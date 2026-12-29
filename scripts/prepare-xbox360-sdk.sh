#!/usr/bin/env bash
set -euo pipefail

cache_root=${LCE_XBOX360_SDK_CACHE:-/tmp/lce-xbox360-sdk}
xdk_root=${LCE_XBOX360_XDK_DIR:-$cache_root/extracted/XDK}
archive_url=${XDK_ARCHIVE_URL:-https://archive.org/download/xbox-360-sdk-21256.3_202204/XBOX360%20SDK%2021256.3.zip}
expected_sha256=efec946c7b4436d53a6c41bb6bcff8373387ec97557e92f0ef672c85eadc4bc7

mkdir -p "$cache_root"

if [[ -f "$xdk_root/lib/xbox/xboxkrnl.lib" ]]; then
  echo "$xdk_root"
  exit 0
fi

if [[ -n "${XDK_INSTALLER:-}" ]]; then
  installer=$XDK_INSTALLER
elif [[ -f "$cache_root/XBOX360 SDK 21256.3.exe" ]]; then
  installer="$cache_root/XBOX360 SDK 21256.3.exe"
else
  archive="$cache_root/sdk-21256.3.zip"
  if [[ ! -f "$archive" ]]; then
    echo "Downloading the user-supplied 21256.3 SDK archive..." >&2
    partial="$archive.part"
    rm -f -- "$partial"
    curl --fail --location --retry 5 --retry-delay 5 \
      --connect-timeout 20 --output "$partial" "$archive_url"
    mv -- "$partial" "$archive"
  fi

  rm -rf "$cache_root/archive"
  mkdir -p "$cache_root/archive"
  unzip -q "$archive" -d "$cache_root/archive"
  installer=$(find "$cache_root/archive" -type f \
    -iname 'XBOX360*SDK*21256*3*.exe' -print -quit)
  if [[ -z "$installer" ]]; then
    echo "The downloaded archive did not contain the 21256.3 SDK installer." >&2
    exit 2
  fi
fi

actual_sha256=$(sha256sum "$installer" | awk '{print $1}')
if [[ "$actual_sha256" != "$expected_sha256" ]]; then
  echo "Refusing unknown SDK installer: expected $expected_sha256, got $actual_sha256" >&2
  exit 3
fi

extract_root=${LCE_XBOX360_EXTRACT_DIR:-$cache_root/extracted}
mkdir -p "$extract_root"
scratch=$(mktemp -d "$cache_root/cabs.XXXXXX")
trap 'rm -rf -- "$scratch"' EXIT

offsets=(438272 174654055 250828290 379237894 447533807 509109656 543946771 602771722
         632465480 662612601 789777119 825764658 910665123 1129913590 1408044771)
installer_size=$(stat -c '%s' "$installer")

for ((index=0; index<${#offsets[@]}; index++)); do
  start=${offsets[$index]}
  if ((index + 1 < ${#offsets[@]})); then
    end=${offsets[$((index + 1))]}
  else
    end=$installer_size
  fi
  length=$((end - start))
  cabinet="$scratch/payload-$index.cab"
  dd if="$installer" of="$cabinet" iflag=skip_bytes,count_bytes \
    skip="$start" count="$length" status=none
  7z x -y "-o$extract_root" "$cabinet" >/dev/null
done

marker=$(find "$extract_root" -type f -iname 'xboxkrnl.lib' -print -quit)
if [[ -z "$marker" ]]; then
  echo "Extraction completed but lib/xbox/xboxkrnl.lib was not found." >&2
  exit 4
fi
marker_dir=$(cd "$(dirname "$marker")/../.." && pwd)
xdk_root=$marker_dir

normalizer=${OXDK_DIR:+$OXDK_DIR/xbox/tools/normalize-xdk.sh}
if [[ -n "$normalizer" && -f "$normalizer" ]]; then
  sh "$normalizer" "$xdk_root" >/dev/null
fi

echo "$xdk_root"
