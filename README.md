# Amalgam v0.10.6

**LSFG frame generation for GTA VI on a jailbroken base PS5, with settings you can change while you play.**
Amalgam is a fork of [gk-lzp-lsfg](https://github.com/gangouskhan/gk-lzp-lsfg) v0.9, itself a fork of
[LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen). It keeps gk's tested generator and graphics path
(2× LSFG, dynamic render scale, HDMI 120 Hz, HDR or SDR) and adds:

- **A Graphics tab in GTA VI's own Settings menu** with every Amalgam setting.
- **A web UI** at `http://<ps5-ip>:6161` with live FPS, render scale and frame-gen status.
- **An in-game overlay menu**: hold **L1 + R1 + Right** (frame gen on/off: **L1 + R1 + Left**).
- **Live settings**: frame generation, 30→60 or 40→80 target, render-scale range, sharpness, latency vs
  smoothness, FPS counter. The three menus share one settings file and stay in sync.
- **Visual fixes**: no vignette, no dark edges, no depth of field (live); no lens flare, skip intro logos (next start).
- **Graphics options** for the next start: low shadows, volumetrics, reflections, RT BVH; motion blur;
  weather fix and close fix.
- **Faster frame-gen start**: it begins a few seconds after gameplay frames appear instead of 10 to 20 s later.

## Tested setup

| Item | Setup |
| --- | --- |
| Console and game | Base PS5; GTA VI PPSA38500, version 01.002.001 |
| Jailbreak | Payload Manager, kstuff, BFpilot |
| Display | 4K output, 120 Hz, HDR on |
| Generator | Private LSFG pack built from an owned `Lossless.dll` |

Other game versions are not supported: every patch checks the game's bytes first and leaves anything unexpected alone.

## Install

1. Build your private `lossless.pack` from your own Lossless Scaling DLL with gk's converter
   (see [README-gk-v0.9.md](README-gk-v0.9.md), "Convert your DLL into a private pack") and copy it to
   **`/data/lpz/lossless.pack`**. Neither the DLL nor its shaders are distributed here.
2. Cold boot into your jailbreak with GTA VI closed. Leave the separate FPS Unlocker, VI-Patch, PS-Patch System
   and other frame-gen payloads unloaded; they patch the same game functions.
3. Set PS5 **120 Hz Output** and **VRR** to Automatic and keep 4K output. On a 60 Hz display, frame generation
   runs 30 → 60; 40 → 80 needs 120 Hz.
4. Load **`install/payload/amalgam.elf`** once (Payload Manager or Web File Manager), then start GTA VI.
   A notification shows the web UI address.

**Payload Manager source:** in Payload Manager open **Settings → Manage Sources → Add Source** and enter
`https://raw.githubusercontent.com/amithm3/amalgam/main/payloads.json`. The catalog supplies only the ELF; your
`lossless.pack` still goes to `/data/lpz/lossless.pack`.

Amalgam patches **every game start in one console boot**: close GTA VI and start it again, and frame generation comes
back. gk allowed only one session per boot after its testing once saw the console power off when the game closed for
the third time in a boot (cause unproven; see [INCIDENT-V6-THIRD-CLOSE.md](INCIDENT-V6-THIRD-CLOSE.md)). If your
console ever powers off when you close the game, turn off **Relaunch without restart** in the web UI (or set
`multi_session=0` in gk.txt) to go back to one session per boot.

## Settings

Settings live in `/data/lpz/gk.txt` and are written by all three menus. "Live" settings apply within a second;
the others apply at the next game start.

| Setting | Values | When |
| --- | --- | --- |
| Frame generation | on / off | live |
| Target | 30 → 60 (even pacing) or 40 → 80 | live |
| Lowest / highest render scale | 40–65 % / 50–65 % of 4K (default 55–65 %) | live |
| Sharpness | 0 (off) to 6 (4 = default) | live |
| Latency vs smoothness | unlimited / lower lag / smoother | live |
| FPS counter | on / off | live |
| No vignette, no dark edges, no depth of field | on / off | live |
| No lens flare, skip intro logos | on / off | next start |
| Low shadows, volumetrics, reflections, RT BVH; motion blur | on / off | next start |
| Weather fix, close fix | on / off | next start |
| Graphics tab in the game's Settings | on / off | next start |

In the game's Settings tab, sliders show numbers; each row's description says what they mean (for example
Target 0 = 30 → 60, 1 = 40 → 80).

## Build

```sh
PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk ./build_amalgam.sh    # -> install/payload/amalgam.elf
```

Needs the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), LLVM 18 or newer (clang, ld.lld,
llvm-objcopy, llvm-nm) and the SDK's `bin/` on PATH. `build.sh` generates the Settings tab
(`source/boot3/mktab.py` → `gk_tab.h`) and the web page (`source/auto/page.html` → `web_page.h`).
Technical notes: [AMALGAM-NOTES.md](AMALGAM-NOTES.md).

## Credits

Amalgam stands on other people's work:

- **[LPZ Framegen](https://github.com/Lilpez/LPZ-Framegen)** by **Lilpez**: the PS5 payload architecture, LSFG pack
  builder, display hook, GPU presentation path and the original in-game overlay menu that Amalgam's overlay reuses.
- **[gk-lzp-lsfg](https://github.com/gangouskhan/gk-lzp-lsfg)** by **gangouskhan**: the direct upstream: LSFG-only
  profile, dynamic render scale, HDR auto path, focus pause, exit guard, one-session safety and its test records.
- **[Lossless Scaling](https://store.steampowered.com/app/993090/Lossless_Scaling/)** by **THS**: the LSFG shaders,
  extracted locally from each owner's DLL. Not distributed here.
- **[GTA VI FPS Unlocker](https://github.com/HSgod/ps5-fpsunlocker-gta6)** by **HSgod**: patch locations and
  behaviour for timing, graphics, HDMI 120 Hz and close fix (via gk), and Amalgam's weather fix (its forecast
  bypass, GPL-3.0). HSgod in turn credits [illusionyy](https://github.com/illusionyy/ps-patch-system) (the HDMI
  120 Hz negotiation method), [Eizovoid](https://github.com/Eizovoid/gta-vi-ps5-patches) (the close-game error lead),
  Criminai (fwTimer offsets), [OverkillLabs3](https://github.com/OverkillLabs3) (graphics-settings mapping) and
  [armanate](https://github.com/armanate/rdr2-60fps-runtime-patcher) (runtime patcher architecture).
- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** by **ZiZc3**, and the researchers it credits: the byte patches for
  no vignette, no dark edges, no depth of field, no lens flare and skip intro logos, used under GPL-3.0 with credit
  by ZiZc3's permission ([VI-Patch#156](https://github.com/ZiZc3/VI-Patch/issues/156)). VI-Patch's Settings tab
  showed how GTA VI's menu can be extended; Amalgam's Graphics tab is its own implementation.
- **ViceTuner**: the inspiration for the web UI and the live-settings feature set.
- **[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)**: the toolchain.
- **[ps5debug-NG](https://github.com/Pharaoh2k/ps5debug-NG)** by **Pharaoh2k**: the debugger that pinpointed the
  Settings-tab crash (see AMALGAM-NOTES.md).
- **[ps5-mvfg](https://github.com/Swordpdf/ps5-mvfg)**: earlier motion-artifact investigation (credited by gk).

## License

[GNU GPL v3 or later](LICENSE), like gk-lzp-lsfg and LPZ Framegen. VI-Patch's patches are used under GPL-3.0 with ZiZc3's permission.
