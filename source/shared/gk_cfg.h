#pragma once
/* gk QoL settings: /data/lpz/gk.txt, one key=value per line.
 * Written by the web UI (auto), read by boot3 at game launch and by the
 * injector (mihawk) every second for the live settings. Unknown keys and
 * out-of-range values are ignored, so a damaged file falls back to defaults. */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define GK_CFG_PATH "/data/lpz/gk.txt"
#define GK_STATUS_PATH "/data/lpz/gk_status.txt"
#define GK_WEB_PORT 6161
/* boot3 -> launcher/injector, at the third-buffer record + 0x28: which display path frame generation may use */
#define GK_READY_120 0x12001200u   /* HDMI 120 Hz and the game's dividers: 30->60 or 40->80 */
#define GK_READY_60  0x06000600u   /* 60 Hz display, stock 30 FPS timing restored: LPZ's 30->60 at 60 Hz */
/* boot3 -> launcher: why the launch patches were not applied (one integer, boot3's result code) */
#define GK_BOOT3_RESULT "/data/lpz/boot3_result.txt"
static inline const char *gk_boot3_reason(int r) {
  switch (r) {
  case -1: return "Amalgam: game version not supported (needs GTA VI 01.002.001); frame generation off";
  case -2: return "Amalgam: loaded too late. Close GTA VI, load Amalgam, then start the game";
  case -5: case -8: case -9:
           return "Amalgam: another patcher (FPS Unlocker, ViceTuner, VI-Patch, patch XML) changed the game first. Load Amalgam alone";
  case -11: return "Amalgam: a launch patch failed; frame generation off this session (see /data/lpz/boot3.txt)";
  case 0:  return "Amalgam: the game did not finish loading in time; frame generation off this session";
  default: return "Amalgam: launch patches not applied; frame generation off (see /data/lpz/boot3.txt)";
  }
}

struct gk_cfg {
  /* live, applied by the injector */
  int fg;              /* frame generation on/off */
  int fps_target;      /* real FPS the game is held at: 30 (-> 60 shown) or 40 (-> 80 shown) */
  int drs_min, drs_max;/* internal render scale range, percent (40..65, steps of 5) */
  int sharp;           /* RCAS sharpness index 0..6 (4 = default) */
  int fila;            /* frame queue: 0 unlimited, 2 lower lag, 3 smoother */
  /* live, applied to the game's code by the launcher */
  int no_vignette, no_dof, no_dark_edges;
  /* next game launch (boot3) */
  int no_lens_flare, skip_intro;
  int low_shadows, low_volumetric, low_reflections, low_bvh, motion_blur;
  int weather_fix, close_fix;
  /* in-game menu */
  int fps_counter, menu_combo, fg_combo;
  int game_menu;       /* gk tab in GTA VI's own Settings (next start) */
  int multi_session;   /* 1: patch every game start in one console boot; 0: gk's one session per boot */
  /* diagnostics (next start): leave one part of gk out to find a conflict */
  int dbg_no_mihawk, dbg_no_pad, dbg_no_pool, dbg_no_visual;
  int dbg_pool_extra;  /* extra memory freed from the game's main pool at launch, in 64 MB steps (0..4) */   /* combos: index into the menu's list (0 L1+R1+Right, 1 L1+R1+Left, ...) */
};

struct gk_key { const char *k; size_t off; int lo, hi, step; };
#define GK_K(name, lo, hi, step) {#name, offsetof(struct gk_cfg, name), lo, hi, step}
static const struct gk_key GK_KEYS[] = {
  GK_K(fg, 0, 1, 1), GK_K(fps_target, 30, 40, 10), GK_K(drs_min, 40, 65, 5), GK_K(drs_max, 40, 65, 5),
  GK_K(sharp, 0, 6, 1), GK_K(fila, 0, 3, 1),
  GK_K(no_vignette, 0, 1, 1), GK_K(no_dof, 0, 1, 1), GK_K(no_dark_edges, 0, 1, 1),
  GK_K(no_lens_flare, 0, 1, 1), GK_K(skip_intro, 0, 1, 1),
  GK_K(low_shadows, 0, 1, 1), GK_K(low_volumetric, 0, 1, 1), GK_K(low_reflections, 0, 1, 1),
  GK_K(low_bvh, 0, 1, 1), GK_K(motion_blur, 0, 1, 1),
  GK_K(weather_fix, 0, 1, 1), GK_K(close_fix, 0, 1, 1),
  GK_K(fps_counter, 0, 1, 1), GK_K(menu_combo, 0, 6, 1), GK_K(fg_combo, 0, 6, 1), GK_K(game_menu, 0, 1, 1), GK_K(multi_session, 0, 1, 1),
  GK_K(dbg_no_mihawk, 0, 1, 1), GK_K(dbg_no_pad, 0, 1, 1), GK_K(dbg_no_pool, 0, 1, 1), GK_K(dbg_no_visual, 0, 1, 1), GK_K(dbg_pool_extra, 0, 4, 1),
};
#define GK_NKEYS ((int)(sizeof GK_KEYS / sizeof GK_KEYS[0]))

