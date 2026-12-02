# gk-lpz automatic SDR/HDR trial

**Historical trial record:** v2 and v6 failed the stability gate. Do not
launch either. The tested v7 profile is published as gk-lpz v0.7; use the
[README](README.md) for current setup and limits. The sections below retain
their contemporaneous trial observations.
v2 completed two gameplay and close
cycles with PS5 HDR set to Always On. The first settled on 8-bit format-28
buffers; the second settled on 10-bit format-24 buffers. Both generated frames
with clean, normal-speed gameplay and an initially responsive home screen.
On the third launch, PS5 HDR was Off and the game settled on format 28/type 11;
gameplay and the initial home screen after close were clean, but the PS5 then
shut itself down. Causation is unproven, but this fails the stability gate.
Do not run v2 again or publish it pending a close-lifecycle investigation.
GTA VI's in-game HDR setting was Off when checked during the second launch.
Sony says PS5 Always On can convert non-HDR game output to an HDR HDMI signal;
the 10-bit buffer registration therefore does not by itself prove native HDR
game rendering. At the time of this v2 trial, v0.6 remained the published
release.

The trial starts from v0.6 and adds the narrow HDR path from upstream LPZ
v1.2.1, plus local safeguards for the reported firmware 13.60 HDR teardown
and display-reset risks. The gameplay startup gate worked in three supervised
launches, but the close path failed the stability gate. It retains the v0.6 50%
internal render scale, 4K output, LPZ
Performance shadows/volumetrics, lower reflection-map and BVH settings, motion
blur off, sharpness level 4, MihawkGen 2× without Guard, 60 real FPS cap,
120 Hz HDMI request (with VRR enabled on the TV and PS5), weather fix, and close-game fix. The separate FPS Unlocker
and PS-Patch System should remain unloaded, as with v0.6.

Startup sequence:

1. boot3 applies the same checked game patches and installs the v0.6 120 Hz
   VideoOut wrapper. It also stages permission for the third display buffer
   to use either the game's SDR format 28 or HDR format 24.
2. The game chooses the actual display format when it registers its buffers.
   The existing cave creates a third buffer with the game's own registration
   attributes. SDR still allocates direct-memory type 11. HDR now allocates
   type 12, which is used for extra HDR display buffers by ps5-mvfg and is a
   specific, untested candidate fix for the firmware 13.60 close freeze. It
   records the registration format and state 2 for either format.
3. The launcher waits for boot3 to confirm both HDMI 120 Hz and the six game
   flip-rate dividers. If confirmation fails, it leaves frame generation off.
   The injector then waits for LPZ's game-vector and depth-buffer reference
   thresholds, requires eight seconds of unchanged registration, and confirms
   those game textures are still ready. This is a gameplay-readiness heuristic:
   if it never passes, frame generation stays off. It allows splash-screen
   HDR/SDR switches to finish before choosing a pipeline.
4. The injector reads the game's settled format. SDR uses the unchanged RGBA8
   descriptors. HDR uses the upstream 2:10:10:10 descriptors for the display
   and colour intermediates. Both use MihawkGen without Guard. Unknown
   formats are rejected. It permits completed startup re-registrations when
   the third buffer was added again, and rechecks buffer identity before GPU
   upload. In both HDR and SDR gameplay, the in-game flip hook stops generated flips if the
   reset flag, game buffer addresses, registered format or registration count
   changes. It then drains for eight real flips and retires its GPU pipe.

The original v0.6 file at `install/payload/gk-lpz.elf` remains unchanged. The
separate v2 trial payload is `install/trial/gk-lpz-hdr-auto-trial-v2.elf`; a local
build also writes `build/gk-lpz-hdr-auto-trial-v2.elf`. The original first
trial remains in `install/trial/gk-lpz-hdr-auto-trial.elf`. A second diagnostic,
`install/trial/gk-lpz-hdr-buffer-only-trial.elf`, applies the same launch
patches and registers the third buffer but never starts the GPU generator.
It isolates whether the HDR buffer itself still causes a close freeze. Build
the two variants with `build_hdr_auto_target.sh` and
`build_hdr_buffer_only_target.sh`. Build with the PS5 payload
SDK and LLVM available:

```sh
bash build_hdr_auto_target.sh
```

## Offline audit

- PS5 SDK / LLVM 23.1.5 builds passed. Both trial ELFs are FreeBSD-style
  x86-64 PIEs. Full v2 trial SHA-256:
  `857fc9e31dce122cc33e5dad1e12da9615c0c5e4eba8f6f653d59a302897e7d8`.
  Buffer-only diagnostic SHA-256:
  `a108af11e43d9483f48cab289b00dd0f1911f7f947b63f58d9d5bfac2cb55cfa`.
