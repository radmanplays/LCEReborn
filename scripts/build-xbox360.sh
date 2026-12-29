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
    if [ -n "${XDK_INSTALLER:-}" ] || [ -n "${XDK_ARCHIVE:-}" ] ||
       [ -f "${LCE_XBOX360_SDK_CACHE:-/tmp/lce-xbox360-sdk}/XBOX360 SDK 21256.3.exe" ] ||
       [ -f "${LCE_XBOX360_SDK_CACHE:-/tmp/lce-xbox360-sdk}/sdk-21256.3.zip" ]; then
        XDK_DIR=$("$repo_root/scripts/prepare-xbox360-sdk.sh")
    else
        echo "Set XDK_DIR to a legally supplied local Xbox 360 XDK, or set XDK_INSTALLER." >&2
        exit 2
    fi
fi

cmake -S "$repo_root/cmake/xbox360" -B "$build_dir" \
    -DOXDK_DIR="$OXDK_DIR" -DXDK_DIR="$XDK_DIR"
cmake --build "$build_dir" --target "$target"