static inline void gk_cfg_defaults(struct gk_cfg *c) {
  memset(c, 0, sizeof *c);
  c->fg = 1; c->fps_target = 40; c->drs_min = 55; c->drs_max = 65; c->sharp = 4; c->fila = 3;
  c->no_vignette = 1; c->no_dark_edges = 1; c->skip_intro = 1;
  c->low_bvh = 1;                 /* the drs65-stockgfx profile: stock shadows/volumetrics/reflections, lighter RT */
  c->weather_fix = 1; c->close_fix = 1;
  c->menu_combo = 0; c->fg_combo = 1; c->game_menu = 1; c->multi_session = 1;
}
static inline int *gk_cfg_field(struct gk_cfg *c, const struct gk_key *k) { return (int *)((char *)c + k->off); }

/* one "key=value" pair; returns 1 if it was a known key with a valid value */
static inline int gk_cfg_set(struct gk_cfg *c, const char *key, size_t klen, long v) {
  for (int i = 0; i < GK_NKEYS; i++) {
    const struct gk_key *k = &GK_KEYS[i];
    if (strlen(k->k) != klen || memcmp(k->k, key, klen)) continue;
    if (v < k->lo || v > k->hi || (v - k->lo) % k->step) return 0;
    if (!strcmp(k->k, "fila") && v == 1) return 0;
    *gk_cfg_field(c, k) = (int)v;
    return 1;
  }
  return 0;
}
static inline void gk_cfg_fix(struct gk_cfg *c) {
  if (c->menu_combo == c->fg_combo) c->fg_combo = (c->menu_combo + 1) % 7;
  if (c->drs_min > c->drs_max) { int t = c->drs_min; c->drs_min = c->drs_max; c->drs_max = t; }
}
/* parses "k=v" items split by any of seps (newline for the file, '&' for a web form) */
static inline int gk_cfg_parse(struct gk_cfg *c, const char *s, const char *seps) {
  int n = 0;
  while (*s) {
    size_t len = strcspn(s, seps);
    const char *eq = memchr(s, '=', len);
    if (eq) {
      char num[16]; size_t nl = len - (size_t)(eq + 1 - s);
      if (nl && nl < sizeof num) {
        memcpy(num, eq + 1, nl); num[nl] = 0;
        char *end; long v = strtol(num, &end, 10);
        while (*end == ' ' || *end == '\r') end++;
        if (end != num && !*end) n += gk_cfg_set(c, s, (size_t)(eq - s), v);
      }
    }
    s += len; if (*s) s++;
  }
  gk_cfg_fix(c);
  return n;
}
static inline int gk_cfg_load(struct gk_cfg *c) {
  gk_cfg_defaults(c);
  FILE *f = fopen(GK_CFG_PATH, "r"); if (!f) return 0;
  char buf[2048]; size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f); buf[n] = 0;
  gk_cfg_parse(c, buf, "\n");
  return 1;
}
static inline int gk_cfg_save(const struct gk_cfg *c) {
  FILE *f = fopen(GK_CFG_PATH ".tmp", "w"); if (!f) return 0;
  struct gk_cfg *m = (struct gk_cfg *)c;
  for (int i = 0; i < GK_NKEYS; i++) fprintf(f, "%s=%d\n", GK_KEYS[i].k, *gk_cfg_field(m, &GK_KEYS[i]));
  int ok = !fclose(f);
  return ok && !rename(GK_CFG_PATH ".tmp", GK_CFG_PATH);
}
/* JSON object of every key */
static inline int gk_cfg_json(const struct gk_cfg *c, char *out, size_t sz) {
  size_t n = 0; struct gk_cfg *m = (struct gk_cfg *)c;
  n += (size_t)snprintf(out + n, sz - n, "{");
  for (int i = 0; i < GK_NKEYS && n < sz; i++)
    n += (size_t)snprintf(out + n, sz - n, "%s\"%s\":%d", i ? "," : "", GK_KEYS[i].k, *gk_cfg_field(m, &GK_KEYS[i]));
  if (n < sz) n += (size_t)snprintf(out + n, sz - n, "}");
  return n < sz;
}
