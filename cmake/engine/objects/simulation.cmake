include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The simulation as Linux, macOS and Android build it, scfa_sim: its files in the engine's order as an object library. Every
# object is linked, so every static initializer runs, as in the Windows executable.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
include("${CMAKE_CURRENT_LIST_DIR}/lua-interpreter-options.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../archive.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../build-info.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../precompiled-headers.cmake")

# The targets scfa_sim, scfa_sim_whole for the tests, and scfa_sim_settings. The x87 math adds its files after it
# (cmake/engine/x87.cmake), and then scfa_add_simulation_services its own: the order of the files is that of the link.
function(scfa_add_simulation)
  include("${PROJECT_SOURCE_DIR}/src/sources.cmake")
  scfa_read_engine_sources(SCFA_ENGINE_SOURCES)
  include("${PROJECT_SOURCE_DIR}/src/sim_sources.cmake")
  scfa_select_simulation_sources()

  # The Windows platform services (call stacks, crash-report paths, message
  # boxes); the POSIX implementation of the same functions is plan WPL.5.
  list(FILTER SCFA_SIM_SOURCES EXCLUDE REGEX "^moho/misc/WinPlatform\\.cpp$")
  # The crash diagnostics on dbghelp, vectored exception handlers, minidumps and debug
  # registers; scfa/core/diagnostics/posix/DiagnosticsPosix.cpp implements their headers.
  list(FILTER SCFA_SIM_SOURCES EXCLUDE REGEX "^scfa/core/diagnostics/(CrashHooks|CrashReport|ProbeWatch)\\.cpp$")
  # The lockstep transport (moho/net's connectors and sockets) calls platform::net (issue #259):
  # the Winsock implementation is left out here, and the POSIX one is added to scfa_sim below.
  list(FILTER SCFA_SIM_SOURCES EXCLUDE REGEX "^platform/windows/")

  set(_scfa_sim_files "")
  foreach(_src IN LISTS SCFA_SIM_SOURCES)
    if(IS_ABSOLUTE "${_src}")
      list(APPEND _scfa_sim_files "${_src}")
    else()
      list(APPEND _scfa_sim_files "${PROJECT_SOURCE_DIR}/src/${_src}")
    endif()
  endforeach()
  list(LENGTH _scfa_sim_files _scfa_sim_count)
  message(STATUS "scfa_sim: ${_scfa_sim_count} translation units")

  # The wire format of server-authoritative sessions (remote/sources.cmake, SCFA_REMOTE_SOURCES),
  # after the engine's sources as in the Windows server-mode build: headless's wire checks
  # use it, and the Linux game server will.
  include("${PROJECT_SOURCE_DIR}/src/remote/sources.cmake")
  scfa_read_remote_sources()
  # The client half too (SCFA_REMOTE_CLIENT_SOURCES), as Windows' server-mode scfa_engine links it:
  # sim-side server-mode code (SetFocusArmy's driver lookup) calls into it.
  foreach(_src IN LISTS SCFA_REMOTE_SOURCES SCFA_REMOTE_CLIENT_SOURCES)
    list(APPEND _scfa_sim_files "${PROJECT_SOURCE_DIR}/src/${_src}")
  endforeach()

  scfa_target(scfa_sim KIND OBJECT FOR "the simulation's objects" SOURCES ${_scfa_sim_files})
  set_target_properties(scfa_sim PROPERTIES SCFA_OBJECTS "$<TARGET_OBJECTS:scfa_sim>") # for the gates that read them
  set(arch ${SCFA_TARGET_ARCH}-linux)
  if(SCFA_PLATFORM_MACOS)
    set(arch ${SCFA_TARGET_ARCH}-macos)
  elseif(SCFA_PLATFORM_ANDROID)
    set(arch ${SCFA_TARGET_ARCH}-android)
  endif()
  scfa_add_build_info_of_tests(${arch})
  scfa_engine_archive(scfa_sim_whole OF scfa_sim FOR "the tests that take the whole simulation")
  # Its compile and link settings, which targets built from a few sim sources
  # (tests/sim_math) share without depending on every scfa_sim object.
  scfa_target(scfa_sim_settings KIND INTERFACE
    FOR "the compile and link settings of the simulation, shared without the whole simulation")
  target_link_libraries(scfa_sim PUBLIC scfa_sim_settings)

  # The git commit for scfa/core/diagnostics/BuildInfo.cpp, read on every build.
  scfa_build_info(scfa_sim ${arch})
endfunction()

