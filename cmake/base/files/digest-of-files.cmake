include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# One SHA-256 of the files given, in their order, for the name of a folder that the files fill: the SHA-256 of each
# file as it stands, and one SHA-256 of those digests. Raw: a changed comment may change nothing that is made, but to
# guess which changes may is what failed before, where a comment held words that the code reads.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#states

# Sets <out> to one digest of <file>... . A file that is not there stops here, at file(SHA256), by CMake itself.
function(scfa_digest_of_files out)
  set(digests "")
  foreach(file IN LISTS ARGN)
    file(SHA256 "${file}" digest)
    string(APPEND digests "${digest}\n")
  endforeach()
  string(SHA256 digest "${digests}")
  set(${out} "${digest}" PARENT_SCOPE)
endfunction()
