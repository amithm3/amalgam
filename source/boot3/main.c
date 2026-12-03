/* Menoli boot3 - na abertura: 3o buffer de tela (intercepta o registro dos buffers do jogo,
 * acrescentando um nosso no mesmo conjunto) + reduz o heap de render ("transient") do GTA VI na abertura, para sobrar
 * memoria direta livre (para a frame gen). Nao altera arquivos: so a memoria do processo.
 *
 * Fluxo: rodar com o jogo FECHADO -> espera o GTA VI abrir (ate 10 min) -> congela o processo
 * (SIGSTOP) -> confere os bytes originais e que o heap ainda nao foi criado -> troca
 * 0x2d80 paginas (728 MB) por HEAP_PAGES -> descongela. Log em /data/lpz/boot3.txt
 * Baseado nos enderecos publicados pelo ps5-fpsunlocker-gta6 (base_highres). */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <time.h>
#include <ps5/kernel.h>
#ifdef GK_EXIT_GUARD
#include "../shared/game_exit_guard.h"
#define kernel_proc_copyin game_exit_guard_copyin
#define kernel_proc_copyout game_exit_guard_copyout
#endif
#include "../shared/fps_compat.h"
#ifdef GK_DRS40
#include "../shared/drs40.h"
#include "../mihawk/state.h"
#define DRS_SCALE_ADDR (MH_STATE_ADDR + __builtin_offsetof(struct mh_state, drs_scale_bits))
#if !defined(LPZ_HEADLESS) || !defined(LPZ_TIMING_ONLY) || !defined(GK_FOCUS_PAUSE)
#error GK_DRS40 requires the headless timing and focus profile
#endif
#if defined(GK_60HZ_SIDE) && (!defined(GK_DRS40) || !defined(GK_HDR_AUTO))
#error GK_60HZ_SIDE requires the v0.9 DRS and HDR profile
#endif
#endif
#include "../shared/app_info.h"
#if defined(GK_HDR_AUTO) && (!defined(LPZ_HEADLESS) || !defined(LPZ_TIMING_ONLY) || defined(LPZ_NO_120))
#error GK_HDR_AUTO requires the tested headless 120 Hz timing profile
#endif
#ifndef LPZ_NO_120
#include "force120.h"
#endif
#ifdef FOUR_BUF
#include "cave4.h"   /* versao Private: 3o e 4o buffer (quadro extra quando o jogo atrasa) */
#else
#include "cave.h"
#endif
#ifdef GK_DRS40
_Static_assert((DRS_SCALE_ADDR & 3) == 0, "DRS scale must be 4-byte aligned");
_Static_assert(CAVE_STATE + 0x80 <= MH_STATE_ADDR, "third-buffer state overlaps Mihawk state");
_Static_assert(DRS_SCALE_ADDR + 4 <= MH_STATE_ADDR + 0xF00, "DRS scale exceeds Mihawk state cave");
#endif
int sceKernelGetAppInfo(pid_t pid, app_info_t *info);
int sceNotificationSend(int userId, bool isLogged, const char *payload);
static void notify(const char *msg) {
  char buf[512];
  snprintf(buf, sizeof buf, "{\"rawData\":{\"viewTemplateType\":\"InteractiveToastTemplateB\",\"channelType\":\"Downloads\",\"useCaseId\":\"IDC\",\"toastOverwriteType\":\"No\",\"isImmediate\":true,\"priority\":100,\"viewData\":{\"message\":{\"body\":\"%s\"}},\"platformViews\":{}},\"createdDateTime\":\"2026-01-01T00:00:00.000Z\",\"expirationDuration\":0,\"queueType\":\"NotificationQueue\",\"viewTemplateType\":\"InteractiveToastTemplateB\",\"localNotificationId\":\"lpzfg\"}", msg);
  sceNotificationSend(0xFE, true, buf);
}
#define BASE            0x400000UL
#ifndef LPZ_VERSION
#define LPZ_VERSION "dev"   /* build.sh passes the git version */
#endif
#define HEAP_IMM        (BASE + 0x3e0fb70)   /* b8 50350000 (Pro) bb 802d0000 (base) */
#define HEAP_CREATED    (BASE + 0xe3d1f20)   /* qword: paginas do heap, 0 ate ser criado */
#define HEAP_PAGES_STOCK 0x2d80u             /* 728 MB em paginas de 64 KB */
#ifdef FOUR_BUF
#define POOL_CUT         0xA000000ULL        /* 160 MB: 2 buffers de tela (64) + MihawkGen (94) */
#else
#define POOL_CUT         0x8000000ULL        /* 128 MB tirados do pool principal */
#endif
static const uint8_t STOCK[10] = {0xb8, 0x50, 0x35, 0x00, 0x00, 0xbb, 0x80, 0x2d, 0x00, 0x00};
static const uint32_t POOL_RVAS[10] = {0xc7a3e1u, 0xc7a627u, 0x148f3b7u, 0x64a230eu, 0x67a2cf2u,
                                       0x8480de4u, 0x84811d7u, 0x85443a4u, 0x8b032ecu, 0x8b03968u};
static const uint64_t POOL_STOCK = 0x185c00000ULL;
static const uint64_t POOL_NEW = 0x185c00000ULL - POOL_CUT;
static struct fps_compat g_fps;

static FILE *g_log;
static long ms_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000L + t.tv_nsec / 1000000L; }

