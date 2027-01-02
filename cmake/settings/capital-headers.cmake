# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The headers with a capital letter that a source includes and no file of the repository is. The architecture check
# (include-capitals) refuses each other one, as the headers of Windows have small letters.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#
#   scfa_capital_header(<header, or folder/ of a library> "<who names it so>")

# ---- Of libraries and systems ----

scfa_capital_header(CoreFoundation/ "a framework of macOS")
scfa_capital_header(CoreGraphics/ "a framework of macOS")
scfa_capital_header(CoreServices/ "a framework of macOS")
scfa_capital_header(DirectXMath.h "the library DirectXMath")
scfa_capital_header(DirectXPackedVector.h "the library DirectXMath")
scfa_capital_header(DirectXTex.h "the library DirectXTex")
scfa_capital_header(F3DAudio.h "the library FAudio")
scfa_capital_header(FACT.h "the library FAudio")
scfa_capital_header(SDL3/ "the library SDL")
scfa_capital_header(clang-c/CXCompilationDatabase.h "the library LLVM")
scfa_capital_header(clang-c/Index.h "the library LLVM")
scfa_capital_header(core/ShapeDistanceFinder.h "the library msdfgen")
scfa_capital_header(tracy/ "the library Tracy")

# ---- Made by the build ----

scfa_capital_header(faf/BuildInfoGenerated.h "made by cmake/engine/build-info.cmake")
scfa_capital_header(faf/EngineSwitchesGenerated.h "made by cmake/engine/build-info.cmake")
scfa_capital_header(faf/ExeName.h "made by cmake/programs/windows-client.cmake")
scfa_capital_header(online/FafUidKey.h "made by cmake/deps/faf-uid-key.cmake")
