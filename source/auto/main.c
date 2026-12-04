/* Menoli auto - maestro residente da frame gen do GTA VI.
 * Fica rodando: dispara o boot3 (espera o jogo abrir e aplica heap + 3o buffer na abertura) e,
 * quando o 3o buffer estiver registrado, dispara o MihawkGen (ligado ate o jogo fechar).
 * Um elf so: o boot3 e o MihawkGen vao embutidos aqui (.incbin) e sao enviados da memoria ao carregador local
 * (127.0.0.1:9021). Nada precisa ficar em /data/lpz/bin. */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <ps5/kernel.h>
#ifdef GK_EXIT_GUARD
#include "../shared/game_exit_guard.h"
#define kernel_proc_copyin game_exit_guard_copyin
#define kernel_proc_copyout game_exit_guard_copyout
#endif
#include "../shared/fps_compat.h"
#include "../shared/app_info.h"
int sceKernelGetAppInfo(pid_t pid, app_info_t *info);
int sceNotificationSend(int userId, bool isLogged, const char *payload);
int sceKernelSetProcessName(const char *name);
static void notify(const char *msg) {
  char buf[512];
  snprintf(buf, sizeof buf, "{\"rawData\":{\"viewTemplateType\":\"InteractiveToastTemplateB\",\"channelType\":\"Downloads\",\"useCaseId\":\"IDC\",\"toastOverwriteType\":\"No\",\"isImmediate\":true,\"priority\":100,\"viewData\":{\"message\":{\"body\":\"%s\"}},\"platformViews\":{}},\"createdDateTime\":\"2026-01-01T00:00:00.000Z\",\"expirationDuration\":0,\"queueType\":\"NotificationQueue\",\"viewTemplateType\":\"InteractiveToastTemplateB\",\"localNotificationId\":\"lpzfg\"}", msg);
  sceNotificationSend(0xFE, true, buf);
}
static pid_t find_game(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}; size_t sz = 0; pid_t found = -1;
  if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return -1;
  void *buf = malloc(sz); if (!buf || sysctl(mib, 4, buf, &sz, NULL, 0)) return -1;
  for (char *p = buf; p < (char *)buf + sz;) { struct kinfo_proc *ki = (struct kinfo_proc *)p; p += ki->ki_structsize;
    app_info_t ai; memset(&ai, 0, sizeof ai);
    if (!sceKernelGetAppInfo(ki->ki_pid, &ai) && !strcmp(ki->ki_comm, "eboot.bin") && !strcmp(ai.title_id, GTA6_TITLE_ID)) { found = ki->ki_pid; break; } }
  free(buf); return found;
}
#define BASE 0x400000
#ifndef LPZ_VERSION
#define LPZ_VERSION "dev"   /* build.sh passes the git version */
#endif
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
static FILE *g_log;
static void logf2(const char *msg) { if (g_log) { fprintf(g_log, "%s\n", msg); fflush(g_log); } }
/* os dois payloads embutidos (caminhos passados pelo build: -DBOOT3_ELF / -DMIHAWK_ELF) */
#define STR2(x) #x
#define STR(x) STR2(x)
#define EMBED(name, file) __asm__(".section .rodata\n.balign 16\n.global " #name "\n" #name ":\n.incbin \"" file "\"\n" \
  ".global " #name "_end\n" #name "_end:\n.previous\n"); extern const unsigned char name[], name##_end[];
