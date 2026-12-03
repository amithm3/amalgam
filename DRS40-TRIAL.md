# Dynamic render resolution / 40 real FPS trial

This is a separate local experiment based on the tested gk-lzp-lsfg v0.8
source. It has **not** been run on a PS5 or published. The v0.8 ELF and its
release remain unchanged.

## What changes

- Set the GTA VI real-frame cap to 40 FPS (`25,000 us`) on the confirmed 120 Hz
  display path. LSFG still requests one generated frame per real frame, so the
  nominal displayed result is 80 FPS when the base rate holds 40.
- Start at 50% internal TAA2U scale (1920×1080), with a 40–50% range. The 4K
  display buffers, LSFG's own 50% optical-flow scale, graphics quality patches,
  sharpness, weather/close fixes and SDR/HDR selector remain as in v0.8.
- Count real game flip calls in three-second windows. Below 38.5 FPS, lower
  internal scale by five points. After at least 15 seconds of stable 39.5+
  FPS, and a cooldown following a prior change, probe one five-point increase.
  Stop adjusting while PS5 Home has focus or frame generation is inactive.
- Point the game's **original** `TAA2U::Update` broadcast at a 4-byte aligned
  scale value in the payload's reserved state. The controller writes that float
  only when its readback matches the prior value; it stops on a mismatch. Code
  bytes are checked before the startup patch. No live code rewrite is needed
  to change scale.
- If 120 Hz negotiation fails, restore the game's stock timing instructions
  and leave frame generation off for that game session.

This is a target, not a guaranteed 40 FPS lock. A CPU-limited scene, LSFG
contention, or GPU load that remains too high at 40% can still dip. The cap
also masks spare GPU capacity, so upward changes are conservative probes rather
than direct GPU-utilization measurements.

## Build

Run `build_drs40_trial.sh` with the same PS5 Payload SDK and LLVM toolchain as
v0.8. It writes `install/payload/gk-lzp-lsfg-drs40-trial.elf`. The existing
private `/data/lpz/lossless.pack` is still required; it is not embedded here.

## First supervised console check

1. Cold boot into the normal jailbreak and kstuff setup. Keep GTA VI closed.
   Enable 120 Hz output and VRR on PS5 and display. Use the existing 4K output
   and choose SDR first. Do not run the separate FPS Unlocker or v0.8 payload.
2. Launch the trial ELF once with Web File Manager or Payload Manager, then
   start GTA VI. Confirm normal gameplay speed, 120 Hz output, an approximately
   40 real-FPS ceiling, clean generated motion, and stable controls.
3. Compare quiet and busy scenes. Check `/data/lpz/mihawk.txt` for `live FPS:
   cap=40 target=25000 us`, `DRS40 sample`, and any `internal scale` change.
   The log confirms a scale *request*; visible image changes and frame-rate
   response are needed to establish that the game actually applies it live.
4. Show PS5 Home for ten seconds and return. The log should show focus pause
   and resume without scale changes on Home. Save and close the game, then
   watch Home for three minutes. Cold reboot before another session.
5. Only after the SDR path passes, repeat from a fresh boot with HDR Always On.

If the first startup reports a changed TAA patch site or occupied state area,
the trial should refuse frame generation. If the game has visual corruption,
wrong speed or a crash, stop the trial and use the unchanged v0.8 build after
a cold reboot. The actual runtime behavior remains unverified until this check.
