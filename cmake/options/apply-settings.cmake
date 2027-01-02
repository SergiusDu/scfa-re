# Gives this build the options of cmake/settings that follow from its system, its processor and what it is for. Which
# option that is stands in cmake/settings alone; people and presets choose
#
#   SCFA_MODE=<value>                  what the build is for: cmake/settings/modes.cmake
#   SCFA_PROCESSOR=<row>               cmake/settings/processors.cmake; the default starts everywhere
#   a switch of modes.cmake, as SCFA_THINLTO=OFF, against what the mode says
#   SCFA_PGO_PROFILE=<file.profdata>   a profile of your own instead of the stored one
#
# Include this before the first target.
include("${CMAKE_CURRENT_LIST_DIR}/settings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/pgo-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/compare-apple-processors.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/switches-that-fit.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/toolchains/compiler-without-option-files.cmake")

if(CMAKE_GENERATOR MATCHES "Ninja") # the compiler was looked at by the toolchain file
  scfa_ninja_too_old(_scfa_wrong "${CMAKE_MAKE_PROGRAM}" "`scfa health` names the command")
  if(_scfa_wrong)
    message(FATAL_ERROR "The build needs ${_scfa_wrong}")
  endif()
endif()

# ---- The system, its processor and the compiler ----

set(SCFA_SETTINGS_SYSTEM "")
foreach(_system IN LISTS SCFA_SYSTEMS)
  if(SCFA_PLATFORM_${_system})
    set(SCFA_SETTINGS_SYSTEM ${_system})
  endif()
endforeach()
set(SCFA_SETTINGS_ARCHITECTURE "")
foreach(_architecture IN LISTS SCFA_ARCHITECTURES)
  if(SCFA_ARCH_${_architecture})
    set(SCFA_SETTINGS_ARCHITECTURE ${_architecture})
  endif()
endforeach()
scfa_support_of(_scfa_state _scfa_reason "${SCFA_SETTINGS_SYSTEM}" "${SCFA_SETTINGS_ARCHITECTURE}")
if(_scfa_state STREQUAL "not built")
  message(FATAL_ERROR "There is no build for ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR}: ${_scfa_reason} "
    "(cmake/settings/support.cmake).")
endif()
if(SCFA_PLATFORM_ANDROID)
  set(SCFA_SETTINGS_COMPILER NDK)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set(SCFA_SETTINGS_COMPILER CLANG)
endif()
get_property(_scfa_compilers GLOBAL PROPERTY "SCFA_SUPPORT_${SCFA_SETTINGS_SYSTEM}_${SCFA_SETTINGS_ARCHITECTURE}")
if(NOT SCFA_SETTINGS_COMPILER IN_LIST _scfa_compilers)
  message(FATAL_ERROR "${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE} is built with ${_scfa_compilers}, and this is "
    "${CMAKE_CXX_COMPILER_ID} (${CMAKE_CXX_COMPILER}). Take one of the presets; `scfa fetch` brings the compiler.")
endif()

# ---- The switches: cmake/options/choices-of-this-build.cmake ----

get_property(_scfa_switches GLOBAL PROPERTY SCFA_SWITCHES)

# Compiles one product and sum for the processor <name>, with the words of <instead> replaced. Sets <out> to `unknown`
# when the compiler does not know the processor, to `fused` when it makes one operation of the two, else to `apart`.
function(_scfa_try_processor out name)
  set(source "${PROJECT_BINARY_DIR}/settings/Fused.cpp")
  if(NOT EXISTS "${source}")
    file(WRITE "${source}" "extern \"C\" float Fused(float a, float b, float c) { return a * b + c; }\n")
  endif()
  scfa_processor_options(options ${SCFA_SETTINGS_SYSTEM} "${name}")
  foreach(row IN ITEMS optimize floating-point no-contraction)
    scfa_place(place ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE} "${name}" ${SCFA_SETTINGS_COMPILER} ${SCFA_MODE_USED})
    scfa_setting_options(more ${row} "${place}")
    list(APPEND options ${more})
  endforeach()
  if(ARGN)
    string(REPLACE ${ARGN} options "${options}")
  endif()
  scfa_take_compiler_option()
  set(target "")
  if(CMAKE_CXX_COMPILER_TARGET)
    set(target "--target=${CMAKE_CXX_COMPILER_TARGET}")
  endif()
  execute_process(COMMAND "${CMAKE_CXX_COMPILER}" ${SCFA_COMPILER_OPTION} ${target} ${options} -S -o - "${source}"
    RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_VARIABLE said)
  if(NOT status EQUAL 0)
    if(said MATCHES "(unknown|unsupported|invalid)[^\n]*(cpu|CPU|arch)")
      set(${out} unknown PARENT_SCOPE)
      return()
    endif()
    message(FATAL_ERROR "The compiler does not compile one line for ${name}:\n${said}")
  endif()
  if(text MATCHES "[ \t](fn?m(add|sub)|fml[as]|vfn?m(add|sub))")
    set(${out} fused PARENT_SCOPE)
  elseif(text MATCHES "mul")
    set(${out} apart PARENT_SCOPE)
  else()
    message(FATAL_ERROR "No product is in what the compiler made for ${name}:\n${text}")
  endif()
