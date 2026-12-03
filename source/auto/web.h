/* gk QoL web UI, served by the resident launcher (single thread: requests are
 * answered while the launcher waits in nap_ms).
 *   GET  /             the page
 *   GET  /api/status   launcher phase, settings, patch states, injector status
 *   POST /api/config   k=v&k=v  -> gk.txt (+ live code patches on a running game)
 *   POST /api/reset    defaults -> gk.txt
 * The injector picks up its live settings from gk.txt within a second. */
#include <sys/select.h>
#include <fcntl.h>
#include <errno.h>
#include "../shared/gk_cfg.h"

static int write_code(pid_t pid, intptr_t addr, const void *buf, size_t len) {
  if (!kernel_proc_copyin(pid, buf, addr, len)) return 0;
  uint8_t probe;
  if (kernel_proc_copyout(pid, addr, &probe, 1)) return -1;
  intptr_t pg = addr & ~0x3fffL; size_t n = ((addr + len + 0x3fff) & ~0x3fffL) - pg;
  int old = kernel_get_vmem_protection(pid, pg, n);
  if (kernel_mprotect(pid, pg, n, PROT_READ | PROT_WRITE | PROT_EXEC)) return -1;
  int rc = kernel_proc_copyin(pid, buf, addr, len);
  kernel_mprotect(pid, pg, n, old);
  return rc;
}
#include "../shared/gk_patches.h"
#include "../boot3/gk_tab.h"
#include "../shared/gk_tab_sync.h"
#include "../mihawk/state.h"

static void tab_push(void);
static int g_web = -1, g_web_port;
static char g_ip[32] = "?";
static const char *g_phase = "starting";
static pid_t g_live_pid;          /* the game, once boot3 has patched it (live patches allowed) */
static struct gk_cfg g_cfg;

static const struct gk_group *const LIVE_GROUPS[] = {&GK_G_VIGNETTE, &GK_G_DOF, &GK_G_DARK_EDGES, &GK_G_LENS_FLARE, &GK_G_INTRO};
static int cfg_want(const struct gk_group *g) {
  if (g == &GK_G_VIGNETTE) return g_cfg.no_vignette;
  if (g == &GK_G_DOF) return g_cfg.no_dof;
  if (g == &GK_G_DARK_EDGES) return g_cfg.no_dark_edges;
  if (g == &GK_G_LENS_FLARE) return g_cfg.no_lens_flare;
  return g_cfg.skip_intro;
}
/* bring the live patches of the running game in line with gk.txt */
static void live_patches(void) {
  if (g_live_pid <= 0 || find_game() != g_live_pid) return;
  for (size_t i = 0; i < sizeof LIVE_GROUPS / sizeof LIVE_GROUPS[0]; i++) {
    const struct gk_group *g = LIVE_GROUPS[i];
    if (!g->live) continue;
    const char *why; int before = gk_group_state(g_live_pid, g);
    if (before == cfg_want(g)) continue;
    gk_group_set(g_live_pid, g, cfg_want(g), 1, &why);
    char line[200]; snprintf(line, sizeof line, "web UI: %s %s", g->name, why); logf2(line);
  }
}

static void local_ip(void) {   /* the address the LAN reaches us on: a UDP connect sends nothing */
  int s = socket(AF_INET, SOCK_DGRAM, 0); if (s < 0) return;
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(53); a.sin_addr.s_addr = htonl(0x08080808);
  socklen_t l = sizeof a;
  if (!connect(s, (struct sockaddr *)&a, sizeof a) && !getsockname(s, (struct sockaddr *)&a, &l))
    inet_ntop(AF_INET, &a.sin_addr, g_ip, sizeof g_ip);
  close(s);
}
static int web_init(void) {
  gk_cfg_load(&g_cfg);
  if (access(GK_CFG_PATH, F_OK)) gk_cfg_save(&g_cfg);   /* first run: write the defaults so they can be read and edited */
  for (int port = GK_WEB_PORT; port < GK_WEB_PORT + 3; port++) {
    int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0;
    int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons((uint16_t)port); a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (!bind(s, (struct sockaddr *)&a, sizeof a) && !listen(s, 8)) {
      fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
      g_web = s; g_web_port = port; local_ip(); return 1;
    }
    close(s);
  }
  return 0;
}

static const char PAGE[] =
#include "web_page.h"
;

