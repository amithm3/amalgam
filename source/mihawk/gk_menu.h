/* gk in-game menu (GK_MENU): LPZ's overlay, font and controller hook, showing gk's own settings.
 * The menu edits gk.txt, the same file as the web UI: the injector's once-a-second tick applies the
 * live settings, the launcher applies the live code patches, boot3 reads the rest at the next launch.
 * Included by menu_logic.h in place of LPZ's ui_build and menu_tick. */
static void apply_live(pid_t pid);
static void ui_push(pid_t pid);
static void notify(const char *);

static struct gk_cfg g_mc;   /* what the menu shows and edits */
enum { MK_TOGGLE, MK_CHOICE, MK_COMBO, MK_PAGE, MK_BACK, MK_CLOSE };
struct mitem { int kind; const char *label; size_t off; const int *vals; int n; const char *const *names; int restart, page; };
#define MOFF(f) offsetof(struct gk_cfg, f)
static const int V_TARGET[] = {30, 40};            static const char *const N_TARGET[] = {"30 -> 60", "40 -> 80"};
static const int V_MIN[] = {40, 45, 50, 55, 60, 65}; static const char *const N_MIN[] = {"40%", "45%", "50%", "55%", "60%", "65%"};
static const int V_MAX[] = {50, 55, 60, 65};       static const char *const N_MAX[] = {"50%", "55%", "60%", "65%"};
static const int V_SHARP[] = {0, 1, 2, 3, 4, 5, 6};
static const int V_FILA[] = {0, 2, 3};             static const char *const N_FILA[] = {"Unlimited", "Lower lag", "Smoother"};
static const struct mitem P_MAIN[] = {
  {MK_TOGGLE, "Frame generation", MOFF(fg), 0, 0, 0, 0, 0},
  {MK_CHOICE, "Target", MOFF(fps_target), V_TARGET, 2, N_TARGET, 0, 0},
  {MK_CHOICE, "Lowest render scale", MOFF(drs_min), V_MIN, 6, N_MIN, 0, 0},
  {MK_CHOICE, "Highest render scale", MOFF(drs_max), V_MAX, 4, N_MAX, 0, 0},
  {MK_CHOICE, "Sharpness", MOFF(sharp), V_SHARP, 7, 0, 0, 0},
  {MK_CHOICE, "Latency vs smoothness", MOFF(fila), V_FILA, 3, N_FILA, 0, 0},
  {MK_TOGGLE, "FPS counter", MOFF(fps_counter), 0, 0, 0, 0, 0},
  {MK_PAGE, "Visual fixes  >", 0, 0, 0, 0, 0, 1},
  {MK_PAGE, "Graphics and game fixes  >", 0, 0, 0, 0, 0, 2},
  {MK_CLOSE, "Close", 0, 0, 0, 0, 0, 0},
};
static const struct mitem P_VIS[] = {
  {MK_TOGGLE, "No vignette", MOFF(no_vignette), 0, 0, 0, 0, 0},
  {MK_TOGGLE, "No dark edges", MOFF(no_dark_edges), 0, 0, 0, 0, 0},
  {MK_TOGGLE, "No depth of field", MOFF(no_dof), 0, 0, 0, 0, 0},
  {MK_TOGGLE, "No lens flare *", MOFF(no_lens_flare), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Skip intro logos *", MOFF(skip_intro), 0, 0, 0, 1, 0},
  {MK_BACK, "<  Back", 0, 0, 0, 0, 0, 0},
};
static const struct mitem P_GFX[] = {
  {MK_TOGGLE, "Low shadows *", MOFF(low_shadows), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Low volumetrics *", MOFF(low_volumetric), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Low reflections *", MOFF(low_reflections), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Low RT BVH *", MOFF(low_bvh), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Motion blur *", MOFF(motion_blur), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Weather fix *", MOFF(weather_fix), 0, 0, 0, 1, 0},
  {MK_TOGGLE, "Close fix *", MOFF(close_fix), 0, 0, 0, 1, 0},
  {MK_COMBO, "Menu shortcut", MOFF(menu_combo), 0, 0, 0, 0, 0},
  {MK_COMBO, "On/off shortcut", MOFF(fg_combo), 0, 0, 0, 0, 0},
  {MK_BACK, "<  Back", 0, 0, 0, 0, 0, 0},
};
static const struct { const struct mitem *it; int n; const char *title; } PAGES[] = {
  {P_MAIN, (int)(sizeof P_MAIN / sizeof P_MAIN[0]), "  Amalgam"},
  {P_VIS, (int)(sizeof P_VIS / sizeof P_VIS[0]), "  Amalgam  >  Visual fixes"},
  {P_GFX, (int)(sizeof P_GFX / sizeof P_GFX[0]), "  Amalgam  >  Graphics and game fixes"},
};
static int *mval(const struct mitem *m) { return (int *)((char *)&g_mc + m->off); }

static void ui_build(void) {
  memset(g_ui, 0, sizeof g_ui);
  *(uint32_t *)g_ui = g_menu_open ? 1u : 0u;
  ui_line(0, 5, PAGES[g_page].title);
  ui_line(1, 3, g_page == 0 ? "  GTA VI  ·  LSFG frame generation" : g_page == 1 ? "  Live, except *" : "  * applies after a console restart");
  char v[48];
  for (int i = 0; i < PAGES[g_page].n; i++) {
    const struct mitem *m = &PAGES[g_page].it[i]; int sel = g_sel == i, row = 3 + i;
    switch (m->kind) {
    case MK_TOGGLE: ui_item(row, sel, m->label, *mval(m) ? "On" : "Off"); break;
    case MK_CHOICE: {
      const char *name = "?";
      for (int k = 0; k < m->n; k++) if (m->vals[k] == *mval(m)) name = m->names ? m->names[k] : SHARP_NAME[k];
      ui_item(row, sel, m->label, name); } break;
    case MK_COMBO: ui_item(row, sel, m->label, COMBOS[*mval(m) % NCOMBOS].name); break;
    default: ui_action(row, sel, m->label);
    }
  }
  snprintf(v, sizeof v, "  Quick on/off: %s", COMBOS[g_mc.fg_combo % NCOMBOS].name);
  ui_line(13, 3, v);
  ui_line(14, 3, g_page ? "  D-pad: select and change  ·  O: back" : "  D-pad: select and change  ·  O: close");
  ui_line(15, 4, g_msg[0] ? g_msg : "");
}

static uint32_t g_prev_b;
static uint64_t g_hold_menu_ms, g_hold_fg_ms, g_repeat_ms;
static int g_combo_fired;
static void menu_save(FILE *log) {
  if (!gk_cfg_save(&g_mc)) { snprintf(g_msg, sizeof g_msg, "  Could not save gk.txt"); return; }
  if (log) fprintf(log, "in-game menu: settings saved\n");
}
static void menu_change(const struct mitem *m, int d) {
  int *v = mval(m);
  if (m->kind == MK_TOGGLE) *v = !*v;
  else if (m->kind == MK_COMBO) {
    int other = m->off == MOFF(menu_combo) ? g_mc.fg_combo : g_mc.menu_combo;
    do *v = (*v + NCOMBOS + d) % NCOMBOS; while (*v == other);
  } else {
    int k = 0; for (int q = 0; q < m->n; q++) if (m->vals[q] == *v) k = q;
    *v = m->vals[(k + m->n + d) % m->n];
    if (g_mc.drs_min > g_mc.drs_max) {   /* keep the range valid: move the other end along */
      if (m->off == MOFF(drs_min)) g_mc.drs_max = g_mc.drs_min < 50 ? 50 : g_mc.drs_min;
      else g_mc.drs_min = g_mc.drs_max;
    }
  }
  g_msg[0] = 0;
  if (m->restart) snprintf(g_msg, sizeof g_msg, "  Applies after a console restart");
}
/* called about every 10 ms with the raw buttons (before the mask) */
static void menu_tick(pid_t pid, uint32_t b, uint64_t now_ms, FILE *log) {
  uint32_t cm = COMBOS[g_set.c_menu].mask, cf = COMBOS[g_set.c_fg].mask;
  uint32_t pressed = b & ~g_prev_b;
  int changed = 0, save = 0;
  if ((b & cm) == cm) { if (!g_hold_menu_ms) g_hold_menu_ms = now_ms; } else g_hold_menu_ms = 0;
  if ((b & cf) == cf) { if (!g_hold_fg_ms) g_hold_fg_ms = now_ms; } else g_hold_fg_ms = 0;
  if (!(b & (cm | cf))) g_combo_fired = 0;
  if (!g_combo_fired && g_hold_menu_ms && now_ms - g_hold_menu_ms >= 400) {
    g_combo_fired = 1; g_menu_open = !g_menu_open; g_msg[0] = 0; g_page = 0; g_sel = 0;
    if (g_menu_open) gk_cfg_load(&g_mc);   /* the web UI may have changed it */
    changed = 1; apply_live(pid);          /* frame gen pauses while the menu is open */
    if (log) fprintf(log, "in-game menu %s\n", g_menu_open ? "opened" : "closed");
  } else if (!g_combo_fired && g_hold_fg_ms && now_ms - g_hold_fg_ms >= 400) {
    g_combo_fired = 1;
    gk_cfg_load(&g_mc); g_mc.fg = !g_mc.fg; save = 1;
    g_set.fg = g_mc.fg; apply_live(pid);   /* at once; the tick sees the same value in gk.txt */
    notify(g_mc.fg ? "Amalgam: frame generation ON" : "Amalgam: frame generation OFF");
    changed = 1;
  } else if (g_menu_open && !(b & (BT_L1 | BT_R1))) {
    uint32_t nav = pressed;
    if (b & (BT_UP | BT_DOWN)) {
      if (pressed & (BT_UP | BT_DOWN)) g_repeat_ms = now_ms + 350;
      else if (now_ms >= g_repeat_ms) { nav |= b & (BT_UP | BT_DOWN); g_repeat_ms = now_ms + 120; }
    }
    int nit = PAGES[g_page].n;
    if (nav & BT_UP) { g_sel = (g_sel + nit - 1) % nit; changed = 1; }
    if (nav & BT_DOWN) { g_sel = (g_sel + 1) % nit; changed = 1; }
    const struct mitem *m = &PAGES[g_page].it[g_sel];
    int d = (pressed & BT_RIGHT) ? 1 : (pressed & BT_LEFT) ? -1 : (pressed & BT_CROSS) ? 1 : 0;
    if (d) {
      changed = 1;
      switch (m->kind) {
      case MK_PAGE: if (pressed & (BT_CROSS | BT_RIGHT)) { g_page = m->page; g_sel = 0; g_msg[0] = 0; } break;
      case MK_BACK: if (pressed & (BT_CROSS | BT_LEFT)) { g_sel = 6 + g_page; g_page = 0; g_msg[0] = 0; } break;
      case MK_CLOSE: if (pressed & BT_CROSS) { g_menu_open = 0; apply_live(pid); } break;
      default: menu_change(m, d); save = 1;
      }
    }
    if (pressed & BT_CIRCLE) {
      if (g_page) { g_sel = 6 + g_page; g_page = 0; g_msg[0] = 0; }
      else { g_menu_open = 0; apply_live(pid); }
      changed = 1;
    }
    if (!g_menu_open && log) fprintf(log, "in-game menu closed\n");
  }
  g_prev_b = b;
  if (save) menu_save(log);
  if (changed) ui_push(pid);
}
