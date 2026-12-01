# gk-lpz: GTA VI 2× frame generation on base PS5

gk-lpz v0.6 is a technical fork of [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen), based on upstream commit `927aa04` (v1.1.1 era). This branch records the **console-tested v0.6 source and binary**. It has not been rebased onto LPZ v1.2. Upstream updates do not change this branch automatically.

It uses LPZ's MihawkGen neural generator to request one generated frame for each real GTA VI frame. The tested profile targets roughly 40 real FPS at 50% internal resolution, with a 120 Hz VRR display available for the real and generated frames. The 60 real FPS setting is a cap and timing safeguard, not a claim that the game renders 60 real FPS.

## Compatibility and display setup

- Base PS5, firmware 13.60, GTA VI **PPSA38500**, game version **01.002.001**. This is the only tested console/game combination.
- The usual working jailbreak session with kstuff and an ELF loader. The tested session used stock OnionHEN and kstuff 1.15 test 3.
- **SDR:** set PS5 HDR to **Off** before launching the game. This build's generated display buffer is 8-bit SDR; its HDR check leaves frame generation off when GTA VI registers 10-bit HDR buffers.
- **120 Hz with VRR:** set PS5 120 Hz Output and VRR to Automatic, enable VRR on the display, and confirm the display reports 120 Hz VRR during gameplay. The payload requests and verifies HDMI 120 Hz; it does **not** read back the display's VRR status. The supervised test used an LG C3 at 4K/120 Hz with VRR.
- Leave the separate GTA VI FPS Unlocker and PS-Patch System unloaded. Their game-memory patches can overlap this payload's patches.

## Load sequence

1. Cold boot the PS5 and start the normal OnionHEN/kstuff session and ELF loader. Keep GTA VI closed.
2. Confirm HDR is Off and the display's 120 Hz and VRR settings are enabled.
3. Send or launch [`install/payload/gk-lpz.elf`](install/payload/gk-lpz.elf) **once**, then start GTA VI. This is a manual payload; no autoloader or in-game menu is required. The resident launcher watches later game starts in the same boot.
   The adjacent `install/payload/lpz_framegen.elf` is the original upstream LPZ binary retained by the fork; it is not this tested gk-lpz build.
4. Check the game runs at normal speed. The payload writes `/data/lpz/auto.txt`, `/data/lpz/boot3.txt`, and `/data/lpz/mihawk.txt`. Successful startup logs include `HDMI 120 Hz confirmed`, `MihawkGen without Guard`, and `live FPS: cap=60 target=16666 us`.

Cold reboot before switching to a different LPZ or gk-lpz build. v0.6 ignores `/data/gtavi-unlockfps/fps.txt` and fixes the settings below at build time. The runtime notification still uses LPZ's original text because changing that text would change the tested binary.

### Why HDR disables frame generation

GTA VI registers different display-buffer formats for SDR and HDR: format `28` is the 8-bit SDR path, while format `24` is the 10-bit HDR path. gk-lpz's generated-frame buffer and GPU output are configured for SDR. Registering that extra buffer alongside the game's HDR buffers previously froze the console when the game closed. The startup hook therefore records an HDR state, skips extra-buffer registration, and leaves the game running without frame generation.

HDR support would need a compatible 10-bit output buffer, matching GPU image/shader formats and presentation handling, and a verified allocation and shutdown path. Disabling the HDR check alone would recreate the unsafe mixed-format case. The close-game fix described below addresses a separate save-data check; it does not make the HDR buffer path safe. The relevant HDR checks are in `source/boot3/mkcave3.py`, `source/auto/main.c`, and `source/mihawk/main.c`.

## Changes from LPZ

