include_guard()
# The software x87 against what an Intel processor stored.
function(scfa_run_check_recipe)
scfa_check_only_on_github("all sets take one computer hours, so there each part has its own" "scfa_x87_soft_digest --check" "scfa_x87_soft_tests")
scfa_check_job(build)
scfa_check_needs(ANDROID SYSTEM linux MACHINE x64)
scfa_check_configure(android-x64-release -DSCFA_ANDROID_STATIC_EXECUTABLES=ON)
scfa_check_build(android-x64-release --target scfa_x87_workflow_tests scfa_x87_soft_digest)
scfa_check_configure(android-arm64-release -DSCFA_ANDROID_STATIC_EXECUTABLES=ON)
scfa_check_build(android-arm64-release --target scfa_x87_soft_tests scfa_x87_soft_digest)
# The workflow starts on each change that can alter a result, and on no other.
scfa_check_run(cmake "-DX64=${SCFA_CHECK_FOLDER}" "-DARM64=${SCFA_CHECK_BUILD}" -P tests/x87_soft/workflow.cmake)
endfunction()
