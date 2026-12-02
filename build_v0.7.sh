#!/usr/bin/env bash
# gk-lpz v0.7 release profile. The embedded version string matches the
# byte-for-byte console-tested v7 binary.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_FOCUS_PAUSE -DGK_FOCUS_KEEP_LAST -DGK_BOOT3_NO_FINAL_NOTIFY -DGK_EXIT_GUARD -DGK_ONE_SESSION"
export LPZ_VERSION="gk-lpz-hdr-exit-guard-v7"
bash "$ROOT/build.sh"
mkdir -p "$ROOT/install/payload"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/install/payload/gk-lpz.elf"
sha256sum "$ROOT/install/payload/gk-lpz.elf"
