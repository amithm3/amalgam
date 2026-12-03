#!/bin/bash
# Amalgam - release build: gk-lzp-lsfg's tested LSFG profile plus the Amalgam QoL layer
# (web UI, in-game overlay menu, Graphics tab in GTA VI's Settings, live settings, 30/40 FPS target, visual fixes).
#   PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk ./build_amalgam.sh   -> install/payload/amalgam.elf
# Needs clang/ld.lld/llvm-objcopy/llvm-nm (LLVM 18 or newer) and the SDK's bin/ (prospero-lld) on PATH.
# Diagnostics build: EXTRA_DIAG="-DGK_FLIGHT" adds the flight recorder (/data/lpz/flight.txt).
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export EXTRA_CFLAGS="-DLPZ_HEADLESS -DLPZ_TIMING_ONLY -DLPZ_PERF_EXTRAS -DLPZ_NO_GUARD -DGK_HDR_AUTO -DGK_FOCUS_PAUSE -DGK_FOCUS_KEEP_LAST -DGK_BOOT3_NO_FINAL_NOTIFY -DGK_EXIT_GUARD -DGK_ONE_SESSION -DGK_LSFG_ONLY -DGK_DRS40 -DGK_MENU ${EXTRA_DIAG:-}"
export LPZ_VERSION="${LPZ_VERSION:-v0.10.0}"
bash "$ROOT/build.sh"
mkdir -p "$ROOT/install/payload"
cp "$ROOT/build/lpz_framegen.elf" "$ROOT/install/payload/amalgam.elf"
shasum -a 256 "$ROOT/install/payload/amalgam.elf"
