#!/usr/bin/env bash
set -euo pipefail

cache_root=${LCE_XBOX360_SDK_CACHE:-/tmp/lce-xbox360-sdk}
xdk_root=${LCE_XBOX360_XDK_DIR:-$cache_root/extracted/XDK}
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
  archive=${XDK_ARCHIVE:-$cache_root/sdk-21256.3.zip}
  if [[ ! -f "$archive" ]]; then
    echo "No local XDK installer/archive found. Obtain the SDK under Microsoft's license, then set XDK_INSTALLER or XDK_ARCHIVE." >&2
    echo "The candidate item supplied for research is https://archive.org/download/xbox-360-sdk-21256.3_202204/XBOX360%20SDK%2021256.3.zip" >&2
    exit 2
  fi

  installer="$cache_root/XBOX360 SDK 21256.3.exe"
  python3 - "$archive" "$installer" <<'PY'
import fnmatch
import shutil
import sys
import zipfile

archive, installer = sys.argv[1:]
with zipfile.ZipFile(archive) as source:
    candidates = [
        item for item in source.infolist()
        if fnmatch.fnmatchcase(item.filename.rsplit("/", 1)[-1].lower(),
                               "xbox360*sdk*21256*3*.exe")
    ]
    if len(candidates) != 1:
        raise SystemExit("ZIP must contain exactly one Xbox 360 SDK 21256.3 installer")
    item = candidates[0]
    if item.file_size > 2_000_000_000:
        raise SystemExit("SDK installer exceeds the 2 GB extraction limit")
    with source.open(item) as src, open(installer, "wb") as dst:
        shutil.copyfileobj(src, dst)
PY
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
