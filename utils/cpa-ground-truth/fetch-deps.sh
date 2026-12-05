#!/usr/bin/env bash
# Copyright 2026, Datadog, Inc.
# Downloads the third-party jars of one group of deps.txt into <libDir>, from Maven Central (or $MAVEN_BASE),
# and fails on any sha256 that differs from the pinned one. A jar already there with the right sha256 is kept.
# Usage: fetch-deps.sh <group> <libDir>
set -euo pipefail
GROUP=$1; LIB=$2
HERE=$(cd "$(dirname "$0")" && pwd)
BASE=${MAVEN_BASE:-https://repo1.maven.org/maven2}
sha256() { if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1; else shasum -a 256 "$1" | cut -d' ' -f1; fi; }
mkdir -p "$LIB"
found=0
while read -r grp path want; do
  [ "$grp" = "$GROUP" ] || continue
  found=1
  dest="$LIB/$(basename "$path")"
  if [ -f "$dest" ] && [ "$(sha256 "$dest")" = "$want" ]; then continue; fi
  tmp="$dest.part"
  curl -fsSL -o "$tmp" "$BASE/$path"
  have=$(sha256 "$tmp")
  if [ "$have" != "$want" ]; then
    mv "$tmp" "$dest.rejected"
    echo "fetch-deps: sha256 mismatch for $path: pinned $want, got $have (kept as $dest.rejected)" >&2
    exit 3
  fi
  mv "$tmp" "$dest"
done < "$HERE/deps.txt"
[ "$found" = 1 ] || { echo "fetch-deps: no group $GROUP in deps.txt" >&2; exit 2; }
