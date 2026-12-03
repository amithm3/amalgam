# LSFG supervised test results

## SDR, 2026-12-03

Console: base PS5, firmware 13.60, stock OnionHEN with external kstuff 1.15
test 3. GTA VI 1.002.001, PPSA38500. PS5 HDR Off, output 3840 × 2160 at
119.88 Hz. The trial used the local `lossless.pack` built from the user's
Lossless.dll and the separate `gk-lpz-lsfg-v0.7-trial.elf`.

The game reached responsive Story Mode at normal speed. The player reported
smooth fast motion and no objectionable road, grass or building artifacts;
they said it felt smoother than the tested MihawkGen v0.7 payload.

`boot3.txt` confirmed the 50% render scale, 60 real-FPS cap, timer floor,
close/weather fixes, LPZ Performance graphics, low reflection map/BVH,
motion blur off and HDMI 120 Hz. `mihawk.txt` confirmed SDR format 28,
memory type 11, the LSFG no-Guard pipe (28 kernels, 156 passes, 52 MiB GPU
allocation), code upload readback and active frame generation.

- Game open: 275 seconds; 12,916 generated frames before close.
- Real-frame 30-second sample averages: 21.3–24.7 ms (about 40.5–46.9 FPS).
- LSFG GPU-list averages: 1.57–1.65 ms across 27 samples; mean 1.62 ms.
  This measures generated GPU work, not end-to-end input latency.
- Generator submission skips: zero in the logged samples.
- Pacing stutters: 136 / 7,772 sampled real frames (1.75%), concentrated
  in a few windows; no late real frames were reported by the game timer.
- Close: Home focus pause logged, GTA VI exited, launcher entered the
  one-session wait state. Home, Web File Manager and klogsrv remained
  responsive for three minutes afterward; player confirmed Home was fine.

Local logs are in ignored `live-tests/lsfg-sdr-first-2026-12-03.klog` and
`live-tests/lsfg-sdr-final-{auto,boot3,mihawk}.txt`. The full klog was recorded
from before launch through more than three minutes after close.

## HDR, 2026-12-03

After a cold boot, the same ELF and private pack were launched with PS5 HDR
Always On. The settled GTA VI display buffer was format 24, memory type 12;
the GPU colour format was 50 (10-bit). Boot3 again verified 4K/120 Hz and
the same graphics, weather, timing and close patches. The player reported
normal speed, clean colours and smooth roads/grass during fast movement.

- Game open: 389 seconds; 17,696 generated frames before close.
- Real-frame 30-second sample averages: 21.3–26.9 ms (about 37.2–46.9 FPS).
- LSFG GPU-list averages: 1.58–1.67 ms across 39 samples; mean 1.63 ms.
- Generator submission skips: zero in the logged samples.
- Pacing stutters: 119 / 10,469 sampled real frames (1.14%).
- Close: GTA VI exited, launcher entered its one-session wait state, and
  Home, Web File Manager and klogsrv remained responsive for three minutes.
  The player reported no error notification.

Local logs are in ignored `live-tests/lsfg-hdr-first-2026-12-03.klog` and
`live-tests/lsfg-hdr-final-{auto,boot3,mihawk}.txt`. The full klog was recorded
from before launch through more than three minutes after close.

These are one SDR run and one HDR run. They prove the trial generates frames
and closes cleanly in those sessions. Repeated boots, longer play and varied
scenes remain untested; do not treat this as a stability guarantee.
