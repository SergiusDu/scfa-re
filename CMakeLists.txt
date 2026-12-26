# FAF engine (recovered Forged Alliance / Moho engine).
#
# The engine and every library it uses, built from source with clang-cl, with
# the C/C++ runtime linked statically (/MT), so the executables import no MSVC
# runtime DLL. Configure fetches and patches dependencies/ (cmake/deps/dependencies.cmake).
#
#   cmake --preset clang-x64-release && cmake --build --preset clang-x64-release
#   cmake --preset clang-x86-release && cmake --build --preset clang-x86-release
#
# See CMakePresets.json and cmake/base/toolchains/ for the toolchain setup; build.ps1
# builds and copies the result into the FAF run folders. Visual Studio 2022
# (Open Folder) and VS Code (CMake Tools) use the same presets.

include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
cmake_minimum_required(VERSION ${CMAKE_MINIMUM_REQUIRED_VERSION}) # CMake looks for this very command
# Options given under their names before 2026-12-08 (FAF_<name>) count for SCFA_<name>.
include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/strict.cmake")
set_property(GLOBAL PROPERTY GLOBAL_DEPENDS_NO_CYCLES ON) # row no-circles in cmake/settings/build-and-test.cmake
include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/plan/plan.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/marks/every-target.cmake")
scfa_open_plan()
include("${CMAKE_CURRENT_LIST_DIR}/cmake/launch/rules.cmake")
scfa_judge_files()
include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/record/record.cmake")
scfa_record()
include("${CMAKE_CURRENT_LIST_DIR}/cmake/base/legacy-names.cmake")

# Temporary: branches written before the gpg -> scfa namespace rename still compile. Remove once they have moved over.
scfa_every_target(COMPILE_DEFINITIONS gpg=scfa GPG_ASSERT=SCFA_ASSERT GPG_PREREGISTER_INIT=SCFA_PREREGISTER_INIT GPG_NONVIRTUAL_DESTROY=SCFA_NONVIRTUAL_DESTROY
  GPG_UNREACHABLE=SCFA_ASSERT_UNREACHABLE
)

# Experimental flow-field pathing (docs/modding/PEER_FEATURES.md, `FlowFieldPathing`): one shared search per move goal instead
# of one per unit. Compiled in by default and off at run time (`path_FlowField`); a game with it on plays only with
# players who have it on too. Off, the build has none of it and never announces it.
# Set before the Linux and macOS block below, which returns early.
option(SCFA_FLOWFIELD_PATHING "Build the experimental flow-field pathing" ON)
if(SCFA_FLOWFIELD_PATHING)
  scfa_every_target(COMPILE_DEFINITIONS SCFA_FLOWFIELD_PATHING=1)
endif()

# What the build is for, before CMake asks for a configuration: cmake/settings/modes.cmake
include("${CMAKE_CURRENT_LIST_DIR}/cmake/options/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/cmake/options/named-options.cmake")
scfa_choose_mode()

# The build for Linux, macOS and Android is chosen by its toolchain file (cmake/base/toolchains), which project() reads.
set(_scfa_posix OFF)
set(_scfa_languages C CXX RC)
if(CMAKE_TOOLCHAIN_FILE MATCHES "/((linux|macos)-clang|android)-[^/]*\\.cmake$")
  set(_scfa_posix ON)
  list(REMOVE_ITEM _scfa_languages RC)
endif()
project(scfa_engine LANGUAGES ${_scfa_languages})
include(cmake/base/platform.cmake)

include(cmake/base/marks/test.cmake)
enable_testing()

# --- Build-wide settings ------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 17)
# compile_commands.json for editors (VS Code's C/C++ extension, clangd).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Locations ------------------------------------------------------------------------
set(SCFA_DEPENDENCIES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/dependencies" CACHE PATH
    "Third-party tree (dependencies/ in the repository)")
# Submodules, pinned downloads and patches: see cmake/deps/dependencies.cmake.
option(SCFA_FETCH_DEPENDENCIES "Fetch and patch dependencies/ at configure time" ON)

