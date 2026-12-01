#pragma once

/* Settings imported from the owner's GTA VI FPS Unlocker file.  LPZ remains the
 * only resident game patcher; the original FPS Unlocker ELF must not run too. */
struct fps_compat {
  unsigned fps;
  unsigned res_pct;
  unsigned refresh_hz;
  unsigned output_res;
  unsigned close_fix;
  unsigned motion_blur;
  unsigned low_shadows;
  unsigned low_reflections;
  unsigned low_volumetric;
  unsigned base_highres;
  unsigned daemon;
  unsigned pro_highres;
  unsigned pro_rt_half;
  unsigned pro_taa2u;
  unsigned lod_scale;
  unsigned low_bvh;
};

#define FPS_COMPAT_PATH "/data/gtavi-unlockfps/fps.txt"

/* 1: file loaded; 0: file absent, defaults used; -1: invalid or unsupported.
 * Recognized v1.21 keys are checked. The old rt_reflections key remains a
 * no-op in v1.21 itself, so it is likewise ignored here. */
int fps_compat_load(const char *path, struct fps_compat *out);