endfunction()

# Plants the fault that the trial of a processor looks for: it has to see it where the processor has such an operation.
function(_scfa_see_a_fused_operation)
  if(SCFA_ARCH_ARM64 OR SCFA_PROCESSOR_USED STREQUAL "x86-64-v3")
    _scfa_try_processor(operation "${SCFA_PROCESSOR_USED}" "contract=off" "contract=fast")
    if(NOT operation STREQUAL "fused")
      scfa_fault(option-effect FOUND "cmake/options/apply-settings.cmake no longer sees a fused operation of this compiler"
        NEEDED "a fused operation of this compiler to be seen" NEXT "Correct _scfa_try_processor, in cmake/options/apply-settings.cmake")
    endif()
  endif()
endfunction()

scfa_processors(_scfa_rows ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE})
list(GET _scfa_rows 0 _scfa_floor)
set(SCFA_PROCESSOR_USED "${SCFA_PROCESSOR}")
if(SCFA_PROCESSOR_USED STREQUAL "")
  set(SCFA_PROCESSOR_USED "${_scfa_floor}")
elseif(NOT SCFA_PROCESSOR_USED IN_LIST _scfa_rows)
  list(JOIN _scfa_rows ", " _scfa_rows)
  message(FATAL_ERROR "SCFA_PROCESSOR is ${SCFA_PROCESSOR}, and ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE} has "
    "${_scfa_rows} (cmake/settings/processors.cmake).")
endif()
while(TRUE)
  _scfa_try_processor(_scfa_operation "${SCFA_PROCESSOR_USED}")
  if(NOT _scfa_operation STREQUAL "unknown")
    break()
  endif()
  get_property(_scfa_below GLOBAL PROPERTY "SCFA_PROCESSOR_${SCFA_PROCESSOR_USED}_INCLUDES")
  message(STATUS "This compiler does not know ${SCFA_PROCESSOR_USED} yet: the game is built for ${_scfa_below}")
  set(SCFA_PROCESSOR_USED "${_scfa_below}")
endwhile()
# GUARDED(sim-parity): a product and a sum stay two operations, whatever the processor could do.
#   Why, evidence: cmake/settings/exact.cmake, the row no-contraction
#   Guard: here, at each configure; _scfa_see_a_fused_operation plants the fault, so that a compiler with other names is noticed.
if(_scfa_operation STREQUAL "fused")
  message(FATAL_ERROR "For ${SCFA_PROCESSOR_USED} the compiler makes one operation of a product and a sum, in spite of "
    "cmake/settings/exact.cmake. The game would compute other results than everybody else's.")
endif()
if(NOT SCFA_PROCESSOR_USED STREQUAL _scfa_floor)
  message(STATUS "SCFA_PROCESSOR: the game starts only on ${SCFA_PROCESSOR_USED} and newer")
endif()

# ---- The profile ----