if(_scfa_posix)
  # ---- Options ----
  include(cmake/options/posix.cmake)
  scfa_options_of_posix()
  if(SCFA_PLATFORM_MACOS AND SCFA_POSIX_CLIENT)
    enable_language(OBJC) # SDL3 does the same, but the compiler of its checks has to be known before
  endif()
  include(cmake/programs/launch-link.cmake)
  scfa_apply_external_launch_link()
  include(cmake/options/apply-settings.cmake)
  # After them: it lets the compiler open the profile that they chose.
  include(cmake/options/compile/compiler-cache.cmake)
  include(cmake/engine/codegen.cmake)
  include(cmake/engine/memory-functions.cmake)
  # Not for Android, which counts as Linux here: the NDK brings a library of its own.
  if(SCFA_PLATFORM_LINUX AND NOT SCFA_PLATFORM_ANDROID)
    include(cmake/options/linux-libcxx.cmake)
  endif()

  # ---- Libraries and the engine ----
  include(cmake/deps/of-posix.cmake)
  scfa_add_libraries_of_posix()
  include(cmake/engine/objects/net.cmake)
  scfa_add_net_objects()
  include(cmake/engine/objects/simulation.cmake)
  scfa_add_simulation()
  include(cmake/engine/x87.cmake) # its files come between those two in each link
  scfa_add_simulation_services()

  # ---- Programs ----
  include(cmake/programs/tools.cmake)
  scfa_add_simulation_tools()
  include(cmake/programs/setup.cmake)
  scfa_add_setup()
  include(cmake/programs/headless.cmake)
  scfa_add_headless()
  include(cmake/programs/server.cmake)
  scfa_add_server()
  if(SCFA_POSIX_CLIENT)
    include(cmake/engine/objects/client.cmake)
    scfa_add_client_objects()
    include(cmake/programs/client.cmake)
    scfa_add_client()
  endif()

  # ---- What looks at their objects ----
  include(cmake/engine/gates/libm.cmake)
  scfa_add_libm_gate(headless scfa_client server)
  include(cmake/engine/gates/x87-calls.cmake)
  scfa_add_x87_calls_gate(headless scfa_client)
  scfa_x87_codegen_guards()

  # ---- What the tests find in this build ----
  include(cmake/assets/lua-archive.cmake) # a build without the client tests it too
  scfa_add_test_options()
  scfa_engine_for_tests(none scfa_test_options scfa_crash_stack)
  scfa_engine_for_tests(simulation scfa_sim_whole)
  if(SCFA_POSIX_CLIENT)
    scfa_engine_for_tests(client scfa_client_whole)
  endif()
  scfa_build_has(client "${SCFA_POSIX_CLIENT}")
  scfa_build_has(server-mode ON)
