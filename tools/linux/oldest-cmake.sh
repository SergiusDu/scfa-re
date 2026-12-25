#!/bin/bash
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# Shows that the two scripts that bring the right CMake still run in the oldest one that has to do it, the package of the
# system in LINUX image of cmake/settings/tools.cmake: cmake/launch/job-tools.cmake, with which each job begins, and `scfa`.
# A word of a newer CMake in anything that these two reach is seen by no other check.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states
#
#   tools/linux/oldest-cmake.sh    as root in a fresh container of that image, before anything else brings a CMake
set -euo pipefail
shopt -s inherit_errexit

own=$(dirname "$0")
root=$(cd "$own/../.." && pwd)
right=$(sed -n 's/^scfa_tool(ALL cmake RELEASE \([0-9.]*\)$/\1/p' "$root/cmake/settings/tools.cmake")
if [ -z "$right" ]; then
  echo "oldest-cmake.sh: cmake/settings/tools.cmake has no row ALL cmake RELEASE" >&2
  exit 1
fi

apt-get update
apt-get install -y --no-install-recommends cmake git ca-certificates
export PATH=/usr/bin:/bin # no CMake that a step before has put into /usr/local
banner=$(cmake --version)
old=${banner%%$'\n'*}
old=${old##* }
if dpkg --compare-versions "$old" ge "$right"; then
  echo "oldest-cmake.sh: the system's own CMake is $old, not older than $right, so this shows nothing" >&2
  exit 1
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
echo "CMake $old runs cmake/launch/job-tools.cmake"
cmake "-DTOOLS=cmake ninja" "-DFOLDER=$work/tools" "-DPATHS=$work/paths" "-DVARIABLES=$work/variables" \
  -P "$root/cmake/launch/job-tools.cmake"
folder=$(head -n 1 "$work/paths")
banner=$("$folder/cmake" --version)
if [ "${banner%%$'\n'*}" != "cmake version $right" ]; then
  echo "oldest-cmake.sh: cmake/launch/job-tools.cmake brought \"${banner%%$'\n'*}\", not $right" >&2
  exit 1
fi

echo "CMake $old runs scfa"
said=$(SCFA_CACHE_DIR="$work/cache" "$root/scfa" help)
if [[ $said != *"scfa <do> <how> <what>"* ]]; then
  echo "oldest-cmake.sh: \`scfa help\` did not give its help: $said" >&2
  exit 1
fi
echo "CMake $old brings $right, in a job and by scfa"
