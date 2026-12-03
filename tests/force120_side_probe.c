#include <assert.h>
#include <string.h>
#include "../source/boot3/force120.h"

int main(void) {
  uint8_t code[sizeof force120_template];
  force120_build(code);
#ifdef GK_60HZ_SIDE
  const uint8_t nop[5] = {0x90, 0x90, 0x90, 0x90, 0x90};
  assert(!memcmp(code + 0x3d, nop, sizeof nop));
#else
  const uint8_t call[5] = {0x41, 0xff, 0x54, 0x24, 0x10};
  assert(!memcmp(code + 0x3d, call, sizeof call));
#endif
  return 0;
}