EMBED(elf_boot3, STR(BOOT3_ELF))
EMBED(elf_mihawk, STR(MIHAWK_ELF))
/* manda um ELF (da memoria) para o carregador local (elfldr) */
static int launch(const unsigned char *p, const unsigned char *end) {
  int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return -2;
  struct sockaddr_in a; memset(&a, 0, sizeof a); a.sin_family = AF_INET; a.sin_port = htons(9021); a.sin_addr.s_addr = htonl(0x7f000001);
  if (connect(s, (struct sockaddr *)&a, sizeof a)) { close(s); return -3; }
  int rc = 0;
  while (p < end) { size_t n = end - p > 65536 ? 65536 : (size_t)(end - p); ssize_t w = write(s, p, n); if (w <= 0) { rc = -4; break; } p += w; }
  close(s); return rc;
}
/* Third display buffer: 2 = ready in either SDR or HDR; 3 = HDR was blocked. */
static uint32_t third_buffer_state(pid_t pid) {
  uint32_t st = 0; kernel_proc_copyout(pid, BASE + 0xE7C6F80, &st, 4); return st;
}
/* o desbloqueador (gtavi-unlockfps: FPS 30, resolucao, sombras, volumetricos, motion blur, correcoes) ja roda? */
static int unlocker_running(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}; size_t sz = 0; int found = 0;
  if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return 0;
  void *buf = malloc(sz); if (!buf || sysctl(mib, 4, buf, &sz, NULL, 0)) { free(buf); return 0; }
  for (char *p = buf; p < (char *)buf + sz;) { struct kinfo_proc *ki = (struct kinfo_proc *)p; p += ki->ki_structsize;
    if (strstr(ki->ki_comm, "gtavi_fps") || strstr(ki->ki_comm, "unlockfps") ||
        strstr(ki->ki_comm, "ViceTuner") || strstr(ki->ki_comm, "vicetuner")) { found = 1; break; } }
  free(buf); return found;
}
/* one LPZ at a time: a second launcher (loaded again without a full restart; rest mode keeps payloads alive) would run its
 * own boot3 and injector on the same game - they race, one fakes a crash for the other (p13+p14, p16+p17). The running
 * launcher stamps /data/lpz/auto.pid with its pid, the boot time and the time, every few seconds; a fresh stamp from this
 * boot means one is running. (A process-name check did not work on the console.) */
