# gk-lzp-lsfg v0.8

**LSFG 2× frame generation for GTA VI on a jailbroken base PS5.** This is a
technical fork of [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen).
Version 0.8 makes Lossless Scaling frame generation (LSFG) the fixed, headless
generator. It keeps the tested v0.7 game graphics, timing and close fixes and
automatically selects the SDR or 10-bit display path after gameplay begins.
There is no in-game menu, autoloader or separate FPS Unlocker requirement.

**[Download v0.8](https://github.com/gangouskhan/gk-lzp-lsfg/releases/tag/v0.8)**
includes `gk-lzp-lsfg.elf` and the local pack builder ZIP. The payload needs
`lossless.pack` generated from **your own** installed copy of Lossless Scaling.
Neither the DLL nor its extracted shaders are included in the release.

## Tested setup

| Item | Supervised setup |
| --- | --- |
| Console and game | Base PS5, firmware 13.60; GTA VI PPSA38500, version 01.002.001 |
| Jailbreak | Stock OnionHEN, external kstuff 1.15 test 3, manual ELF launch through Web File Manager or Payload Manager |
| Display | LG C3, 4K output, 120 Hz and VRR enabled |
| Game render scale | 50% (1920 × 1080 internally at 4K output) |
| Lossless Scaling | Owned Steam installation; pack built from `Lossless.dll` 3.2.2.0 |

Other game builds, consoles, firmware, displays and DLL versions have not been
console-tested with this payload. Lossless Scaling 3.2.2 or newer is needed by
the builder; later versions may change the shaders and need a builder update.

## Prepare your private shader pack

The release's **`gk-lzp-lsfg-pack-builder-v0.8.zip`** is the compatible tool.
The upstream LPZ builder currently selects Guard; this payload was built and
tested with **no Guard**, so use the builder packaged with this release.

1. Install or update [Lossless Scaling on Steam](https://store.steampowered.com/app/993090/Lossless_Scaling/) and find `Lossless.dll` in its install folder. On Windows, the usual path is `C:\Program Files (x86)\Steam\steamapps\common\Lossless Scaling\Lossless.dll`; on a typical Linux Steam install it is `~/.local/share/Steam/steamapps/common/Lossless Scaling/Lossless.dll`. Use **`Lossless.dll`**, not `lsfg-vk.dll`.
2. Download the pack builder ZIP from the v0.8 release and **extract** it. Python 3 is required. On Windows, double-click `start-builder.bat`. On Linux or macOS, run `sh start-builder.sh` in that folder. This opens a page served only on your computer.
3. In the page, choose or drop your `Lossless.dll`. It extracts the required shaders and compiles them for PS5 automatically. Wait until it says **Done**, then click **Download lossless.pack**. The DLL is processed in the browser and is not uploaded. The page needs internet access to load Pyodide from jsDelivr.
4. With GTA VI closed, copy the resulting `lossless.pack` to **`/data/lpz/lossless.pack`** on your PS5 using Web File Manager or FTP. Keep the pack private; do not attach it to a bug report or publish it.

The builder prints a short SHA-256 check value and its output size. If the
payload says the pack is missing or invalid, check the exact path and rebuild
with the builder from the same release. The payload refuses to start game
patches when the pack is missing; it does **not** fall back to MihawkGen.

## Run the payload

1. Cold boot into your normal jailbreak session with stock OnionHEN and your
   working kstuff. Keep GTA VI closed. Do not also run the separate GTA VI FPS
   Unlocker, PS-Patch System or another framegen payload; they can patch the
   same game and display functions.
2. In PS5 video settings, set **120 Hz Output** and **VRR** to Automatic and
   enable VRR on your display. Leave your preferred output resolution at 4K.
   For SDR, set PS5 HDR to Off. For the tested 10-bit display path, set HDR to
   Always On. You can choose either before launching; v0.8 selects the matching
   path after the game's display buffers settle.
3. Launch `gk-lzp-lsfg.elf` **once** through Payload Manager or Web File
   Manager, then launch GTA VI and load Story Mode. The payload requests and
   confirms HDMI 120 Hz before frame generation. It leaves output resolution
   under console control. It reads the private pack from `/data/lpz/`.
4. After you close GTA VI, **cold reboot before another game session**. The
   one-session rule is a safeguard inherited from v0.7.

The payload ignores `/data/gtavi-unlockfps/fps.txt`; its settings are built in.
Logs are written to `/data/lpz/auto.txt`, `/data/lpz/boot3.txt`, and
`/data/lpz/mihawk.txt`. VRR status is not read back by the payload; confirm it
on your display if needed.

## What v0.8 does

| Area | Behavior |
| --- | --- |
| Generation | One LSFG generated frame is requested per real frame. The fixed no-Guard LSFG Performance path uses 50% optical-flow scale. There is no MihawkGen fallback or menu. |
| Game graphics | LPZ Performance shadows and volumetrics, lower reflection-map and BVH quality, motion blur off, sharpness 4, and 50% internal game render scale. |
| Timing | 60 **real** FPS cap and corrected game timer floor. The cap is a ceiling; the tested real FPS was roughly 37–47 depending on scene. |
| Display | Requests 120 Hz, waits for settled gameplay buffers, then selects SDR format 28 or 10-bit format 24 automatically. It pauses generated GPU work on PS5 Home and checks display identity before resuming. |
| Stability | Includes the weather fix, GTA VI close-error patch, guarded process access and one-session rule from v0.7. |

The 50% **game render scale** and 50% **LSFG optical-flow scale** are separate
settings. Game output remains 4K. The payload requests 52 MiB for the LSFG GPU
pipe; this is not a measurement of total GPU memory use or input latency.

PS5 **HDR Always On** can carry an SDR game image through an HDR HDMI signal.
The supervised HDR-output run used a 10-bit game display buffer and looked
clean; that does not prove GTA VI rendered native HDR internally. The payload
selects by settled game buffer format because HDMI HDR notifications can toggle
during the splash screen.

## Test evidence and limits

The separate LSFG trial that v0.8 promotes completed one supervised SDR and
one supervised 10-bit/HDR-output session on 3 December 2026, using a private
pack built from the owner's DLL. SDR ran for 275 seconds with 12,916 generated
frames; the 10-bit run lasted 389 seconds with 17,696 generated frames. The
generator GPU-list time averaged 1.62–1.63 ms in the sampled windows, with
zero submission skips. This is **GPU work time**, not end-to-end latency.
The owner reported clean, smooth motion in roads, grass and buildings and a
responsive Home screen three minutes after each close. See
[the supervised results](LSFG-TEST-RESULTS.md).

These are two short sessions. Longer play and repeated boots remain to be
tested with LSFG; the long v0.7 MihawkGen results do not establish LSFG
stability. The v0.8 binary changes the trial's version and user-facing strings
while keeping its generator, graphics and timing code path.

## Build and source

Build the ELF with the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)
and LLVM 23 using `build_v0.8.sh`. The general `build.sh` alone does not select
this profile. The ELF contains the game patcher and LSFG pack loader, but **no
Lossless Scaling shaders**. `tools/prepare_lsfg_builder.py` pins and verifies
the upstream LPZ builder files, selects no Guard and adds the menu shader needed
for this pack ABI. `tools/package_pack_builder.py` produces the release ZIP.

The release ELF SHA-256 is:

```text
120216496cd522a3ef3965b316d928237287183c036c2a51c3cf90a2770482c5  gk-lzp-lsfg.elf
```

## Credits and license

- [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen) by Lilpez provides the PS5 payload architecture, LSFG pack builder, display hook and GPU presentation path.
- [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) by THS provides the proprietary LSFG shaders extracted locally from each owner's DLL. This repository and release do not distribute them.
- [GTA VI FPS Unlocker](https://github.com/HSgod/ps5-fpsunlocker-gta6) provides reference patch locations and behavior for timing, graphics, 120 Hz, weather and close fixes; its separate payload is not bundled or required.
- [ps5-mvfg](https://github.com/Swordpdf/ps5-mvfg) informed earlier motion-artifact investigation; its GPU code is not included.

This fork remains under [GNU GPL v3 or later](LICENSE).
