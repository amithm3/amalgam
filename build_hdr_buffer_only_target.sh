#!/usr/bin/env bash
# Diagnostic companion to the full HDR trial: registers the display buffer but
# never starts the GPU generator, to isolate HDR close-time behavior.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_HDR_BUFFER_ONLY"
export LPZ_VERSION="gk-lpz-hdr-buffer-only-trial"
bash "$ROOT/build.sh"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/build/gk-lpz-hdr-buffer-only-trial.elf"
mkdir -p "$ROOT/install/trial"
cp "$ROOT/build/gk-lpz-hdr-buffer-only-trial.elf" "$ROOT/install/trial/gk-lpz-hdr-buffer-only-trial.elf"
sha256sum "$ROOT/build/gk-lpz-hdr-buffer-only-trial.elf"
