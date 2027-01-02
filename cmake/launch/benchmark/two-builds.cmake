include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The baseline and the candidate of `scfa benchmark`: two builds, made by the build of this checkout, that differ
# in what was asked about and in nothing else.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#how-it-works
include("${CMAKE_CURRENT_LIST_DIR}/frozen-checkout.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/judge-sheet.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/admission-result.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/package-digests.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/configured-products.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../profiles.cmake") # brings the rows of cmake/settings
include("${CMAKE_CURRENT_LIST_DIR}/../../options/option-override.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../change.cmake")

# Sets <out> to the commit that <name> means: a commit, a branch, a tag, #<pull request>, <owner>:<branch> of a fork, or a link to a commit, a branch or a
# pull request on GitHub. What GitHub has is asked for by its commit, as FETCH_HEAD can be of a fetch that somebody else runs.
function(scfa_commit_of_state out name fault programs)
  set(${out} "" PARENT_SCOPE)
  set(${fault} "" PARENT_SCOPE)
  set(starts 0)
  set(url "")
  set(references "") # whole names: git takes `fix` for each branch that ends in /fix
  set(revision "${name}")
  if(name MATCHES "^https://github[.]com/([^/]+/[^/]+)/pull/([0-9]+)")
    set(url "https://github.com/${CMAKE_MATCH_1}.git")
    set(references "refs/pull/${CMAKE_MATCH_2}/head")
  elseif(name MATCHES "^https://github[.]com/([^/]+/[^/]+)/commit/([0-9a-f]+)")
    set(url "https://github.com/${CMAKE_MATCH_1}.git")
    set(revision "${CMAKE_MATCH_2}")
  elseif(name MATCHES "^https://github[.]com/([^/]+/[^/]+)/tree/([^?#]+)")
    set(url "https://github.com/${CMAKE_MATCH_1}.git")
    set(revision "${CMAKE_MATCH_2}")
    string(LENGTH "${revision}" length)
    if(NOT length EQUAL 40 OR NOT revision MATCHES "^[0-9a-f]+$") # GitHub shows the files of a commit there too
      set(references "refs/heads/${revision}" "refs/tags/${revision}")
    endif()
  elseif(name MATCHES "^#([0-9]+)$")
    set(url "https://github.com/Draiget/scfa-re.git")
    set(references "refs/pull/${CMAKE_MATCH_1}/head")
  elseif(name MATCHES "^([A-Za-z0-9-]+):([^:]+)$") # a branch of somebody's fork
    set(url "https://github.com/${CMAKE_MATCH_1}/scfa-re.git")
    set(references "refs/heads/${CMAKE_MATCH_2}")
  elseif(name STREQUAL "master") # the project's, not a branch here that is behind it
    set(url "https://github.com/Draiget/scfa-re.git")
    set(references refs/heads/master)
  endif()
  if(url)
    if(NOT "${references}" STREQUAL "")
      scfa_ask_git(status heads ls-remote --exit-code "${url}" ${references}) # 2: it has none of them
      math(EXPR starts "${starts} + 1")
      string(REGEX MATCH "^[0-9a-f]+" revision "${heads}")
      if(NOT status EQUAL 0)
        set(${fault} "GitHub does not say which commit ${name} is: ${heads}" PARENT_SCOPE)
        set(${programs} "${starts}" PARENT_SCOPE)
        return()
      endif()
    endif()
    string(LENGTH "${revision}" length)
    if(length LESS 40) # git here may know another commit that begins so, or a branch of that name
      set(${fault} "${name} names its remote commit in short" PARENT_SCOPE)
      set(${programs} "${starts}" PARENT_SCOPE)
      return()
    endif()
    scfa_ask_git(status text fetch --quiet --no-tags --no-recurse-submodules --no-write-fetch-head --no-auto-maintenance
      "${url}" "${revision}")
    math(EXPR starts "${starts} + 1")
    if(NOT status EQUAL 0)
      set(${fault} "git could not fetch ${name}: ${text}" PARENT_SCOPE)
      set(${programs} "${starts}" PARENT_SCOPE)
      return()
    endif()
  endif()
  scfa_ask(commit WHY "which commit a side of the benchmark is" EACH_END_BECAUSE "an unresolved revision is a source-admission fault"
    COMMAND git rev-parse --quiet --verify --end-of-options "${revision}^{commit}" WORKING_DIRECTORY "${SCFA_ROOT}" ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  math(EXPR starts "${starts} + 1")
  set(${programs} "${starts}" PARENT_SCOPE)
  if(NOT commit_END STREQUAL "0" OR NOT commit MATCHES "^[0-9a-f]+$")
    set(${fault} "${name} is no commit, branch, tag or link that git knows here" PARENT_SCOPE)
    return()
  endif()
  set(${out} "${commit}" PARENT_SCOPE)
endfunction()

# Deletes <folder>, as an object or an answer of an older question would count for this one. Stops when something of it stays.
function(_scfa_benchmark_empty folder)
  if(SCFA_DRY_RUN OR NOT EXISTS "${folder}")
    return()
  endif()
  scfa_delete_made(kept "${SCFA_ROOT}" "${folder}")
  if(kept)
    message("${kept}")
    scfa_exit(1)
  endif()
endfunction()

# Configures <folder> from <checkout> for <build>, baseline or candidate. The compile cache gives nothing: each object is then
# made by the command that the sheet shows. The linker tells Ninja each file that it opens, also what a library names in turn; CMake
# leaves that off for Ninja. <override> is the question about an option, empty for none.
function(_scfa_benchmark_configure out folder build checkout override)
  include("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/package-configure-options.cmake")
  scfa_benchmark_package_options(package_options)
  _scfa_benchmark_mark("${folder}")
  if(NOT SCFA_DRY_RUN)
    set(query "${folder}/.cmake/api/v1/query")
    file(MAKE_DIRECTORY "${query}")
    file(TOUCH "${query}/codemodel-v2")
  endif()
  scfa_try_logged(status "benchmark-${build}-configure" "" cmake --preset "release-${SCFA_HOST}" -S "${checkout}" -B "${folder}"
    ${package_options}
    "-DSCFA_OPTION_OVERRIDE=${override}")
  set(${out} "${status}" PARENT_SCOPE)
endfunction()

# Marks <folder> as one of these commands: its sources lie in another folder than this checkout, so nothing else says whose it is.
function(_scfa_benchmark_mark folder)
  if(SCFA_DRY_RUN)
    return()
  endif()
  scfa_mark(failed "${folder}")
  if(failed)
    message("${folder} cannot be written: ${failed}")
    scfa_exit(1)
  endif()
endfunction()

# Moves the build folder <from> to <to>, so that the other side can be built under the same name: compilers and linkers put it into
# what they make.
function(_scfa_benchmark_move from to)
  if(SCFA_DRY_RUN)
    return()
  endif()
  scfa_move(failed "${from}" "${to}")
  if(failed)
    message("${from} stays, so the other side cannot be built under the same name: ${failed}")
    scfa_exit(1)
  endif()
  _scfa_benchmark_mark("${to}")
endfunction()

# Sets <out> to the Ninja that <folder> is built with.
function(_scfa_benchmark_ninja out folder)
  cmake_path(RELATIVE_PATH folder BASE_DIRECTORY "${SCFA_ROOT}" OUTPUT_VARIABLE below)
  scfa_cached("${below}" CMAKE_MAKE_PROGRAM ninja)
  set(${out} "${ninja}" PARENT_SCOPE)
endfunction()

# Prints the sheet: what both builds are made with and each difference, before anything is compiled. Stops when one of them
# was not asked for. <mode> is control, code or options; the lines of the question about `src` follow. With BUILT both builds are
# finished, and what they read and made is compared as well.
function(_scfa_benchmark_sheet results target mode)
  set(question ${ARGN})
  set(built "")
  if(BUILT IN_LIST question)
    list(REMOVE_ITEM question BUILT)
    set(built --read "${read_baseline}" "${read_candidate}")
  endif()
  scfa_make_benchmark_report(program)
  set(report_program "${program}" PARENT_SCOPE)
  if(SCFA_DRY_RUN)
    return()
  endif()
  scfa_benchmark_configured_executable(baseline_product "${folder_baseline}" "${target}")
  scfa_benchmark_configured_executable(candidate_product "${folder_candidate}" "${target}")
  if(NOT baseline_product STREQUAL candidate_product)
    scfa_fault(benchmark-builds FOUND "the configured product paths differ: ${baseline_product} and ${candidate_product}"
      NEEDED "one executable path in both build folders" NEXT "Choose the same product recipe for each side")
  endif()
  if(built AND NOT baseline_product STREQUAL program_file)
    scfa_fault(benchmark-builds FOUND "the admitted product path changed from ${program_file} to ${baseline_product}"
      NEEDED "both executable paths from the admitted plan" NEXT "Prepare a new benchmark package")
  endif()
  set(work "${SCFA_ROOT}/tmp/benchmark/scratch/sheet")
  _scfa_benchmark_empty("${work}")
  scfa_run(WHY "the answers of Ninja and of the compilers lie there" COMMAND "${CMAKE_COMMAND}" -E make_directory "${work}")
  _scfa_benchmark_ninja(ninja "${folder_baseline}")
  cmake_path(RELATIVE_PATH folder_baseline BASE_DIRECTORY "${SCFA_ROOT}" OUTPUT_VARIABLE below)
  scfa_cached("${below}" CMAKE_OBJDUMP objdump) # one for both programs, and known before anything is compiled
  set(release "")
  if(EXISTS "${objdump}")
    scfa_ask(release WHY "whether it is the one of LLVM" ENDS 0 COMMAND "${objdump}" --version)
  endif()
  if(NOT release MATCHES "LLVM version") # CMake takes the one of GNU when there is no other, and that knows other words
    message("The machine code of both programs is compared by llvm-objdump, and CMake has not found it: CMAKE_OBJDUMP is \"${objdump}\".")
    scfa_exit(1)
  endif()
  if(mode STREQUAL "options")
    cmake_path(RELATIVE_PATH folder_candidate BASE_DIRECTORY "${SCFA_ROOT}" OUTPUT_VARIABLE below) # scfa_cached wants it so
    scfa_cached("${below}" SCFA_OPTION_OVERRIDE_SAID said)
    list(APPEND question ${said})
  endif()
  list(JOIN question "\n" question)
  scfa_write("${work}/question.txt" CONTENT "${question}\n" WHY "what may differ: a command line has no room for all of it")
  scfa_ask(said WHY "in what both builds differ" ENDS 0 1 2 3 COMMAND "${program}" sheet ${mode} --target ${target} --ninja "${ninja}" --objdump "${objdump}"
    --work "${work}" --sheet "${results}/sheet.txt" --baseline "${folder}" "${folder_baseline}" "${checkout}"
    --candidate "${folder}" "${folder_candidate}" "${checkout}" --product "${baseline_product}" --question "${work}/question.txt" ${built}
    ERROR_VARIABLE said_wrong)
  message("${said}${said_wrong}")
  if(said_END EQUAL 3) # its last line says it: both have made the same program
    scfa_exit(1)
  endif()
  scfa_judge_benchmark_sheet(${said_END} "${results}/sheet.txt")
  set(program_file "${baseline_product}" PARENT_SCOPE)
endfunction()

# Writes into <file> what the finished build in <folder> was made of. The other side has its files under the same names, so it has to be
# done before that one comes.
function(_scfa_benchmark_look_at_finished folder checkout target file program)
  if(SCFA_DRY_RUN)
    return()
  endif()
  set(work "${SCFA_ROOT}/tmp/benchmark/scratch/sheet")
  _scfa_benchmark_empty("${work}")
  scfa_run(WHY "the answers of Ninja and of the compilers lie there" COMMAND "${CMAKE_COMMAND}" -E make_directory "${work}")
  _scfa_benchmark_ninja(ninja "${folder}")
  scfa_run(WHY "each file that the build has read, by its bytes" COMMAND "${program}" read ${target} "${ninja}" "${work}" "${folder}" "${checkout}"
    "${folder}/build-begins.txt" "${file}")
endfunction()

# Sets <out> to a line of the question for each file that differs between two trees: source|, new| or gone|<name>.
function(_scfa_benchmark_changed_sources out baseline candidate)
  scfa_ask(said WHY "which files of the game differ" ENDS 0
    COMMAND git -c core.quotePath=false diff --name-status --no-renames "${baseline}" "${candidate}" -- src WORKING_DIRECTORY "${SCFA_ROOT}")
  string(REPLACE "\n" ";" lines "${said}")
  list(TRANSFORM lines REPLACE "^A\t" "new|")
  list(TRANSFORM lines REPLACE "^D\t" "gone|")
  list(TRANSFORM lines REPLACE "^[A-Z]\t" "source|")
  set(${out} "${lines}" PARENT_SCOPE)
endfunction()

# Sets <target> and <file> to the target that is built for <subject> and to its program below a build folder.
function(scfa_benchmark_subject target file subject)
  set(${target} headless PARENT_SCOPE)
  set(${file} "${SCFA_HEADLESS}" PARENT_SCOPE)
  if(subject STREQUAL "library")
    set(${target} scfa_library_parts PARENT_SCOPE)
    string(REGEX REPLACE "headless(_x64|_x86)?" "scfa_library_parts" program "${SCFA_HEADLESS}")
    set(${file} "${program}" PARENT_SCOPE)
  endif()
endfunction()

# Makes both builds and writes in the folder <results>, a whole path, what they are. Stops when they differ in more than <option> or the commits.
function(scfa_make_two_builds results subject game option same sheet_only frozen baseline candidate)
  scfa_benchmark_subject(target program_file "${subject}")
  set(commits ${ARGN})
  list(LENGTH commits count)
  if(count EQUAL 1) # against this checkout as it is now
    list(APPEND commits here)
  endif()
  if(same)
    set(question "the same program on both sides")
  elseif(NOT option STREQUAL "")
    set(question "${option}")
  else()
    list(JOIN commits " against " question)
  endif()
  scfa_note("Both sides are built from a copy of this checkout as it is now: what is edited from here on is in neither")
  set(checkout "${SCFA_ROOT}/tmp/benchmark/scratch/checkout")
  foreach(build IN ITEMS baseline candidate)
    set(what_${build} "this checkout")
    set(commit_${build} "${${build}}")
    set(game_${build} "")
    if(NOT "${commits}" STREQUAL "") # a branch may be called off
      list(POP_FRONT commits name)
      set(what_${build} "${name}")
      set(game_${build} "${commit_${build}}")
      scfa_note("The ${build}: ${name}, ${commit_${build}}, built as this checkout is")
    endif()
  endforeach()
  set(folder "${SCFA_ROOT}/build/benchmark/${SCFA_HOST}") # the one name under which each side is built
  foreach(old IN ITEMS "${folder}" "${folder}-baseline" "${folder}-candidate")
    _scfa_benchmark_empty("${old}")
  endforeach()
  scfa_make_frozen_checkout(tree_baseline "${checkout}" "${frozen}" "${game_baseline}")
  _scfa_benchmark_configure(configure_baseline "${folder}" baseline "${checkout}" "")
  _scfa_benchmark_move("${folder}" "${folder}-baseline")
  scfa_make_frozen_checkout(tree_candidate "${checkout}" "${frozen}" "${game_candidate}")
  _scfa_benchmark_configure(configure_candidate "${folder}" candidate "${checkout}" "${option}")
  set(phase P2)
  set(faults "")
  set(fault_count 0)
  foreach(side IN ITEMS baseline candidate)
    if(NOT configure_${side} EQUAL 0)
      scfa_benchmark_record_fault(configure-plan "${side}" "${what_${side}}" "configure exited ${configure_${side}}"
        "a usable release plan" "inspect the benchmark-${side}-configure log and fix the frozen inputs")
    endif()
  endforeach()
  if(fault_count)
    scfa_benchmark_show_phase(P2 0 2 "${faults}")
  endif()
  set(folder_baseline "${folder}-baseline")
  set(folder_candidate "${folder}")
  set(mode options)
  set(changed "")
  if(same)
    set(mode control)
  elseif(option STREQUAL "" AND SCFA_DRY_RUN) # nothing is configured, so nobody has read a file
    set(mode code)
  elseif(option STREQUAL "")
    set(mode code)
    _scfa_benchmark_ninja(ninja "${folder_baseline}")
    scfa_refuse_change_of_build("${commit_baseline}" "${commit_candidate}" "${ninja}" "${folder_baseline};${folder_candidate}"
      "${checkout}")
    scfa_name_what_is_left_out(left_out "${commit_baseline}" "${commit_candidate}" "${tree_baseline}" "${tree_candidate}" "${checkout}")
    _scfa_benchmark_changed_sources(changed "${tree_baseline}" "${tree_candidate}")
    if(NOT changed)
      list(TRANSFORM left_out REPLACE "^left[|]" "\n  " OUTPUT_VARIABLE names)
      list(JOIN names "" names)
      message("${what_baseline} and ${what_candidate} have the same game, so there is no change of it to compare. They differ in:${names}")
      scfa_exit(1)
    endif()
    list(APPEND changed ${left_out})
  endif()
  _scfa_benchmark_sheet("${results}" ${target} ${mode} ${changed})
  if(sheet_only)
    return()
  endif()
  foreach(build IN ITEMS candidate baseline) # the candidate lies there still
    if(build STREQUAL "baseline")
      _scfa_benchmark_move("${folder}-baseline" "${folder}")
      scfa_make_frozen_checkout(tree_baseline "${checkout}" "${frozen}" "${game_baseline}")
    endif()
    if(NOT SCFA_DRY_RUN)
      string(RANDOM LENGTH 12 letters) # another text each time, so that it is written
      scfa_write("${folder}/build-begins.txt" CONTENT "${letters}\n" WHY "what is younger came out of the build, or was changed while it ran")
    endif()
    scfa_run_logged("${what_${build}} cannot be built by the build of this checkout, so there is nothing to compare."
      "benchmark-${build}-build" cmake --build "${folder}" --target ${target})
    scfa_check_still_frozen("${checkout}" "${tree_${build}}")
    set(read_${build} "${SCFA_ROOT}/tmp/benchmark/scratch/${build}-build-reads.fb")
    _scfa_benchmark_look_at_finished("${folder}" "${checkout}" ${target} "${read_${build}}" "${report_program}")
    if(NOT SCFA_DRY_RUN)
      scfa_run(WHY "keep each manifest beside the build whose sources are active"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${results}/${build}")
      _scfa_benchmark_ninja(ninja "${folder}")
      set(manifest "${results}/${build}/build-products.txt")
      scfa_ask(seal_log WHY "seal the packaged executable and its objects for rebuild verification"
        EACH_END_BECAUSE "an unavailable build receipt leaves the program measurable"
        COMMAND "${CMAKE_COMMAND}" -DPACKAGE_PRODUCTS=ON "-DNINJA=${ninja}" "-DBINARY=${folder}"
        "-DSOURCE=${checkout}" "-DTARGET=${target}" "-DPROGRAM=${program_file}" "-DREPORT=${report_program}"
        "-DPACKAGE_SYSTEM=${CMAKE_HOST_SYSTEM_NAME}" "-DOUTPUT=${manifest}"
        -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/build-preset.cmake" ERROR_VARIABLE seal_error)
      if(NOT seal_log_END EQUAL 0)
        foreach(temporary IN ITEMS "${manifest}" "${manifest}.compdb.json" "${manifest}.files")
          scfa_made("${temporary}")
          scfa_delete("${temporary}" IN "${results}/${build}" WHY "discard partial package evidence")
        endforeach()
        scfa_note("No ${build} package build manifest. ${seal_log} ${seal_error}")
      endif()
    endif()
    _scfa_benchmark_move("${folder}" "${folder}-${build}")
    set(folder_${build} "${folder}-${build}")
  endforeach()
  if(SCFA_DRY_RUN)
    return()
  endif()

  _scfa_benchmark_sheet("${results}" ${target} ${mode} ${changed} BUILT)
  file(SHA256 "${results}/sheet.txt" sheet)
  set(work library)
  if(subject STREQUAL "game")
    set(work "${game}")
  endif()
  set(text "QUESTION|${question}\nWORK|${work}\n")
  foreach(build IN ITEMS baseline candidate)
    file(SHA256 "${folder_${build}}/${program_file}" program_${build})
    string(APPEND text "BUILD|${build}|commit|${commit_${build}}\nBUILD|${build}|program|${program_${build}}\n"
      "BUILD|${build}|sheet|${sheet}\n")
    cmake_path(GET program_file FILENAME name)
    file(COPY_FILE "${folder_${build}}/${program_file}" "${results}/${build}/${name}")
  endforeach()
  if(EXISTS "${results}/baseline/build-products.txt" AND EXISTS "${results}/candidate/build-products.txt")
    file(SHA256 "${results}/baseline/build-products.txt" baseline_manifest)
    file(SHA256 "${results}/candidate/build-products.txt" candidate_manifest)
    scfa_benchmark_package_identity(package_digest "${text}" "${baseline_manifest}" "${candidate_manifest}"
      "${frozen}" "${commit_baseline}" "${commit_candidate}" "${option}")
    string(APPEND text "BUILD|package|digest|${package_digest}\n")
    scfa_run(WHY "bind the verified build recipe to the packaged programs and object manifests"
      COMMAND "${report_program}" write-package-build-recipe "${results}" "${frozen}"
        "${commit_baseline}" "${commit_candidate}" "${package_digest}" "${option}")
  endif()
  scfa_write("${results}/builds.txt" CONTENT "${text}" WHY "each machine adds its times to what the two builds are")
endfunction()
