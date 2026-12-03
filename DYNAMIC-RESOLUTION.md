# v0.9 dynamic render scale

Version 0.9 adds a controller to the v0.8 LSFG profile. The game render
scale starts at 50% and can move between 40% and 50% in five-point steps.
The 4K output resolution, LSFG optical-flow scale, LPZ Performance graphics,
sharpness, weather and close fixes, and SDR/HDR selection remain unchanged.

The confirmed 120 Hz path requests a 25,000 us game timer floor. This aims
for 40 real FPS and about 80 presented frames after 2× generation, but LSFG
can let real flip delivery exceed 40. The timer floor is not a hard cap.

## Controller

Mihawk counts real game SetFlip calls over roughly three-second windows.
It lowers scale by five points when the window averages below 38.5 FPS. After
five stable windows above 39.5 FPS, plus a change cooldown, it tries a
five-point increase. Scale holds while PS5 Home has focus or frame generation
is inactive. It never goes below 40% or above 50%.

Boot3 verifies the original 18-byte TAA2U instruction and a vacant state
slot, seeds an aligned scale float, and changes only the instruction's RIP
displacement. The monitor writes the float rather than rewriting live code.
Each write checks the previous value and reads back the new value; a mismatch
disables further adjustments. If HDMI 120 Hz setup fails, the payload restores
stock timing instructions and leaves frame generation off for that session.

This controls the game's scale request. The supervised trials verified the
memory writes and observed clean gameplay through down/up transitions, but did
not directly capture the internal texture dimensions. A CPU-bound scene or a
GPU-bound scene still overloaded at 40% can remain below 40 FPS.

## Build and evidence

Build the release profile with `build_v0.9.sh` using the PS5 Payload SDK and
LLVM 23. `build_drs40_trial.sh` reproduces the earlier test profile. Both
define `GK_DRS40` with the same LSFG, display, graphics and close-time flags;
their version strings and output file names differ.

See [DRS40-TEST-RESULTS.md](DRS40-TEST-RESULTS.md) for the supervised SDR and
HDR results. The controller's host-side test is
`tests/drs40_controller.c`.
