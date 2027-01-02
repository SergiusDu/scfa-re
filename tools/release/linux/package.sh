#!/bin/bash
# Packs the Linux download, scfa-engine-<tag>-linux-<x64|arm64>.tar.gz, from a scfa_client build made with the
# pinned toolchain (tools/linux/toolchain.sh --client, which also installs patchelf). `scfa package`
# runs it (cmake/launch/release/linux.cmake), on a computer with the processor that the package is for.
#
#   tools/release/linux/package.sh <build dir> <tag> <out dir> [-<processor>]
#
# The last one goes into the names: a package that only newer processors run.
#
# The download must run on the oldest glibc that players have, the row LINUX oldest-glibc of
# cmake/settings/tools.cmake (issue #394): the engine is checked to need nothing newer, and on x64
# Microsoft's DXC libraries, built on glibc 2.38, get libfaf-glibc-compat.so (glibc_compat.c) and
# weak GLIBC_2.35+ requirements (tools/release/inspect-release.cmake). The step fails when any file still needs a
# newer glibc, or when DXC needs a function from a newer glibc that the compat library lacks. For ARM64
# Microsoft has none: the build made DXC from its source, with the glibc of the engine (issue #1159).
# tools/release/linux/check-package.sh then loads the result on several distributions.
set -euo pipefail

build="$1"
tag="$2"
out="$3"
suffix="${4:-}"
machine=$(uname -m)
case "$machine" in
  x86_64) computer=x64 ;;
  aarch64) computer=arm64 ;;
  *)
    echo "package.sh: there is no package for $machine" >&2
    exit 1
    ;;
esac
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
glibc_max=$(cmake "-DTOOL=LINUX oldest-glibc RELEASE" -P "$root/cmake/base/tools/tool-of.cmake")
llvm=$(cmake "-DTOOL=LINUX llvm RELEASE" -P "$root/cmake/base/tools/tool-of.cmake")
llvm="/usr/lib/llvm-${llvm%%.*}/bin"

inspect_glibc() (
  cd "$root"
  cmake -P tools/release/inspect-release.cmake glibc "$@"
)

stage="$(mktemp -d)/pkg"
mkdir -p "$stage" "$out"
install -m 0755 "$build/scfa_client" "$stage/ForgedAlliance"
install -m 0755 "$build/server" "$stage/server" # the game starts it to host a game On my PC
if [ "$computer" == x64 ]; then
  install -m 0755 "$root/dependencies/dxc-linux/lib/libdxcompiler.so" "$root/dependencies/dxc-linux/lib/libdxil.so" "$stage/"
else
  install -m 0755 "$build/libdxcompiler.so" "$stage/" # cmake/deps/dxc/build.cmake
fi
cp -r "$root/data/scfa" "$stage/"
install -m 0644 "$build/scfa-lua.nx2" "$stage/"
cp -R "$build/licenses" "$stage/" # cmake/assets/package-licences.cmake
install -m 0644 "$build/scfa-ui.nx2" "$stage/" # cmake/assets/ui-archive.cmake
install -m 0755 "$here/scfa-launch" "$stage/scfa-launch"
# The oldest and the newest game version of FAF that this engine plays: scfa-launch reads it when FAF's client starts it.
tr -d '\r' < "$root/src/moho/sim/FafGameVersionNumber.h" |
  sed -n 's/^#define SCFA_FAF_GAME_VERSION_\(OLDEST\|LATEST\) \([0-9]*\)$/\2/p' | paste -sd ' ' > "$stage/faf-game-versions"
grep -qxE '[0-9]+ [0-9]+' "$stage/faf-game-versions" || {
  echo "package.sh: src/moho/sim/FafGameVersionNumber.h does not name the two versions" >&2
  exit 1
}
# The picture of setup's entries in the menu and on the desktop, and of the game's window. As it is: the build's container
# has no tool that makes a smaller one.
install -m 0644 "$root/docs/images/logo.png" "$stage/scfa-re.png"
today=$(date +%F)
{
  echo "FAF engine $tag (Linux $computer$suffix), built $today"
  echo
  cat "$root/tools/release/INSTALL_linux.txt"
} > "$stage/INSTALL.txt"

# The engine and its server must not need more than that.
inspect_glibc report "$stage/ForgedAlliance" "$stage/server"
"$llvm/llvm-readelf" -d "$stage/ForgedAlliance" "$stage/server" | grep NEEDED

