# Historical gk-lpz LSFG side trial

This is the original v0.7 side-trial plan and is retained for provenance.
The trial was subsequently promoted as **gk-lzp-lsfg v0.8**. See the
[current README](README.md) for installation and use, and
[test results](LSFG-TEST-RESULTS.md) for the completed SDR/HDR runs.

This branch starts from the console-tested gk-lpz v0.7 source and replaces its
MihawkGen frame generator with a private Lossless Scaling shader pack. It is a
separate test build. One supervised SDR run and one supervised HDR run passed
on a base PS5; see `LSFG-TEST-RESULTS.md`.

## Payload behavior

- Manual launch through Web File Manager or Payload Manager with GTA VI closed.
  The ELF then waits for GTA VI and checks the same 120 Hz setup as v0.7.
- Keeps the v0.7 50% game render scale with 4K output, LPZ Performance graphics
  patches, 60 real FPS cap, game timing fix, weather and close patches, focus
  pause, HDR/SDR display-format selection, and one game session per cold boot.
- Uses 2x LSFG Performance at 50% optical-flow scale. Guard and game motion
  vector reads are disabled. The pack requests 52 MiB of game GPU allocation.
- No in-game setup menu is needed. A missing or wrong-version pack makes the
  launcher exit before it starts the game-patching child payload.

The **50% game render scale** and **50% LSFG optical-flow scale** are different
settings. The output remains 3840 × 2160. The pack's 52 MiB allocation is
smaller than the v0.7 generator's 94 MiB allocation; that alone does not prove
lower GPU execution time or better frame pacing.

## Local files

- Trial ELF: `install/trial/gk-lpz-lsfg-v0.7-trial.elf`
- Private pack: `private/lossless.pack`
- Pack audit: `python3 tools/audit_lsfg_pack.py private/lossless.pack`
- Build: `PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk LLVM_BIN=/path/to/llvm/bin bash build_lsfg_trial.sh`

`private/`, `install/trial/`, and `local-builder/` are ignored by Git. Do not
publish the pack or bundle it with the ELF: it contains shaders extracted from
your own Lossless Scaling installation.

## Regenerate the private pack

Run `python3 tools/prepare_lsfg_builder.py`, then serve `local-builder/` on
localhost with the command it prints. Open its `index.html` in a browser,
choose your installed `Lossless.dll`, and save `lossless.pack` into `private/`.
The script pins LPZ's ABI-2 builder source, adds the v0.7 menu shader that its
Guard-only bundle omits, and selects no Guard. It does not copy your DLL into
the builder directory. Audit the resulting pack before use.

## First supervised PS5 test

1. Cold boot into the usual y2JB / stock OnionHEN / kstuff session. Keep GTA VI
   closed. Do not start the separate FPS Unlocker or PS-Patch System.
2. Copy `private/lossless.pack` to `/data/lpz/lossless.pack` and the trial ELF
   to a convenient payload path with Web File Manager. Start klogsrv and record
   its output before launching the trial ELF through Web File Manager or
   Payload Manager.
3. Set PS5 HDR Off for the first run. Keep 120 Hz and VRR enabled on the LG C3.
   Launch the ELF once, then GTA VI. Check normal game speed, real FPS, 2x
   smoothness, image artifacts, and game/Home responsiveness.
4. Save and close GTA VI from Home. Observe Home for three minutes and inspect
   the live kernel log plus `/data/lpz/auto.txt`, `boot3.txt`, and `mihawk.txt`.
   Use a new cold boot for an HDR run or another trial.

HDR selection is wired to the settled game's 8-bit or 10-bit display buffer.
The first supervised SDR and HDR runs passed gameplay, motion, Home focus and
three-minute close checks. Repeated boots and longer play remain to be tested
before replacing or publishing the working v0.7 payload.
