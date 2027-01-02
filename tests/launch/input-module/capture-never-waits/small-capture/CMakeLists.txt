# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# A small library whose configured build says whether its function may wait. The source is the same for both.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
include("${SCFA_ROOT}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION})
project(ScfaCaptureNeverWaitsTest LANGUAGES C CXX)
include("${CMAKE_CURRENT_LIST_DIR}/small-capture-target.cmake")

scfa_add_small_capture()
