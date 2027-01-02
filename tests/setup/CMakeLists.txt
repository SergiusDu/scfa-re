# scfa-re-setup and what it shares with the game (tools/setup, src/update; issue #648): its install, update and
# uninstall with their undo, the signed release.json, the FAF sign-in it hands to the game and FAF's game files, against
# a stand-in server on 127.0.0.1, and the release key. Ported from the Go installer's tests. Also the Android app's
# import of Forged Alliance's files from an archive (src/update/FaArchive.cpp, compiled in here: only the Android build
# has it in a library), FAF's client starting the engine (FafClient.cpp, FafWrap.cpp), and the download of the game's
# files from Steam (src/steampipe, issue #1355). Added from CMakeLists.txt.

add_executable(scfa_setup_tests EXCLUDE_FROM_ALL
  "${CMAKE_CURRENT_LIST_DIR}/FaArchiveTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FafClientTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/FafWrapTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/HttpKeepTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/HttpRedirectTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SetupDesktopEntryTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SetupGameFilesTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SetupInstallTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SetupSteamTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/SteamPipeTests.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/UpdateLibraryTests.cpp"
  "${PROJECT_SOURCE_DIR}/src/update/FaArchive.cpp")
function(scfa_link_setup_tests)
  target_sources(scfa_setup_tests PRIVATE $<TARGET_OBJECTS:scfa_build_info_of_tests>)
  target_link_libraries(scfa_setup_tests PRIVATE scfa_setup_core scfa_steampipe scfa_mbedtls scfa_zlib scfa_zstd
    scfa_checkout_for_tests gtest_main)
endfunction()
scfa_link_setup_tests()
function(scfa_setup_windows_fixture)
  target_compile_definitions(scfa_setup_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
  add_dependencies(scfa_setup_tests scfa_faf_wrap)
  scfa_path_for_tests(faf-wrap "$<TARGET_FILE:scfa_faf_wrap>")
endfunction()
if(SCFA_PLATFORM_WINDOWS)
  scfa_setup_windows_fixture()
endif()
set_target_properties(scfa_setup_tests PROPERTIES FOLDER "Tests/Setup")
add_test(NAME setup COMMAND scfa_setup_tests)
scfa_test_reads(setup tools/release)
set_tests_properties(setup PROPERTIES LABELS "Setup")
