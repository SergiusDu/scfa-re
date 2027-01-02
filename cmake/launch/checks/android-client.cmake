include_guard()
# The Android client, its app and the app's tests: in the form that people get, and in the plain one, which a pull request
# builds that cannot break the other in a way of its own (.github/scripts/shipped-form.js).
function(scfa_run_check_recipe)
scfa_check_job(build)
scfa_check_needs(ANDROID SYSTEM macos linux PROGRAMS java)
scfa_check_configure(android-arm64-release -DSCFA_POSIX_CLIENT=ON)
scfa_check_build(android-arm64-release --target scfa_client)
scfa_check_run(cmake "-DFOLDER=${SCFA_CHECK_BUILD}" -DTARGETS=scfa_client -P cmake/engine/gates/check-made-files.cmake)
scfa_check_run(node .github/scripts/shipped-form.js)
scfa_check_step_that_downloads(cmake -E chdir android ./gradlew --no-daemon "-PscfaBuildDir=${SCFA_CHECK_BUILD}"
  assembleRelease testReleaseUnitTest)
scfa_check_run(cmake -DAPK=android/app/build/outputs/apk/release/app-release.apk "-DWORK=${SCFA_CHECK_BUILD}/apk"
  -P cmake/launch/check-apk.cmake)
scfa_check_job(build-plain)
scfa_check_needs(ANDROID SYSTEM macos linux PROGRAMS java)
scfa_check_configure(android-arm64-dev -DSCFA_POSIX_CLIENT=ON)
scfa_check_build(android-arm64-dev --target scfa_client)
scfa_check_run(cmake "-DFOLDER=${SCFA_CHECK_BUILD}" -DTARGETS=scfa_client -P cmake/engine/gates/check-made-files.cmake)
scfa_check_step_that_downloads(cmake -E chdir android ./gradlew --no-daemon "-PscfaBuildDir=${SCFA_CHECK_BUILD}"
  assembleRelease testReleaseUnitTest)
scfa_check_run(cmake -DAPK=android/app/build/outputs/apk/release/app-release.apk "-DWORK=${SCFA_CHECK_BUILD}/apk"
  -P cmake/launch/check-apk.cmake)
endfunction()