- The Mihawk GPU pipeline, weights and no-Guard command stream are byte-for-byte
  identical to v0.6. `WEATHER_FIX`, `CLOSE_FIX`, `MB_FIX`, `GFX_FIX`,
  `LOW_REFL_MAP` and `LOW_BVH` patch arrays are also unchanged.
- The generated boot cave is 460 bytes, inside its 1024-byte code area.
  Disassembly confirms format 24 takes the HDR allocation path only when the
  staged option bit is set; HDR selects direct-memory type 12, while SDR keeps
  type 11. The registration format is captured once and reused for allocation.
- The build script now passes the HDR flag to the in-game blob compiler.
  Disassembly confirms the reset flag and both game buffer pointers are checked
  before generated-frame work. This was missing from the first local trial.
- Both embedded payloads are present in the final launcher ELF. The tracked
  v0.6 `install/payload/gk-lpz.elf` remains at SHA-256
  `c46c4b3c19de9b44cdc90e73d85912127b5aac79507490fd96aea9f087697e79`.
- The first full trial reached responsive gameplay on an HDR HDMI signal but
  recorded one buffer re-registration and format 28 at injector setup. Its
  display mismatch guard refused GPU upload and reported zero generated
  frames. The user reported the splash screen flashing HDR several times.
- In v2, the first scan saw only 2 vector and 2 depth references. A later scan
  found 270 vector and 1,321 depth references; the format then settled at 28
  with one completed re-registration and direct-memory type 12. The SDR GPU
  pipeline uploaded successfully. Its first logged sample counted 49 generated
  flips and the next recorded 54 generated flips per second with no skipped
  submissions. The final log recorded 10,122 generated flips over 245 seconds
  before the game exited. The user reported clean, normal-speed, responsive
  gameplay and a responsive home screen after closing. Web File Manager stopped
  answering during the run, but the user restarted it afterward and the final
  logs were recovered. The launch log verified the close, weather, graphics,
  render-scale and 120 Hz patches.
- On the second launch, the startup gate again waited through low loading
  references, then settled on format 24 with direct-memory type 12 and two
  completed re-registrations. The 10-bit GPU format-50 path generated 10,495
  flip requests over 257 seconds. The user reported clean, responsive gameplay
  and a responsive home screen after closing. The in-game HDR setting was Off
  during this launch; PS5 HDR remained Always On. Buffer format and HDMI HDR
  indicators alone do not establish the game's native HDR rendering mode.
- The third launch used PS5 HDR Off. Its live log confirmed format 28,
  direct-memory type 11, HDMI 120 Hz and generated flips. The user reported
  clean gameplay and a responsive home screen immediately after closing, then
  reported that the PS5 shut down by itself. The final log was not recovered
  before power loss. Treat v2 as failed; the shutdown may be due to the
  repeated game-launch/close lifecycle, the display buffer, generator teardown,
  or an unrelated console fault. Current evidence cannot distinguish them.

## Close-lifecycle evidence

- Do not launch v2 or the buffer-only diagnostic while the close lifetime is
  unresolved. The third run ended with a spontaneous console shutdown after
  the game had closed. The local `/data/lpz` captures end while gameplay was
  active, so they do not record the power-off. No live klogsrv stream was saved
  during that run; a reboot cannot recover its volatile history.
- The injector exits its monitoring loop when the game process disappears.
  Its normal `req_stop` cleanup depends on eight subsequent game flips. That
  cannot be relied upon during dashboard close. This is a lifetime gap, not
  proof that it caused the earlier shutdown.

### v3 close-drain test

`install/trial/gk-lpz-hdr-close-drain-v3.elf` is a separate, **superseded**
candidate. SHA-256: `69ea287524100c7bf253102a77fb2185153d092f3254728bc62fdc45cc5a570e`.
It keeps the v2 graphics, timing and format selection and intercepts GTA VI's
own `sceVideoOutUnregisterBuffers` import. For unregister index 0, it stops
new generated work, waits up to 0.5 s for a concurrent flip hook to return,
then up to 1 s for `sceVideoOutIsFlipPending` to reach zero before forwarding
the original unregister call. The wait is bounded and its result is written
to the shared state. A pending-query error or timeout still forwards the
game's call; this is a risk, not a proven fix. It does not separately unregister
the third buffer or prove all GPU work has completed. It retains the close-game
save-data patch, which addresses a different exit error.