static pid_t find_game(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0}; size_t sz = 0; pid_t found = -1;
  if (sysctl(mib, 4, NULL, &sz, NULL, 0)) return -1;
  sz += 16 * 1024;
  void *buf = malloc(sz); if (!buf) return -1;
  if (sysctl(mib, 4, buf, &sz, NULL, 0)) { free(buf); return -1; }
  for (char *p = buf; p < (char *)buf + sz;) { struct kinfo_proc *ki = (struct kinfo_proc *)p; if (ki->ki_structsize <= 0) break; p += ki->ki_structsize;
    if (strcmp(ki->ki_comm, "eboot.bin")) continue;
    app_info_t ai; memset(&ai, 0, sizeof ai);
    if (!sceKernelGetAppInfo(ki->ki_pid, &ai) && !strcmp(ai.title_id, GTA6_TITLE_ID)) { found = ki->ki_pid; break; } }
  free(buf); return found;
}
static int write_code(pid_t pid, intptr_t addr, const void *buf, size_t len) {
  if (!kernel_proc_copyin(pid, buf, addr, len)) return 0;
  uint8_t probe;   /* process gone or address not mapped: do not touch its memory map */
  if (kernel_proc_copyout(pid, addr, &probe, 1)) return -1;
  intptr_t pg = addr & ~0x3fffL; size_t n = ((addr + len + 0x3fff) & ~0x3fffL) - pg;
  int old = kernel_get_vmem_protection(pid, pg, n);
  if (kernel_mprotect(pid, pg, n, PROT_READ | PROT_WRITE | PROT_EXEC)) return -1;
  int rc = kernel_proc_copyin(pid, buf, addr, len);
  kernel_mprotect(pid, pg, n, old);
  return rc;
}
static void restore_pool(pid_t pid) {
  for (int i = 9; i >= 0; i--) {
    uint64_t now;
    if (!kernel_proc_copyout(pid, BASE + POOL_RVAS[i], &now, 8) && now == POOL_NEW)
      write_code(pid, BASE + POOL_RVAS[i], &POOL_STOCK, 8);
  }
}

/* The original FPS Unlocker writes these exact game-version sites.  In this
 * merged build boot3 owns them; a second FPS Unlocker must not run. */
