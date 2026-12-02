# gk-lpz v0.7: GTA VI 2× frame generation on base PS5

gk-lpz is a technical fork of [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen). It uses LPZ's MihawkGen path to request one generated frame for each real GTA VI frame. v0.7 automatically selects an 8-bit SDR or 10-bit HDR generated buffer after the game's display format settles. The payload is a manually launched ELF with no menu or autoloader.

**[Download v0.7](https://github.com/gangouskhan/gk-lpz/releases/tag/v0.7)** · [ELF in this repository](install/payload/gk-lpz.elf)

## Tested setup

| Item | Tested configuration |
| --- | --- |
| Console and game | Base PS5, firmware 13.60; GTA VI **PPSA38500**, version **01.002.001** |
| Jailbreak | Stock OnionHEN with external kstuff 1.15 test 3, using Payload Manager or Web File Manager to launch the ELF |
| Display | 4K output, 120 Hz Output and VRR enabled, LG C3 4K/120 Hz VRR |
| Game rendering | 50% internal render scale (1920×1080 at 4K output), upscaled by the game |

Other consoles, firmware versions, game builds and displays have not been tested with this binary.

## Install and use

1. **Cold boot** the PS5 into your normal OnionHEN/kstuff session. Keep GTA VI closed. Leave the separate GTA VI FPS Unlocker and PS-Patch System unloaded because their game patches can overlap this payload's patches.
2. Set PS5 HDR to **Off** for the SDR path or **Always On** for the tested 10-bit path. Set 120 Hz Output and VRR to Automatic, and enable VRR on the display.
3. Launch `gk-lpz.elf` **once** through Payload Manager or Web File Manager, then start GTA VI and load Story Mode. The payload requests HDMI 120 Hz and selects frame generation only after gameplay buffers settle. It leaves the console's selected output resolution unchanged.
4. After GTA VI closes, **cold reboot before another game session or another framegen payload**. v0.7 deliberately allows one GTA VI session per boot.

The payload ignores `/data/gtavi-unlockfps/fps.txt`. It logs to `/data/lpz/auto.txt`, `boot3.txt`, and `mihawk.txt`. HDMI 120 Hz is confirmed by the payload; VRR status is not read back, so verify VRR on the display.

### SDR and HDR selection

GTA VI registered display format `28` in the supervised SDR run and format `24` in the supervised HDR-output run. v0.7 uses matching 8-bit and 10-bit GPU color formats, respectively. It waits for stable gameplay display registration before enabling generation, and stops generating if that registration changes during play.

The PS5's **Always On** setting can output an SDR game through an HDR HDMI signal. Our 10-bit buffer test confirms compatibility with that display path; it does not establish that GTA VI was rendering native HDR internally.

## What v0.7 changes

| Area | Behavior |
| --- | --- |
| Frame generation | MihawkGen without LPZ Guard, one generated request per real frame. Removing Guard eliminated motion-dependent speckles in the tested scenes. |
| Game graphics | LPZ Performance shadows and volumetrics, lower reflection-map and BVH quality, motion blur off, sharpness 4, and 50% internal render scale. |
| Timing | 60 **real** FPS cap and corrected game timer floor. The cap does not guarantee 60 real FPS; tested gameplay was around 40 FPS, with dips in busy scenes. |
| Display | Requests and confirms HDMI 120 Hz, then applies the matching game flip-rate dividers. Output resolution remains under console control. |
| Stability | Applies the weather fix and GTA VI close-error patch after checking expected game bytes. Pauses generated GPU work while Home has focus, checks display identity, guards game process access, and prevents a second injection in the same boot. |

No HSgod frame-generation shader, ps5-mvfg GPU path, or v8 queue-skip experiment is included in v0.7.

## Test evidence and limits

The **same ELF** completed a first-session **18 min 23 s SDR** run (46,881 generated flip requests) and a first-session **40 min 17 s 10-bit** run (104,169 requests). Both included a Home → game round trip, normal gameplay and close, live kernel logging, and three minutes of responsive Home after close. The owner reported clean motion and normal game speed. The 60 FPS cap remained in place; real FPS varied by scene.

An earlier v6 trial powered the console off after a **third game close in one boot**. Its cause remains unproven. v0.7 avoids that tested sequence by permitting one game session per cold boot; it has **not** established multi-session or general long-term stability. See [HDR trial notes](HDR-AUTO-TRIAL.md) and the [v6 incident report](INCIDENT-V6-THIRD-CLOSE.md).

The release ELF and `install/payload/gk-lpz.elf` have SHA-256:

```text
22bf61edf0412c16931ddd36e5530dfd897f807d85caa2cdedba2cc9258fe49a  gk-lpz.elf
```

## Build

The tested binary was rebuilt byte-for-byte from this source with the local PS5 Payload SDK and LLVM 23 toolchain. Use `build_v0.7.sh` to build the v0.7 profile; the general `build.sh` alone does not select its feature flags. The build script embeds the boot patcher and MihawkGen injector into one ELF. Compiled shader blobs and weights are included in the repository.

## Credits and license

- [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen) by Lilpez provides the payload architecture, display-buffer hook, MihawkGen integration, and presentation path.
- [MihawkGen](https://github.com/mihawk-99/PS5_MihawkGen) provides the neural generator and weights; see [its license notice](third_party/MihawkGen-LICENSE.md).
- [GTA VI FPS Unlocker](https://github.com/HSgod/ps5-fpsunlocker-gta6) provides reference game-version patch locations and behavior for timing, graphics options, 120 Hz and the close-game fix. gk-lpz does not bundle that separate payload or its newer framegen shader.
- [ps5-mvfg](https://github.com/Swordpdf/ps5-mvfg) informed the motion-artifact investigation; no ps5-mvfg GPU code is included.

This fork remains under the [GNU GPL v3 or later](LICENSE).