The exact original EBOOT has two calls to the unregister import in its teardown
routine, including one directly before the VideoOut close call. The offline
`tools/audit_close_drain.py` checks the EBOOT hash, import NID and GOT address,
both call sites, and the original empty code area. The new injected code is
4,719 bytes in a 4,736-byte area ending before VI-Patch's known code site;
the compiler also rejects an oversized blob. The blob has no relocations.
The console-tested v0.6 ELF and the v2 trial ELF still have their original
hashes. In the first supervised v3 SDR run, the game reached normal gameplay,
requested 4,642 generated flips over 98 seconds, and closed. The home screen
remained active for three minutes afterward. The live klog is saved at
`live-tests/hdr-close-drain-v3/console.klog`.

The v3 close hook recorded **zero calls**. The klog shows ShellUI transferring
focus to Home (`SetControllerFocus(0x00000007)`), then requesting `KillApp` for
GTA VI with suspension. Syscore suspended and killed the game process without
calling GTA VI's own VideoOut unregister routine. Thus the clean close did not
exercise v3's mitigation, and it must not be treated as a validated fix.

### v4 focus-pause trial

`install/trial/gk-lpz-hdr-focus-pause-v4.elf` retains v2's HDR/SDR selector,
50% render scale, LPZ graphics profile, weather patch, close-game save patch,
120 Hz, and no-Guard generator. It removes v3's unused unregister hook. The
resident payload polls `kern.msgbuf` for the latest positive controller-focus
event every 50 ms. When focus leaves GTA VI, it sets a shared pause flag; the
game flip hook then forwards the game's original flip without adding generated
GPU work. If game focus returns, the flag clears. If focus status cannot be
read, it pauses as a precaution. Startup refuses frame generation unless the
running game's app ID and focus agree. This is a trial mitigation for pending
GPU work during dashboard close; it does not unregister the extra display
buffer or establish the cause of v2's shutdown.

The v4 payload is built with deterministic SHA-1 ELF build IDs; two complete
builds matched byte-for-byte. SHA-256:
`53280f13489ad66b998b22b4cbb78a0f188fabb80a4a1cc21c59f38910848264`.
The game hook blob is 4,553 bytes within the 4,736-byte area before VI-Patch,
has no relocations, and contains no unregister hook. The focus log parser
passed host tests for multiple events, transient `-1`, partial records,
malformed IDs, and embedded NUL bytes. The console-tested v0.6 and original v2
trial hashes remain unchanged. v4 is staged on the PS5 and its startup log is
correct. In one same-boot SDR launch, the injector selected format 28 / memory
type 11 and requested 4,993 generated flips over 130 s. Two Home/game focus
round trips logged successful `pause=1` and `pause=0` writes. On close, it
logged a final pause before the game process disappeared. Home and Web File
Manager remained responsive for three minutes after close. The live stream is
`live-tests/hdr-focus-pause-v4/console.klog`.

The second launch in that boot selected format 24 / memory type 12, a new game
app ID, and the HDR GPU colour format 50. It requested 4,388 generated flips
over 109 s. The user reported normal image and gameplay speed; the close
logged `pause=1`, and Home remained responsive for three minutes. Its live
stream is `live-tests/hdr-focus-pause-v4/console-cycle2.klog`.

The third SDR launch in that boot lasted 1,325 s and requested 25,845
generated flips. The user reported normal gameplay, then closed the game;
Home and Web File Manager remained responsive for the three-minute check.
However, after about nine minutes the 128 KiB `kern.msgbuf` ring had evicted
the last positive focus event. v4 incorrectly interpreted this as loss of
focus and paused frame generation for the rest of gameplay. The third close
was therefore **not** a valid test of focus pausing active frame generation.
The live stream is in `live-tests/hdr-focus-pause-v4/console-cycle3.klog` and
`console-cycle3-continued.klog`; the final game log is in
`live-tests/hdr-focus-pause-v4/cycle3-after-close/`.

The live klogs also show a short-lived `payload.elf` helper process taking a
SIGSEGV during the first and third boot3 startup, while GTA VI continued.
The third fault was interleaved with a notification-service log. This suggests
that boot3's final notification may race its process exit, but the cause is
unproven. A separate, unlaunched v5 candidate removes only that final boot3
notification; the launcher and generator retain their v4 behavior. Its
reproducible ELF SHA-256 is
`38552f265d69309eca580d0f7d4c4b336064cb33fe6a8b17a6f1dbf5dfa20884`.
The raw `live-tests/` folder stays local and is ignored by Git because kernel
logs can contain account and console metadata.

### v6 long-session candidate

