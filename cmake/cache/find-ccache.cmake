# Which ccache the builds of this checkout use, or why they do without one: for cmake/options/compile/compiler-cache.cmake, and for
# `scfa health`, which has no project and gives the same reasons.


include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/versions.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/write.cmake")
scfa_tool_of(SCFA_CCACHE_OLDEST ALL ccache RELEASE)

# Runs ccache with these arguments, for the function below, and sets _answer to what it prints. When that fails, what it
# said is the reason.
macro(_scfa_ask_ccache)
  execute_process(COMMAND "${_ccache}" ${ARGN} RESULT_VARIABLE _status OUTPUT_VARIABLE _answer ERROR_VARIABLE _said)
  if(NOT _status EQUAL 0)
    string(REGEX REPLACE "^ccache: error: |\n.*" "" _said "${_said}")
    if(_said STREQUAL "")
      set(_said "${_status}")
    endif()
    set(${why} "ccache fails: ${_said}" PARENT_SCOPE)
    set(SCFA_CCACHE_FAILED ON CACHE INTERNAL "ccache was there and failed in the last configure")
    return()
  endif()
endmacro()

# scfa_find_ccache(<ccache> <why> [<compiler> <folder> [<setting>=<value>...]])
#   Sets <ccache> to the program, or to "" and <why> to the reason. A program that <ccache> names already stays, when it
#   is still there. With a compiler, an empty source in <folder> is compiled through it twice: only that shows that
#   its cache stores, and then gives back.
function(scfa_find_ccache out why)
  # cmake/launch/configured.cmake runs CMake again while it is ON: a full disk or a lock passes.
  set(SCFA_CCACHE_FAILED OFF CACHE INTERNAL "ccache was there and failed in the last configure")
  set(_ccache "${${out}}")
  set(${out} "" PARENT_SCOPE)
  if(NOT CMAKE_HOST_WIN32 AND CMAKE_CURRENT_FUNCTION_LIST_DIR MATCHES ":") # ccache divides its lists there
    set(${why} "the path of this checkout holds a colon" PARENT_SCOPE)
    return()
  endif()
  if(NOT EXISTS "${_ccache}")
    unset(_ccache)
    find_program(_ccache ccache NO_CACHE OPTIONAL)
  endif()
  if(NOT _ccache)
    set(${why} "ccache is not installed" PARENT_SCOPE)
    return()
  endif()
  _scfa_ask_ccache(--version)
  string(REGEX MATCH "[0-9.]+" _version "${_answer}")
  if(_version VERSION_LESS SCFA_CCACHE_OLDEST) # also when it says none
    set(${why} "${_ccache} is not ccache ${SCFA_CCACHE_OLDEST} or newer" PARENT_SCOPE)
    return()
  endif()
  _scfa_ask_ccache(--get-config disable)
  if(_answer MATCHES "true")
    set(${why} "ccache is switched off in its configuration" PARENT_SCOPE)
    return()
  endif()
  if(ARGC GREATER 2)
    set(_settings ${ARGN})
    list(REMOVE_AT _settings 0 1)
    set(_source "${ARGV3}/scfa-ccache")
    file(CONFIGURE OUTPUT "${_source}.cpp" CONTENT "")
    # The compiler with the words that stand with it in every compile of the build: those of its toolchain, its target, and
    # the one that keeps a configuration file of this computer out, which could stop the probe and no other compile.
    set(_driver "")
    if(DEFINED CMAKE_CXX_COMPILER_ARG1)
      separate_arguments(_driver NATIVE_COMMAND "${CMAKE_CXX_COMPILER_ARG1}")
    endif()
    if(CMAKE_CXX_COMPILER_TARGET)
      list(APPEND _driver "--target=${CMAKE_CXX_COMPILER_TARGET}")
    endif()
    set(_every_option "")
    if(COMMAND scfa_of_every_target)
      scfa_of_every_target(_every_option COMPILE_OPTIONS)
    endif()
    if(_every_option MATCHES "--no-default-config" AND NOT "--no-default-config" IN_LIST _driver)
      list(APPEND _driver --no-default-config)
    endif()
    set(_probe "${ARGV2}" ${_driver} -c "${_source}.cpp" -o "${_source}.o")
    # Nothing before the compiler, as a developer's own settings may have it; and it writes, also what it has already.
    _scfa_ask_ccache(${_settings} prefix_command= prefix_command_cpp= recache=true ${_probe})
    # The status above is the compiler's also when ccache let the compile go past it, as it does for a file of
    # extra_files_to_hash that it cannot read. So the same compile has to come from what the first one stored. The answer
    # stands in a log of its own: the counters of the cache are those of every build of this user.
    scfa_write("${_source}.log" CONTENT "" WHY "the log holds only the answer to the next command")
    _scfa_ask_ccache(${_settings} prefix_command= prefix_command_cpp= "stats_log=${_source}.log" ${_probe})
    set(_answer "")
    if(EXISTS "${_source}.log")
      file(READ "${_source}.log" _answer)
    endif()
    if(NOT _answer MATCHES "(direct|preprocessed)_cache_hit")
      string(REGEX REPLACE "#[^\n]*\n" "" _answer "${_answer}")
      string(REGEX REPLACE "\n+" " " _answer "${_answer}")
      string(STRIP "${_answer}" _answer)
      set(${why} "ccache does not give back what it has just stored: ${_answer}" PARENT_SCOPE)
      return()
    endif()
  endif()
  set(${out} "${_ccache}" PARENT_SCOPE)
  set(${why} "" PARENT_SCOPE)
endfunction()
