# v6 third-close power-off (2026-12-02)

**Status: v6 failed the stability gate. Do not launch or publish it.** The
console owner reported a spontaneous power-off after closing GTA VI on the
third launch of one boot. This repeats the v2 trial's SDR third-close pattern.
The v6 ELF was `aa79cf9a08d867c0096e1aa3cd617496c0de90c9ab298dc1b6ac908745a0c574`.

The same resident ELF handled these three sessions:

| Launch | Format | Active frame generation | Close outcome |
| --- | --- | --- | --- |
| 1 | SDR 28/type 11 | 1,169 s, 49,379 generated requests | Home responsive >3 min |
| 2 | HDR 24/type 12 | 138 s, 5,676 generated requests | Home responsive >3 min |
| 3 | SDR 28/type 11 | Confirmed active at 61 s, zero skips in sample | Console powered off after close |

## Close-sequence comparison

| Recorded event | SDR close 1 | HDR close 2 | SDR close 3 |
| --- | --- | --- | --- |
| Recovered `mihawk.txt` | `focus pause=1 write=0`; `jogo fechou`, 49,379 generated | `focus pause=1 write=0`; `jogo fechou`, 5,676 generated | Final `focus pause=1 write=0` after `t=210`; no `jogo fechou` line |
| Recovered `auto.txt` | `ciclo 1: jogo fechou`; next boot3 armed | `ciclo 2: jogo fechou`; next boot3 armed | Ends at `ciclo 3: frame gen disparada rc=0`; no third close line |
| Kernel suspend and game kill | Completed, PID 107 terminated | Completed, PID 124 terminated | Completed, PID 137 terminated |
| Kernel GPU queue after game removal | Read/write pointers match; idle wait succeeded | Read/write pointers match; idle wait succeeded | Read/write pointers match; idle wait succeeded |
| Kernel `payload.elf` process | Exited with value 0 | Exited with value 0 | Exited with value 0 |
| ShellUI after closing scene unload | Continued responding in recording | Continued responding in recording | Missed 1,006 ms heartbeat; stream then disconnected |

The persisted LPZ files were recovered after the reboot. They confirm that
the third focus pause succeeded. The missing `jogo fechou` and `ciclo 3: jogo
fechou` lines distinguish the failed run's persisted files, but do not prove
that either helper hung. The focus-transition logger explicitly calls `fsync`,
while the auto close logger only calls `fflush` and the Mihawk close logger
does not call `fsync`; an abrupt shutdown can lose their final writes. The
kernel log reports one `payload.elf` exiting normally after game termination,
without identifying which embedded helper it was. `boot3.txt` records startup,
not shutdown. ShellUI's missed heartbeat remains the only unique failure
signal in the kernel stream.

The third live klog records Home gaining controller focus, ShellUI requesting
`KillApp` for app ID `0x6018`, successful suspension, game PID 137 terminating,
and Home's `AppClosingScene` unloading. The last abnormal message is
`No heart beat of Shell UI has been observed for 1006 msec.` There is no
explicit GPU fault or kernel panic in the captured tail. The stream stops
after that message. It cannot show whether the GPU, ShellUI, or another
subsystem caused the power loss. The `process_mount.cpp at 8177` message also
appears in both clean closes, so it does not distinguish the failure.

The live kernel log records the game's suspend completing, PID 137
terminating, a `payload.elf` process (PID 143) exiting with value 0, and a
GPU queue status with matching read/write pointers after the game's process
was removed. The clean closes contain similar GPU-idle messages. These lines
do not establish which embedded payload process PID 143 was or whether the
generator completed its own teardown.

The focus monitor paused generation on Home in all three closes. The
recovered third Mihawk log reaches `t=210` with generation active and zero
sampled skips, then records a final `pause=1 write=0`. It does not contain a
game-close line. The recovered `auto.txt` stops at `ciclo 3: frame gen
disparada rc=0`. These missing final lines may reflect a lack of process
detection or lost filesystem writes after an abrupt shutdown. v4's third
close survived, although v4 had accidentally paused generation for roughly
13 minutes before that close because its focus event rotated out of the
bounded kernel log. That comparison makes active generation or its extra
display buffer a plausible contributor, not a proven cause.

