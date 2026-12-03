# gk-lzp-lsfg v0.9

**2× LSFG frame generation with dynamic game render scale for GTA VI on a
jailbroken base PS5.** This technical fork of [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen)
keeps the tested v0.8 graphics and generator path. Version 0.9 starts at 50%
internal render scale and adjusts between 40% and 50% when the measured real
frame rate falls below its 40 FPS target. The console output remains 4K. There
is no in-game menu, autoloader, separate FPS Unlocker, or MihawkGen fallback.

**[Download v0.9](https://github.com/gangouskhan/gk-lzp-lsfg/releases/tag/v0.9)**:
get `gk-lzp-lsfg.elf` and `gk-lzp-lsfg-dll-converter-v0.9.zip`. The converter
creates a private `lossless.pack` from **your own** installed Lossless Scaling
DLL. Neither the DLL nor its shaders are distributed here.

## PS5 Payload Manager source

In Payload Manager, open **Settings → Manage Sources → Add Source** and enter:

`https://raw.githubusercontent.com/gangouskhan/gk-lzp-lsfg/main/payloads.json`

This catalog lists the tested 120 Hz v0.9 ELF. Install or update it through
Payload Manager, then launch it using the steps below. Adding the source does
not enable autoload. The experimental 60 Hz ELF remains a separate manual
download on the v0.9 release page.

The catalog supplies only the ELF. Build your private `lossless.pack` with the
release converter and place it at `/data/lpz/lossless.pack` as described below.
When publishing a new ELF, update the catalog's version, release URL, date and
SHA-256 checksum together so Payload Manager can detect and verify the update.

## Tested setup

| Item | Supervised setup |
| --- | --- |
| Console and game | Base PS5, firmware 13.60; GTA VI PPSA38500, version 01.002.001 |
| Jailbreak | Stock OnionHEN, external kstuff 1.15 test 3; manual launch through Web File Manager or Payload Manager |
| Display | LG C3, 4K output, 120 Hz and VRR enabled |
| Generator | Private LSFG pack built from an owned `Lossless.dll` 3.2.2.0 |

Other game versions, consoles, firmware and displays have not been tested with
v0.9. Lossless Scaling 3.2.2 or newer is needed by the converter; later DLLs
may need a converter update if their shaders change.

## Convert your DLL into a private pack

1. Install [Lossless Scaling on Steam](https://store.steampowered.com/app/993090/Lossless_Scaling/)
   and locate **`Lossless.dll`** in its install folder. A typical Windows path
   is `C:\Program Files (x86)\Steam\steamapps\common\Lossless Scaling\Lossless.dll`;
   on Linux it is often `~/.local/share/Steam/steamapps/common/Lossless Scaling/Lossless.dll`.
   Do not select `lsfg-vk.dll`.
2. Download and **extract** `gk-lzp-lsfg-dll-converter-v0.9.zip` from the v0.9
   release. Python 3 is required. On Windows, double-click `start-builder.bat`.
   On Linux or macOS, run `sh start-builder.sh` inside the extracted folder.
3. In the local browser page, select or drop your `Lossless.dll`. Wait for
   **Done**, then click **Download lossless.pack**. The DLL is processed in your
   browser and is not uploaded. The page loads Pyodide from jsDelivr, so it
   needs internet access.
4. With GTA VI closed, copy `lossless.pack` to **`/data/lpz/lossless.pack`** on
   the PS5 using Web File Manager or FTP. Keep the pack private; do not upload
   or share it.

Use this release's converter. It selects the no-Guard ABI-2 shader pack used by
the payload. If the pack is missing or invalid, the payload refuses to apply
game patches; it does not silently switch generators.

## Run the payload

1. Cold boot into your normal jailbreak and working kstuff setup with GTA VI
   closed. Leave separate FPS Unlocker, PS-Patch System and other framegen
   payloads unloaded because they patch the same game and display functions.
2. Set PS5 **120 Hz Output** and **VRR** to Automatic, enable VRR on the display,
   and keep the output resolution at 4K. Set PS5 HDR to **Off** for SDR or
   **Always On** for the tested 10-bit display path.
3. Launch `gk-lzp-lsfg.elf` once through Payload Manager or Web File Manager,
   then launch GTA VI and load Story Mode. The payload requests and confirms
   HDMI 120 Hz and waits for settled gameplay buffers before frame generation.
4. After closing GTA VI, cold reboot before another game session. The payload
   deliberately supports one game session per boot as a close-time safeguard.

The payload ignores `/data/gtavi-unlockfps/fps.txt`; its settings are built in.
Logs are written to `/data/lpz/auto.txt`, `boot3.txt`, and `mihawk.txt`. It
cannot read back VRR status, so confirm that on your display if needed.

## How v0.9 works

| Area | Behavior |
| --- | --- |
| Frame generation | Requests one no-Guard LSFG generated frame per real frame. LSFG optical-flow scale remains fixed at 50%, with sharpness 4. |
| Game render scale | Starts at 50%; adjusts in five-point steps down to 40% and back to 50%. The 4K display buffers and output resolution stay fixed. |
| Timing | Targets 40 real FPS using a 25 ms game timer floor on the confirmed 120 Hz path. This is **not a strict cap** while LSFG is active; real frames can exceed 40. |
| Graphics | Retains v0.8 LPZ Performance shadows and volumetrics, lower reflection-map and BVH quality, and motion blur off. |
| Display | Selects SDR format 28 or 10-bit format 24 from settled game buffers. Generated GPU work pauses when PS5 Home has focus. |
| Stability | Keeps the weather fix, GTA VI close-error patch, guarded process access, and one-session rule. |

The controller counts real game flip calls in roughly three-second windows.
Below 38.5 FPS it reduces game render scale by five points. After at least
15 seconds above 39.5 FPS and a cooldown, it tries a five-point increase.
It holds the value while Home has focus or frame generation is inactive, and
stops changing it if the game memory readback differs from its expected value.
The 40 FPS target cannot guarantee 40 FPS in every CPU-limited or GPU-heavy
scene. It is separate from LSFG's own fixed 50% optical-flow scale.

PS5 **HDR Always On** can carry an SDR game image through an HDR HDMI signal.
The supervised HDR-output run used 10-bit game display buffers and looked
clean; it does not establish that GTA VI rendered native HDR internally.
Selection uses settled game buffer format because the HDR signal can toggle
during the splash screen.

## Test evidence and limits

The same dynamic-resolution code completed supervised SDR and HDR-output
sessions on 3 December 2026. Each ran for 341 seconds. SDR logged 16,477
generated flips and a clean **50% → 45% → 50%** scale change. HDR logged 16,017
generated flips, multiple down/up changes, clean motion and a responsive Home
screen after close. Sampled GPU submission skips were zero. See the
[v0.9 test results](DRS40-TEST-RESULTS.md).

These are first sessions, not a long-term stability guarantee. The controller
verified each scale-value write, but exact internal texture dimensions were
not captured. The v0.9 release changes the tested trial's version strings;
the game patch, scale controller and LSFG compile flags are the same.

## Build and source

Build with the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) and
LLVM 23 using `build_v0.9.sh`. The general `build.sh` alone does not select
this profile. Run `python3 tools/package_pack_builder.py` to make the release
converter ZIP. The ELF contains no proprietary Lossless Scaling shader.

Release file SHA-256 values are listed in `RELEASE-NOTES-v0.9.md` and on the
GitHub release.

## Credits and license

- [LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen) by Lilpez provides the PS5 payload architecture, LSFG pack builder, display hook and GPU presentation path.
- [Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/) by THS provides the proprietary shaders extracted locally from each owner's DLL. This repository and release do not distribute them.
- [GTA VI FPS Unlocker](https://github.com/HSgod/ps5-fpsunlocker-gta6) provides reference patch locations and behavior for timing, graphics, 120 Hz, weather and close fixes; its separate payload is not required.
- [ps5-mvfg](https://github.com/Swordpdf/ps5-mvfg) informed earlier motion-artifact investigation; its GPU code is not included.

This fork remains under [GNU GPL v3 or later](LICENSE).
