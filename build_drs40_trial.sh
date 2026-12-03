#!/usr/bin/env bash
# Separate experimental build. The published v0.8 profile is untouched.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_FOCUS_PAUSE -DGK_FOCUS_KEEP_LAST -DGK_BOOT3_NO_FINAL_NOTIFY -DGK_EXIT_GUARD -DGK_ONE_SESSION -DGK_LSFG_ONLY -DGK_DRS40"
export LPZ_VERSION="gk-lzp-lsfg-drs40-trial"
bash "$ROOT/build.sh"
mkdir -p "$ROOT/install/payload"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/install/payload/gk-lzp-lsfg-drs40-trial.elf"
sha256sum "$ROOT/install/payload/gk-lzp-lsfg-drs40-trial.elf"
