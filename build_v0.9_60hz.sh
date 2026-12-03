#!/usr/bin/env bash
# Experimental 30-real-FPS / 60-Hz side build for the v0.9 release.
# It has a distinct output path and does not replace the tested 120-Hz ELF.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_FOCUS_PAUSE -DGK_FOCUS_KEEP_LAST -DGK_BOOT3_NO_FINAL_NOTIFY -DGK_EXIT_GUARD -DGK_ONE_SESSION -DGK_LSFG_ONLY -DGK_DRS40 -DGK_60HZ_SIDE"
export LPZ_VERSION="gk-lzp-lsfg-v0.9-60hz-test"
bash "$ROOT/build.sh"
mkdir -p "$ROOT/install/payload"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/install/payload/gk-lzp-lsfg-60hz.elf"
sha256sum "$ROOT/install/payload/gk-lzp-lsfg-60hz.elf"
