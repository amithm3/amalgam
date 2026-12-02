#!/usr/bin/env bash
# v0.6 graphics/timing profile with upstream's experimental 10-bit HDR path.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO"
export LPZ_VERSION="gk-lpz-hdr-auto-trial-v2"
bash "$ROOT/build.sh"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/build/gk-lpz-hdr-auto-trial-v2.elf"
mkdir -p "$ROOT/install/trial"
cp "$ROOT/build/gk-lpz-hdr-auto-trial-v2.elf" "$ROOT/install/trial/gk-lpz-hdr-auto-trial-v2.elf"
sha256sum "$ROOT/build/gk-lpz-hdr-auto-trial-v2.elf"