static void send_all(int c, const char *p, size_t n) {
  while (n) { ssize_t w = write(c, p, n); if (w <= 0) return; p += w; n -= (size_t)w; }
}
static void reply(int c, const char *code, const char *type, const char *body, size_t n) {
  char h[256];
  int hl = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", code, type, n);
  send_all(c, h, (size_t)hl); send_all(c, body, n);
}
static void status_json(char *o, size_t sz) {
  char cfg[1024]; gk_cfg_json(&g_cfg, cfg, sizeof cfg);
  char inj[512] = "null";
  FILE *f = fopen(GK_STATUS_PATH, "r");
  if (f) {
    size_t n = fread(inj, 1, sizeof inj - 1, f); fclose(f); inj[n] = 0;
    char *w = strstr(inj, "\"wall\":"); long wall = w ? atol(w + 7) : 0;
    if (!n || inj[0] != '{' || !g_live_pid || (long)time(NULL) - wall > 5) strcpy(inj, "null");   /* stale: injector not running */
  }
  char pat[256]; size_t pn = 0; pat[pn++] = '{';
  for (size_t i = 0; i < sizeof LIVE_GROUPS / sizeof LIVE_GROUPS[0]; i++) {
    int st = g_live_pid > 0 && find_game() == g_live_pid ? gk_group_state(g_live_pid, LIVE_GROUPS[i]) : -2;
    pn += (size_t)snprintf(pat + pn, sizeof pat - pn, "%s\"%s\":%d", i ? "," : "", LIVE_GROUPS[i]->name, st);
  }
  snprintf(pat + pn, sizeof pat - pn, "}");
  snprintf(o, sz, "{\"version\":\"%s\",\"phase\":\"%s\",\"game\":%d,\"ip\":\"%s\",\"port\":%d,\"config\":%s,\"patches\":%s,\"fg\":%s}",
           LPZ_VERSION, g_phase, g_live_pid > 0, g_ip, g_web_port, cfg, pat, inj);
}
static void web_client(int c) {
  struct timeval tv = {1, 0};
  setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv); setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char req[4096]; size_t n = 0; char *body = NULL; long clen = 0;
  while (n < sizeof req - 1) {
    ssize_t r = read(c, req + n, sizeof req - 1 - n); if (r <= 0) break;
    n += (size_t)r; req[n] = 0;
    if (!body && (body = strstr(req, "\r\n\r\n"))) {
      body += 4;
      char *cl = strcasestr(req, "Content-Length:"); clen = cl ? atol(cl + 15) : 0;
      if (clen < 0 || clen > (long)(sizeof req - 1 - (size_t)(body - req))) clen = 0;
    }
    if (body && (long)(req + n - body) >= clen) break;
  }
  req[n] = 0;
  if (!body) { reply(c, "400 Bad Request", "text/plain", "bad request", 11); return; }
  body[clen] = 0;
  static char out[4096];
  if (!strncmp(req, "GET / ", 6) || !strncmp(req, "GET /index.html ", 16)) {
    reply(c, "200 OK", "text/html; charset=utf-8", PAGE, sizeof PAGE - 1);
  } else if (!strncmp(req, "GET /api/status ", 16)) {
    status_json(out, sizeof out); reply(c, "200 OK", "application/json", out, strlen(out));
  } else if (!strncmp(req, "POST /api/config ", 17) || !strncmp(req, "POST /api/reset ", 16)) {
    struct gk_cfg nc = g_cfg; int k = 1;
    if (req[6] == 'r') gk_cfg_defaults(&nc); else k = gk_cfg_parse(&nc, body, "&\n");
    int saved = k > 0 && gk_cfg_save(&nc);
    if (saved) {
      g_cfg = nc; live_patches(); tab_push();
      char line[160]; snprintf(line, sizeof line, "web UI: %s (%d values)", req[6] == 'r' ? "reset to defaults" : "settings saved", k); logf2(line);
    }
    snprintf(out, sizeof out, "{\"ok\":%s,\"changed\":%d}", saved ? "true" : "false", k);
    reply(c, saved ? "200 OK" : "400 Bad Request", "application/json", out, strlen(out));
  } else reply(c, "404 Not Found", "text/plain", "not found", 9);
}
/* gk tab in the game's Settings: the rows' values live in game memory. A changed row -> gk.txt; a changed gk.txt
 * (web UI, overlay menu) -> the rows. */
