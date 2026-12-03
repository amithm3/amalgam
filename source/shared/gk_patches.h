#pragma once
/* Visual QoL patches for GTA VI 01.002.001 (PPSA38500), the same RVAs gk's
 * boot3 uses (runtime address = 0x400000 + rva). No vignette, no dark edges and
 * no depth of field are Amalgam's own patches, written against the game code.
 * No lens flare and skip intro logos are still VI-Patch's byte sequences
 * (src/patches.h), credited in the README, until Amalgam's own replace them.
 *
 * Every group is all-or-nothing: it is written only when every site holds
 * the stock bytes (to switch on) or the patched bytes (to switch off).
 * Anything else (another tool's version, a different game build) is left
 * exactly as it is.
 *
 * The includer defines BASE and
 *   static int write_code(pid_t, intptr_t, const void *, size_t);
 * before including this file. */
#include <stdint.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

struct gk_site { uint32_t rva; uint8_t len; const char *orig, *patch; };
struct gk_group {
  const char *name;
  const struct gk_site *s; int n;
  int live;    /* 0: next launch only; 1: one byte per site, safe on a running game; 2: running game paused for the write */
};

/* No vignette (Amalgam's own): the timecycle code applies the speed/aim vignette modifiers in two blocks.
 * Block 1 runs when a state byte == 1: compare with 0xff instead (never true). Block 2 is skipped when
 * (al & 0x40) == 0 or bl: test al with 0 instead, so the skip is always taken. One byte each: live-safe. */
static const struct gk_site GK_VIGNETTE[] = {
  {0xa722ae, 1, "01", "ff"},   /* cmp byte [state], 1  ->  cmp byte [state], 0xff */
  {0xa724c4, 1, "40", "00"},   /* test al, 0x40        ->  test al, 0 */
};
/* No depth of field (Amalgam's own): the depth-of-field setup has its own "off" path (mode = 0, also stored at
 * +0x1b8) that it takes when a capability check fails. Make that branch unconditional (je -> jmp), one byte. */
static const struct gk_site GK_DOF[] = {
  {0x40253d4, 1, "74", "eb"},
};
/* No dark edges (Amalgam's own): the post-effects edge gradient reads five runtime parameters. Point those loads at
 * Amalgam's own neutral constants (1.0 x4, then zeros) in the RELRO page slack; only RIP displacements change. */
#define GK_EDGE_CONST_RVA 0xa3eff00u
static const uint8_t GK_EDGE_CONST[32] = {0, 0, 0x80, 0x3f, 0, 0, 0x80, 0x3f, 0, 0, 0x80, 0x3f, 0, 0, 0x80, 0x3f};
static const struct gk_site GK_DARK_EDGES[] = {
  {0x64b7466, 8, "c5f81005fe2b2e07", "c5f81005928af303"},     /* -> 1.0 x4 */
  {0x64b7481, 8, "c5fa1005ff2b2e07", "c5fa1005878af303"},     /* -> 0 */
  {0x64b748f, 9, "c5f8c605f42b2e074c", "c5f8c605788af3034c"}, /* -> 0 */
  {0x64b754b, 8, "c5fa10058d2b2e07", "c5fa1005bd89f303"},     /* -> 0 */
  {0x64b7559, 9, "c5f8c605822b2e074c", "c5f8c605ae89f3034c"}, /* -> 0 */
};
/* No lens flare: the perf-mode timecycle slot applies PhotoMode_LensFlaresMin (instruction layout changes: launch only) */
static const struct gk_site GK_LENS_FLARE[] = {
  {0xa7300e, 4, "2c5e924b", "94ade917"},
  {0xa72ff4, 4, "2c5e924b", "94ade917"},
  {0xa727e9, 23, "c4c17a1086f4010000c5f057c9c5f82ec10f87ec070000", "c5fa100577a34509e9f607000090909090909090909090"},
};
/* Skip intro logos: the Rockstar logo movie is skipped (start-up only) */
static const struct gk_site GK_INTRO[] = {
  {0x4477f50, 16, "e94be8ffffcccccccccccccccccccccc", "817f04a45f0e057502ebe8e940e8ffff"},
  {0x4477f43, 9, "cccccccccccccccccc", "c7470801000000eb0f"},
};
#define GK_GROUP(name, arr, live) {name, arr, (int)(sizeof arr / sizeof arr[0]), live}
static const struct gk_group GK_G_VIGNETTE = GK_GROUP("no_vignette", GK_VIGNETTE, 1);
static const struct gk_group GK_G_DOF = GK_GROUP("no_dof", GK_DOF, 1);
static const struct gk_group GK_G_DARK_EDGES = GK_GROUP("no_dark_edges", GK_DARK_EDGES, 2);
static const struct gk_group GK_G_LENS_FLARE = GK_GROUP("no_lens_flare", GK_LENS_FLARE, 0);
static const struct gk_group GK_G_INTRO = GK_GROUP("skip_intro", GK_INTRO, 0);

