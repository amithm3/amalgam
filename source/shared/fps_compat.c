#include "fps_compat.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *trim(char *s) {
  while (isspace((unsigned char)*s)) s++;
  char *e = s + strlen(s);
  while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
  return s;
}

static int number(const char *s, unsigned *out) {
  char *end;
  errno = 0;
  if (!*s || *s == '-') return -1;
  unsigned long v = strtoul(s, &end, 10);
  if (errno || *trim(end) || v > 0xffffffffUL) return -1;
  *out = (unsigned)v;
  return 0;
}

int fps_compat_load(const char *path, struct fps_compat *out) {
  if (!path || !out) return -1;
  *out = (struct fps_compat){
    .fps = 30, .res_pct = 50, .refresh_hz = 60, .output_res = 0,
    .close_fix = 1, .motion_blur = 1
  };
  FILE *f = fopen(path, "r");
  if (!f) return errno == ENOENT ? 0 : -1;
  char line[256];
  int bad = 0;
  while (fgets(line, sizeof line, f)) {
    if (!strchr(line, '\n') && !feof(f)) { bad = 1; break; }
    char *comment = strchr(line, '#');
    if (comment) *comment = 0;
    char *key = trim(line);
    if (!*key) continue;
    char *eq = strchr(key, '=');
    if (!eq) { bad = 1; break; }
    *eq++ = 0;
    key = trim(key);
    eq = trim(eq);
    unsigned *dst = 0;
    if (!strcmp(key, "fps")) dst = &out->fps;
    else if (!strcmp(key, "res_pct")) dst = &out->res_pct;
    else if (!strcmp(key, "refresh_hz")) dst = &out->refresh_hz;
    else if (!strcmp(key, "output_res")) dst = &out->output_res;
    else if (!strcmp(key, "close_fix")) dst = &out->close_fix;
    else if (!strcmp(key, "motion_blur")) dst = &out->motion_blur;
    else if (!strcmp(key, "low_shadows")) dst = &out->low_shadows;
    else if (!strcmp(key, "low_reflections")) dst = &out->low_reflections;
    else if (!strcmp(key, "low_volumetric")) dst = &out->low_volumetric;
    else if (!strcmp(key, "base_highres")) dst = &out->base_highres;
    else if (!strcmp(key, "daemon")) dst = &out->daemon;
    else if (!strcmp(key, "pro_highres")) dst = &out->pro_highres;
    else if (!strcmp(key, "pro_rt_half")) dst = &out->pro_rt_half;
    else if (!strcmp(key, "pro_taa2u")) dst = &out->pro_taa2u;
    else if (!strcmp(key, "lod_scale")) dst = &out->lod_scale;
    else if (!strcmp(key, "low_bvh")) dst = &out->low_bvh;
    /* v1.21 deliberately ignores the old rt_reflections setting.  Reject any
     * other unknown key, since a newer setting might affect frame timing or
     * graphics and should never be silently dropped by this merged build. */
    if (!dst && strcmp(key, "rt_reflections")) { bad = 1; break; }
    if (dst && number(eq, dst)) { bad = 1; break; }
  }
  if (ferror(f)) bad = 1;
  fclose(f);
  if (bad || (out->fps != 30 && out->fps != 60) ||
      (out->res_pct != 50 && out->res_pct != 55 && out->res_pct != 60 &&
       out->res_pct != 65 && out->res_pct != 67) ||
      (out->refresh_hz != 60 && out->refresh_hz != 120) ||
      (out->fps == 60 && out->refresh_hz != 120) ||
      out->output_res != 0 || out->close_fix > 1 ||
      out->motion_blur > 1 || out->low_shadows > 1 ||
      out->low_reflections > 1 || out->low_volumetric > 1 ||
      out->base_highres != 0 || out->daemon > 1 ||
      out->pro_highres != 0 || out->pro_rt_half != 0 ||
      out->pro_taa2u != 0 || out->lod_scale != 0 ||
      out->low_bvh > 1) return -1;
  return 1;
}
