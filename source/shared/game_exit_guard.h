/* Stop remote game-memory access once the target starts exiting.
 * Keep this behind GK_EXIT_GUARD so existing release artifacts are unchanged. */
#pragma once
#include <errno.h>
#include <stddef.h>
#include <sys/sysctl.h>
#include <sys/user.h>
#include <ps5/kernel.h>

#ifndef P_WEXIT
#define P_WEXIT 0x02000
#endif
#ifndef SZOMB
#define SZOMB 5
#endif
#if defined(GK_EXIT_GUARD_SUSPEND)
#ifndef SSTOP
#define SSTOP 4
#endif
#ifndef P_STOPPED
#define P_STOPPED (0x20000 | 0x40000 | 0x80000)
#endif
#endif

static pid_t g_exit_guard_gone_pid;
static int game_exit_guard_blocked(pid_t pid) {
  if (pid <= 0 || pid == g_exit_guard_gone_pid) return 1;
  union { struct kinfo_proc ki; char raw[4096]; } result;
  size_t n = sizeof result;
  int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, pid };
  /* A failed or undersized query cannot establish that remote memory is safe. */
  if (sysctl(mib, 4, &result, &n, NULL, 0) ||
      n < offsetof(struct kinfo_proc, ki_pid) + sizeof result.ki.ki_pid ||
      n < offsetof(struct kinfo_proc, ki_stat) + sizeof result.ki.ki_stat ||
      n < offsetof(struct kinfo_proc, ki_flag) + sizeof result.ki.ki_flag ||
      result.ki.ki_pid != pid) return 1;
  if ((result.ki.ki_flag & P_WEXIT) || result.ki.ki_stat == SZOMB) {
    g_exit_guard_gone_pid = pid;
    return 1;
  }
#ifdef GK_EXIT_GUARD_SUSPEND
  /* The injector does not SIGSTOP the game. Its memory polling can wait while
   * ShellUI has the process suspended, then resume if the player returns. */
  if (result.ki.ki_stat == SSTOP || (result.ki.ki_flag & P_STOPPED)) return 1;
#endif
  return 0;
}

static inline int game_exit_guard_copyin(pid_t pid, const void *src, uintptr_t dst, size_t len) {
  return game_exit_guard_blocked(pid) ? -1 : kernel_proc_copyin(pid, src, dst, len);
}
static inline int game_exit_guard_copyout(pid_t pid, uintptr_t src, void *dst, size_t len) {
  return game_exit_guard_blocked(pid) ? -1 : kernel_proc_copyout(pid, src, dst, len);
}
