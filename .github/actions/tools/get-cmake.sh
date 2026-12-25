#!/usr/bin/env bash
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# get-cmake.sh <folder> [<commit>]: fetches the CMake of the row ALL cmake in cmake/settings/tools.cmake, compares it
# with its digest there, and prints the folder of its programs. Prints nothing when the CMake of this computer is new
# enough. It is the shell's work, as no script of CMake runs before there is a CMake that can read it.
#
# With <commit> it takes the release from the file of that commit, which the checkout has or can fetch, when it names an
# archive for this computer. That file is only read as text; the address is always the one of CMake's own releases.
set -euo pipefail
shopt -s inherit_errexit 2> /dev/null || true # the bash of macOS does not know it

folder=$1
commit=${2:-}
own=$(dirname "$0")
root=$(cd "$own/../../.." && pwd)
tools=$root/cmake/settings/tools.cmake

system=$(uname -s)
processor=$(uname -m)
case "$system-$processor" in
  Linux-x86_64) platform=linux-x64 name=linux-x86_64.tar.gz bin=bin ;;
  Linux-aarch64) platform=linux-arm64 name=linux-aarch64.tar.gz bin=bin ;;
  Darwin-arm64) platform=macos-arm64 name=macos-universal.tar.gz bin=CMake.app/Contents/bin ;;
  MINGW*-x86_64 | MSYS*-x86_64) platform=windows-x64 name=windows-x86_64.zip bin=bin ;;
  *)
    echo "get-cmake.sh: no CMake is named for $system on $processor" >&2; exit 1
    ;;
esac

# What stands behind a word in the row.
row_of() {
  tr -d '\r' | awk '/^scfa_tool\(ALL cmake /{ inside = 1 } inside { print } inside && /\)$/ { inside = 0 }'
}
row=$(row_of < "$tools")
if [ -n "$commit" ]; then
  if ! [[ $commit =~ ^[0-9a-f]+$ ]]; then
    echo "get-cmake.sh: not a commit: $commit" >&2; exit 1
  fi
  git cat-file -e "$commit^{commit}" 2> /dev/null || git fetch --quiet --depth=1 origin "$commit"
  theirs=$( (git show "$commit:cmake/settings/tools.cmake" 2> /dev/null || true) | row_of)
  if [[ $theirs == *"SHA256 $platform "* ]]; then row=$theirs; fi
fi
release=$(sed -nE '1s/^.* RELEASE ([0-9]+(\.[0-9]+)*)\)?$/\1/p' <<< "$row")
least=$(sed -nE 's/^ +FLOOR ([0-9]+(\.[0-9]+)*)\)?$/\1/p' <<< "$row")
digest=$(sed -nE "s/^ +SHA256 $platform ([0-9a-f]{64})\)?\$/\1/p" <<< "$row")
if [ -z "$release" ] || [ -z "$least" ] || [ -z "$digest" ]; then
  echo "get-cmake.sh: the row ALL cmake of $tools lacks its RELEASE, its FLOOR or its SHA256 $platform" >&2
  exit 1
fi

# shellcheck disable=SC2312 # without a CMake there is no version, and sed has nothing to fail at
here=$(cmake --version 2> /dev/null | sed -nE '1s/^cmake version ([0-9]+\.[0-9]+\.[0-9]+).*$/\1/p' || true)
sorted=$(printf '%s\n%s\n' "$least" "$here" | sort -V) # the sort of macOS has -V too
if [ -n "$here" ] && [ "${sorted%%$'\n'*}" == "$least" ]; then
  echo "CMake $here is here already" >&2
  exit 0
fi

mkdir -p "$folder"
archive="$folder/cmake-$release-$name"
curl --retry 5 --retry-all-errors -fsSL -o "$archive" \
  "https://github.com/Kitware/CMake/releases/download/v$release/cmake-$release-$name"
if command -v sha256sum > /dev/null; then found=$(sha256sum < "$archive"); else found=$(shasum -a 256 < "$archive"); fi
if [ "${found%% *}" != "$digest" ]; then
  echo "get-cmake.sh: $archive has the digest ${found%% *} and not $digest" >&2
  exit 1
fi
case $name in
  # The tar of Windows itself: Git's shell has no unzip, and its own tar reads no zip.
  *.zip) "$(cygpath -u "${SYSTEMROOT:?}")/System32/tar.exe" -xf "$(cygpath -w "$archive")" -C "$(cygpath -w "$folder")" ;;
  *) tar -xzf "$archive" -C "$folder" ;;
esac
rm -f "$archive"
name=${name%.tar.gz}
echo "CMake $release is fetched" >&2
echo "$folder/cmake-$release-${name%.zip}/$bin"
