#pragma once
#include <stddef.h>
#include <stdint.h>

/* Measured on the owner's FW 13.60 console. The title begins at byte 16 of
 * sceKernelGetAppInfo's output; the older LPZ struct mislabeled its first four
 * bytes as app_type and exposed only "38500" through title_id. */
typedef struct {
  uint32_t app_id;
  uint64_t u1;
  char title_id[10];
  char u2[0x40];
} app_info_t;

_Static_assert(offsetof(app_info_t, title_id) == 16, "AppInfo title offset");
_Static_assert(sizeof(app_info_t) == 96, "AppInfo buffer size");

#define GTA6_TITLE_ID "PPSA38500"
