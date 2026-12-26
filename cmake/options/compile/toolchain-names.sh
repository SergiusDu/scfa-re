#!/bin/sh
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
# Read by compile.sh and preprocess.sh, which lie beside it: how they start the compiler, so that no text and no object
# says in which folder of this computer LLVM and the SDK of macOS lie.
#
# These folders are others on each computer, often below the user's own, and a compiler writes the whole names of the
# headers in them into the text of a source, and into an object for the debugger. So no computer found an object that
# another one had made of the same source. The build folder, where the compiler runs, has a link to each in toolchain/
# (cmake/options/compile/compiler-cache.cmake), and the compiler gets the names of the links.
# https://github.com/Draiget/scfa-re/blob/master/docs/reference/SWITCHES.md#compiler-cache
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

: "${SCFA_COMPILE_LLVM?}" "${SCFA_COMPILE_SDK?}" # compile.sh exports both, a folder that is not there for none

# with_toolchain_names <reader|compiler> <compiler> <option>...
#   reader    prints the text of a source: the compiler itself gets the name of the link too, as it looks for its headers
#             from its own folder on. Without the option it would follow the link and give them their whole names.
#   compiler  gets a text that has its headers, and looks for the few files that it may open under its own name
#             (cmake/options/compile/compile-files.cmake).
with_toolchain_names() {
  role=$1 program=$2
  shift 2
  if [ "$role" = reader ]; then
    case $program in
      "$SCFA_COMPILE_LLVM"/*)
        program=toolchain/llvm${program#"$SCFA_COMPILE_LLVM"}
        set -- -no-canonical-prefixes "$@"
        ;;
      *) ;;
    esac
  fi
  left=$#
  while [ "$left" -gt 0 ]; do
    word=$1 folder="" link=""
    shift
    case $word in
      *"$SCFA_COMPILE_LLVM"/*) folder=$SCFA_COMPILE_LLVM link=toolchain/llvm ;;
      *"$SCFA_COMPILE_SDK" | *"$SCFA_COMPILE_SDK"/*) folder=$SCFA_COMPILE_SDK link=toolchain/MacOSX.sdk ;;
      *) ;;
    esac
    if [ -n "$folder" ]; then
      before=${word%%"$folder"*}
      case $before in # what a path can stand behind. In a definition it is part of the program and stays
        "" | -I | -isystem | -iquote | -idirafter | --sysroot=) word=$before$link${word#"$before$folder"} ;;
        *) ;;
      esac
    fi
    set -- "$@" "$word"
    left=$((left - 1))
  done
  "$program" "$@"
}