static uint32_t g_tab_last[GKT_NVALS];
static int g_tab_on;   /* 1 once the tab is seen installed in this game */
static void tab_push(void) {
  if (!g_tab_on) return;
  uint32_t v[GKT_NVALS]; gkt_values(&g_cfg, v);
  for (int i = 0; i < GKT_NVALS; i++) if (v[i] != g_tab_last[i]) kernel_proc_copyin(g_live_pid, &v[i], BASE + GKT_VALS[i].rva, 4);
  memcpy(g_tab_last, v, sizeof v);
}
static void tab_sync(void) {
  if (g_live_pid <= 0) { g_tab_on = 0; return; }
  if (!g_tab_on) {
    const struct gkt_line *h = &GKT_LINES[GKT_NLINES - 2];   /* the tab hook */
    uint8_t b[8];
    if (kernel_proc_copyout(g_live_pid, BASE + h->rva, b, h->len) || memcmp(b, h->new_, h->len)) return;
    g_tab_on = 1; memset(g_tab_last, 0xff, sizeof g_tab_last); tab_push(); logf2("gk tab: found in the game's Settings");
    return;
  }
  uint32_t cur[GKT_NVALS]; struct gk_cfg n = g_cfg; int changed = 0;
  for (int i = 0; i < GKT_NVALS; i++) {
    if (kernel_proc_copyout(g_live_pid, BASE + GKT_VALS[i].rva, &cur[i], 4)) return;
    if (cur[i] == g_tab_last[i]) continue;
    int *f = gkt_field(&n, GKT_VALS[i].key); if (!f) continue;
    int old = *f; char item[48];
    snprintf(item, sizeof item, "%s=%d", GKT_VALS[i].key, gkt_to_cfg(GKT_VALS[i].key, cur[i]));
    if (gk_cfg_parse(&n, item, "&") != 1) continue;   /* out of range: ignored, the row is put back below */
    if (!strcmp(GKT_VALS[i].key, "drs_min") && n.drs_min > n.drs_max) n.drs_max = n.drs_min < 50 ? 50 : n.drs_min;
    if (!strcmp(GKT_VALS[i].key, "drs_max") && n.drs_min > n.drs_max) n.drs_min = n.drs_max;
    if (*f != old) changed = 1;
  }
  if (changed && gk_cfg_save(&n)) {
    g_cfg = n; live_patches(); logf2("gk tab: settings changed in the game's Settings");
  }
  tab_push();   /* puts back rejected values and the other end of the DRS range */
}
/* the in-game menus write gk.txt too: pick their changes up */
static void cfg_watch(void) {
  static long last_ms;
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  long now = ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
  if (now - last_ms < 250) return;
  last_ms = now;
  tab_sync();
  static int tick; if (++tick % 4) return;   /* gk.txt once a second */
  struct gk_cfg n; gk_cfg_load(&n);
  if (!memcmp(&n, &g_cfg, sizeof n)) return;
  g_cfg = n; live_patches(); tab_push();
}
/* diagnostics: flight recorder. Every 100 ms while the game runs, one line per change of frame gen's counters or
 * the GK tab's memory, synced to disk so it survives a crash: /data/lpz/flight.txt */
static void __attribute__((unused)) flight(void) {
  static FILE *fl; static long last_ms; static char prev[512];
  if (g_live_pid <= 0) return;
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  long now = ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
  if (now - last_ms < 100) return;
  last_ms = now;
  if (!fl) { fl = fopen("/data/lpz/flight.txt", "w"); if (!fl) return; }
  struct mh_state s; memset(&s, 0, sizeof s);
  int ok = !kernel_proc_copyout(g_live_pid, MH_STATE_ADDR, &s, sizeof s);
  uint32_t v[GKT_NVALS] = {0}; uint64_t m0[13] = {0};
  if (g_tab_on) {
    for (int i = 0; i < GKT_NVALS; i++) kernel_proc_copyout(g_live_pid, BASE + GKT_VALS[i].rva, &v[i], 4);
    kernel_proc_copyout(g_live_pid, BASE + 0xe7c5500 + 0x40 + 4 * GKT_NVALS + 4, m0, sizeof m0);   /* first member record */
  }
  char line[512]; int n = 0;
  n += snprintf(line + n, sizeof line - n, "st%d fg%d stage%d calls%lu gen%lu solo%u sk_sp%lu sk_bad%lu sk_wait%lu wrc%d words%u spmin%u menu%u |",
                ok, s.fg_on, s.stage, (unsigned long)s.calls, (unsigned long)s.gen_frames, s.solo_frames, (unsigned long)s.skip_space,
                (unsigned long)s.skip_bad, (unsigned long)s.skip_wait, s.wait_rc, s.last_words, s.sp_min, s.menu_open);
  for (int i = 0; i < GKT_NVALS && n < (int)sizeof line - 16; i++) n += snprintf(line + n, sizeof line - n, " %u", v[i]);
  n += snprintf(line + n, sizeof line - n, " | m0 %lx %lx %lx %lx", (unsigned long)m0[6], (unsigned long)m0[7], (unsigned long)m0[9], (unsigned long)m0[10]);
  /* calls/gen/solo change every frame: compare the rest only, but print the full line */
  char key[512]; const char *bar = strchr(line, '|'); snprintf(key, sizeof key, "%d %d %lu %lu %lu %u %s", s.fg_on, s.stage, (unsigned long)s.skip_space, (unsigned long)s.skip_bad, (unsigned long)s.skip_wait, s.menu_open, bar ? bar : "");
  static long last_full;
  if (strcmp(key, prev) || now - last_full >= 2000) {
    strcpy(prev, key); last_full = now;
    fprintf(fl, "%ld.%03ld %s\n", (long)ts.tv_sec, ts.tv_nsec / 1000000L, line); fflush(fl); fsync(fileno(fl));
  }
}
static void web_poll(int ms) {
  cfg_watch();
#ifdef GK_FLIGHT
  flight();   /* diagnostics build only: frame-gen counters and tab memory to /data/lpz/flight.txt */
#endif
  if (g_web < 0) { usleep((useconds_t)ms * 1000); return; }
  fd_set rd; FD_ZERO(&rd); FD_SET(g_web, &rd);
  struct timeval tv = {ms / 1000, (ms % 1000) * 1000};
  if (select(g_web + 1, &rd, NULL, NULL, &tv) <= 0) return;
  for (int i = 0; i < 8; i++) {
    int c = accept(g_web, NULL, NULL); if (c < 0) break;
    fcntl(c, F_SETFL, fcntl(c, F_GETFL) & ~O_NONBLOCK);
    web_client(c); close(c);
  }
}
