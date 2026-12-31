#!/usr/bin/env bash
set -euo pipefail

# Validate a locally supplied, already-extracted Xbox 360 XDK.
# This script never downloads, unpacks, or modifies SDK files.

usage()
{
    echo "Usage: $0 /path/to/extracted/XDK" >&2
    echo "Or set LCE_XBOX360_XDK_DIR or XDK_DIR to that path." >&2
}

xdk_root="${1:-${LCE_XBOX360_XDK_DIR:-${XDK_DIR:-}}}"

if [[ -z "$xdk_root" ]]; then
    echo "No extracted XDK path supplied." >&2
    echo "Obtain the XDK under its license, extract it yourself, then pass the directory that contains lib/xbox/xboxkrnl.lib." >&2
    usage
    exit 2
fi

if [[ ! -d "$xdk_root" ]]; then
    echo "XDK path is not a directory: $xdk_root" >&2
    exit 2
fi

xdk_root=$(CDPATH= cd "$xdk_root" && pwd)

if [[ ! -f "$xdk_root/lib/xbox/xboxkrnl.lib" ]]; then
    echo "Not an extracted XDK root: lib/xbox/xboxkrnl.lib is missing in $xdk_root" >&2
    echo "Extract the SDK with your own tools first. This script does not extract installers." >&2
    exit 3
fi

if [[ -n "${OXDK_DIR:-}" && -f "$OXDK_DIR/xbox/tools/normalize-xdk.sh" ]]; then
    echo "OXDK filename normalizer available: $OXDK_DIR/xbox/tools/normalize-xdk.sh" >&2
    echo "On a case-sensitive host, run it once on your local XDK before building." >&2
fi

echo "$xdk_root"
