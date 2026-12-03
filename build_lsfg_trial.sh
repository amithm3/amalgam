#!/usr/bin/env bash
# Separate LSFG trial using the graphics, timing and close guards from v0.7.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_FOCUS_PAUSE -DGK_FOCUS_KEEP_LAST -DGK_BOOT3_NO_FINAL_NOTIFY -DGK_EXIT_GUARD -DGK_ONE_SESSION -DGK_LSFG_ONLY"
export LPZ_VERSION="gk-lpz-lsfg-v0.7-trial"
bash "$ROOT/build.sh"
mkdir -p "$ROOT/install/trial"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/install/trial/gk-lpz-lsfg-v0.7-trial.elf"
sha256sum "$ROOT/install/trial/gk-lpz-lsfg-v0.7-trial.elf"