else()
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    message(FATAL_ERROR "This build expects clang-cl: use a preset from CMakePresets.json.")
  endif()
  # The Windows build has the x87 unit's routines only (src/legacy/math/X87Math64.asm, X87Math.cpp).
  if(NOT SCFA_ARCH_X87 OR SCFA_SOFT_X87)
    message(FATAL_ERROR "The Windows build runs the x87 math on the x87 unit: it targets x86 and x64, without SCFA_SOFT_X87.")
  endif()

  # SCFA_TARGET_ARCH (x86 or x64) comes from cmake/base/platform.cmake.
  if(SCFA_TARGET_ARCH STREQUAL "x64")
    enable_language(ASM_MASM)
    # CMake maps the Embedded debug format to ml64's -Zi, which llvm-ml64 does
    # not support and ignores with a warning; the object is the same without it.
    set(CMAKE_ASM_MASM_COMPILE_OPTIONS_MSVC_DEBUG_INFORMATION_FORMAT_Embedded "")
  endif()


  # Static C/C++ runtime everywhere (/MT): no MSVCP140/VCRUNTIME140/api-ms-win-crt
  # imports.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  # Checked iterators off in Debug as well, for every target, the dependencies' and the tests' too: the setting changes the
  # size of every std container, and the linker refuses two values in one program (/failifmismatch).
  scfa_every_target(COMPILE_DEFINITIONS $<$<CONFIG:Debug>:_ITERATOR_DEBUG_LEVEL=0>)
  # CodeView in the objects (/Z7) - no shared compiler PDB for parallel builds to
  # contend on; the linker writes the executable's PDB.
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded)

  # Exception handling is chosen per target (the engine needs /EHs, see
  # src/CMakeLists.txt), so drop CMake's default /EHsc.
  string(REGEX REPLACE "/EH[a-z-]+" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
  # CMake's /W1-/W4 defaults are replaced per target.
  string(REGEX REPLACE "/W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
  string(REGEX REPLACE "/W[0-4]" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

  if(SCFA_FETCH_DEPENDENCIES)
    include("${PROJECT_SOURCE_DIR}/cmake/deps/dependencies.cmake")
  endif()
  if(DEFINED ENV{DXSDK_DIR})
    file(TO_CMAKE_PATH "$ENV{DXSDK_DIR}" _scfa_dxsdk_default)
  else()
    set(_scfa_dxsdk_default "C:/Program Files (x86)/Microsoft DirectX SDK (June 2010)")
  endif()
  string(REGEX REPLACE "/$" "" _scfa_dxsdk_default "${_scfa_dxsdk_default}")
  set(SCFA_DXSDK_DIR "${_scfa_dxsdk_default}" CACHE PATH "DirectX SDK (June 2010): D3DX9, XACT3, X3DAudio")
  if(NOT EXISTS "${SCFA_DXSDK_DIR}/Include/d3dx9.h")
    message(FATAL_ERROR "DirectX SDK (June 2010) not found: SCFA_DXSDK_DIR=${SCFA_DXSDK_DIR}")
  endif()

  # Every option of the compiler and the linker, before the first target: cmake/settings has them.
  include("${PROJECT_SOURCE_DIR}/cmake/options/compile/compiler-cache.cmake") # before them: it decides how a source is named, and the stored profile has these names
  include("${PROJECT_SOURCE_DIR}/cmake/options/apply-settings.cmake")
  include("${PROJECT_SOURCE_DIR}/cmake/engine/codegen.cmake")

  # Server-authoritative sessions (docs/reference/SWITCHES.md, "Server mode"): the client's side of games
  # on our servers (the launcher's, `/connectserver`). On by default: it runs only in such a game,
  # and every other game is the same lockstep game. Off, the build contains none of it.
  option(SCFA_SERVER_MODE "Build the client side of server-authoritative sessions (games on our servers)" ON)

  # headless and the server link the simulation's objects out of scfa_engine (src/CMakeLists.txt, scfa_sim). Off, a build
  # of them compiles all of scfa_engine first, the client's sources too. On, it compiles only the objects they link: the
  # same objects, in the same order, by the same commands; such a build folder does not build the game. `scfa check
  # --plan --same <off>=<on>` compares two build folders in exactly that, and nothing turns this on by itself.
  option(SCFA_SIM_ALONE "A build folder for headless and the server alone: they wait for the objects they link only" OFF)

  include("${CMAKE_CURRENT_LIST_DIR}/cmake/programs/launch-link.cmake")

  # --- Dependencies (built here, /MT, read-only sources) ----------------------------------
  add_subdirectory(cmake/deps/libjuice)
  add_subdirectory(cmake/deps/libdatachannel)
  add_subdirectory(cmake/deps/zlib)
  add_subdirectory(cmake/deps/monocypher)
  add_subdirectory(cmake/deps/zstd)
  add_subdirectory(cmake/deps/freetype)
  add_subdirectory(cmake/deps/msdfgen)
  add_subdirectory(cmake/deps/lunasvg)
  add_subdirectory(cmake/deps/meshoptimizer)
  add_subdirectory(cmake/deps/googletest)
  add_subdirectory(cmake/deps/directxtex)
  add_subdirectory(cmake/deps/imgui)
  add_subdirectory(cmake/deps/sdl3)

  # --- Profiler (optional Tracy integration) --------------------------------------------
  if(SCFA_ENABLE_TRACY)
    include(FetchContent)
    include("${PROJECT_SOURCE_DIR}/cmake/base/tools/versions.cmake")
    scfa_library_of(_scfa_tracy tracy)
    # A folder that is not there: FetchContent only brings the files, and they are added as those of each library are.
    FetchContent_Declare(tracy URL ${_scfa_tracy_URLS} URL_HASH SHA256=${_scfa_tracy_SHA256} SOURCE_SUBDIR only-fetched)
    # Tracy's own CMake builds the TracyClient target. A static client that only
    # collects while a profiler is connected.
    set(TRACY_ENABLE ON)
    set(TRACY_ON_DEMAND ON)
    set(TRACY_STATIC ON)
    FetchContent_MakeAvailable(tracy)
    scfa_add_library_folder("${tracy_SOURCE_DIR}" "${tracy_BINARY_DIR}")
    # scfa_codegen's options, not a link to it: Tracy exports TracyClient, and an
    # export cannot reference scfa_codegen.
    target_compile_options(TracyClient PRIVATE $<TARGET_PROPERTY:scfa_codegen,INTERFACE_COMPILE_OPTIONS>)
    target_compile_definitions(TracyClient PRIVATE $<TARGET_PROPERTY:scfa_codegen,INTERFACE_COMPILE_DEFINITIONS>)
  endif()

  # --- Peer links (issue #229) -------------------------------------------------------------
  add_subdirectory(src/netlink)
  # FAF sign-in, HTTP and WebSocket for the map editor and the in-game launcher (.plans/ingame-launcher).
  add_subdirectory(src/online)
  # What the launcher and scfa-re-setup share to install and update the engine and FAF's game files (issue #648).
  add_subdirectory(src/update)

  # --- Engine -----------------------------------------------------------------------------
  add_subdirectory(src)

  # --- scfa-re-setup and the release signing tool (issue #648), on the engine's own code ---------------------------
  add_subdirectory(tools/setup)
  add_subdirectory(tools/release-sign)

  # ---- What the tests find in this build ----
  include(cmake/programs/tools.cmake)
  scfa_add_engine_tools()
  include(cmake/engine/archive.cmake)
  scfa_engine_archive(scfa_engine_whole OF scfa_engine FOR "the tests that take the whole engine")
  # Windows has no d3dx9_43.dll of its own: it comes with the DirectX runtime of June 2010, which a player installs. A test
  # with the engine in it starts without it, as the game does (src/CMakeLists.txt). A build for coverage keeps the
  # functions that no test calls (cmake/settings/diagnose.cmake), so there each test asks for it, and none started: the
  # program ended with 0xC0000135 and no word.
  scfa_target_takes(scfa_engine_whole INTERFACE link d3dx-late)
  target_link_libraries(scfa_engine_whole INTERFACE delayimp)
  scfa_add_fault_stack()
  scfa_engine_for_tests(none scfa_sim_settings scfa_fault_stack scfa_stack)
  scfa_engine_for_tests(simulation scfa_engine_whole scfa_fault_stack)
  scfa_engine_for_tests(client scfa_engine_whole scfa_fault_stack)
  scfa_build_has(client ON)
  scfa_build_has(server-mode "${SCFA_SERVER_MODE}")
  add_subdirectory(tests/memory)
endif()

# --- Tests ------------------------------------------------------------------------------
# One row for each program, for every system: cmake/tests.
foreach(_scfa_library IN ITEMS online netlink)
  if(TARGET scfa_${_scfa_library})
    scfa_build_has(${_scfa_library} ON)
  else()
    scfa_build_has(${_scfa_library} OFF)
  endif()
endforeach()
include(src/editor/graph/presets/EmbedGraphs.cmake)
scfa_embed_terrain_graphs(_scfa_graphs) # a source of the test editor_field
scfa_build_has(x86 "${SCFA_ARCH_X86}")
scfa_build_has(races "${SCFA_TSAN}")
scfa_build_has(memory "${SCFA_ASAN}")
include(cmake/tests/core.cmake)
include(cmake/tests/net.cmake)
include(cmake/tests/sim.cmake)
include(cmake/tests/render.cmake)
include(cmake/tests/vulkan.cmake)
include(cmake/tests/interface.cmake)
include(cmake/tests/editor.cmake)
if(_scfa_posix)
  scfa_check_memory_functions(scfa_library_memory_tests)
endif()
if(SCFA_ARCH_X86)
  scfa_check_x87_registers(scfa_x87_block_tests)
endif()
if(NOT SCFA_PLATFORM_ANDROID) # they test what this computer runs
  add_subdirectory(tests/launch)
  add_subdirectory(tests/plan)
endif()
if(TARGET scfa_online)
  add_subdirectory(tests/setup)
endif()
include(cmake/programs/test-programs.cmake)
scfa_add_tests_target("${PROJECT_SOURCE_DIR}")

if(SCFA_PLATFORM_MACOS AND TARGET scfa_client AND TARGET scfa_re_setup)
  include(cmake/programs/macos-app.cmake) # once the client, the server and the setup are there
endif()

# Old target names (faf_<name>) for scripts written before 2026-12-08.
include(cmake/programs/legacy-targets.cmake)

scfa_check_settings()
scfa_give_every_target()
scfa_close_plan()
