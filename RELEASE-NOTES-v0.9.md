# gk-lzp-lsfg v0.9 — dynamic render scale

Version 0.9 keeps v0.8's 2× no-Guard LSFG, LPZ Performance graphics, SDR/10-bit
display selection, 4K/120 Hz VRR setup, weather and close fixes, and Home focus
pause. It adds a 40 real-FPS timing target and a game render-scale controller.
The controller starts at 50%, lowers in five-point steps to 40% when sustained
real FPS falls below 38.5, and restores quality when performance recovers.
The 40 FPS setting is a target, **not a strict cap** while LSFG is active.

## Release files

- `gk-lzp-lsfg.elf` — launch once with GTA VI closed after a cold boot into
  your normal jailbreak and kstuff setup.
- `gk-lzp-lsfg-dll-converter-v0.9.zip` — local browser tool that extracts and
  compiles shaders from **your own** `Lossless.dll` into `lossless.pack`.
  Extract the ZIP and run `start-builder.bat` on Windows or
  `sh start-builder.sh` on Linux/macOS; Python 3 is required. Put the generated
  pack at `/data/lpz/lossless.pack` on the PS5. The ZIP contains no Lossless
  Scaling DLL, shader, or private pack.
- GitHub's source archives — matching source, build scripts and test notes.

Use 4K output with 120 Hz and VRR enabled. Set PS5 HDR Off for SDR or Always On
for the tested 10-bit display path. The game render scale changes independently
of LSFG's fixed 50% optical-flow scale. Cold reboot before another GTA VI
session after closing the game. The payload ignores `fps.txt`.

## Supervised test scope

A base PS5 on firmware 13.60 with GTA VI PPSA38500 01.002.001 completed a
341-second SDR run and a 341-second HDR-output run with the pre-release trial.
Both showed clean motion through live 50% → 45% → 50% scale changes, active
generated flips and an immediately responsive Home screen after close. The
release build uses the same game, graphics, scale-controller and LSFG compile
flags, with a new version string. Exact internal texture dimensions and
long-term reliability remain unverified. See `DRS40-TEST-RESULTS.md`.

## SHA-256

```text
b866769e4f8f5e0aed19e0c7d1d726db2c17ef906ca62f70d28376939f9dc088  gk-lzp-lsfg.elf
e76c8d2b734a16ecf2c73c312a28de15f7f78a08b64fb1566b1f9efb045bc892  gk-lzp-lsfg-dll-converter-v0.9.zip
```