static long boot_time(void) {
  int mib[2] = {CTL_KERN, KERN_BOOTTIME}; struct timeval tv; size_t sz = sizeof tv;
  return sysctl(mib, 2, &tv, &sz, NULL, 0) ? 0 : (long)tv.tv_sec;
}
static void heartbeat(void) {   /* at most every 5 s: a 40-byte file */
  static long last; long now = (long)time(NULL); if (last && now - last < 5) return; last = now;
  FILE *pf = fopen("/data/lpz/auto.pid", "w"); if (pf) { fprintf(pf, "%d %ld %ld\n", getpid(), boot_time(), (long)time(NULL)); fclose(pf); }
}
static int another_launcher(void) {
  FILE *pf = fopen("/data/lpz/auto.pid", "r"); int op = 0; long ob = 0, ot = 0;
  if (pf) { if (fscanf(pf, "%d %ld %ld", &op, &ob, &ot) != 3) op = 0; fclose(pf); }
  long now = (long)time(NULL);
  if (op > 0 && op != getpid() && ob && ob == boot_time() && now - ot >= 0 && now - ot < 15) return 1;
  heartbeat(); return 0;
}
#include "web.h"
/* waits ms milliseconds while answering the web UI */
static void nap_ms(unsigned ms) {
  struct timespec t0, t; clock_gettime(CLOCK_MONOTONIC, &t0);
  for (;;) {
    heartbeat();
    clock_gettime(CLOCK_MONOTONIC, &t);
    long el = (t.tv_sec - t0.tv_sec) * 1000L + (t.tv_nsec - t0.tv_nsec) / 1000000L;
    if (el >= (long)ms) return;
    long left = (long)ms - el; web_poll(left < 100 ? (int)left : 100);
  }
}
static void nap(unsigned s) { nap_ms(s * 1000u); }
int main(void) {
  sceKernelSetProcessName("Amalgam.elf");   /* instead of the loader's generic payload.elf */
  mkdir("/data/lpz", 0777);
  if (another_launcher()) { notify("Amalgam: already running - restart the console to load a different version"); return 1; }
  g_log = fopen("/data/lpz/auto.txt", "w");
  logf2("lpz framegen auto " LPZ_VERSION ": residente");
  { char line[160];
    if (web_init()) snprintf(line, sizeof line, "web UI: http://%s:%d", g_ip, g_web_port);
    else snprintf(line, sizeof line, "web UI: could not open a port (%d-%d busy)", GK_WEB_PORT, GK_WEB_PORT + 2);
    logf2(line); }
  /* o que a frame gen precisa do GTA VI FPS Unlocker agora vem no proprio LPZ (boot3). Se ele estiver rodando junto,
   * ele pode destravar o FPS (o padrao dele e fps=60) e brigar com as mesmas correcoes: avisa. */
  if (unlocker_running()) {
    logf2("GTA VI FPS Unlocker or ViceTuner already running; refusing concurrent game patches");
    notify("Amalgam: stop the FPS Unlocker / ViceTuner before loading Amalgam");
    remove("/data/lpz/auto.pid");
    return 1;
  }
#ifdef GK_LSFG_ONLY
  /* Check the private pack before boot3 changes GTA VI's render heap or
   * display buffers. The injector performs the full bounds check later. */
  FILE *pack = fopen("/data/lpz/lossless.pack", "rb");
  char magic[8] = {0}; uint32_t abi = 0;
  int pack_ok = pack && fread(magic, 1, sizeof magic, pack) == sizeof magic &&
      fread(&abi, 1, sizeof abi, pack) == sizeof abi &&
      !memcmp(magic, "LPZPACK1", sizeof magic) && abi == 2;
  if (pack) fclose(pack);
  if (!pack_ok) {
    logf2("private lossless.pack missing or wrong ABI; refusing game patches");
    notify("Amalgam: copy your private lossless.pack to /data/lpz first");
    remove("/data/lpz/auto.pid");
    return 1;
  }
#endif
  #ifndef LPZ_HEADLESS
  struct fps_compat fps;
  if (fps_compat_load(FPS_COMPAT_PATH, &fps) != 1) {
    logf2("fps.txt missing or unsupported; refusing game patches");
    notify("Amalgam: check fps.txt; this build needs FPS 30/60 and explicit refresh_hz");
    remove("/data/lpz/auto.pid");
    return 1;
  }
  notify("Amalgam " LPZ_VERSION ": merged payload waiting for GTA VI");
  #else
#ifdef GK_LSFG_ONLY
  { char msg[160];
    if (g_web >= 0) snprintf(msg, sizeof msg, "Amalgam " LPZ_VERSION ": waiting for GTA VI. Settings: http://%s:%d", g_ip, g_web_port);
    else snprintf(msg, sizeof msg, "Amalgam " LPZ_VERSION ": waiting for GTA VI (web UI unavailable)");
    notify(msg); }
#else
  notify("Amalgam " LPZ_VERSION ": LPZ-only payload waiting for GTA VI");
#endif
  #endif
  for (int ciclo = 1; ; ciclo++) {
    char line[160];
    /* 1. sem jogo: dispara o boot3 (ele espera o jogo para sempre) */
    g_phase = "waiting for GTA VI to close (it was already open)";
    while (find_game() > 0) nap(2);              /* (se ligou com o jogo aberto, espera ele fechar) */
    g_phase = "waiting for GTA VI to start";
    remove(GK_BOOT3_RESULT);
    int r = launch(elf_boot3, elf_boot3_end);
    snprintf(line, sizeof line, "ciclo %d: boot3 disparado rc=%d", ciclo, r); logf2(line);
    if (r) { nap(10); continue; }
    /* 2. espera o jogo abrir e o 3o buffer ser registrado */
    pid_t pid = -1;
    for (;;) { pid = find_game(); if (pid > 0) break; nap_ms(250); }
    g_phase = "game starting: patching at launch";
    int ok = 0;
    /* rede de seguranca: o boot3 congela o jogo (SIGSTOP) para aplicar as correcoes; se ele cair no meio, o jogo
     * ficaria parado para sempre. Nos primeiros 30 s, manda SIGCONT a cada segundo (sem efeito se ja esta rodando). */
    int hdr = 0, boot3_fail = 1;
    for (int t = 0; t < 2400 && find_game() == pid; t++) {   /* QoL: every 250 ms (was 1 s), same 10 min limit */
      if (t >= 12 && t < 120 && t % 4 == 0) kill(pid, SIGCONT);
      uint32_t st = third_buffer_state(pid);
      if (st == 2) { ok = 1; break; }
      if (st == 3) { hdr = 1; break; }
      if (t % 4 == 0) { FILE *rf = fopen(GK_BOOT3_RESULT, "r");   /* boot3 gave up: no need to wait for the buffer */
        if (rf) { if (fscanf(rf, "%d", &boot3_fail) != 1) boot3_fail = -99; fclose(rf); break; } }
      nap_ms(250);
    }
    uint8_t display_fmt = 0;
    if (ok) kernel_proc_copyout(pid, BASE + 0xE7BBA94, &display_fmt, sizeof display_fmt);
    snprintf(line, sizeof line, "ciclo %d: jogo pid=%d 3o buffer=%d hdr_bloqueado=%d formato=%u (%s)",
             ciclo, pid, ok, hdr, display_fmt, display_fmt == 24 ? "HDR" : display_fmt == 28 ? "SDR" : "unknown"); logf2(line);
    if (hdr) {
      g_phase = "HDR display buffer rejected: frame generation off this session";
#ifdef GK_HDR_AUTO
      notify("Amalgam: HDR display buffer was rejected; frame generation left off");
#else
      notify("Amalgam: HDR is not supported yet - turn off HDR in PS5 settings");
#endif
    } else if (ok) {
      g_live_pid = pid; live_patches();           /* settings changed since boot3 read gk.txt */
      g_phase = "waiting for gameplay: frame generation starts by itself";
      nap(2);                                     /* QoL: was 8 s; the injector's gameplay gate checks the display itself */
      if (find_game() == pid) {
#ifdef GK_HDR_BUFFER_ONLY
        logf2("HDR buffer-only diagnostic: third buffer registered; GPU generator deliberately not started");
        notify("Amalgam HDR buffer-only diagnostic: no generated frames this session");
#else
#ifdef GK_HDR_AUTO
        /* boot3 confirms HDMI 120 Hz and the game divider patch before the
         * generator can choose SDR or HDR. A 60 Hz fallback stays untouched. */
        uint32_t ready120 = 0;
        for (int t = 0; t < 15 && find_game() == pid; t++) {
          if (!kernel_proc_copyout(pid, BASE + 0xE7C6F80 + 0x28, &ready120, sizeof ready120) &&
              (ready120 == GK_READY_120 || ready120 == GK_READY_60)) break;
          nap(1);
        }
        if (ready120 == GK_READY_60) {
          logf2("60 Hz display: frame generation 30 -> 60 at 60 Hz (40 -> 80 needs 120 Hz)");
          notify("Amalgam: 60 Hz display, frame generation runs 30 -> 60");
        }
        if (ready120 != GK_READY_120 && ready120 != GK_READY_60) {
          logf2("120 Hz was not confirmed; frame generation left off in this game session");
          notify("Amalgam: 120 Hz could not be confirmed; frame generation left off");
        } else {
#endif
        if (g_cfg.dbg_no_mihawk) { logf2("diagnostic: frame-gen process not started"); g_phase = "diagnostic: frame generation not started"; r = 0; }
        else r = launch(elf_mihawk, elf_mihawk_end);
        snprintf(line, sizeof line, "ciclo %d: frame gen disparada rc=%d", ciclo, r); logf2(line);
        g_phase = r ? "frame generation could not be started (see auto.txt)" : "waiting for gameplay: frame generation starts by itself";
#ifdef GK_HDR_AUTO
        }
#endif
#endif
      }
    } else {
      if (boot3_fail != 1) {
        snprintf(line, sizeof line, "ciclo %d: boot3 result %d: %s", ciclo, boot3_fail, gk_boot3_reason(boot3_fail)); logf2(line);
        g_phase = gk_boot3_reason(boot3_fail) + 9;   /* without the "Amalgam: " prefix */
        notify(gk_boot3_reason(boot3_fail));
      } else {
        g_phase = "third display buffer missing: frame generation not started";
        notify(find_game() == pid ? "Amalgam: the game did not register its display buffers in 10 min; frame generation not started"
                                  : "Amalgam: GTA VI closed before frame generation could start");
      }
    }
    /* 3. espera o jogo fechar */
    while (find_game() == pid) nap(1);
    g_live_pid = 0;
    g_phase = "game closed";
    snprintf(line, sizeof line, "ciclo %d: jogo fechou", ciclo); logf2(line);
#ifdef GK_ONE_SESSION
    /* gk held one game session per boot after a console power-off on a third close (INCIDENT-V6-THIRD-CLOSE.md,
     * cause unproven, before its exit-state guard). multi_session=1 (default) rearms for the next game start. */
    if (!g_cfg.multi_session) {
      logf2("one-session mode: no new boot3 or injector until a cold reboot");
      g_phase = "game closed: restart the console to play with frame generation again";
      for (;;) nap(10);  /* keep auto.pid fresh, preventing a second launcher */
    }
    logf2("relaunch allowed: patching the next game start too");
#endif
    nap(2);
  }
  return 0;
}