The resident auto-launcher starts a new boot3 helper soon after each game
process disappears. A new `payload.elf` is visible near the failed close, but
the same rearming behavior and helper appear after the two successful closes.
A one-session build can remove this overlap as an isolated test; it would not
establish that the extra buffer teardown is safe. Repeated live tests should
wait for a reviewable change and a recovery plan.

The v6 injector also polls and writes game memory until it notices the process
has disappeared. A process may be suspended or exiting while it is still
listed, so a simple PID-presence check leaves a race. The current upstream LPZ
source [has a process-state guard](https://github.com/Lilpez/LPZ-Framegen/blob/main/source/mihawk/main.c)
around remote memory copies. A separate v7
candidate adds a guard for exiting and suspended game states and disables
automatic rearming after the first close. This addresses two plausible paths,
but changes both at once and cannot isolate which one matters without later
controlled testing. It does not unregister the extra display buffer or prove
that pending GPU work is drained.

## v7 follow-up (2026-12-02)

The v7 single-session candidate passed one SDR and one HDR gameplay/close
cycle, each in a fresh boot. In both, frame generation was active, the focus
monitor paused it on Home, and `auto.txt` recorded the game close followed by
the one-session guard. The live kernel recording stayed connected for more
than three minutes after each close, without a missed ShellUI heartbeat.
This establishes that the guarded, one-session path can close successfully in
both formats. It does not distinguish the exit-state guard from the disabled
rearm and does not validate multiple game sessions in one boot. The v6 cause
remains unproven; retain the one-session limit while investigating teardown.

v7 recordings (local only, ignored by Git):

- `live-tests/hdr-exit-guard-v7/console-sdr-cycle1.klog` — SHA-256 `96bcefc169dcfe83fd9cd172146170677cce699de61a7ad0326940d9922f12b4`
- `live-tests/hdr-exit-guard-v7/console-hdr-cycle1.klog` — SHA-256 `6cedbc2937bb4cc1b1297dba878795ccb8ebc2ca5080c8ad9e8cb037bbc349ea`
- `live-tests/hdr-exit-guard-v7/console-sdr-long-cycle1.klog` — SHA-256 `c48ac846ef9647d82a98c6a07708af28781741007f6fea33e8898e2daa72fff9`; 18 min 23 s active SDR, clean Home round trip and close, no missed heartbeat in the three-minute observation
- `live-tests/hdr-exit-guard-v7/console-hdr-long-cycle1.klog` — SHA-256 `0d213eb4c9924547389c5040b9876f7dcb25e9d87fd2009b48eacad8f5d51f43`; first part of the long HDR run
- `live-tests/hdr-exit-guard-v7/console-hdr-long-cycle1-continuation.klog` — SHA-256 `4a19ece274907954fda2494725fa09986db8d13fe60a53e6ace9a92de6a00521`; covers the 40 min 17 s HDR close and three-minute Home observation, without a missed heartbeat

Local recordings (ignored by Git because they may contain account metadata):

- `live-tests/hdr-focus-stable-v6/console-sdr-cycle1.klog` — SHA-256 `d1c720b9f732d7aabb6bf0bb531d46fb1a91726b0405f731ec19a1decc3ce896`
- `live-tests/hdr-focus-stable-v6/console-hdr-cycle2.klog` — SHA-256 `0c49b1ec345b62d453f4371464bbb1b2f44e9b924f0bf6a8b2c2a872d077a782`
- `live-tests/hdr-focus-stable-v6/console-sdr-cycle3.klog` — SHA-256 `16e9221cd91f465b134b6d5b758bcbdf7a5a71ce52ad7b1f34c7fc67f07bd5cd`
- `live-tests/hdr-focus-stable-v6/recovered-after-reboot/auto.txt` — SHA-256 `3866475847b55ec91cddff4491387402bc5ed241bed1f4e4c3f9df789d008f54`
- `live-tests/hdr-focus-stable-v6/recovered-after-reboot/mihawk.txt` — SHA-256 `87a536e7316ade4784d730df70886000d40a765a977fe4c74092442c5716c6a9`
