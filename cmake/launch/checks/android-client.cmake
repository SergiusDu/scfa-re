# The Android client, its app and the app's tests.
scfa_check_job(build)
scfa_check_needs(ANDROID SYSTEM macos linux PROGRAMS java)
# The app's interface (the remastered look, the Modern launcher's faces) is in scfa-ui.nx2: without its tools the configure
# stops instead of making an APK without it.
scfa_check_configure(android-arm64-release -DSCFA_POSIX_CLIENT=ON -DSCFA_UI_TEXTURES=ON)
scfa_check_build(android-arm64-release --target scfa_client)
scfa_check_run(cmake "-DFOLDER=${SCFA_CHECK_BUILD}" -DTARGETS=scfa_client -P cmake/engine/gates/check-made-files.cmake)
scfa_check_step_that_downloads(cmake -E chdir android ./gradlew --no-daemon "-PscfaBuildDir=${SCFA_CHECK_BUILD}"
  assembleRelease testReleaseUnitTest)
scfa_check_run(cmake -DAPK=android/app/build/outputs/apk/release/app-release.apk "-DWORK=${SCFA_CHECK_BUILD}/apk"
  -P cmake/launch/check-apk.cmake)
