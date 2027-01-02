include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Both the package builder and the measuring machine configure the same release recipe.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-build-in-every-other-benchmark
function(scfa_benchmark_package_options out)
  set(${out} -DSCFA_RELEASED=OFF -DSCFA_COMPILER_CACHE=OFF -DSCFA_LINKER_CACHE=OFF
    -DCMAKE_LINK_DEPENDS_USE_LINKER=ON -DSCFA_COMMIT_LEFT_OUT=ON PARENT_SCOPE)
endfunction()
