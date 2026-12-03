#include <assert.h>
#include <stdint.h>
#include "../source/shared/drs40.h"

int main(void) {
  struct drs40_ctrl c = {0};
  unsigned fps = 0;
  assert(drs40_step(&c, 1000000, 0, 1, &fps) == 0);
  assert(c.pct == 50);
  assert(drs40_step(&c, 4000000, 111, 1, &fps) == -1);
  assert(c.pct == 45 && fps == 37000);
  assert(drs40_step(&c, 7000000, 222, 1, &fps) == -1);
  assert(c.pct == 40);
  assert(drs40_step(&c, 10000000, 333, 1, &fps) == 0);
  assert(c.pct == 40);  /* bounded at minimum, even if target is missed */
  for (int i = 0; i < 10; i++)
    drs40_step(&c, 13000000ULL + (uint64_t)i * 3000000ULL,
               453 + (uint64_t)i * 120, 1, &fps);
  assert(c.pct == 45);  /* recovery probe after cooldown and stable samples */
  drs40_step(&c, 44000000, 1600, 0, &fps);
  assert(c.pct == 45);  /* focus loss cannot change resolution */
  assert(drs40_scale_bits(50) == 0x3f000000u);
  return 0;
}
