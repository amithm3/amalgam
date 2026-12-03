# Experimental 60 Hz ELF for the v0.9 release

`gk-lzp-lsfg-60hz.elf` is a **separate, untested** build for volunteers with a
60 Hz display. The tested `gk-lzp-lsfg.elf` remains the 40-FPS / 120-Hz build.
Do not load both payloads in the same boot.

## What changes

- Game timing target: 30 real FPS (33,333 microsecond timer floor), nominally
  60 presented FPS with one LSFG frame per real frame. This is a target rather
  than a strict frame cap; the real rate can vary.
- Dynamic game render scale: starts at 50%, decreases in 5-point steps to 40%
  after sustained results below 28.5 FPS, and can recover toward 50% after
  sustained results at or above 29.5 FPS. Output stays at 4K.
- Display gate: the existing VideoOut wrapper queries support for the 120 Hz
  mode. Its call that configures 120 Hz is removed. This side build starts
  frame generation only when that probe reports 120 Hz **unsupported**. An
  inconclusive result or reported 120 Hz support leaves frame generation off.
  This is a proxy for a 60 Hz display, **not a direct refresh-rate measurement**.
  Confirm 60 Hz in the display's own HDMI information screen.

Everything else uses the v0.9 profile: the owned `lossless.pack` and no-Guard
LSFG shader path, graphics settings, SDR/10-bit buffer selection, weather and
game-close patches, Home focus pause, and one game session per cold boot.

## Volunteer setup

1. Use a 4K 60 Hz display with the PS5 output resolution set to 4K.
   Disable PS5 120 Hz Output. Confirm the television
   reports a 60 Hz input. Set HDR Off for SDR or Always On for an HDR-output
   trial. The 60 Hz path has **not** been tested in either mode.
2. Make your private `/data/lpz/lossless.pack` with the converter included in
   the [v0.9 release](https://github.com/gangouskhan/gk-lzp-lsfg/releases/tag/v0.9).
   The same pack is used by both ELFs. Do not share the pack or the DLL.
3. Cold boot into your normal jailbreak and kstuff setup, with GTA VI closed.
   Leave the separate FPS Unlocker, PS-Patch System, and other framegen
   payloads unloaded. Run **`gk-lzp-lsfg-60hz.elf`** once using your payload
   manager, then start GTA VI Story Mode. Cold reboot before another session.

The payload is title/version specific to GTA VI PPSA38500 01.002.001 on a
base PS5. Other game versions and hardware have not been evaluated. The
display probe may reject a 120-capable display even when its current setting
is 60 Hz. The 60 Hz result is a research build and has no console test evidence.

## Useful test report

Report the display's HDMI refresh rate, PS5 HDR setting, real FPS overlay
range, visible motion or image defects, and whether closing the game leaves
Home responsive. If available, include `/data/lpz/auto.txt`, `boot3.txt`, and
`mihawk.txt`. A successful run should show `DRS30 experimental` and
`60 Hz gate: 120 Hz unsupported` in `boot3.txt`, followed by generated-frame
counts in `mihawk.txt`. If the gate does not pass, no frame generation starts.

Build from this source branch with `build_v0.9_60hz.sh` using the PS5 Payload
SDK and LLVM 23. The release ELF contains no Lossless Scaling shaders.