| Area | gk-lpz v0.6 behavior | Source |
| --- | --- | --- |
| Generator | MihawkGen alone (`modo=0`, `pipe_kind=0`), one generated request per real game frame. LPZ's Guard motion/depth correction is bypassed. | `source/mihawk/main.c` |
| Resolution and visuals | 50% internal render scale on the normal 4K output; LPZ Performance shadows/volumetrics, motion blur off, sharpness 4. | `source/boot3/main.c`, `source/mihawk/main.c` |
| Extra GPU headroom | Lower reflection-map resolution and lower ray-tracing BVH quality using GTA VI FPS Unlocker game-version patch locations. | `source/boot3/main.c` |
| Game timing | A 60 real FPS cap plus 16,666 µs live frame-time/fTimer values. These corrected the double-speed gameplay seen in an earlier 120 Hz LPZ-only test. | `source/boot3/main.c`, `source/mihawk/main.c` |
| Output | A guarded VideoOut wrapper requests HDMI 120 Hz and applies six flip-rate dividers after confirmation. | `source/boot3/main.c`, `source/boot3/force120.h` |
| Close-game fix | Retains the FPS Unlocker-documented `close_fix` patch: it bypasses GTA VI's synchronous `SAVEDATAA00` / `SPACECHECK00.dat` check associated with CE-108255-1 on exit. It is applied only when the expected game bytes match. | `source/boot3/main.c` |
| Startup | A single resident ELF embeds the boot patcher and MihawkGen injector, waits for the game, and avoids a second simultaneous FPS Unlocker. | `source/auto/main.c`, `build.sh` |

The weather fix from LPZ remains. The supervised v0.6 startup log reported `close_fix: applied and verified`; the game then closed normally. Patch groups check expected game bytes and verify writes; a mismatch fails the patch instead of treating another game build as compatible.

[ps5-mvfg PR #19](https://github.com/Swordpdf/ps5-mvfg/pull/19) informed the investigation of motion-dependent speckles: it reports pixel noise when GTA VI motion vectors are sampled at flip time at 50% resolution. **No ps5-mvfg code or GPU path is included** in gk-lpz. The v0.6 test isolated LPZ Guard by disabling it while holding the other settings constant.

## Tested result and limits

The bundled ELF is the exact artifact from the supervised 233-second run. SHA-256:

```text
c46c4b3c19de9b44cdc90e73d85912127b5aac79507490fd96aea9f087697e79  gk-lpz.elf
```

The owner reported normal-speed, clean, smooth gameplay with no visible motion-dependent speckles while panning over the surfaces that showed them in the Guard build. The FPS overlay was mostly **40–41 real FPS**, with dips in busy places. The log recorded **10,462 generated flip requests**, two VideoOut flips per game delivery in sampled windows, and no skipped requests in the later samples. This establishes one successful short supervised run; other scenes and long-term stability remain untested. Without Guard, some motion may show blur or ghosting that Guard would have corrected.

The in-tree build script is `build_no_guard_target.sh`. A source rebuild is a new binary and should be tested separately before replacing the bundled ELF. The payload uses the [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk), LLVM, and the committed shader blobs. The top-level `build.sh` generates the embedded boot patcher and injector before linking the resident ELF.

## Credits and license

- [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen) by Lilpez provides the payload architecture, game display-buffer hook, presentation path, Performance setting, and Guard integration. gk-lpz modifies that source as described above.
- [MihawkGen](https://github.com/mihawk-99/PS5_MihawkGen) by Mihawk provides the neural generator and weights; see `third_party/MihawkGen-LICENSE.md`.
- [GTA VI FPS Unlocker](https://github.com/leomars32012-cyber/ps5-fpsunlocker-gta6-Experimental) documents the game-version patch locations used for timing, graphics adjustments, and the close-game fix. gk-lpz does not bundle the separate FPS Unlocker payload.
- [ps5-mvfg](https://github.com/Swordpdf/ps5-mvfg) provided a research clue; no code was copied.

The fork remains under the **GNU GPL v3 or later**; see [`LICENSE`](LICENSE). Modified version: gk-lpz v0.6, 2026-12-01.
