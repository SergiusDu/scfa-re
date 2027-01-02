# Added in our engine implementation (dedicated-server plan WPR.12): headless's imports, checked after
# every link. headless links only the simulation, which must not reach for UI, graphics or audio code; a
# DLL outside the list below (USER32, GDI32, D3D*, DSOUND, XAudio, the window library's comctl32, ...) or
# a COM call beyond starting COM (XACT is created through COM, which the linker cannot show) fails the
# build and names what was imported.
#
# Debug builds keep every function of every object they link, so they show what a release
# build's dead-code elimination hides.
#
#   cmake -DREADOBJ=<llvm-readobj> -DEXE=<headless> [-DTRACY=ON] [-DASAN=ON] -P cmake/programs/headless-imports.cmake
#
# TRACY=ON (the Profile presets) also allows what the Tracy client itself imports:
# user32.dll (MessageBoxA when the profiler fails to start, TracyProfiler.cpp) and
# secur32.dll (Tracy's CMake links TracyClient to it).
#
# ASAN=ON (the memory preset) also allows the runtime of AddressSanitizer.

include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/fault.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../options/address-sanitizer.cmake")

# api-ms-win-core-synch-l1-2-0.dll is kernel32's WaitOnAddress/WakeByAddress* API set, not UI: the C++ library waits by it.
# api-ms-win-crt-<part>-l1-1-0.dll are the C functions of Windows itself (ucrtbase.dll). That the simulation takes no sine and
# no power from there: cmake/engine/gates/libm.cmake.
set(_allowed_dlls kernel32.dll advapi32.dll ole32.dll shell32.dll shlwapi.dll ws2_32.dll dbghelp.dll
  api-ms-win-core-synch-l1-2-0.dll)
if(TRACY)
  list(APPEND _allowed_dlls user32.dll secur32.dll)
endif()
if(ASAN)
  scfa_windows_asan_dll_name(_asan_dll)
  list(APPEND _allowed_dlls "${_asan_dll}")
endif()
set(_allowed_ole32 CoInitialize CoInitializeEx CoUninitialize)

execute_process(
  COMMAND "${READOBJ}" --coff-imports "${EXE}"
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _err
  RESULT_VARIABLE _rc)
if(NOT _rc EQUAL 0)
  message(FATAL_ERROR "headless imports: ${READOBJ} failed on ${EXE}: ${_err}")
endif()

string(REPLACE ";" "," _out "${_out}")
string(REPLACE "\n" ";" _lines "${_out}")
set(_dll "")
set(_bad "")
foreach(_line IN LISTS _lines)
  if(_line MATCHES "^ *Name: (.+)$")
    string(TOLOWER "${CMAKE_MATCH_1}" _dll)
    if(NOT _dll IN_LIST _allowed_dlls AND NOT _dll MATCHES "^api-ms-win-crt-[a-z]+-l1-1-0[.]dll$")
      list(APPEND _bad "${_dll}")
    endif()
  elseif(_dll STREQUAL "ole32.dll" AND _line MATCHES "^ *Symbol: ([A-Za-z0-9_]+)")
    if(NOT CMAKE_MATCH_1 IN_LIST _allowed_ole32)
      list(APPEND _bad "ole32.dll!${CMAKE_MATCH_1}")
    endif()
  endif()
endforeach()

if(_bad)
  list(REMOVE_DUPLICATES _bad)
  list(JOIN _bad " " _bad_text)
  scfa_fault(option-effect FOUND "headless imports ${_bad_text}"
    NEEDED "a simulation image that uses no UI, graphics or audio code"
    NEXT "Find the caller in the objects with llvm-readobj --coff-imports and apply the split in src/sim_sources.cmake")
endif()
