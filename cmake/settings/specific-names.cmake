# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# The scopes and the prescribed and empty names of the naming policy.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names

scfa_name_scope(cmake/ "the descriptions and commands of the build")
scfa_name_scope(tools/architecture-guard/ "the program that checks the build")
scfa_name_scope(tests/launch/ "the tests of the build commands")
scfa_name_scope(.github/ "the workflows and their supporting files")

scfa_prescribed_filename(CMakeLists.txt . "CMake reads this filename as the entry to a source directory")
scfa_prescribed_filename(README.md . "GitHub displays this filename as a directory's introduction")
scfa_prescribed_filename(action.yml .github/actions/ "GitHub Actions reads this filename for a composite action")
scfa_prescribed_filename(action.yaml .github/actions/ "GitHub Actions also accepts this action manifest spelling")

scfa_empty_names(misc common utils helpers manager new)