static int gk_hex(const char *h, uint8_t *out, int len) {
  for (int i = 0; i < len; i++) {
    unsigned v = 0;
    for (int j = 0; j < 2; j++) {
      char c = h[i * 2 + j]; v <<= 4;
      if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
      else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
      else return 0;
    }
    out[i] = (uint8_t)v;
  }
  return h[len * 2] == 0;
}

/* -1 unknown bytes (or unreadable), 0 stock, 1 patched */
static int gk_group_state(pid_t pid, const struct gk_group *g) {
  int orig = 1, done = 1;
  for (int i = 0; i < g->n; i++) {
    uint8_t cur[32], o[32], p[32]; int len = g->s[i].len;
    if (len > 32 || !gk_hex(g->s[i].orig, o, len) || !gk_hex(g->s[i].patch, p, len)) return -1;
    if (kernel_proc_copyout(pid, BASE + g->s[i].rva, cur, (size_t)len)) return -1;
    if (memcmp(cur, o, (size_t)len)) orig = 0;
    if (memcmp(cur, p, (size_t)len)) done = 0;
  }
  return done ? 1 : orig ? 0 : -1;
}

/* Brings group g to want (0 stock, 1 patched). running: the game is not
 * stopped by the caller. Returns the resulting state, -1 if left untouched.
 * why receives a short reason for the log. */
static int gk_group_set(pid_t pid, const struct gk_group *g, int want, int running, const char **why) {
  int st = gk_group_state(pid, g);
  *why = "";
  if (st < 0) { *why = "bytes differ from stock and from the patch (another tool or game version); left as is"; return -1; }
  if (st == want) { *why = want ? "already on" : "already off"; return st; }
  if (running && !g->live) { *why = "applies at the next game launch"; return st; }
  if (want && g->s == GK_DARK_EDGES) {   /* our constants first (all zero before = free; or already ours) */
    uint8_t c[32];
    if (kernel_proc_copyout(pid, BASE + GK_EDGE_CONST_RVA, c, 32) ||
        (memcmp(c, GK_EDGE_CONST, 32) && (write_code(pid, BASE + GK_EDGE_CONST_RVA, GK_EDGE_CONST, 32) ||
         kernel_proc_copyout(pid, BASE + GK_EDGE_CONST_RVA, c, 32) || memcmp(c, GK_EDGE_CONST, 32)))) {
      *why = "could not write the edge constants; left as is"; return st;
    }
  }
  int paused = 0;
  if (running && g->live == 2) {
    if (kill(pid, SIGSTOP)) { *why = "could not pause the game; left as is"; return st; }
    usleep(2000); paused = 1;
  }
  int written = 0, ok = 1;
  for (int i = 0; i < g->n; i++) {
    uint8_t b[32], chk[32]; int len = g->s[i].len;
    gk_hex(want ? g->s[i].patch : g->s[i].orig, b, len);
    if (write_code(pid, BASE + g->s[i].rva, b, (size_t)len) ||
        kernel_proc_copyout(pid, BASE + g->s[i].rva, chk, (size_t)len) || memcmp(chk, b, (size_t)len)) { ok = 0; break; }
    written = i + 1;
  }
  if (!ok) {   /* put back what was written, so the group is never left half done */
    for (int i = 0; i <= written && i < g->n; i++) {
      uint8_t b[32]; int len = g->s[i].len;
      gk_hex(want ? g->s[i].orig : g->s[i].patch, b, len);
      write_code(pid, BASE + g->s[i].rva, b, (size_t)len);
    }
    *why = "write failed; rolled back";
  } else *why = want ? "switched on" : "switched off";
  if (paused) kill(pid, SIGCONT);
  return ok ? want : st;
}
