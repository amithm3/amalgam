# gk-lzp-lsfg v0.8 — LSFG default

This release promotes the supervised LSFG side trial. It uses Lossless Scaling
frame generation without Guard, while retaining the v0.7 50% game render
scale, LPZ Performance graphics, 60 real-FPS cap, weather and close fixes,
120 Hz request, Home focus pause and automatic SDR/10-bit buffer selection.
There is no menu or MihawkGen fallback.

## Files

- `gk-lzp-lsfg.elf` — manually launch once with GTA VI closed.
- `gk-lzp-lsfg-pack-builder-v0.8.zip` — local browser tool for extracting and
  compiling the shaders from **your own** `Lossless.dll` into `lossless.pack`.
  The ZIP contains no Lossless Scaling DLL or proprietary shader.
- GitHub's Source code archives — corresponding source and builder packaging
  scripts. The generated private pack is excluded.

The README gives the full step-by-step instructions. In short: extract the
builder ZIP; run `start-builder.bat` on Windows or `sh start-builder.sh` on
Linux/macOS (Python 3 required); choose your installed `Lossless.dll` in the
browser; download the resulting pack; copy it to `/data/lpz/lossless.pack` on
the PS5; cold boot, launch the ELF, then start GTA VI. Set 120 Hz and VRR on
the console and display. SDR and the tested 10-bit HDR-output path are selected
automatically after gameplay display buffers settle.

## Test scope

On a base PS5 at firmware 13.60 with GTA VI PPSA38500 01.002.001, the side
trial completed a 275-second SDR run and a 389-second 10-bit/HDR-output run.
The owner reported clean, smooth roads, grass and building edges, normal game
speed and a responsive Home screen three minutes after each close. Generator
GPU-list time averaged 1.62–1.63 ms in logged samples; this does not measure
end-to-end input latency. See `LSFG-TEST-RESULTS.md`. Longer LSFG sessions and
other game/console versions remain untested.

SHA-256:

```text
120216496cd522a3ef3965b316d928237287183c036c2a51c3cf90a2770482c5  gk-lzp-lsfg.elf
```
