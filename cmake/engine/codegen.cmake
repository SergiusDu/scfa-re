# What every library and program of the engine takes, each static library under cmake/deps too (zlib and the image codecs
# get the same rules, so that no object differs by accident): the rows of cmake/settings that are FOR engine and FOR
# programs. The engine's own sources take those FOR own as well.
#
# The MSVC build of the shipped game gets its results with /fp:precise, /arch:SSE2 on x86 and the x87 helpers in
# src/legacy/math. clang has to be held to the same code, which cmake/settings/exact.cmake does:
#
#  - /fp:precise without contraction. clang's precise model contracts a*b+c into FMA where the target has it; MSVC's
#    /fp:precise never does.
#
#  - Math library calls stay calls. With the functions recognised as builtins, LLVM folds them on constant arguments with
#    the compiler's own libm, rewrites pow(x, 2.0) to x*x and pow(2.0, x) to exp2, and - because it then treats them as not
#    reading memory - may move them across the _controlfp calls that set the precision. The game's results come from the
#    x87 bodies of the original's CRT at 24 bits (pow(21.4163856f, 2) is not x*x there), so the transcendental functions
#    are not builtins. Exact functions (fabs, floor, ceil, trunc, fmod, ldexp, ...) are unaffected and keep their builtins.
#
#  - x86: sqrt is a CRT call as well, the clang counterpart of platform/X87SqrtCall.h's `#pragma function(sqrt)`. These
#    options are what hold it: with them, clang reports that pragma as ignored (-Wignored-pragma-intrinsic). Under the
#    sim's _PC_24 control word the CRT's fsqrt rounds to 24 bits where an inlined sqrtsd would not. x64 keeps sqrt inline:
#    MSVC x64 inlines sqrtsd too.
#
#  - Undefined behaviour MSVC does not exploit stays unexploited: no type-based alias analysis, wrapping signed overflow,
#    null checks kept, no forward-progress assumption for loops, and no "unreachable" after a missing return. A float
#    outside the range of its integer gives the nearest integer and NaN gives 0, on every system. MSVC's code gives
#    0x80000000 there: https://github.com/Draiget/scfa-re/issues/958 is about the places where that matters.

include("${CMAKE_CURRENT_LIST_DIR}/../base/marks/target.cmake")
add_library(scfa_codegen INTERFACE)