struct fps_site { uint32_t rva; uint8_t len, orig[8], patch[8]; uint64_t ctx; };
static struct fps_site g_fps_sites[] = {
  {0x3f73e51u, 6, {0x8b,0x83,0x1c,0x0e,0x00,0x00}, {0}, 0x3e0bbde362dba7f3ULL},
  {0x40d2be1u, 7, {0x41,0x8b,0x86,0x04,0x02,0x00,0x00}, {0}, 0x612e1eaefff59585ULL},
  {0x3f73ecdu, 6, {0x8b,0x80,0x14,0x06,0x00,0x00}, {0xb8,0xb8,0x0b,0x00,0x00,0x90}, 0x93cde36a8c8b7db0ULL},
  {0x41ec831u, 8, {0xc5,0xfa,0x11,0x05,0x67,0xec,0x9b,0x06}, {0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90}, 0x5f713fd4d534090cULL},
  {0x44a326eu, 1, {0x3c}, {0x78}, 0x688b4cbd1a0b7ff8ULL},
  {0x44a3288u, 1, {0x3d}, {0x79}, 0xdb5a92473b057f4fULL},
  {0x851c81eu, 1, {0x3c}, {0x78}, 0xcc6f0a5e40303bcdULL},
  {0x851c838u, 1, {0x3d}, {0x79}, 0xf393f34de076068cULL},
  {0x852228cu, 1, {0x3c}, {0x78}, 0x3cb180183b575878ULL},
  {0x85222a7u, 1, {0x3d}, {0x79}, 0x585096add6e63974ULL}
};
#define FPS_SITES (sizeof g_fps_sites / sizeof g_fps_sites[0])
static void u32le(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static uint64_t context_hash(const uint8_t *p) {
  uint64_t h = 0xcbf29ce484222325ULL;
  for (int i = 0; i < 64; i++) h = (h ^ p[i]) * 0x100000001b3ULL;
  return h;
}
static int fps_preflight(pid_t pid) {
  const size_t n = FPS_SITES;  /* validate the 120 Hz group before modifying anything */
  u32le(g_fps_sites[0].patch + 1, g_fps.fps);
  g_fps_sites[0].patch[0] = 0xb8; g_fps_sites[0].patch[5] = 0x90;
  u32le(g_fps_sites[1].patch + 1, g_fps.fps);
  g_fps_sites[1].patch[0] = 0xb8; g_fps_sites[1].patch[5] = 0x66; g_fps_sites[1].patch[6] = 0x90;
  for (size_t i = 0; i < n; i++) {
    uint8_t now[64]; struct fps_site *s = &g_fps_sites[i];
    if (kernel_proc_copyout(pid, BASE + s->rva - 32, now, sizeof now) ||
        context_hash(now) != s->ctx || memcmp(now + 32, s->orig, s->len)) {
      fprintf(g_log, "fps preflight: site %zu (%#x) changed; no memory modified\n", i, s->rva);
      return -1;
    }
  }
  return 0;
}
#if !defined(LPZ_HEADLESS) || defined(LPZ_TIMING_ONLY)
static int fps_apply(pid_t pid) {
  const size_t n = 4;  /* 120 Hz dividers wait for confirmed HDMI negotiation */
  /* These instructions must be patched before game startup.  The live RAM
   * frame-time globals are initialized later, so Mihawk updates them after
   * the game has reached its in-game stage. */
  size_t code_done = 0;
  for (; code_done < n; code_done++) {
    struct fps_site *s = &g_fps_sites[code_done]; uint8_t now[8];
    if (write_code(pid, BASE + s->rva, s->patch, s->len) ||
        kernel_proc_copyout(pid, BASE + s->rva, now, s->len) || memcmp(now, s->patch, s->len)) goto rollback;
  }
  fprintf(g_log, "fps unlocker timing applied: cap=%u real, requested refresh=%u, target generated=%u, scale=%u%%\n",
          g_fps.fps, g_fps.refresh_hz, g_fps.fps * 2, g_fps.res_pct);
  return 0;
rollback:
  /* Also restore the failed site: a copyin may have written only part of it. */
  if (code_done < n) code_done++;
  while (code_done) { struct fps_site *s = &g_fps_sites[--code_done];
    write_code(pid, BASE + s->rva, s->orig, s->len); }
  fprintf(g_log, "fps unlocker integrated: write failed; rollback attempted\n");
  return -1;
}
#ifdef GK_DRS40
/* Return early timing instructions to stock if the required display gate
 * fails; the live timer is still untouched at this point. */
static int fps_restore_stock(pid_t pid) {
  int ok = 1;
  for (size_t i = 0; i < 4; i++) {
    struct fps_site *s = &g_fps_sites[i];
    uint8_t now[8];
    if (kernel_proc_copyout(pid, BASE + s->rva, now, s->len)) { ok = 0; continue; }
    if (!memcmp(now, s->orig, s->len)) continue;
    if (memcmp(now, s->patch, s->len) ||
        write_code(pid, BASE + s->rva, s->orig, s->len) ||
        kernel_proc_copyout(pid, BASE + s->rva, now, s->len) ||
        memcmp(now, s->orig, s->len)) ok = 0;
  }
#ifdef GK_60HZ_SIDE
  fprintf(g_log, "DRS30: stock FPS timing restore %s\n", ok ? "verified" : "incomplete");
#else
  fprintf(g_log, "DRS40: stock FPS timing restore %s\n", ok ? "verified" : "incomplete");
#endif
  return ok;
}
#endif
#endif
#ifndef LPZ_NO_120
#ifndef GK_60HZ_SIDE
static int fps_apply_120(pid_t pid) {
  size_t done = 0, touched = 0;
  for (; done < 6; done++) {
    struct fps_site *s = &g_fps_sites[4 + done]; uint8_t now = 0;
    if (kernel_proc_copyout(pid, BASE + s->rva, &now, 1) || now != s->orig[0]) goto rollback;
    touched = done + 1;  /* this site may have been partly written */
    if (write_code(pid, BASE + s->rva, s->patch, 1) ||
        kernel_proc_copyout(pid, BASE + s->rva, &now, 1) || now != s->patch[0]) goto rollback;
  }
  fprintf(g_log, "force120hz: six flip-rate dividers applied and verified\n");
  return 1;
rollback:
  while (touched) { struct fps_site *s = &g_fps_sites[4 + --touched];
    write_code(pid, BASE + s->rva, s->orig, 1); }
  fprintf(g_log, "force120hz: divider write failed; rollback attempted\n");
  return 0;
}
#endif

/* Match v1.21's video-output sequence. Every destination is verified before
 * writing; the executable wrapper and symbol block are inert until the
 * single sceVideoOutOpen GOT pointer is changed last. The 60 Hz side build
 * replaces the configure call with NOPs before installing this wrapper. */
static int force120_stage(pid_t pid, const struct force120_syms *syms, uint64_t got) {
  const uint64_t cave_va = BASE + FORCE120_CAVE_RVA;
  uint64_t current_got = 0;
  if (kernel_proc_copyout(pid, BASE + FORCE120_GOT_RVA, &current_got, 8) ||
      current_got != got || got != syms->fn_open) {
    fprintf(g_log, "force120hz: GOT changed before installation; 60 Hz fallback\n"); return 0;
  }
  uint8_t want[sizeof force120_template], cave[sizeof force120_template], symcur[sizeof *syms];
  uint32_t status = 0;
  force120_build(want);
  if (kernel_proc_copyout(pid, cave_va, cave, sizeof cave) ||
      kernel_proc_copyout(pid, BASE + FORCE120_SYM_RVA, symcur, sizeof symcur) ||
      kernel_proc_copyout(pid, BASE + FORCE120_STATUS_RVA, &status, 4)) {
    fprintf(g_log, "force120hz: could not read cave/symbol/status memory; 60 Hz fallback\n"); return 0;
  }
  int clean_cave_zero = 1, clean_cave_cc = 1, clean_sym_zero = 1, clean_sym_cc = 1;
  for (size_t i = 0; i < sizeof cave; i++) { clean_cave_zero &= cave[i] == 0; clean_cave_cc &= cave[i] == 0xcc; }
  for (size_t i = 0; i < sizeof symcur; i++) { clean_sym_zero &= symcur[i] == 0; clean_sym_cc &= symcur[i] == 0xcc; }
  if ((!clean_cave_zero && !clean_cave_cc) || (!clean_sym_zero && !clean_sym_cc) || status) {
    fprintf(g_log, "force120hz: cave/symbol/status already occupied; 60 Hz fallback\n"); return 0;
  }
  if (write_code(pid, BASE + FORCE120_SYM_RVA, syms, sizeof *syms) ||
      write_code(pid, cave_va, want, sizeof want)) {
    fprintf(g_log, "force120hz: failed to stage wrapper; 60 Hz fallback\n"); return 0;
  }
  uint8_t check[sizeof force120_template]; struct force120_syms check_syms;
  if (kernel_proc_copyout(pid, cave_va, check, sizeof check) || memcmp(check, want, sizeof want) ||
      kernel_proc_copyout(pid, BASE + FORCE120_SYM_RVA, &check_syms, sizeof check_syms) || memcmp(&check_syms, syms, sizeof *syms)) {
    fprintf(g_log, "force120hz: staged wrapper verification failed; 60 Hz fallback\n"); return 0;
  }
  if (write_code(pid, BASE + FORCE120_GOT_RVA, &cave_va, 8)) {
    fprintf(g_log, "force120hz: GOT write failed; 60 Hz fallback\n"); return 0;
  }
  uint64_t verify_got = 0;
  if (kernel_proc_copyout(pid, BASE + FORCE120_GOT_RVA, &verify_got, 8) || verify_got != cave_va) {
    write_code(pid, BASE + FORCE120_GOT_RVA, &got, 8);
    fprintf(g_log, "force120hz: GOT verification failed; restoration attempted\n"); return 0;
  }
  return 1;
}

static int force120_negotiate(pid_t pid) {
  struct force120_syms syms = {0}; uint32_t vo = 0;
  uint64_t got = 0; uint32_t status = 0;
  for (unsigned i = 0; i < 800; i++) {
    if (kill(pid, 0)) return 0;
    if (!kernel_dynlib_handle(pid, "libSceVideoOut.sprx", &vo) && vo) {
      syms.fn_open = (uint64_t)kernel_dynlib_dlsym(pid, vo, "sceVideoOutOpen");
      syms.fn_is_supported = (uint64_t)kernel_dynlib_dlsym(pid, vo, "sceVideoOutIsOutputSupported");
      syms.fn_configure = (uint64_t)kernel_dynlib_dlsym(pid, vo, "sceVideoOutConfigureOutput");
      if (syms.fn_open && syms.fn_is_supported && syms.fn_configure &&
          !kernel_proc_copyout(pid, BASE + FORCE120_GOT_RVA, &got, 8) && got == syms.fn_open) break;
    }
    usleep(5000);
  }
  if (!syms.fn_open || !syms.fn_is_supported || !syms.fn_configure || !got) {
    fprintf(g_log, "force120hz: VideoOut symbols/GOT unavailable after 4s; 60 Hz fallback\n"); return 0;
  }
  if (got != syms.fn_open) {
    fprintf(g_log, "force120hz: known GOT slot %#lx != sceVideoOutOpen %#lx; 60 Hz fallback\n", got, syms.fn_open);
    return 0;
  }
  if (kill(pid, SIGSTOP)) {
    fprintf(g_log, "force120hz: could not pause game for GOT installation; 60 Hz fallback\n"); return 0;
  }
  usleep(1000);
  int installed = force120_stage(pid, &syms, got);
  if (kill(pid, SIGCONT)) fprintf(g_log, "force120hz: warning: SIGCONT failed after installation\n");
  if (!installed) return 0;
  fprintf(g_log, "force120hz: sceVideoOutOpen hooked; waiting for HDMI result\n");
  for (unsigned i = 0; i < 300; i++) {
    if (kill(pid, 0)) return 0;
    if (!kernel_proc_copyout(pid, BASE + FORCE120_STATUS_RVA, &status, 4) && (status == 1 || status == 2)) break;
    usleep(50000);
  }
  if (status == 1) {
#ifdef GK_60HZ_SIDE
    fprintf(g_log, "60 Hz gate: display reports 120 Hz support; no mode change, framegen disabled\n");
    return 1;
#else
    fprintf(g_log, "force120hz: HDMI 120 Hz confirmed\n");
    if (fps_apply_120(pid)) {
      const uint8_t auto_lock = 0xff;
      kernel_proc_copyin(pid, &auto_lock, BASE + FORCE120_FRAMELOCK_RVA, 1);
      return 1;
    }
#endif
  }
#ifdef GK_60HZ_SIDE
  if (status == 2) {
    fprintf(g_log, "60 Hz gate: 120 Hz unsupported; leaving default output mode unchanged\n");
    return 2;
  }
  fprintf(g_log, "60 Hz gate: output probe inconclusive (status=%u); framegen disabled\n", status);
#else
  else fprintf(g_log, "force120hz: HDMI result=%u; keeping 60 Hz dividers\n", status);
#endif
  return 0;
}
#endif
/* com o processo congelado: 1 = aplicado, 0 = ainda nao carregado (tentar de novo), <0 = desistir */
static int try_patch(pid_t pid) {
  uint8_t cur[10]; uint64_t created = 0;
  if (kernel_proc_copyout(pid, HEAP_IMM, cur, sizeof cur)) return 0;      /* eboot ainda nao mapeado */
  if (cur[0] == 0 && cur[5] == 0) return 0;
  if (memcmp(cur, STOCK, 10)) {
    fprintf(g_log, "bytes do heap diferentes: "); for (int i = 0; i < 10; i++) fprintf(g_log, "%02x", cur[i]);
    fprintf(g_log, "\n"); return -1;
  }
  if (kernel_proc_copyout(pid, HEAP_CREATED, &created, 8)) return 0;
  if (created) { fprintf(g_log, "tarde demais: heap ja criado (%lu paginas)\n", created); return -2; }
  /* the third-buffer record must be free (zero) before anything is changed: another game patch keeping data there would
   * be overwritten, and would overwrite ours (LPZ PR #12 found one at the old address 0xE7C7F00) */
  { uint8_t rec[0x80]; int used = 0;
    if (kernel_proc_copyout(pid, CAVE_STATE, rec, sizeof rec)) return 0;
    for (size_t i = 0; i < sizeof rec; i++) used |= rec[i];
    if (used) { fprintf(g_log, "registro do 3o buffer (%#llx) em uso por outra coisa: nada aplicado\n", (unsigned long long)CAVE_STATE); return -8; } }
  /* Validate every owner-specific hook before shrinking the game's pool.
   * The previous order could leave a smaller pool when the cave hook was
   * already occupied by a second patch. */
  uint8_t h[5], cave[sizeof CAVE_CODE]; int cave_used = 0;
  if (kernel_proc_copyout(pid, CAVE_HOOK, h, sizeof h)) return 0;
  if (memcmp(h, CAVE_ORIG, sizeof h)) {
    fprintf(g_log, "chamada do registro diferente: %02x%02x%02x%02x%02x\n", h[0], h[1], h[2], h[3], h[4]); return -5;
  }
  if (kernel_proc_copyout(pid, CAVE_ADDR, cave, sizeof cave)) return 0;
  for (size_t i = 0; i < sizeof cave; i++) cave_used |= cave[i];
  if (cave_used) { fprintf(g_log, "cave do 3o buffer em uso: nada aplicado\n"); return -8; }
  if (fps_preflight(pid)) return -9;
  /* memoria para a frame gen: tirada do POOL PRINCIPAL do jogo (streaming, 6236 MB), como o
   * unlocker faz no base_highres; o heap de render fica no tamanho original (resolucao maior). */
  for (int i = 0; i < 10; i++) {
    uint64_t v = 0; kernel_proc_copyout(pid, BASE + POOL_RVAS[i], &v, 8);
    if (v != POOL_STOCK) { fprintf(g_log, "pool: local %d diferente (%#lx)\n", i, v); return -7; }
  }
  int pool_written = 0, hook_attempted = 0, hdr_option_written = 0, fail = -3;
  for (int i = 0; i < 10; i++) {
    uint64_t v = 0; pool_written = i + 1;
    if (write_code(pid, BASE + POOL_RVAS[i], &POOL_NEW, 8) ||
        kernel_proc_copyout(pid, BASE + POOL_RVAS[i], &v, 8) || v != POOL_NEW) goto rollback;
  }
  fprintf(g_log, "pool principal: %lu -> %lu MB (heap de render original, %u MB)\n",
          POOL_STOCK >> 20, POOL_NEW >> 20, HEAP_PAGES_STOCK / 16);
  /* Leave the code cave inert until the five-byte hook is verified. */
  fail = -6;
  if (write_code(pid, CAVE_ADDR, CAVE_CODE, sizeof CAVE_CODE)) goto rollback;
  { uint8_t chk[sizeof CAVE_CODE];
    if (kernel_proc_copyout(pid, CAVE_ADDR, chk, sizeof chk) || memcmp(chk, CAVE_CODE, sizeof chk)) goto rollback; }
#ifdef GK_HDR_AUTO
  /* The cave reads this bit only when GTA VI registers its display buffers,
   * after VideoOut has selected SDR (28) or HDR (24). Stage it before making
   * the cave reachable. The separate v0.6 build leaves the record at zero. */
  { const uint32_t allow_hdr = 1; uint32_t readback = 0;
    if (kernel_proc_copyin(pid, &allow_hdr, CAVE_STATE + 0x24, sizeof allow_hdr)) goto rollback;
    hdr_option_written = 1;
    if (kernel_proc_copyout(pid, CAVE_STATE + 0x24, &readback, sizeof readback) || readback != allow_hdr) goto rollback;
    fprintf(g_log, "HDR auto: third buffer enabled for either display format (28 SDR / 24 HDR)\n"); }
#endif
  hook_attempted = 1;
  if (write_code(pid, CAVE_HOOK, CAVE_CALL, 5) ||
      kernel_proc_copyout(pid, CAVE_HOOK, h, sizeof h) || memcmp(h, CAVE_CALL, sizeof h)) goto rollback;
#ifndef LPZ_HEADLESS
  fail = -10;
  if (fps_apply(pid)) goto rollback;
  fprintf(g_log, "3o buffer: routine and hook verified; fps settings applied\n");
#else
  #ifdef LPZ_TIMING_ONLY
  fail = -10;
  if (fps_apply(pid)) goto rollback;
  fprintf(g_log, "3o buffer: routine and hook verified; FPS cap and timer floor applied; LPZ visuals retained\n");
  #else
  fprintf(g_log, "3o buffer: routine and hook verified; LPZ-only, FPS cap unchanged\n");
  #endif
#endif
  return 1;
rollback:
  if (hook_attempted) write_code(pid, CAVE_HOOK, CAVE_ORIG, sizeof CAVE_ORIG);
  if (hdr_option_written) { const uint32_t zero = 0; kernel_proc_copyin(pid, &zero, CAVE_STATE + 0x24, sizeof zero); }
  while (pool_written) write_code(pid, BASE + POOL_RVAS[--pool_written], &POOL_STOCK, 8);
  fprintf(g_log, "boot3: failure %d; hook/pool rollback attempted\n", fail);
  return fail;
}
/* Correcoes do jogo trazidas do gtavi-unlockfps (PPSA38500 01.002.001), so as correcoes:
 *  close_fix   - CE-108255-1 ao fechar o jogo: pula a checagem sincrona SAVEDATAA00/SPACECHECK00.dat
 *  weather_fix - devolve a variacao de clima
 * Cada trecho so e escrito se estiver com os bytes originais; se ja estiver corrigido (pelo desbloqueador),
 * fica como esta. Grupo com bytes desconhecidos ou misturados: nao mexe. */
struct fix_site { uint32_t rva; uint8_t len; uint8_t orig[20], patch[20]; };
static const struct fix_site CLOSE_FIX[] = {
  {0x65742c0u, 7, {0x48,0x8d,0x9d,0x54,0xfe,0xff,0xff}, {0x31,0xdb,0xe9,0x49,0x04,0x00,0x00}},   /* lea rbx,[rbp-0x1ac] -> xor ebx,ebx; jmp */
};
static const struct fix_site WEATHER_FIX[] = {
  {0x14e749fu, 4, {0x41,0x8b,0x0c,0x90}, {0x89,0xd1,0x66,0x90}},
  {0x14e744du, 3, {0x8d,0x42,0xff}, {0x8d,0x42,0x72}},
  {0x14e7445u, 4, {0x41,0x8b,0x04,0x90}, {0x89,0xd0,0x66,0x90}},
  {0x14e7439u, 5, {0x4c,0x8b,0x44,0xfe,0x08}, {0x0f,0x1f,0x44,0x00,0x00}},
  {0x14e7435u, 4, {0x41,0x89,0x57,0x08}, {0x0f,0x1f,0x40,0x00}},
  {0x14e742cu, 6, {0x44,0x0f,0xb7,0x4c,0xfe,0x10}, {0x41,0xb9,0xb5,0x00,0x00,0x00}},
  {0x14e7421u, 9, {0x48,0x8b,0x74,0xd6,0x08,0x48,0x8d,0x3c,0xbf}, {0x6b,0xc0,0x43,0x66,0x0f,0x1f,0x44,0x00,0x00}},
};
/* graficos para a frame gen (enderecos do GTA VI 01.002.001; so aplica se o original bater):
 *   motion blur desligado (o borrao estraga o quadro gerado), sombras e volumetricos mais leves (folga de GPU
 *   para a frame gen manter os 30 FPS do jogo). Achados publicados pelo GTA VI FPS Unlocker (leomars32012-cyber). */
static const struct fix_site MB_FIX[] = {
  {0x4067792u, 6, {0x8a,0x80,0x28,0x05,0x00,0x00}, {0x30,0xc0,0x90,0x90,0x90,0x90}},   /* motion blur: mov al,[rax+0x528] -> xor al,al */
  {0x64bbf36u, 6, {0x8a,0x80,0x28,0x05,0x00,0x00}, {0x30,0xc0,0x90,0x90,0x90,0x90}},   /* motion blur (2o) */
};
/* modo Performance (padrao; menu: Graphics): sombras e volumetricos mais leves. Native: como o jogo vem */
static const struct fix_site GFX_FIX[] = {
  {0x3f74417u, 6, {0x8b,0x83,0x64,0x0c,0x00,0x00}, {0xb8,0x01,0x00,0x00,0x00,0x90}},   /* sombras: mapa tier 1 (1280) */
  {0x3f741b9u, 6, {0x8b,0x83,0xa8,0x0d,0x00,0x00}, {0x31,0xc0,0x90,0x90,0x90,0x90}},   /* volumetricos (raymarch) tier 0 */
  {0x3f741c5u, 6, {0x8b,0x83,0xa4,0x0d,0x00,0x00}, {0x31,0xc0,0x90,0x90,0x90,0x90}},   /* volumetricos (luz) tier 0 */
};
#if !defined(LPZ_HEADLESS) || defined(LPZ_PERF_EXTRAS) || defined(LPZ_OPT_REFL)
static const struct fix_site LOW_REFL_MAP[] = {
  {0x3f73f11u, 7, {0x83,0xbb,0x88,0x0c,0x00,0x00,0x00}, {0x39,0xc0,0x90,0x90,0x90,0x90,0x90}}
};
#endif
#if !defined(LPZ_HEADLESS) || defined(LPZ_PERF_EXTRAS) || defined(LPZ_OPT_BVH)
static const struct fix_site LOW_BVH[] = {
  {0x3f7444fu, 6, {0x8b,0x83,0xbc,0x0c,0x00,0x00}, {0x31,0xc0,0x90,0x90,0x90,0x90}}
};
#endif
/* TAA2U::Update. The tested release writes the fixed scale into both fields.
 * The DRS profile preserves the game's original broadcast/store instructions
 * and changes only the broadcast's RIP displacement to our state float.
 * Runtime changes touch data only, never live executable instructions. */
static struct fix_site g_res_fix = {0x62eadc0u, 18,
  {0xc4,0xe2,0x79,0x18,0x05,0x23,0x0c,0x99,0x03,0xc5,0xf8,0x13,0x87,0x90,0x00,0x00,0x00,0xc3}, {0}};
static int build_res_fix(int pct) {
#ifdef GK_DRS40
  (void)pct;
  int64_t disp = (int64_t)DRS_SCALE_ADDR - (int64_t)(BASE + g_res_fix.rva + 9);
  if (disp < INT32_MIN || disp > INT32_MAX) return 0;
  int32_t rel = (int32_t)disp;
  memcpy(g_res_fix.patch, g_res_fix.orig, g_res_fix.len);
  memcpy(g_res_fix.patch + 5, &rel, sizeof rel);
#else
  float f = pct / 100.0f; uint32_t b; memcpy(&b, &f, 4);
  static const uint8_t tail[13] = {0x89,0x87,0x90,0x00,0x00,0x00, 0x89,0x87,0x94,0x00,0x00,0x00, 0xc3};
  g_res_fix.patch[0] = 0xb8; memcpy(g_res_fix.patch + 1, &b, 4); memcpy(g_res_fix.patch + 5, tail, 13);
#endif
  return 1;
}
static int apply_fix_group(pid_t pid, const struct fix_site *s, int n, const char *name) {
  int orig = 1, done = 1; uint8_t cur[sizeof s->orig];   /* mesmo tamanho dos bytes guardados (antes 10: o de 18 estourava) */
  for (int i = 0; i < n; i++) {
    if (s[i].len > sizeof cur) { fprintf(g_log, "%s: tamanho invalido\n", name); return 0; }
    if (kernel_proc_copyout(pid, BASE + s[i].rva, cur, s[i].len)) { fprintf(g_log, "%s: leitura falhou\n", name); return 0; }
    if (memcmp(cur, s[i].orig, s[i].len)) orig = 0;
    if (memcmp(cur, s[i].patch, s[i].len)) done = 0;
  }
  if (done) { fprintf(g_log, "%s: ja estava aplicada\n", name); return 1; }
  if (!orig) { fprintf(g_log, "%s: bytes diferentes do esperado, nao aplicada\n", name); return 0; }
  int written = 0;
  for (int i = 0; i < n; i++) {
    written = i + 1;
    if (write_code(pid, BASE + s[i].rva, s[i].patch, s[i].len) ||
        kernel_proc_copyout(pid, BASE + s[i].rva, cur, s[i].len) ||
        memcmp(cur, s[i].patch, s[i].len)) goto rollback;
  }
  fprintf(g_log, "%s: applied and verified\n", name);
  return 1;
rollback:
  while (written) {
    --written;
    write_code(pid, BASE + s[written].rva, s[written].orig, s[written].len);
  }
  fprintf(g_log, "%s: write failed; group rollback attempted\n", name);
  return 0;
}
int main(void) {
  mkdir("/data/lpz", 0777);
  rename("/data/lpz/boot3.txt", "/data/lpz/boot3_anterior.txt");   /* keep the last launch's log: this one waits for the next */
  g_log = fopen("/data/lpz/boot3.txt", "w"); if (!g_log) return 1;
  setvbuf(g_log, NULL, _IONBF, 0);
  fprintf(g_log, "lpz framegen boot3 %s: esperando o GTA VI abrir\n", LPZ_VERSION);
  #ifdef LPZ_HEADLESS
  #ifdef LPZ_NO_120
  g_fps.refresh_hz = 60;
  fprintf(g_log, "LPZ-only: 50%% render scale, native LPZ graphics defaults, stock HDMI timing; fps.txt not read\n");
  #else
  #ifdef LPZ_TIMING_ONLY
  #ifdef GK_DRS40
#ifdef GK_60HZ_SIDE
  g_fps.fps = 30; g_fps.res_pct = GK_DRS_START_PCT;
#else
  g_fps.fps = 40; g_fps.res_pct = GK_DRS_START_PCT;
#endif
  #else
  g_fps.fps = 60; g_fps.res_pct = 50;
  #endif
#ifdef GK_60HZ_SIDE
  g_fps.refresh_hz = 60;
#else
  g_fps.refresh_hz = 120;
#endif
  #ifdef GK_DRS40
#ifdef GK_60HZ_SIDE
  fprintf(g_log, "DRS30 experimental: 30 real FPS target, internal scale 40-50%% starting at 50%%, 4K output, 60 Hz gate; fps.txt not read\n");
#else
  fprintf(g_log, "DRS40: 40 real FPS target, internal scale 40-50%% starting at 50%%, 4K output, 120 Hz; fps.txt not read\n");
#endif
  #else
  fprintf(g_log, "LPZ visuals: 50%% scale, default graphics and generator, 60 FPS real cap, timer fix, HDMI 120 Hz; fps.txt not read\n");
  #endif
  #else
  g_fps.refresh_hz = 120;
  fprintf(g_log, "LPZ-only: 50%% render scale, native LPZ graphics defaults, HDMI 120 Hz requested; fps.txt not read\n");
  #endif
  #endif
  #else
  int fps_file = fps_compat_load(FPS_COMPAT_PATH, &g_fps);
  if (fps_file != 1) {
    fprintf(g_log, "fps.txt is missing or has invalid/unsupported settings; game left untouched\n");
    fclose(g_log); notify("LPZ Framegen: check fps.txt (need 30/60 FPS, 50-67%, 4K)"); return 1;
  }
  fprintf(g_log, "fps.txt %s: fps=%u res_pct=%u refresh_hz=%u output_res=%u shadows=%u reflections=%u volumetric=%u bvh=%u motion_blur=%u close_fix=%u\n",
          fps_file ? "loaded" : "absent, safe defaults", g_fps.fps, g_fps.res_pct,
          g_fps.refresh_hz, g_fps.output_res, g_fps.low_shadows, g_fps.low_reflections,
          g_fps.low_volumetric, g_fps.low_bvh, g_fps.motion_blur, g_fps.close_fix);
  #endif
  if (find_game() > 0) { fprintf(g_log, "o jogo ja esta aberto: feche e rode de novo\n"); fclose(g_log); notify("LPZ Framegen: close GTA VI and run again"); return 1; }
#ifndef WAIT_FOREVER
  notify("LPZ Framegen: ready. Start GTA VI");
#endif
  long start = ms_now(); pid_t pid = -1;
#ifdef WAIT_FOREVER
  for (;;) { pid = find_game(); if (pid > 0) break; usleep(2000); }   /* modo automatico: espera o jogo para sempre */
#else
  while (ms_now() - start < 600000) { pid = find_game(); if (pid > 0) break; usleep(1000); }
#endif
  if (pid <= 0) { fprintf(g_log, "o jogo nao abriu em 10 min\n"); fclose(g_log); notify("LPZ Framegen: timed out"); return 1; }
  fprintf(g_log, "pid=%d achado em %ld ms\n", pid, ms_now() - start);
  int r = 0, tries = 0;
  int idle = 0;
  for (; tries < 5000; tries++) {                       /* ate ~5 s de tentativas */
    /* while the game is still being created (eboot not mapped yet) only LOOK at its memory: stopping and resuming a
     * process that is still loading, 1000 times a second, is the likeliest cause of the console hanging at game launch.
     * The process is frozen once, when its code is there and the patch can go in. */
    uint8_t pr[10];
    if (kernel_proc_copyout(pid, HEAP_IMM, pr, sizeof pr) || (pr[0] == 0 && pr[5] == 0)) { idle++; usleep(1000); continue; }
    if (kill(pid, SIGSTOP)) { r = -12; fprintf(g_log, "could not stop target process; refusing patch\n"); break; }
    usleep(1000);  /* let the stop reach all game threads before changing code */
    r = try_patch(pid);
    if (r == 1) {
      int fixes = 1;
      #ifdef LPZ_HEADLESS
      if (!apply_fix_group(pid, CLOSE_FIX, 1, "close_fix")) fixes = 0;
      if (!apply_fix_group(pid, WEATHER_FIX, 7, "weather_fix")) fixes = 0;
      if (!apply_fix_group(pid, MB_FIX, 2, "LPZ motion blur off")) fixes = 0;
      if (!apply_fix_group(pid, GFX_FIX, 3, "LPZ Performance graphics")) fixes = 0;
      #if defined(LPZ_PERF_EXTRAS) || defined(LPZ_OPT_REFL)
      if (!apply_fix_group(pid, LOW_REFL_MAP, 1, "low_reflections map")) fixes = 0;
      #endif
      #if defined(LPZ_PERF_EXTRAS) || defined(LPZ_OPT_BVH)
      if (!apply_fix_group(pid, LOW_BVH, 1, "low_bvh")) fixes = 0;
      #endif
      if (!build_res_fix(50)) fixes = 0;
      #else
      if (g_fps.close_fix && !apply_fix_group(pid, CLOSE_FIX, 1, "close_fix")) fixes = 0;
      if (!apply_fix_group(pid, WEATHER_FIX, 7, "weather_fix")) fixes = 0;
      if (!g_fps.motion_blur && !apply_fix_group(pid, MB_FIX, 2, "motion blur")) fixes = 0;
      if (g_fps.low_shadows && !apply_fix_group(pid, GFX_FIX, 1, "low_shadows")) fixes = 0;
      if (g_fps.low_volumetric) {
        if (!apply_fix_group(pid, GFX_FIX + 1, 2, "low_volumetric graphics")) fixes = 0;
      }
      if (g_fps.low_reflections && !apply_fix_group(pid, LOW_REFL_MAP, 1, "low_reflections map")) fixes = 0;
      if (g_fps.low_bvh && !apply_fix_group(pid, LOW_BVH, 1, "low_bvh")) fixes = 0;
      if (!build_res_fix((int)g_fps.res_pct)) fixes = 0;
      #endif
#ifdef GK_DRS40
      uint32_t drs_old = 0, drs_init = drs40_scale_bits(GK_DRS_START_PCT), drs_check = 0;
      int drs_blank = !kernel_proc_copyout(pid, DRS_SCALE_ADDR, &drs_old, sizeof drs_old) && !drs_old;
      int drs_seeded = drs_blank &&
          !kernel_proc_copyin(pid, &drs_init, DRS_SCALE_ADDR, sizeof drs_init) &&
          !kernel_proc_copyout(pid, DRS_SCALE_ADDR, &drs_check, sizeof drs_check) &&
          drs_check == drs_init;
      if (!drs_seeded) {
        fprintf(g_log, "DRS40: state slot occupied or seed failed; refusing scale hook\n");
        fixes = 0;
      }
      if (fixes && !apply_fix_group(pid, &g_res_fix, 1, "dynamic TAA2U")) fixes = 0;
#else
      if (!apply_fix_group(pid, &g_res_fix, 1, "res_pct TAA2U")) fixes = 0;
#endif
      if (!fixes) {
#ifdef GK_DRS40
        /* The game is stopped here. The optional patch group is incomplete;
         * return the scale function to its stock bytes before clearing data. */
        uint8_t drs_code[18];
        if (!kernel_proc_copyout(pid, BASE + g_res_fix.rva, drs_code, sizeof drs_code) &&
            !memcmp(drs_code, g_res_fix.patch, sizeof drs_code))
          write_code(pid, BASE + g_res_fix.rva, g_res_fix.orig, sizeof drs_code);
        if (drs_blank) {
          const uint32_t zero = 0;
          kernel_proc_copyin(pid, &zero, DRS_SCALE_ADDR, sizeof zero);
        }
        fps_restore_stock(pid);
#endif
        int undo = write_code(pid, CAVE_HOOK, CAVE_ORIG, sizeof CAVE_ORIG);
#ifdef GK_HDR_AUTO
        const uint32_t zero = 0;
        kernel_proc_copyin(pid, &zero, CAVE_STATE + 0x24, sizeof zero);
#endif
        restore_pool(pid);
        fprintf(g_log, "optional game patch failed: third-buffer hook disabled rc=%d, pool restored\n", undo);
        r = -11;
      }
    }
    if (kill(pid, SIGCONT)) fprintf(g_log, "warning: SIGCONT failed (game may have exited)\n");
    #ifndef LPZ_NO_120
#ifdef GK_60HZ_SIDE
    if (r == 1 && g_fps.refresh_hz == 60) {
      int probe = force120_negotiate(pid);
      if (probe != 2) {
        if (!kill(pid, SIGSTOP)) {
          usleep(1000);
          fps_restore_stock(pid);
          if (kill(pid, SIGCONT)) fprintf(g_log, "DRS30: SIGCONT failed after display gate rejection\n");
        } else fprintf(g_log, "DRS30: could not pause game to restore timing after gate rejection\n");
      } else {
        /* The 120 Hz configure call is absent in this profile. No six-divider
         * patch is applied. Only an unsupported result releases Mihawk. */
        const uint32_t ready = 0x60006000u; uint32_t check = 0;
        if (kernel_proc_copyin(pid, &ready, CAVE_STATE + 0x28, sizeof ready) ||
            kernel_proc_copyout(pid, CAVE_STATE + 0x28, &check, sizeof check) || check != ready)
          fprintf(g_log, "DRS30: 60 Hz gate marker write/readback failed; framegen will stay off\n");
      }
    }
#else
    if (r == 1 && g_fps.refresh_hz == 120) {
      int ready120 = force120_negotiate(pid);
#ifdef GK_DRS40
      if (!ready120) {
        if (!kill(pid, SIGSTOP)) {
          usleep(1000);
          fps_restore_stock(pid);
          if (kill(pid, SIGCONT)) fprintf(g_log, "DRS40: SIGCONT failed during 60 Hz fallback\n");
        } else fprintf(g_log, "DRS40: could not pause game for 60 Hz fallback\n");
      }
#endif
#ifdef GK_HDR_AUTO
      /* The launcher waits for this marker before starting either GPU path.
       * It means both HDMI negotiation and the six game dividers succeeded. */
      if (ready120) {
        const uint32_t ready = 0x12001200u; uint32_t check = 0;
        if (kernel_proc_copyin(pid, &ready, CAVE_STATE + 0x28, sizeof ready) ||
            kernel_proc_copyout(pid, CAVE_STATE + 0x28, &check, sizeof check) || check != ready)
          fprintf(g_log, "HDR auto: 120 Hz ready marker write/readback failed; framegen will stay off\n");
      }
#endif
    }
#endif
    #endif
    if (r != 0) break;
    usleep(1000);
  }
  fprintf(g_log, "resultado=%d tentativas=%d (sem congelar, esperando o eboot: %d)\n", r, tries, idle);
  fclose(g_log);
#ifndef GK_BOOT3_NO_FINAL_NOTIFY
  notify(r == 1 ? "LPZ Framegen: third buffer + 128 MB pool ready" : "LPZ Framegen: not applied, see heap.txt");
#endif
  return r == 1 ? 0 : 1;
}
