#!/usr/bin/env sh
set -eu

script_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd "$script_dir/.." && pwd)
build_dir=${LCE_XBOX360_BUILD_DIR:-"$repo_root/build/xbox360"}

if [ -z "${OXDK_DIR:-}" ]; then
    echo "Set OXDK_DIR to a local OXDK checkout." >&2
    exit 2
fi
if [ -z "${XDK_DIR:-}" ]; then
    echo "Set XDK_DIR to a legally supplied local Xbox 360 XDK." >&2
    exit 2
fi

cmake -S "$repo_root/cmake/xbox360" -B "$build_dir" \
    -DOXDK_DIR="$OXDK_DIR" -DXDK_DIR="$XDK_DIR"
cmake --build "$build_dir" --target xbox360_smoke