# Sets <out> to what is compiled in the source folder <dir> and those below it, without the code of other projects.
function(_scfa_own_targets out dir)
  get_property(all DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
  set(own "")
  foreach(target IN LISTS all)
    get_target_property(type ${target} TYPE)
    if(type MATCHES "^(EXECUTABLE|(STATIC|SHARED|MODULE|OBJECT)_LIBRARY)$")
      list(APPEND own ${target})
    endif()
  endforeach()
  get_property(folders DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
  foreach(folder IN LISTS folders)
    foreach(others "${PROJECT_SOURCE_DIR}/cmake/deps" "${PROJECT_SOURCE_DIR}/dependencies" "${SCFA_DEPENDENCIES_DIR}")
      cmake_path(IS_PREFIX others "${folder}" NORMALIZE is_theirs)
      if(is_theirs)
        break()
      endif()
    endforeach()
    if(NOT is_theirs)
      _scfa_own_targets(below "${folder}")
      list(APPEND own ${below})
    endif()
  endforeach()
  set(${out} "${own}" PARENT_SCOPE)
endfunction()

# Lets a warning of the compiler or the linker stop the build of each target of ours: the rows BY a property.
function(_scfa_warnings_stop)
  scfa_settings_with(rows compile "${SCFA_SWITCHES_ON}" ours)
  scfa_settings_with(link_rows link "${SCFA_SWITCHES_ON}" programs)
  foreach(row IN LISTS rows link_rows)
    get_property(by GLOBAL PROPERTY "SCFA_SETTING_${row}_BY")
    if(by)
      set_property(TARGET ${ARGN} PROPERTY ${by} ON)
    endif()
  endforeach()
endfunction()

# Makes scfa_test_options: what each source of ours is compiled with, for a test that links nothing of the engine. Windows
# has scfa_sim_settings for it (src/CMakeLists.txt), as exceptions are asked for there.
#
# And scfa_crash_stack, the objects by which such a test names the function that a fault stopped, as the engine does by
# itself (src/platform/posix/FatalSignals.h). Without them ctest says SegFault and nothing else.
function(scfa_add_test_options)
  add_library(scfa_test_options INTERFACE)
  scfa_options_for(options compile ours)
  target_compile_options(scfa_test_options INTERFACE ${options})
  target_link_libraries(scfa_test_options INTERFACE scfa_codegen)
  scfa_target(scfa_crash_stack KIND OBJECT FOR "names the function in which a test without the engine stopped"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/posix/Backtrace.cpp" "${PROJECT_SOURCE_DIR}/src/platform/posix/FatalSignals.cpp"
      "${PROJECT_SOURCE_DIR}/src/platform/posix/FunctionName.cpp"
    EXCLUDE_FROM_ALL)
  target_include_directories(scfa_crash_stack PRIVATE "${PROJECT_SOURCE_DIR}/src")
  target_link_libraries(scfa_crash_stack PRIVATE scfa_test_options PUBLIC ${CMAKE_DL_LIBS}) # dladdr
endfunction()

# The same on Windows: scfa_fault_stack for every test, and scfa_stack, which the engine has in it, for those without it.
function(scfa_add_fault_stack)
  scfa_target(scfa_stack KIND OBJECT FOR "walks a stack and finds the names in it"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/windows/Stack.cpp" EXCLUDE_FROM_ALL)
  scfa_target(scfa_fault_stack KIND OBJECT FOR "names the function in which a test stopped"
    SOURCES "${PROJECT_SOURCE_DIR}/src/platform/windows/FaultStack.cpp" EXCLUDE_FROM_ALL)
  foreach(target IN ITEMS scfa_stack scfa_fault_stack)
    target_link_libraries(${target} PRIVATE scfa_sim_settings PUBLIC dbghelp)
  endforeach()
endfunction()

# Every build of a program or library of ours first looks whether the commands have the options of cmake/settings, on
# whatever way they were set. For the project's last line, when all of them are there.
function(scfa_check_settings)
  list(JOIN SCFA_SETTINGS_PLACE "+" place)
  list(JOIN SCFA_SWITCHES_ON "+" on)
  include("${PROJECT_SOURCE_DIR}/cmake/base/rows/settings.cmake")
  scfa_command_settings(files "${PROJECT_SOURCE_DIR}")
  set(stamp "${PROJECT_BINARY_DIR}/settings-checked.stamp")
  add_custom_command(OUTPUT "${stamp}"
    COMMAND "${CMAKE_COMMAND}" "-DBUILD=${PROJECT_BINARY_DIR}" "-DPLACE=${place}" "-DON=${on}"
            "-DPROFILE=${SCFA_PGO_PROFILE_USED}" "-DPROFILE_NAMES=${SCFA_PGO_NAMES_USED}" "-DSOURCE=${PROJECT_SOURCE_DIR}"
            -P "${PROJECT_SOURCE_DIR}/cmake/options/check-settings.cmake"
    COMMAND "${CMAKE_COMMAND}" -E touch "${stamp}"
    DEPENDS "${PROJECT_SOURCE_DIR}/cmake/options/check-settings.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/settings.cmake"
            "${PROJECT_SOURCE_DIR}/cmake/options/row-fields.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/check-rows.cmake"
            "${PROJECT_SOURCE_DIR}/cmake/options/expression-rows.cmake" "${PROJECT_SOURCE_DIR}/cmake/options/unknown-arguments.cmake"
            # the commands that compile, and those that link: a change of an option of the linker is in the second file alone
            ${files} "${PROJECT_BINARY_DIR}/compile_commands.json" "${PROJECT_BINARY_DIR}/build.ninja"
    COMMENT "Checking the settings of the engine"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" VERBATIM)
  add_custom_target(engine_check DEPENDS "${stamp}")
  _scfa_own_targets(targets "${PROJECT_SOURCE_DIR}")
  _scfa_warnings_stop(${targets})
  foreach(target IN LISTS targets)
    add_dependencies(${target} engine_check)
  endforeach()
endfunction()
add_library(scfa::codegen ALIAS scfa_codegen)

scfa_options_for(_scfa_options compile engine)
target_compile_options(scfa_codegen INTERFACE ${_scfa_options})

if(SCFA_PLATFORM_POSIX)
  # What a C++ command gets from the toolchain, the directory's own options and this file, in order, one option a line:
  # codegen-CXX.txt.
  # - Read by: cmake/engine/gates/check-x87-commands.cmake, which allows the software x87 these and the options of
  #   cmake/engine/x87-codegen.cmake only.
  # - Not for a multi-configuration generator: the file would differ between its configurations.
  get_property(_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  if(NOT _multi_config)
    scfa_of_every_target(_everywhere COMPILE_OPTIONS)
    get_target_property(_options scfa_codegen INTERFACE_COMPILE_OPTIONS)
    string(TOUPPER "${CMAKE_BUILD_TYPE}" _config)
    separate_arguments(_flags NATIVE_COMMAND "${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${_config}}")
    file(GENERATE OUTPUT "${PROJECT_BINARY_DIR}/codegen-$<COMPILE_LANGUAGE>.txt"
         CONTENT "$<$<COMPILE_LANGUAGE:CXX>:$<JOIN:${_flags};${_everywhere};${_options},\n>>\n")
  endif()
endif()

scfa_options_for(_scfa_options link programs)
target_link_options(scfa_codegen INTERFACE ${_scfa_options})
