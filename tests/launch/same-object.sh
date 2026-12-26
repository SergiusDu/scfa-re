#!/bin/sh
# Compiles one source twice: from its files, and through cmake/options/compile/preprocess.sh and cmake/options/compile/compile.sh, as ccache
# does. Prints whether the objects are the same and whether ccache may keep it. The objects go through pipes, so nothing
# is written. CompilerCacheRules.cpp runs it in the build folder with the options of the build.
#   SCFA_COMPILE_FILES=<list of files> SCFA_COMPILE_LLVM=<folder> SCFA_COMPILE_SDK=<folder>
#     sh tests/launch/same-object.sh <compiler> <option>... <source>
# shellcheck disable=SC2312 # the statuses go into the digests

here=$(cd "${0%/*}" && pwd) || exit
for source; do :; done
SCFA_COMPILE_CCACHE=$here/compile.sh # it only makes the digest
export SCFA_COMPILE_CCACHE SCFA_COMPILE_LLVM SCFA_COMPILE_SDK
# shellcheck source=cmake/options/compile/toolchain-names.sh
. "$here/../../cmake/options/compile/toolchain-names.sh" || exit

# digest_of <program> <argument>...: a digest of the object that the program writes to /dev/fd/9, and its status.
digest_of() {
  {
    "$@" 9>&1 > /dev/null
    echo "status $?"
  } | cksum
}
nothing=$(true | cksum)
failed=$({ echo "status 1"; } | cksum)

# All options but the source, which comes last, after the object.
left=$(($# - 1))
while [ "$left" -gt 0 ]; do
  set -- "$@" "$1"
  shift
  left=$((left - 1))
done
shift

named=$(SCFA_COMPILE_TEXT=/dev/null sh "$here/../../cmake/options/compile/preprocess.sh" "$@" -E "$source" 2> /dev/null)
# The names of the links stand in the object of the files too: only by them does an object say where LLVM lies.
files=$(digest_of with_toolchain_names reader "$@" -o /dev/fd/9 -c "$source")
text=$(
  echo "$named" | SCFA_COMPILE_TEXT=/dev/stdin digest_of sh "$here/../../cmake/options/compile/compile.sh" "$@" \
    -MD -MF /dev/null -MT object -o /dev/fd/9 -c "$source"
)
case $files in "$nothing" | "$failed")
  echo "the compiler fails"; exit
  ;;
*) ;;
esac
[ "$files" = "$text" ] && echo "the same object" || echo "another object, or not kept"
