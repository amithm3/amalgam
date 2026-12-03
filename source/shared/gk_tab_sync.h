#pragma once
/* gk tab in the game's Settings: row value <-> gk.txt field. Needs gk_cfg.h and boot3/gk_tab.h. */
static int *gkt_field(struct gk_cfg *c, const char *key) {
  for (int i = 0; i < GK_NKEYS; i++) if (!strcmp(GK_KEYS[i].k, key)) return gk_cfg_field(c, &GK_KEYS[i]);
  return 0;
}
/* what the row shows for a config value (fila 0/2/3 is a 0..2 slider) */
/* sliders are 0-based steps (VI-Patch's convention): Target 0/1 = 30/40, lowest scale 0..5 = 40..65 %,
 * highest scale 0..3 = 50..65 %, queue 0..2 = 0/2/3 */
static uint32_t gkt_from_cfg(const char *key, int v) {
  if (!strcmp(key, "fila")) return v == 3 ? 2u : v == 2 ? 1u : 0u;
  if (!strcmp(key, "fps_target")) return v >= 40 ? 1u : 0u;
  if (!strcmp(key, "drs_min")) return v >= 40 ? (uint32_t)(v - 40) / 5u : 0u;
  if (!strcmp(key, "drs_max")) return v >= 50 ? (uint32_t)(v - 50) / 5u : 0u;
  return (uint32_t)v;
}
static int __attribute__((unused)) gkt_to_cfg(const char *key, uint32_t v) {
  if (!strcmp(key, "fila")) return v >= 2 ? 3 : v == 1 ? 2 : 0;
  if (!strcmp(key, "fps_target")) return v ? 40 : 30;
  if (!strcmp(key, "drs_min")) return 40 + 5 * (int)(v > 5 ? 5 : v);
  if (!strcmp(key, "drs_max")) return 50 + 5 * (int)(v > 3 ? 3 : v);
  return (int)v;
}
/* all row values, in GKT_VALS order */
static void gkt_values(struct gk_cfg *c, uint32_t *out) {
  for (int i = 0; i < GKT_NVALS; i++) { int *f = gkt_field(c, GKT_VALS[i].key); out[i] = f ? gkt_from_cfg(GKT_VALS[i].key, *f) : 0; }
}
