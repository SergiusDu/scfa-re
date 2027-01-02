# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# Tries the options of cmake/settings with the compiler and the linker of this build, once for each set of them:
#   1. Each option is accepted, without a warning. A compiler that does not know one mostly goes on without it.
#   2. In an optimized game they have the effect that they are there for: a virtual call with one target becomes a direct
#      one, across files, and what nobody calls is not in the program. An option can be accepted and do nothing, for
#      example when another one that it needs is missing.
#   3. A warning stops the build where it has to: try-warnings.cmake.
#   4. A file of options that lies on this computer reaches no compile and no link: the trial has one that would stop both.
#   5. In an optimized game the static initializers run in the order of the link, which the registrations of the engine
#      rely on: https://github.com/Draiget/scfa-re/blob/master/cmake/programs/client.cmake
#   6. No virtual call into the C++ library becomes a direct one: its other classes lie where the linker does not look:
#      try-class-of-the-library.cmake.
#   7. Where the library comes with bitcode, a function of its own files is inlined: try-function-in-the-cxx-library.cmake.
# The small files of cmake/options/try become libraries, which are only looked at, so it works for a phone too. Then an option is
# left out on purpose, and the effect has to be gone, and two files are linked the other way round, and the order has to
# turn: else the look itself would see nothing.
#
# GUARDED(speed): the two looks. Everything is in the build folder, and takes about a second.
#   Why: nobody sees that an option does nothing. The game runs as before and is only slower.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/EffectRules.cpp
#   To change it: a new effect needs a text of its own in cmake/options/try, and an option without which that is another one.
#
# After cmake/options/apply-settings.cmake, which knows the place and the switches of this build.

include("${CMAKE_CURRENT_LIST_DIR}/../base/tools/start-order.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/toolchains/compiler-without-option-files.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/try-warnings.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/try-file-of-this-computer.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/try-class-of-the-library.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/try-function-in-the-cxx-library.cmake")

set(_scfa_try_folder "${PROJECT_BINARY_DIR}/settings/try")
set(_scfa_try_for everything engine own interpreter programs)
set(_scfa_try_whole_program thinlto direct-calls library-classes-stay-open split-units) # the rows that leave code for the linker to compile

# Sets <out> to the options of <kind> for <language>, without the rows <ARGN>.
function(_scfa_try_options out kind language)
  set(options "")
  foreach(for IN LISTS _scfa_try_for)
    if(NOT for IN_LIST SCFA_${kind}_FOR)
      continue()
    endif()
    scfa_settings_with(rows ${kind} "${SCFA_SWITCHES_ON}" ${for})
    foreach(row IN LISTS rows)
      get_property(languages GLOBAL PROPERTY "SCFA_SETTING_${row}_LANGUAGES")
      if(row IN_LIST ARGN OR (kind STREQUAL "compile" AND NOT language IN_LIST languages))
        continue()
      endif()
      scfa_setting_options(its ${row} "${SCFA_SETTINGS_PLACE}")
      foreach(option IN LISTS its)
        scfa_option_has_two_words(two "${option}")
        scfa_fill_option(option "${option}" "${SCFA_PGO_PROFILE_USED}" "${PROJECT_BINARY_DIR}/${SCFA_PGO_NAMES_USED}"
          "${PROJECT_SOURCE_DIR}") # the trial runs in another folder than the build
        if(option MATCHES "^-include ") # a header of ours, which every source tries
          continue()
        endif()
        if(two)
          string(REGEX REPLACE "^([^ ]+) " "\\1;" option "${option}")
        endif()
        list(APPEND options "${option}")
      endforeach()
    endforeach()
  endforeach()
  set(${out} "${options}" PARENT_SCOPE)
endfunction()

# Sets <out> to the command that compiles <source> of cmake/options/try into <object>, without the rows <ARGN>.
function(_scfa_try_compile out source object)
  scfa_take_compiler_option()
  set(language CXX)
  set(standard -std=c++23)
  set(own -fno-rtti) # without it the library needs that of the compiler
  if(source MATCHES "[.]c$")
    set(language C)
    set(standard -std=c17)
    set(own "")
  endif()
  set(to -c -o "${_scfa_try_folder}/${object}")
  separate_arguments(flags NATIVE_COMMAND "${CMAKE_${language}_COMPILER_ARG1} ${CMAKE_${language}_FLAGS}")
  list(APPEND flags "--config-user-dir=${_scfa_try_folder}/of-this-computer")
  _scfa_try_options(options compile ${language} ${ARGN})
  scfa_processor_options(processor ${SCFA_SETTINGS_SYSTEM} "${SCFA_PROCESSOR_USED}")
  set(${out} "${CMAKE_${language}_COMPILER}" ${SCFA_COMPILER_OPTION} ${_scfa_try_target} ${flags} ${standard} ${processor} ${options} ${own}
    "-I${PROJECT_SOURCE_DIR}/src" ${to} -- "${PROJECT_SOURCE_DIR}/cmake/options/try/${source}" PARENT_SCOPE)
