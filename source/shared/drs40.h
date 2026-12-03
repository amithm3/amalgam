#pragma once
#include <stdint.h>
#include <string.h>

/* Experimental base-PS5 profile. Percentages scale GTA VI's internal image;
 * the VideoOut buffer and the LSFG optical-flow scale remain unchanged. */
#define GK_DRS_START_PCT 50   /* fallback; Amalgam starts at gk.txt's drs_max */
#define GK_DRS_MIN_PCT 40
#define GK_DRS_MAX_PCT 50
#define GK_DRS_STEP_PCT 5
/* QoL build: the range comes from gk.txt (web UI) and can change while playing */
static unsigned g_drs_min __attribute__((unused)) = GK_DRS_MIN_PCT;
static unsigned g_drs_max __attribute__((unused)) = GK_DRS_MAX_PCT;
static unsigned g_drs_fps __attribute__((unused)) = 40;   /* real FPS target: 30 or 40 */

static inline uint32_t drs40_scale_bits(unsigned pct) {
  float scale = pct / 100.0f;
  uint32_t bits;
  memcpy(&bits, &scale, sizeof bits);
  return bits;
}
/* the percentage whose float bits these are (40..65 in steps of 5), 0 if none */
static inline unsigned drs40_pct_from_bits(uint32_t bits) {
  for (unsigned p = 40; p <= 65; p += GK_DRS_STEP_PCT) if (drs40_scale_bits(p) == bits) return p;
  return 0;
}

struct drs40_ctrl {
  unsigned pct, good_windows, cooldown_windows, samples;
  uint64_t last_us, last_calls;
};

/* One sample spans approximately three seconds of actual game flip calls.
 * A 40-FPS cap hides spare capacity, so recovery is a slow, reversible probe.
 * A slow sample reduces resolution; no controller can fix a CPU-bound dip. */
static inline int drs40_step(struct drs40_ctrl *c, uint64_t now_us,
                             uint64_t calls, int active, unsigned *fps_milli) {
  if (!c->pct) c->pct = GK_DRS_START_PCT;
  if (!active || !c->last_us || calls < c->last_calls || now_us <= c->last_us ||
      now_us - c->last_us > 6000000ULL) {
    c->last_us = now_us;
    c->last_calls = calls;
    c->good_windows = 0;
    return 0;
  }
  uint64_t dt = now_us - c->last_us;
  if (dt < 3000000ULL) return 0;
  uint64_t frames = calls - c->last_calls;
  c->last_us = now_us;
  c->last_calls = calls;
  unsigned fps = (unsigned)(frames * 1000000000ULL / dt);
  if (fps_milli) *fps_milli = fps;
  c->samples++;
  if (c->cooldown_windows) c->cooldown_windows--;
  if (fps < g_drs_fps * 1000u - 1500u) {
    c->good_windows = 0;
    c->cooldown_windows = 6;
    if (c->pct > g_drs_min) {
      c->pct -= GK_DRS_STEP_PCT;
      return -1;
    }
  } else if (fps >= g_drs_fps * 1000u - 500u) {
    if (c->good_windows < 5) c->good_windows++;
    if (c->good_windows >= 5 && !c->cooldown_windows && c->pct < g_drs_max) {
      c->good_windows = 0;
      c->cooldown_windows = 6;
      c->pct += GK_DRS_STEP_PCT;
      return 1;
    }
  } else {
    c->good_windows = 0;
  }
  return 0;
}
