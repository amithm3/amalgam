# Amalgam v0.10.0

First Amalgam release, forked from gk-lzp-lsfg v0.9 (generator, graphics path and safety rules unchanged).

## New

- Graphics tab in GTA VI's own Settings menu with every Amalgam setting.
- Web UI on port 6161 with live FPS, render scale and frame-gen status.
- In-game overlay menu (hold L1 + R1 + Right; frame gen on/off: L1 + R1 + Left).
- Live settings: frame generation, 30 → 60 or 40 → 80 target, render-scale range, sharpness, latency vs smoothness,
  FPS counter.
- Visual fixes from VI-Patch: no vignette, no dark edges, no depth of field (live); no lens flare, skip intro logos.
- Graphics, weather fix and close fix as options for the next start.
- Faster frame-gen start: the gameplay check runs around the texture scan instead of waiting extra seconds.

## Fixes found along the way

- Settings-tab row sort numbers below 983 crash the Settings page; Amalgam keeps its rows within range.
- The frame-gen injection overwrites the rest of its code page; Amalgam keeps its own code before the blob. gk's
  third-buffer routine is still affected (see AMALGAM-NOTES.md).

## File

`install/payload/amalgam.elf`  SHA-256 `c2eef1c2693ce83df7b6324a945f7cc99b3da2dd1f85208927271215c3853533`
