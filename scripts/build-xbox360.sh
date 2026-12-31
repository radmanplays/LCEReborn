#!/usr/bin/env sh
set -eu

script_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd "$script_dir/.." && pwd)
build_dir=${LCE_XBOX360_BUILD_DIR:-"$repo_root/build/xbox360"}
target=${1:-xbox360_smoke}

if [ -z "${OXDK_DIR:-}" ]; then
    echo "Set OXDK_DIR to a local OXDK checkout." >&2
    exit 2
fi
if [ -z "${XDK_DIR:-}" ]; then
    echo "Set XDK_DIR to a locally supplied, already-extracted Xbox 360 XDK." >&2
    echo "Run scripts/prepare-xbox360-sdk.sh /path/to/extracted/XDK to validate the path." >&2
    exit 2
fi

XDK_DIR=$("$repo_root/scripts/prepare-xbox360-sdk.sh" "$XDK_DIR")

cmake -S "$repo_root/cmake/xbox360" -B "$build_dir" \
    -DOXDK_DIR="$OXDK_DIR" -DXDK_DIR="$XDK_DIR"
cmake --build "$build_dir" --target "$target"