set(SCFA_PGO_PROFILE_USED "")
set(_scfa_stored "")
if(SCFA_PGO_PROFILE OR SCFA_PROFILE)
  set(_scfa_stored "${SCFA_PGO_PROFILE}")
  if(NOT _scfa_stored)
    string(REGEX REPLACE "\\..*$" "" _scfa_compiler "${CMAKE_CXX_COMPILER_ID}-${CMAKE_CXX_COMPILER_VERSION}")
    string(TOLOWER "${_scfa_compiler}" _scfa_compiler)
    scfa_processor_profile(_scfa_stored "${SCFA_PROCESSOR_USED}" ${SCFA_SETTINGS_SYSTEM} "${_scfa_compiler}")
  endif()
  if(NOT _scfa_stored)
    message(STATUS "No profile is stored for ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE}: the game is built without")
  elseif(NOT EXISTS "${_scfa_stored}")
    message(FATAL_ERROR "SCFA_PGO_PROFILE: there is no ${_scfa_stored}")
  else()
    # The compiler reads the profile, but nothing tells the build that: a new profile under the same name left every
    # object as it was. Its hash in a definition makes a changed profile rebuild everything; CMake configures again when
    # the file changes.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_scfa_stored}")
    file(MD5 "${_scfa_stored}" _scfa_pgo_profile_md5)
    scfa_every_target(COMPILE_DEFINITIONS SCFA_PGO_PROFILE_ID=${_scfa_pgo_profile_md5})
    # LLVM's tools of the same release as the compiler stand beside it, in Xcode and the NDK too.
    cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH _scfa_llvm_bin)
    find_program(SCFA_LLVM_PROFDATA NAMES llvm-profdata HINTS "${_scfa_llvm_bin}" NO_DEFAULT_PATH REQUIRED)
    scfa_pgo_profile(SCFA_PGO_PROFILE_USED "${_scfa_stored}" "${SCFA_LLVM_PROFDATA}")
  endif()
endif()

set(SCFA_PGO_PROFILE_STORED "${_scfa_stored}" CACHE INTERNAL "The profile that this folder is built with, or nothing")

# ---- The options ----

set(SCFA_SWITCHES_ON "")
foreach(_switch IN LISTS _scfa_switches)
  get_property(_variable GLOBAL PROPERTY "SCFA_SWITCH_${_switch}_VARIABLE")
  if(_variable)
    if(${_variable})
      list(APPEND SCFA_SWITCHES_ON ${_switch})
    endif()
  endif()
endforeach()
if(SCFA_ANDROID_STATIC_EXECUTABLES)
  list(APPEND SCFA_SWITCHES_ON STATIC_LIBC)
endif()
set(_scfa_file "")
if(SCFA_PGO_PROFILE_USED)
  set(_scfa_file "${_scfa_stored}")
endif()
scfa_switches_that_follow(SCFA_SWITCHES_ON "${CMAKE_BUILD_TYPE}" ${SCFA_SETTINGS_SYSTEM} "${_scfa_file}")
include("${CMAKE_CURRENT_LIST_DIR}/option-override.cmake")
scfa_place_with_its_rows(SCFA_SETTINGS_PLACE ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE} ${SCFA_PROCESSOR_USED}
  ${SCFA_SETTINGS_COMPILER} ${SCFA_MODE_USED})

# Sets <out> to the options of <kind> FOR the words behind it, as target_compile_options and target_link_options take them,
# and set_property(SOURCE) for the groups of files. FOR_ANOTHER_BUILD leaves the options as the compiler takes them.
function(scfa_options_for out kind)
  cmake_parse_arguments(PARSE_ARGV 2 s "FOR_ANOTHER_BUILD" "" "")
  scfa_settings_with(rows ${kind} "${SCFA_SWITCHES_ON}" ${s_UNPARSED_ARGUMENTS})
  set(options "")
  foreach(row IN LISTS rows)
    get_property(by GLOBAL PROPERTY "SCFA_SETTING_${row}_BY")
    if(by)
      continue() # scfa_warnings_stop
    endif()
    scfa_setting_options(its ${row} "${SCFA_SETTINGS_PLACE}")
    get_property(languages GLOBAL PROPERTY "SCFA_SETTING_${row}_LANGUAGES")
    list(JOIN languages "," languages)
    foreach(option IN LISTS its)
      scfa_option_has_two_words(two "${option}")
      scfa_fill_option(option "${option}" "${SCFA_PGO_PROFILE_USED}" "${SCFA_PGO_NAMES_USED}" "${PROJECT_SOURCE_DIR}")
      if(s_FOR_ANOTHER_BUILD)
        list(APPEND options "${option}")
        continue()
      endif()
      if(two)
        string(PREPEND option "SHELL:")
      endif()
      if(kind STREQUAL "compile" AND NOT ARGN MATCHES "^(event-tables|effects11)$") # assembler and resource files take none of them
        set(option "$<$<COMPILE_LANGUAGE:${languages}>:${option}>")
      endif()
      list(APPEND options "${option}")
    endforeach()
  endforeach()
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# Applies one group of compile settings to standalone targets.
function(scfa_compile_for scope)
  scfa_options_for(options compile ${scope})
  foreach(target IN LISTS ARGN)
    target_compile_options(${target} PRIVATE ${options})
  endforeach()
endfunction()

# Gives targets of ours that stand without the engine the options for each source of ours.
function(scfa_ours)
  scfa_compile_for(ours ${ARGN})