`install/trial/gk-lpz-hdr-focus-stable-v6.elf` retains v4's game patches,
graphics, SDR/HDR selector, 120 Hz setup, and focus pause. When the circular
kernel log contains no positive focus event, v6 retains the last confirmed
focus state; an actual focus event updates it, and a failed `sysctl` read
still pauses generation. This addresses the v4 nine-minute shutdown of frame
generation. It also omits only boot3's final success notification to test
the possible helper-exit race; this is not a proven SIGSEGV fix.

The v6 ELF rebuilt byte-for-byte with SHA-256
`aa79cf9a08d867c0096e1aa3cd617496c0de90c9ab298dc1b6ac908745a0c574`.
The 4,553-byte game hook still fits the 4,736-byte cave and has no relocations.
The v0.6, v2, and v4 artifacts retain their recorded hashes. The host focus
parser tests and `git diff --check` pass. In the first supervised SDR launch,
boot3's helper exited normally, 120 Hz was confirmed, and format 28/type 11
was selected. A Home/game round trip at about eleven minutes logged successful
`pause=1` and `pause=0` writes, with generation continuing afterward. The
game stayed open 1,169 s and recorded 49,379 generated flip requests. At close,
the focus monitor wrote `pause=1` before ShellUI suspended and terminated the
game. The home screen and Web File Manager were still responsive three minutes
later, with no shutdown in the live stream. The recording is saved at
`live-tests/hdr-focus-stable-v6/console-sdr-cycle1.klog` and the final payload
logs at `live-tests/hdr-focus-stable-v6/after-close/`.

The focus-log rotation marker did not appear in this run: a Home round trip
created a new focus event before the older one aged out. Thus the particular
v4 nine-minute bug fix has **not** yet been exercised on console, despite the
long SDR gameplay and clean close. In the second launch of the same boot,
boot3 and the injector selected HDR format 24/type 12 and GPU colour format
50, confirmed 120 Hz, and requested 39 generated flips in the 61-second
sample with zero skips. The user reported normal-speed, responsive HDR
gameplay with a clean image during motion. The HDR game closed after 138 s
and 5,676 generated flip requests. A final `pause=1` preceded ShellUI's
suspend/kill. Home and Web File Manager remained responsive for the full
three-minute observation, with no shutdown in the live stream. The recording
is `live-tests/hdr-focus-stable-v6/console-hdr-cycle2.klog`; the final payload
logs are in `live-tests/hdr-focus-stable-v6/hdr-after-close/`. The third
same-boot launch selected SDR format 28/type 11 and generated frames normally
at its 61-second sample. After the game closed, the console powered off. The
live kernel stream ends after a missed ShellUI heartbeat, without an explicit
GPU fault or kernel panic. See [INCIDENT-V6-THIRD-CLOSE.md](INCIDENT-V6-THIRD-CLOSE.md).
The persisted third-run LPZ logs were recovered after reboot. Mihawk logged
`focus pause=1 write=0` after its 210-second sample, confirming the Home
pause; neither its file nor `auto.txt` contains a third game-close line. An
abrupt shutdown may have lost those final writes because the close lines are
not explicitly `fsync`ed.
The log-rotation fix remains unexercised. v6 is unsafe for further console use.

### v7 process-state and one-session candidate

`install/trial/gk-lpz-hdr-exit-guard-v7.elf` is a separate offline candidate.
It retains v6's graphics, 50% render scale, 120 Hz request, SDR/HDR selector,
weather and close-game patches, and no-Guard generator. Its injector stops
remote game-memory copies when the process is suspended, exiting or gone; its
boot patcher and auto launcher stop such copies when the process is exiting or
gone. After the first game closes, the resident launcher keeps its heartbeat
but does not arm a second game launch until a cold reboot. This avoids a new
boot3 helper overlapping the first close. It is not a tested fix for the
extra display buffer or pending GPU work. Reopening the game in the same boot
will not run this payload's patches or frame generation.

v7 was launched in two fresh console boots on 2026-12-02, once with PS5 HDR
Off and once with HDR Always On. In both, GTA VI reached normal, responsive
gameplay. The user reported a clean HDR image. The logs confirm frame
generation active (SDR format 28/type 11, HDR format 24/type 12), HDMI 120 Hz,
and zero skips at the 61-second sample. SDR closed after 157 s and 6,675
generated requests; HDR closed after 108 s and 4,530 generated requests.
Each close recorded `pause=1`, then `jogo fechou`, then the one-session guard
message. The live klogsrv stream stayed connected for at least three minutes
after each close, without a ShellUI missed-heartbeat line. The user reported
Home responsive immediately after each close and confirmed it was still
responsive at the HDR three-minute mark. These are **single-session
close passes**, not proof of repeat-launch stability or an isolated root-cause
fix. v7 deliberately prevents a second injection in the same boot, so the
third-close failure path from v6 was avoided rather than reproduced and fixed.