endfunction()

# Sets <out> to the command that links the objects <ARGN> of cmake/options/try into <library>, without the row <without>. A name
# without .dll is that of a program, for Apple's linker.
function(_scfa_try_link out library without)
  scfa_take_compiler_option()
  _scfa_try_options(options link CXX ${without})
  list(TRANSFORM ARGN PREPEND "${_scfa_try_folder}/")
  separate_arguments(flags NATIVE_COMMAND "${CMAKE_CXX_COMPILER_ARG1} ${CMAKE_CXX_FLAGS} ${CMAKE_SHARED_LINKER_FLAGS}")
  list(APPEND flags "--config-user-dir=${_scfa_try_folder}/of-this-computer")
  set(alone -nostdlib)
  if(APPLE) # its linker makes nothing without the library of the system
    set(alone "")
  elseif(ANDROID AND (SCFA_PGO_GENERATE OR SCFA_COVERAGE OR SCFA_TSAN)) # their runtime asks for it, and a name that is missing stops
    set(alone "")
  endif()
  if(SCFA_PLATFORM_WINDOWS)
    if(SCFA_PGO_GENERATE OR SCFA_COVERAGE OR SCFA_ASAN)
      set(alone "--sysroot=${CMAKE_SYSROOT}")
    else()
      list(APPEND alone -Wl,--entry=)
    endif()
  endif()
  set(shared -shared)
  if(NOT library MATCHES "[.]dll$")
    set(shared "")
  endif()
  set(${out} "${CMAKE_CXX_COMPILER}" ${SCFA_COMPILER_OPTION} ${_scfa_try_target} ${flags} ${shared} ${alone} ${options} ${ARGN}
    -o "${_scfa_try_folder}/${library}" PARENT_SCOPE)
endfunction()

# Runs the commands in the variables <ARGN> at the same time. Sets <out> to what the failed ones said, "" when none did.
function(_scfa_try_run out)
  set(commands "")
  foreach(name IN LISTS ARGN)
    list(APPEND commands COMMAND ${${name}})
  endforeach()
  execute_process(${commands} WORKING_DIRECTORY "${_scfa_try_folder}" RESULTS_VARIABLE results
    OUTPUT_VARIABLE said ERROR_VARIABLE said)
  set(wrong "")
  foreach(result IN LISTS results)
    if(NOT result STREQUAL "0")
      set(wrong "${said}\n(${result})")
    endif()
  endforeach()
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# Ends configure for the options of <kind>, about which the compiler or the linker <said> something: names the row without
# which it is content.
function(_scfa_try_blame kind said)
  foreach(for IN LISTS _scfa_try_for)
    if(NOT for IN_LIST SCFA_${kind}_FOR)
      continue()
    endif()
    scfa_settings_with(rows ${kind} "${SCFA_SWITCHES_ON}" ${for})
    foreach(row IN LISTS rows)
      if(kind STREQUAL "compile")
        _scfa_try_compile(cxx Call.cpp blame.obj ${row})
        _scfa_try_compile(c Library.c blame-c.obj ${row})
        _scfa_try_run(wrong cxx c)
      else()
        _scfa_try_link(link blame.dll ${row} Call.obj Square.obj Library.obj)
        _scfa_try_run(wrong link)
      endif()
      if(wrong STREQUAL "")
        scfa_glob_pattern(pattern "${PROJECT_SOURCE_DIR}/cmake/settings")
        file(GLOB files RELATIVE "${PROJECT_SOURCE_DIR}" "${pattern}/*.cmake")
        foreach(file IN LISTS files)
          file(STRINGS "${PROJECT_SOURCE_DIR}/${file}" found REGEX "^scfa_setting\\(${row} ")
          if(found)
            message(FATAL_ERROR "${file}: the row ${row} does not fit this ${CMAKE_CXX_COMPILER_ID} "
              "${CMAKE_CXX_COMPILER_VERSION}. What it says about it:\n${said}")
          endif()
        endforeach()
      endif()
    endforeach()
  endforeach()
  message(FATAL_ERROR "More than one row of cmake/settings does not fit this ${CMAKE_CXX_COMPILER_ID} "
    "${CMAKE_CXX_COMPILER_VERSION}. What it says about them:\n${said}")