endfunction()

function(_scfa_prepare_instrumentation)
  if(SCFA_ASAN AND SCFA_PLATFORM_WINDOWS)
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/address-sanitizer.cmake")
    scfa_prepare_windows_address_sanitizer()
  endif()
  if(SCFA_PGO_GENERATE OR SCFA_COVERAGE)
    scfa_every_target(COMPILE_DEFINITIONS SCFA_COVERAGE_PROFILE=1)
  endif()
  if(SCFA_PLATFORM_WINDOWS AND (SCFA_PGO_GENERATE OR SCFA_COVERAGE))
    set(archive "${SCFA_CXX_LIBRARY}/lib/${CMAKE_CXX_COMPILER_TARGET}/libclang_rt.profile.a")
    if(NOT EXISTS "${archive}")
      scfa_fault(compiler-not-pinned FOUND "the Windows target resource bundle lacks ${archive}"
        NEEDED "the profiling archive from the pinned LLVM source"
        NEXT "Configure with the project-built Windows resource bundle, or provide the archive in the named bundle")
    endif()
  endif()
endfunction()

function(scfa_apply_compiler_and_linker_settings)
  scfa_look_at_switches()
  _scfa_see_a_fused_operation()
  if(SCFA_PLATFORM_MACOS)
    scfa_processors(_scfa_rows ${SCFA_SETTINGS_SYSTEM} ${SCFA_SETTINGS_ARCHITECTURE})
    scfa_compare_apple_processors("${_scfa_rows}")
  endif()
  # What CMake and the NDK add for a configuration, as -O3 or /O2 for Release: it stands in cmake/settings, fast.cmake and
  # diagnose.cmake.
  foreach(_flags C_FLAGS_RELEASE C_FLAGS_RELWITHDEBINFO C_FLAGS_DEBUG CXX_FLAGS_RELEASE CXX_FLAGS_RELWITHDEBINFO CXX_FLAGS_DEBUG
      OBJC_FLAGS_RELEASE OBJC_FLAGS_RELWITHDEBINFO OBJC_FLAGS_DEBUG OBJCXX_FLAGS_RELEASE OBJCXX_FLAGS_RELWITHDEBINFO OBJCXX_FLAGS_DEBUG)
    set(CMAKE_${_flags} "")
  endforeach()

  scfa_processor_options(_scfa_options ${SCFA_SETTINGS_SYSTEM} "${SCFA_PROCESSOR_USED}")
  foreach(_option IN LISTS _scfa_options)
    scfa_every_target(COMPILE_OPTIONS "$<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:${_option}>")
    scfa_every_target(LINK_OPTIONS "${_option}") # clang tells the linker of ThinLTO too
  endforeach()
  scfa_options_for(_scfa_options compile everything)
  scfa_every_target(COMPILE_OPTIONS ${_scfa_options})
  scfa_options_for(_scfa_options link everything)
  scfa_every_target(LINK_OPTIONS ${_scfa_options})

  _scfa_prepare_instrumentation()
  if(SCFA_THINLTO)
    if(SCFA_SETTINGS_SYSTEM STREQUAL "LINUX") # its system's ar does not read such objects. The other toolchains bring one that does
      cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH _scfa_llvm_bin)
      find_program(SCFA_LLVM_AR NAMES llvm-ar HINTS "${_scfa_llvm_bin}" NO_DEFAULT_PATH REQUIRED)
      find_program(SCFA_LLVM_RANLIB NAMES llvm-ranlib HINTS "${_scfa_llvm_bin}" NO_DEFAULT_PATH REQUIRED)
      set(CMAKE_AR "${SCFA_LLVM_AR}")
      set(CMAKE_RANLIB "${SCFA_LLVM_RANLIB}")
    endif()
    include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../cache/link-cache.cmake")
    if(SCFA_LINKER_CACHE)
      scfa_use_linker_cache()
    endif()
  endif()

  # Whether this compiler and linker take all of them, and whether they do what they are there for.
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/try-settings.cmake")
  set(for_build CMAKE_AR CMAKE_RANLIB CMAKE_C_LINKER_LAUNCHER CMAKE_CXX_LINKER_LAUNCHER)
  foreach(language IN ITEMS C CXX OBJC OBJCXX)
    foreach(configuration IN ITEMS RELEASE RELWITHDEBINFO DEBUG)
      list(APPEND for_build "CMAKE_${language}_FLAGS_${configuration}")
    endforeach()
  endforeach()
  return(PROPAGATE ${for_build})
endfunction()