The ELF SHA-256 is
`22bf61edf0412c16931ddd36e5530dfd897f807d85caa2cdedba2cc9258fe49a`.
An additional SDR soak on 2026-12-02 used this same ELF in another fresh
boot. The game ran for 1,103 s (18 min 23 s) and recorded 46,881 generated
requests. The focus history rotated while gameplay remained active; v7 kept
the last confirmed game focus instead of pausing generation. A deliberate
Home round trip then logged `pause=1`, `pause=0`, and continued generation
with zero skips at the 901- and 1,081-second samples. The user reported
normal gameplay with no new artifacts. Close logged `pause=1`, `jogo fechou`,
and the one-session guard. The live kernel stream stayed connected for the
three-minute Home observation and recorded no missed heartbeat. Its local
recording is `live-tests/hdr-exit-guard-v7/console-sdr-long-cycle1.klog`,
SHA-256 `c48ac846ef9647d82a98c6a07708af28781741007f6fea33e8898e2daa72fff9`.
The matching long HDR run on 2026-12-02 also used v7 in a fresh boot. GTA VI
registered HDR format 24/type 12 and ran with active generation for 2,417 s
(40 min 17 s), recording 104,169 generated requests. The user reported
normal, clean HDR gameplay. Focus history rotated twice without pausing active
generation. A deliberate Home round trip logged `pause=1`, then `pause=0`;
generation continued with zero skips through the 2,401-second sample. The
close logged a final `pause=1`, `jogo fechou`, and the one-session guard. The
kernel recording was rotated during gameplay with a short recording gap; its
continuation covered the entire game close and three-minute Home observation,
stayed connected, and contained no missed ShellUI heartbeat. The user
reported Home responsive immediately after closing and confirmed it remained
responsive after three minutes. The local recordings are
`live-tests/hdr-exit-guard-v7/console-hdr-long-cycle1.klog` (SHA-256
`0d213eb4c9924547389c5040b9876f7dcb25e9d87fd2009b48eacad8f5d51f43`)
and `console-hdr-long-cycle1-continuation.klog` (SHA-256
`4a19ece274907954fda2494725fa09986db8d13fe60a53e6ace9a92de6a00521`).

Both longer first-session SDR and HDR close tests have now passed. This does
not establish that multiple game sessions in one boot are safe; v7 intentionally
prevents that sequence. The specific cause of v6's third-close shutdown is
still unproven.

Build script: `build_hdr_exit_guard_one_session_target.sh`. The trial source
is guarded by `GK_EXIT_GUARD` and `GK_ONE_SESSION`; the published v0.6 ELF is
unchanged. The comparison with v6 is limited because v7 changes two close
behaviors together. Local recordings are under `live-tests/hdr-exit-guard-v7/`.
The console should be cold rebooted before another v7 game session.

The game registered 3840×2160 display buffers, but a ShellUI VideoOut status
line during the SDR run reported an HDMI mode of 2560×1440 at 119.88 Hz. This
status has not yet been cross-checked against the TV's HDMI information screen.
Do not infer the physical HDMI resolution from the game buffer size alone.
[Independent PS5 VideoOut measurements](https://github.com/mihawk-99/PS5_Vulkan/blob/main/docs/HARDWARE_FINDINGS.md#2026-10-10--videoouts-120-hz-mode-follows-the-consoles-output-resolution-radv)
found that mode 15 follows the console's selected output resolution; this
suggests checking the PS5's Video Output Resolution setting, but does not
itself establish this console's TV signal.

For the supervised v6 test, keep `tools/record_klog.py` running through game
close and at least three minutes on Home. Verify a `focus transition` log line
with `pause=1` *before* ShellUI's suspend/kill lines. Also test returning from
Home to gameplay: `pause=0` should appear and generated flips should resume.
Verify generated flips still increase after ten minutes before treating a close
as a valid focus-pause test. Only after those checks should repeated SDR and
HDR close cycles be tried.
The [firmware 13.60 HDR report](https://github.com/Lilpez/LPZ-Framegen/issues/21)
also describes a close freeze when frame generation never started, so a focus
pause cannot by itself establish HDR close safety. The extra display buffer
remains registered until the game process is killed. Upstream v1.2.1's newer
character/subtitle, menu and general pacing changes remain outside this trial.

Upstream HDR reference: Lilpez/LPZ-Framegen v1.2.1, source/boot3/mkcave3.py,
source/mihawk/blob.c, source/mihawk/main.c, and README.md.

PS5 Always On behavior: https://www.playstation.com/en-us/support/hardware/ps5-enable-adjust-hdr/
