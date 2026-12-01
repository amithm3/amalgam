#!/usr/bin/env bash
# Diagnostic LPZ profile: same 50%/120 Hz timing and graphics as v0.5,
# MihawkGen's Guard pass disabled to isolate motion/depth-related speckles.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD"
export LPZ_VERSION="lpz-50-perf-noguard-120-0.6"
bash "$ROOT/build.sh"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/build/lpz_50_perf_noguard_120_headless.elf"
sha256sum "$ROOT/build/lpz_50_perf_noguard_120_headless.elf"