# What the system has to give the simulation, and the settings that whatever is built from its files shares.
function(scfa_add_simulation_services)
  # scfa::gal::Math without D3DX (plan WPR.12; Windows' scfa_main links it too, #317).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/scfa/gal/MatrixPortable.cpp")
  # The Win32 calls the shared code makes, on POSIX (plan WPL.5).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/Win32Shim.cpp")
  # The system services the shim and the diagnostics read, per system (/proc on Linux, Mach on macOS).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/SystemPosix.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/posix/GiveWay.cpp" "${PROJECT_SOURCE_DIR}/src/platform/posix/LoaderLift.cpp")
  # The programs this one watches without owning them (src/platform/ProgramWatch.h).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/ProgramWatchPosix.cpp")
  if(SCFA_PLATFORM_MACOS)
    target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/macos/ProcessUsageMacos.cpp")
  else()
    target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/linux/ProcessUsageLinux.cpp")
  endif()
  if(SCFA_PLATFORM_MACOS) # the Trash
    target_link_libraries(scfa_sim PUBLIC "$<LINK_LIBRARY:FRAMEWORK,Foundation,CoreFoundation>" objc)
  endif()
  # platform::net (src/platform/Net.h) on BSD sockets, for moho/net's lockstep transport (issue #259).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/NetPosix.cpp")
  # Stacks for the diagnostics below: the walk of Android, whose bionic declares backtrace(3) from API level 33
  # only (platform/posix/Backtrace.h), and the names of the functions.
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/Backtrace.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/posix/FunctionName.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/posix/FatalSignals.cpp")
  # The crash diagnostics' headers on POSIX (plan WPL.5).
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/scfa/core/diagnostics/posix/DiagnosticsPosix.cpp")
  # moho/misc/WinPlatform.cpp's platform services (call stacks, error text, message boxes) and
  # the type_info of client classes the sim names (plan WPL.5).
  target_sources(scfa_sim PRIVATE
    "${PROJECT_SOURCE_DIR}/src/moho/misc/posix/PlatformPosix.cpp"
    "${PROJECT_SOURCE_DIR}/src/platform/posix/ClientTypeInfoPosix.cpp")
  # Every thread's floating-point control state as on Windows x64 (plan WPL.9), the main thread's
  # from a constructor. On x86-64 every other thread's x87 control word and MXCSR from
  # pthread_create, wrapped in every program that links the sim (lld --wrap; Linux starts threads
  # at x87 precision 64). On ARM64 a new thread starts at FPCR 0, the simulation's value: macOS's
  # default, and on Linux (Android) its creator's, which is 0 for the engine's threads; every
  # simulation thread loads it again (platform/X87Precision.h).
  # The wrapper also starts a thread with the process's CPUs rather than its creator's, on every
  # architecture of Linux and Android: https://github.com/Draiget/scfa-re/issues/633
  target_sources(scfa_sim PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/posix/FpEnvPosix.cpp")
  scfa_target_takes(scfa_sim_settings INTERFACE link thread-start)

  # The Windows build's engine definitions without the Win32 ones (WIN32,
  # _WINDOWS, WIN32_LEAN_AND_MEAN, UNICODE, _CRT_*).
  target_compile_definitions(scfa_sim_settings INTERFACE
    LUAPLUS_LIB LUA_NUMBER=float
    # The server-mode build, as Windows' scfa_engine with SCFA_SERVER_MODE (whole-engine-on-windows.cmake):
    # the Linux programs are the server and the replay runner.
    SCFA_SERVER_MODE=1)
  target_include_directories(scfa_sim_settings INTERFACE
    "${PROJECT_SOURCE_DIR}/src"
    # <windows.h> and <intrin.h> for the shared code (plan WPL.5).
    "${PROJECT_SOURCE_DIR}/src/platform/posix/win32"
    "${SCFA_DEPENDENCIES_DIR}/zlib")
  target_link_libraries(scfa_sim_settings INTERFACE scfa_codegen)
  target_link_libraries(scfa_sim PUBLIC scfa_zlib scfa_monocypher scfa_zstd)
  # The client half of server mode (remote/client/ServerConnect.cpp, /connectserver) holds the channel to the server:
  # every program built from scfa_sim links the net channel, as Windows' server-mode scfa_main does.
  target_link_libraries(scfa_sim PUBLIC scfa_netchannel)
  # dlopen/dlsym (Win32Shim's LoadLibrary) and dladdr (symbol names in call stacks): part of
  # glibc's libc since 2.34 and of macOS's libSystem, libdl on bionic.
  if(SCFA_PLATFORM_ANDROID)
    target_link_libraries(scfa_sim_settings INTERFACE ${CMAKE_DL_LIBS})
  endif()

  scfa_options_for(_scfa_sim_options compile own ours)
  target_compile_options(scfa_sim_settings INTERFACE ${_scfa_sim_options})
  scfa_set_lua_interpreter_options(scfa_sim)
  target_compile_definitions(scfa_sim_settings INTERFACE $<$<BOOL:${SCFA_PLATFORM_MACOS}>:SCFA_NATIVE_DIALECT=1>)

  scfa_precompile(scfa_sim)
endfunction()
