# First supervised DRS40 result — 3 December 2026

This is a **local trial**, not a release. The tested v0.8 ELF is unchanged.
The PS5 ran `gk-lzp-lsfg-drs40-trial.elf` with SHA-256
`f31d1eed8d83127e10fd7ad97cf6a370ec560d8ed44e3c15607eaf4056a85aaf`.

## SDR session

- Base PS5, GTA VI PPSA38500 version 01.002.001, PS5 HDR Off, 4K output,
  120 Hz negotiation confirmed; user's LG C3 VRR setup was enabled.
- Boot3 verified the exact TAA2U code site, seeded the aligned scale float,
  applied 40-FPS timing, LPZ Performance graphics, reflection/BVH reductions,
  motion blur off, close fix, and weather fix. Mihawk verified the live
  `target_us=25000` value and selected the SDR format-28 LSFG no-Guard path.
- The game ran for 341 seconds with 16,477 generated flip requests. The user
  reported responsive, normal-speed gameplay and a clean image during driving
  and camera motion, including the resolution transitions.
- The controller logged a three-second average of **38.36 real FPS**, then
  changed internal scale **50% → 45%**. The next sampled window was 40.97 FPS.
  In a lighter scene it changed **45% → 50%** at 46.34 FPS. The user reported
  the small dips corrected quickly and saw no artifacts through the changes.
- The LSFG GPU-list samples were about 1.6 ms and the sampled submission skip
  counters remained zero. The game's late-frame diagnostic increased in the
  busier later segments, reaching 51/870 (5.9%) in the last 30-second window;
  the user did not report visible hitching.
- GTA VI closed normally. The injector logged `jogo fechou apos 341 s`, the
  launcher entered its one-session wait state, and the PS5 Home screen stayed
  responsive while the live kernel recording was stopped.

## Interpretation and limits

The scale controller demonstrably wrote **both directions** while gameplay
continued cleanly. The TAA2U hook's live value was checked on each write, but
the trial did not directly capture the game's internal texture dimensions.
The performance response is consistent with a real scale change, not proof of
the exact shaded pixel dimensions.

The 40-FPS timing patch is **not a strict cap in this LSFG path**: the game flip
counter reported windows up to roughly 48 FPS. The in-game frame-generation
hook changes VideoOut flip rate, which likely lets delivery exceed the engine's
25-ms target. The user said frames above 40 are acceptable. The controller
only downscales on sustained averages below 38.5 FPS.

HDR, longer sessions, repeated boots and more demanding scenes remain to be
tested before considering a release. The raw `/data/lpz` text logs and the live
klogsrv capture are retained locally under `test-logs/` and contain console
metadata; they are not included in Git.