endfunction()

# Sets <out> to what the code of cmake/options/try became in <library>: some of direct, indirect and unused.
function(_scfa_try_look out library)
  file(STRINGS "${_scfa_try_folder}/${library}" texts REGEX "scfa-try: ")
  list(TRANSFORM texts REPLACE "^.*scfa-try: ([a-z]+).*$" "\\1")
  list(REMOVE_DUPLICATES texts)
  list(SORT texts)
  set(${out} "${texts}" PARENT_SCOPE)
endfunction()

function(_scfa_try_settings)
  scfa_library_has_the_processor_of_the_game("${SCFA_PROCESSOR_USED}")
  _scfa_try_compile(call Call.cpp Call.obj)
  _scfa_try_compile(square Square.cpp Square.obj)
  _scfa_try_compile(library_class class-of-the-library.cpp class-of-the-library.obj)
  # A library of others, as it comes from its own build: not for the linker to optimize.
  _scfa_try_compile(library Library.c Library.obj ${_scfa_try_whole_program})
  _scfa_try_link(link all.dll "" Call.obj Square.obj class-of-the-library.obj Library.obj)
  file(SHA256 "${CMAKE_CURRENT_FUNCTION_LIST_FILE}" script)
  scfa_glob_pattern(pattern "${PROJECT_SOURCE_DIR}")
  file(GLOB files "${pattern}/cmake/options/try/*")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${files})
  # An edit there asks for another trial, also in a folder that was configured before.
  foreach(file IN LISTS files ITEMS "${PROJECT_SOURCE_DIR}/cmake/base/tools/start-order.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/try-warnings.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/try-file-of-this-computer.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/try-class-of-the-library.cmake"
      "${PROJECT_SOURCE_DIR}/cmake/options/try-function-in-the-cxx-library.cmake")
    file(SHA256 "${file}" digest)
    string(APPEND script ",${digest}")
  endforeach()
  string(SHA256 key "${script};${CMAKE_CXX_COMPILER_VERSION};${call};${square};${library_class};${library};${link};${SCFA_SWITCHES_ON}")
  if(DEFINED SCFA_SETTINGS_TRIED AND key STREQUAL SCFA_SETTINGS_TRIED)
    return()
  endif()
  file(REMOVE_RECURSE "${_scfa_try_folder}")
  file(MAKE_DIRECTORY "${_scfa_try_folder}")
  scfa_try_file_of_this_computer()

  # Library.c also with every option of C, only to see whether they are accepted.
  _scfa_try_compile(c Library.c c.obj)
  set(whole OFF)
  set(joined "")
  if("OPTIMIZED" IN_LIST SCFA_SWITCHES_ON AND "THINLTO" IN_LIST SCFA_SWITCHES_ON AND "VTABLES" IN_LIST SCFA_SWITCHES_ON)
    set(whole ON)
    _scfa_try_compile(call_without Call.cpp Call-without.obj direct-calls)
    _scfa_try_compile(square_without Square.cpp Square-without.obj direct-calls)
    _scfa_try_compile(first First.cpp First.obj)
    _scfa_try_compile(second Second.cpp Second.obj)
    scfa_setting_options(joined cxx-library-bitcode-link "${SCFA_SETTINGS_PLACE}")
    set(more "")
    if(joined)
      set(more own_function)
      _scfa_try_compile(own_function function-in-the-cxx-library.cpp function-in-the-cxx-library.obj)
      list(INSERT own_function 1 "--sysroot=${CMAKE_SYSROOT}") # the only trial that reads the library's headers
    endif()
    _scfa_try_run(wrong call square library_class library c call_without square_without first second ${more})
  else()
    _scfa_try_run(wrong call square library_class library c)
  endif()
  if(wrong)
    _scfa_try_blame(compile "${wrong}")
  endif()
  if(whole)
    _scfa_try_link(link_without without.dll "" Call-without.obj Square-without.obj Library.obj)
    # Apple's linker drops by itself what nobody calls when one object is bitcode. There the row is asked with machine code alone.
    set(links "")
    set(bitcode Call.obj Square.obj)
    if(APPLE)
      set(bitcode "")
      _scfa_try_link(link_drops_unused drops-unused.dll "" Library.obj)
      set(links link_drops_unused)
    endif()
    _scfa_try_link(link_keeps_unused keeps-unused.dll drop-unused ${bitcode} Library.obj)
    if(SCFA_PLATFORM_WINDOWS)
      list(APPEND link_keeps_unused -Wl,--no-gc-sections)
    endif()
    # A program where Apple's tools read it: they show its initializers in another way than a library's.
    set(ending .dll)
    if(APPLE)
      set(ending "")
    endif()
    _scfa_try_link(link_order "order${ending}" "" First.obj Second.obj)
    _scfa_try_link(link_turned "turned${ending}" "" Second.obj First.obj)
    if(NOT APPLE)
      list(APPEND link_order "-Wl,-Map=${_scfa_try_folder}/order.dll.map")
      list(APPEND link_turned "-Wl,-Map=${_scfa_try_folder}/turned.dll.map")
    endif()
    if(joined)
      _scfa_try_link(link_joined joined.dll "" function-in-the-cxx-library.obj)
      _scfa_try_link(link_apart apart.dll cxx-library-bitcode-link function-in-the-cxx-library.obj)
      set(links link_joined link_apart)
      foreach(name IN LISTS links)
        list(REMOVE_ITEM ${name} -nostdlib -Wl,--entry=) # with the library, and what the library itself needs
        list(INSERT ${name} 1 "--sysroot=${CMAKE_SYSROOT}")
      endforeach()
      if(SCFA_PLATFORM_LINUX AND DEFINED SCFA_CXX_LIBRARY AND COMMAND scfa_cxx_library_triple)
        # Both controls link the bundle itself, by full paths: the library that the row decides about is the one
        # the game links, not an installed LLVM's, whose fat objects (or lack of them) would judge another library.
        set(_scfa_trial_archives "${SCFA_CXX_LIBRARY}/lib/libc++.a" "${SCFA_CXX_LIBRARY}/lib/libc++abi.a"
          "${SCFA_CXX_LIBRARY}/lib/libunwind.a")
        set(_scfa_trial_processor "")
        if(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64" OR CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
          set(_scfa_trial_processor "${CMAKE_SYSTEM_PROCESSOR}")
        endif()
        if(NOT _scfa_trial_processor STREQUAL "")
          scfa_cxx_library_triple(_scfa_trial_triple LINUX "${_scfa_trial_processor}")
          list(APPEND _scfa_trial_archives "${SCFA_CXX_LIBRARY}/lib/${_scfa_trial_triple}/libclang_rt.builtins.a")
        endif()
        foreach(name IN LISTS links)
          list(APPEND ${name} ${_scfa_trial_archives})
        endforeach()
      endif()
    endif()
    _scfa_try_run(wrong link link_without link_keeps_unused link_order link_turned ${links})
  elseif(SCFA_PLATFORM_WINDOWS AND SCFA_COVERAGE)
    _scfa_try_link(link_discards_unused discards-unused.dll "" Call.obj Square.obj class-of-the-library.obj Library.obj)
    list(APPEND link_discards_unused -Wl,--gc-sections)
    _scfa_try_run(wrong link link_discards_unused)
  else()
    _scfa_try_run(wrong link)
  endif()
  if(wrong)
    _scfa_try_blame(link "${wrong}")
  endif()
  if(SCFA_PLATFORM_WINDOWS AND SCFA_ASAN)
    scfa_check_windows_asan_link_order(${link})
  endif()
  if(SCFA_PLATFORM_WINDOWS AND SCFA_COVERAGE)
    _scfa_try_look(kept all.dll)
    _scfa_try_look(discarded discards-unused.dll)
    if(NOT "unused" IN_LIST kept OR "unused" IN_LIST discarded)
      scfa_fault(option-effect FOUND "coverage kept ${kept}; its section collection control kept ${discarded}"
        NEEDED "the uncalled function in the coverage image only"
        NEXT "Check the coverage-link row and the uncalled function in cmake/options/try/Library.c")
    endif()
  endif()

  scfa_try_warnings()
  if(whole)
    _scfa_try_look(found all.dll)
    _scfa_try_look(without without.dll)
    _scfa_try_look(kept_unused keeps-unused.dll)
    scfa_class_of_the_library_stays_open(${found})
    if(joined)
      _scfa_try_look(with_the_row joined.dll)
      _scfa_try_look(without_the_row apart.dll)
      scfa_library_is_a_part_of_the_game("${with_the_row}" "${without_the_row}")
    endif()
    list(REMOVE_ITEM found open)
    set(left_out OFF) # `scfa benchmark` can leave these rows out on one side: then their effect has to go too
    set(other_words OFF) # or give them others: what those do is the question then, and the finished program shows it
    get_property(exchanged GLOBAL PROPERTY SCFA_OPTION_OVERRIDE_SAID)
    foreach(row IN ITEMS direct-calls direct-calls-link)
      scfa_setting_options(its ${row} "${SCFA_SETTINGS_PLACE}")
      if("row|${row}" IN_LIST exchanged AND "${its}" STREQUAL "")
        set(left_out ON)
      elseif("row|${row}" IN_LIST exchanged)
        set(other_words ON)
      endif()
    endforeach()
    if("row|drop-unused" IN_LIST exchanged) # whether it stays is the question then, and the finished program shows it
      list(REMOVE_ITEM found unused)
      list(REMOVE_ITEM without unused)
    endif()
    set(control_call "${found}")
    list(REMOVE_ITEM control_call unused)
    if(APPLE)
      list(PREPEND kept_unused ${control_call}) # the machine code alone has no virtual call
      _scfa_try_look(dropped drops-unused.dll)
      if(dropped AND NOT "row|drop-unused" IN_LIST exchanged)
        scfa_fault(option-effect FOUND "the link of machine code with drop-unused contains ${dropped}"
          NEEDED "a program without what nobody calls" NEXT "Correct the row drop-unused of cmake/settings/fast.cmake for MACOS")
      endif()
    endif()
    if(NOT found STREQUAL "direct" AND NOT left_out AND NOT (other_words AND found STREQUAL "indirect"))
      message(FATAL_ERROR "The options of cmake/settings do not have their effect with ${CMAKE_CXX_COMPILER_ID} "
        "${CMAKE_CXX_COMPILER_VERSION}: a virtual call with one target has to be `direct` across files, and nothing "
        "`unused` may be left, but the program has: ${found}. Compare the rows thinlto, direct-calls, hidden and "
        "drop-unused of cmake/settings with what the compiler's documentation asks for. Call.cpp:\n${call}\n${link}")
    elseif(left_out AND NOT found STREQUAL "indirect")
      scfa_fault(benchmark-question FOUND "the rows of direct calls are left out, and the program still has: ${found}"
        NEEDED "a virtual call that stays one, as nothing asks for another" NEXT "Ask for the rows direct-calls and direct-calls-link together")
    elseif(NOT without STREQUAL "indirect")
      scfa_fault(option-effect FOUND "cmake/options/try no longer shows whether virtual calls become direct ones: without the row direct-calls the program has: ${without}"
        NEEDED "an indirect call without the row direct-calls" NEXT "Correct the probe in cmake/options/try-settings.cmake")
    elseif(NOT "${control_call};unused" STREQUAL kept_unused)
      scfa_fault(option-effect FOUND "the link without drop-unused contains ${kept_unused}"
        NEEDED "the same kind of virtual call and the unused marker in the control image"
        NEXT "Keep an unreachable function in the control link of cmake/options/try-settings.cmake")
    endif()
    foreach(name IN ITEMS order turned)
      set(map "${_scfa_try_folder}/${name}.dll.map")
      if(APPLE)
        set(map "")
      endif()
      scfa_start_order(${name} "${_scfa_try_folder}/${name}${ending}" "${map}")
      list(TRANSFORM ${name} REPLACE "[.]cpp$" "") # Apple's names have it
      scfa_start_order(early "${_scfa_try_folder}/${name}${ending}" "${map}" EARLY)
      list(TRANSFORM early REPLACE "[.]cpp$" "")
      if(map AND NOT early STREQUAL "${${name}}")
        scfa_fault(engine-order FOUND "cmake/base/tools/start-order.cmake does not see the early static initializers of ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} in the order of the link: it reads `${early}`, and `${${name}}` for the ordinary ones. It would stop each game."
          NEEDED "the early static initializers in the order of the link" NEXT "Compare the names of the sections in ${map}")
      endif()
    endforeach()
    if(NOT order STREQUAL "First;Second" OR NOT turned STREQUAL "Second;First")
      message(FATAL_ERROR "With ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} the static initializers do not run "
        "in the order of the link, so the engine would register its types and functions in another order than on other "
        "systems. Linked as First;Second they run as: ${order}. Linked as Second;First: ${turned}. A name of "
        "the library is an object that the linker made of several files. Compare the row split-units of cmake/settings.\n${link_order}")
    endif()
  endif()
  set(SCFA_SETTINGS_TRIED "${key}" CACHE INTERNAL "The options that cmake/options/try-settings.cmake has tried")
endfunction()

set(_scfa_try_target "")
if(CMAKE_CXX_COMPILER_TARGET)
  set(_scfa_try_target "--target=${CMAKE_CXX_COMPILER_TARGET}")
endif()
if(APPLE)
  list(APPEND _scfa_try_target -arch "${CMAKE_OSX_ARCHITECTURES}" -isysroot "${CMAKE_OSX_SYSROOT}"
    "-mmacosx-version-min=${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()
_scfa_try_settings()
