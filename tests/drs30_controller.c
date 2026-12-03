#include <assert.h>
#include <stdint.h>
#include "../source/shared/drs40.h"

int main(void) {
  struct drs40_ctrl c = {0};
  unsigned fps = 0;
  assert(GK_DRS_LOW_FPS_MILLI == 28500u);
  assert(GK_DRS_HIGH_FPS_MILLI == 29500u);
  assert(drs40_step(&c, 1000000, 0, 1, &fps) == 0);
  assert(drs40_step(&c, 4000000, 84, 1, &fps) == -1);
  assert(c.pct == 45 && fps == 28000);
  assert(drs40_step(&c, 7000000, 168, 1, &fps) == -1);
  assert(c.pct == 40 && fps == 28000);
  for (int i = 0; i < 11; i++)
    drs40_step(&c, 10000000ULL + (uint64_t)i * 3000000ULL,
               258 + (uint64_t)i * 90, 1, &fps);
  assert(c.pct == 45);
  drs40_step(&c, 43000000ULL, 1261, 0, &fps);
  assert(c.pct == 45);
  return 0;
}