# The shipped closure, asked of every file that ships: no shared C++ runtime but the system's C library. The
# prebuilt DXC libraries are the one named exception for libstdc++ -- Microsoft builds them for x64 and they
# cannot be relinked here -- and only they may need it; the game and its server take the bundle's static libc++.
for file in "$stage/ForgedAlliance" "$stage/server" "$stage"/*.so; do
  [ -f "$file" ] || continue
  while IFS= read -r needed; do
    case "$needed" in
      libc.so.6|libm.so.6|libgcc_s.so.1|libpthread.so.0|libdl.so.2|librt.so.1|libutil.so.1|ld-linux-*.so.*|libfaf-glibc-compat.so)
        ;;
      libstdc++.so.6)
        case "$(basename "$file")" in
          libdxcompiler.so|libdxil.so) ;;
          *) echo "package.sh: $(basename "$file") needs $needed, a C++ runtime from elsewhere: the game ships the bundle's static libc++ only" >&2; exit 1 ;;
        esac
        ;;
      libc++_shared.so*|libc++.so*|libc++abi.so*)
        echo "package.sh: $(basename "$file") needs $needed, a shared C++ library: the game ships the bundle's static libc++ only" >&2
        exit 1
        ;;
      *)
        echo "package.sh: $(basename "$file") needs $needed, which is not the C library of the system or a file of this package" >&2
        exit 1
        ;;
    esac
  done < <("$llvm/llvm-readelf" -d "$file" | sed -n 's/.*Shared library: \[\([^]]*\)\].*/\1/p')
done

if [ "$computer" == arm64 ]; then
  inspect_glibc report "$stage/libdxcompiler.so"
  # What the game asks it for (src/platform/posix/dxc/DxcGlue.cpp); the linker hid everything else.
  offered="$(nm -D --defined-only "$stage/libdxcompiler.so")"
  grep -q " DxcCreateInstance$" <<< "$offered" || {
    echo "package.sh: libdxcompiler.so lacks DxcCreateInstance" >&2
    exit 1
  }
else
  # DXC: its few newer glibc functions come from the compat library when glibc lacks them.
  "$llvm/clang" --no-default-config -O2 -fPIC -shared -fno-builtin -Wall -Werror -Wl,-z,defs -Wl,--as-needed \
    -Wl,-soname,libfaf-glibc-compat.so -o "$stage/libfaf-glibc-compat.so" "$here/glibc_compat.c"
  for lib in libdxcompiler.so libdxil.so; do
    patchelf --add-needed libfaf-glibc-compat.so "$stage/$lib"
    # The compat library sits next to them; a library loaded by path does not search there by itself.
    existing="$(patchelf --print-rpath "$stage/$lib")"
    patchelf --set-rpath "\$ORIGIN${existing:+:$existing}" "$stage/$lib"
  done
  inspect_glibc weaken "$stage/libdxcompiler.so" "$stage/libdxil.so"
  inspect_glibc report \
    "$stage/libdxcompiler.so" "$stage/libdxil.so" "$stage/libfaf-glibc-compat.so"
  # Every symbol bound to a weakened (newer) version must be one the compat library defines.
  provided="$(nm -D --defined-only "$stage/libfaf-glibc-compat.so" | awk '{print $3}' | sort -u)"
  for lib in libdxcompiler.so libdxil.so; do
    needed="$(objdump -T "$stage/$lib" | awk -v oldest="$glibc_max" '/\*UND\*/ && /\(GLIBC_[0-9.]+\)/ {
        v = $0; sub(/.*\(GLIBC_/, "", v); sub(/\).*/, "", v); split(v, p, "."); split(oldest, o, ".");
        if (p[1] + 0 > o[1] + 0 || (p[1] == o[1] && p[2] + 0 > o[2] + 0)) print $NF }' | sort -u)"
    for symbol in $needed; do
      if ! grep -qx "$symbol" <<< "$provided"; then
        echo "package: $lib needs $symbol from a glibc newer than $glibc_max, and libfaf-glibc-compat.so lacks it" >&2
        exit 1
      fi
    done
    count="$(wc -w <<< "$needed")"
    echo "$lib: $count symbols from glibc > $glibc_max, all in libfaf-glibc-compat.so: ${needed//$'\n'/ }"
  done
fi

find "$stage" -type d -exec chmod 0755 {} +
find "$stage" -type f -exec chmod 0644 {} +
chmod 0755 "$stage/ForgedAlliance" "$stage/server" "$stage/scfa-launch" "$stage"/*.so
tar --sort=name --owner=0 --group=0 --numeric-owner -czf "$out/scfa-engine-$tag-linux-$computer$suffix.tar.gz" -C "$stage" .
echo "package: $out/scfa-engine-$tag-linux-$computer$suffix.tar.gz"
