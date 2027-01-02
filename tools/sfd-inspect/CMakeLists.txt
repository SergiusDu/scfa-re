include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/cxx-library/make-once-for-windows.cmake")

function(scfa_prepare_sfd_windows_stack)
  cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../..")
  if(NOT DEFINED CMAKE_TOOLCHAIN_FILE OR NOT CMAKE_TOOLCHAIN_FILE MATCHES "/windows-clang-(x64|x86)[.]cmake$")
    scfa_fault(compiler-not-pinned FOUND "the standalone SFD diagnostic has no GNU Windows toolchain"
      NEEDED "a windows-clang-x64 or windows-clang-x86 toolchain from cmake/base/toolchains"
      NEXT "Configure as tools/sfd-inspect/README.md describes")
  endif()
  scfa_prepare_windows_stack_of_the_game("${CMAKE_MATCH_1}")
  return(PROPAGATE SCFA_ROOT SCFA_LLVM_ROOT SCFA_SYSTEM_LAYER SCFA_CXX_LIBRARY SCFA_CXX_LIBRARY_PROCESSOR)
endfunction()

scfa_prepare_sfd_windows_stack()
project(ScfaSfdDiagnostics LANGUAGES C CXX)
enable_testing()
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(SCFA_SFD_ASSET_DIR "" CACHE PATH "Optional installed game movies directory")
option(SCFA_SFD_ASAN "Instrument new backend and tests with AddressSanitizer" OFF)
if(SCFA_SFD_ASAN)
  include("${SCFA_ROOT}/cmake/options/address-sanitizer.cmake")
  scfa_prepare_windows_address_sanitizer()
endif()
set(SFD_ROOT "${SCFA_ROOT}/src/moho/movie/sfd")
# Use the same generated FFmpeg source lists as the game.
add_subdirectory("${SCFA_ROOT}/cmake/deps/ffmpeg" ffmpeg)
# FFmpeg headers keep their own warning policy.
set_target_properties(${SCFA_FFMPEG_TARGETS} ffmpeg PROPERTIES SYSTEM ON)
add_library(scfa-sfd STATIC
  "${SFD_ROOT}/SfdHeaderParser.cpp" "${SFD_ROOT}/SfdMetadata.cpp"
  "${SFD_ROOT}/FfmpegSfdDecoder.cpp" "${SFD_ROOT}/DirectSoundMovieSink.cpp"
  "${SFD_ROOT}/IndependentSfdBackend.cpp"
  "${SCFA_ROOT}/src/moho/audio/SofdecRuntime.cpp" "${SCFA_ROOT}/src/scfa/core/memory/MemoryRefusal.cpp")
target_include_directories(scfa-sfd PUBLIC "${SCFA_ROOT}/src")
target_link_libraries(scfa-sfd PUBLIC FFmpeg::FFmpeg)
target_link_libraries(scfa-sfd PUBLIC dsound dxguid user32)
add_executable(sfd-inspect main.cpp)
target_link_libraries(sfd-inspect PRIVATE scfa-sfd psapi)
# The parser's synthetic tests are GoogleTest now: tests/movie/SfdHeaderParserTests.cpp in the engine build.
function(scfa_instrument_sfd_diagnostics)
  foreach(target scfa-sfd sfd-inspect)
    target_compile_options(${target} PRIVATE -Wall -Wextra)
    if(SCFA_SFD_ASAN)
      target_compile_options(${target} PRIVATE -fsanitize=address -g)
      target_link_options(${target} PRIVATE -fsanitize=address)
      # ASan keeps freed memory committed, so main.cpp's bound on the process's memory does not apply.
      target_compile_definitions(${target} PRIVATE SCFA_SFD_ASAN)
    endif()
  endforeach()
endfunction()
scfa_instrument_sfd_diagnostics()
if(SCFA_SFD_ASSET_DIR)
  add_test(NAME portrait-decode COMMAND sfd-inspect --decode "${SCFA_SFD_ASSET_DIR}/Abasi.sfd")
  add_test(NAME embedded-audio-decode COMMAND sfd-inspect --decode "${SCFA_SFD_ASSET_DIR}/e3_demo_cut.sfd")
  add_test(NAME portrait-playback COMMAND sfd-inspect --play "${SCFA_SFD_ASSET_DIR}/Abasi.sfd")
  add_test(NAME embedded-audio-playback COMMAND sfd-inspect --play-sound "${SCFA_SFD_ASSET_DIR}/e3_demo_cut.sfd")
  add_test(NAME embedded-audio-nosound COMMAND sfd-inspect --play "${SCFA_SFD_ASSET_DIR}/e3_demo_cut.sfd")
  # The main menu's movie: 1824x1024, the game's largest pictures. Half a second of them nears the player's queue limit.
  add_test(NAME large-playback COMMAND sfd-inspect --play "${SCFA_SFD_ASSET_DIR}/main_menu.sfd")
  add_test(NAME special-composition-rejected COMMAND sfd-inspect --reject "${SCFA_SFD_ASSET_DIR}/FMV_loading02.sfd")
endif()
