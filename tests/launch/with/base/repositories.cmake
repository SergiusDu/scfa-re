include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/988
#
# What the parts of tests/launch/with.cmake share: the repositories that each of them makes for itself, about 3 MB, and
# how it asks. A part begins with begin_part() and ends with end_part(), which says whether all of it held.
#
# <WORK>/<part>/upstream has a master and pull requests as GitHub keeps them (refs/pull/<number>/head), api GitHub's
# answers about them, and "my [a] checkout" the commands of this checkout. The `scfa` of upstream's master is a small
# one that prints what it is given: it stands for the one that a trial folder has.
#
# Nearly all of the time are starts of `scfa`, and most of one are its starts of git. So one git makes all of upstream,
# and a part starts `scfa` only for what a line has to show.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#tests

include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/files/write.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/base/run/run.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/reads.cmake")

# Runs git in <folder> and sets <out> to what it says; ends this script when it fails.
function(git out folder)
  scfa_ask(text WHY "what the test needs of git" ENDS 0 COMMAND git ${ARGN} WORKING_DIRECTORY "${folder}")
  set(${out} "${text}" PARENT_SCOPE)
endfunction()

# Gives the file <path> the text <text> as it is, also half a line, but with \r\n for each \n on Windows as an editor
# does.
function(write path text)
  scfa_write_file(failed "${path}" "${text}")
  if(NOT failed EQUAL 0)
    scfa_fault(file-stays FOUND "the fixture could not write ${path}" NEEDED "the exact fixture bytes"
      NEXT "Check that the fixture folder is writable")
  endif()
endfunction()

# Deletes the files and folders <...> of this part.
function(delete)
  foreach(path IN LISTS ARGN)
    cmake_path(IS_PREFIX WORK "${path}" ours)
    if(NOT ours OR path STREQUAL WORK)
      scfa_fault(script-place FOUND "${path} is outside the fixture ${WORK}" NEEDED "a path below the fixture"
        NEXT "Correct the fixture path")
    endif()
    scfa_delete("${path}" IN "${WORK}" WHY "the fixture starts with none of its previous outputs")
  endforeach()
endfunction()

# Moves the file or folder <from> to <to>.
function(move from to)
  file(RENAME "${from}" "${to}")
endfunction()

# ---- What upstream has ----

# commit, put and pull_request write into STREAM what `publish` hands to one `git fast-import`: a git for each of these
# commits would be seven starts for each.

# A commit on the reference refs/<reference>, on top of <from>, which is ":<mark>" of a commit in the same stream,
# another name of git's, or "" for none. It gets the mark <mark>.
function(commit mark reference from)
  string(APPEND STREAM "commit refs/${reference}\nmark :${mark}\ncommitter test <test@localhost> 1766700000 +0000\n"
    "data <<END\ncommit ${mark}\nEND\n")
  if(NOT from STREQUAL "")
    string(APPEND STREAM "from ${from}\n")
  endif()
  set(STREAM "${STREAM}" PARENT_SCOPE)
endfunction()

# In that commit <file> has <text>, which ends with its line.
function(put file text)
  string(APPEND STREAM "M 100644 inline ${file}\ndata <<END\n${text}END\n")
  set(STREAM "${STREAM}" PARENT_SCOPE)
endfunction()

# A commit in which <file> has <text>, on top of <from>, is the head of pull request <number>, and GitHub says what it
# is.
function(pull_request number from file text)
  cmake_parse_arguments(PARSE_ARGV 4 is "DRAFT;MERGED;CLOSED" "BY;ID;ROLE;BRANCH_OF;BRANCH_ID" "")
  if("${is_BY}" STREQUAL "")
    set(is_BY alice)
    set(is_ID 11)
  endif()
  if(NOT is_BRANCH_OF)
    set(is_BRANCH_OF ${is_BY})
    set(is_BRANCH_ID ${is_ID})
  endif()
  if(NOT is_ROLE)
    set(is_ROLE CONTRIBUTOR)
  endif()
  commit(${number} pull/${number}/head "${from}")
  put("${file}" "${text}")
  set(STREAM "${STREAM}" PARENT_SCOPE)
  set(state open)
  if(is_CLOSED OR is_MERGED)
    set(state closed)
  endif()
  foreach(flag DRAFT MERGED)
    string(TOLOWER "${flag}" name)
    set(${name} false)
    if(is_${flag})
      set(${name} true)
    endif()
  endforeach()
  set_property(GLOBAL APPEND PROPERTY NEW_PULL_REQUESTS ${number})
  set_property(GLOBAL PROPERTY "ANSWER_${number}" "{\"number\": ${number}, \"state\": \"${state}\", \"draft\": ${draft}, \
\"merged\": ${merged}, \"title\": \"title of ${number}; with \\\"quotes\\\" and \\u001b[1m \\u009b1m \\u202e\\u200f\\u061c\\u2028\\u2029\", \"author_association\": \"${is_ROLE}\", \
\"user\": {\"login\": \"${is_BY}\", \"id\": ${is_ID}}, \"base\": {\"user\": {\"id\": 1}}, \"head\": {\"sha\": \
\"<head>\", \"user\": {\"login\": \"${is_BRANCH_OF}\", \"id\": ${is_BRANCH_ID}}}}")
endfunction()

# Upstream has the commits since the last call, and GitHub answers about the pull requests among them.
function(publish)
  scfa_write("${WORK}/stream" CONTENT "${STREAM}" WHY "git reads it as its input")
  set(STREAM "" PARENT_SCOPE)
  # --force: a head may move to a commit that does not have the last one. In one pack, whatever its size: one file.
  scfa_run(WHY "upstream gets its commits" COMMAND git -c fastimport.unpackLimit=0 fast-import --quiet --force
    "--export-marks=${WORK}/marks" WORKING_DIRECTORY "${UPSTREAM}" INPUT_FILE "${WORK}/stream")
  file(STRINGS "${WORK}/marks" marks)
  get_property(numbers GLOBAL PROPERTY NEW_PULL_REQUESTS)
  foreach(number IN LISTS numbers)
    if(NOT "${marks}" MATCHES "(^|;):${number} ([0-9a-f]+)")
      scfa_fault(file-stays FOUND "git fast-import made no commit for pull request ${number}"
        NEEDED "a commit for each fixture pull request" NEXT "Read the import marks")
    endif()
    set(head "${CMAKE_MATCH_2}")
    get_property(answer GLOBAL PROPERTY "ANSWER_${number}")
    string(REPLACE "<head>" "${head}" answer "${answer}")
    write("${WORK}/api/pulls/${number}" "${answer}")
  endforeach()
  set_property(GLOBAL PROPERTY NEW_PULL_REQUESTS "")
endfunction()

# Makes upstream's repository and what GitHub says of its pull requests.
function(_make_upstream)
  set(STREAM "")
  commit(1001 heads/master "")
  put(cmake/launch/scfa.cmake "set(words \"\")
math(EXPR last \"\${CMAKE_ARGC} - 1\")
foreach(index RANGE 4 \${last})
  string(APPEND words \" [\${CMAKE_ARGV\${index}}]\")
endforeach()
file(STRINGS \"\${CMAKE_CURRENT_LIST_DIR}/../../a\" a)
message(\"INNER\${words} a=\${a} with=\$ENV{SCFA_WITH}\")
if(words MATCHES \"nested\") # another line while this one works in the folder
  execute_process(COMMAND \"\${CMAKE_COMMAND}\" \"-DSCFA_UPSTREAM=file://${UPSTREAM}\"
    \"-DSCFA_GITHUB_API=file://${WORK}/api\" -P \"${CHECKOUT}/cmake/launch/scfa.cmake\" -- test dev with 2
    RESULT_VARIABLE status)
  message(\"NESTED \${status}\")
endif()
if(words MATCHES \"fail\")
  cmake_language(EXIT 7)
endif()
")
  put(a "master\n")
  put(b "one\ntwo\nthree\nfour\nfive\nsix\nseven\n")
  put(.gitignore "/build/\n/tmp/\n*.user\n")
  pull_request(1 :1001 a "of 1\n")
  pull_request(2 :1001 b "ONE\ntwo\nthree\nfour\nfive\nsix\nseven\n")
  pull_request(3 :1001 c "new\n" BY bob ID 22)
  pull_request(4 :1001 b "EINS\ntwo\nthree\nfour\nfive\nsix\nseven\n") # against 2
  pull_request(5 :1001 d "of 5\n") # against master, which gets a d of its own below
  pull_request(6 :1001 e "e\n" CLOSED)
  pull_request(7 :1001 f "f\n" MERGED)
  pull_request(8 :1001 g "g\n" DRAFT)
  pull_request(9 :1001 h "h\n" BY carol ID 33 ROLE COLLABORATOR)
  pull_request(12 :1001 i "i\n" BY dave ID 44 ROLE NONE)
  pull_request(13 :1001 j "j\n")
  pull_request(15 :1001 l "l\n" BY carol ID 33 ROLE COLLABORATOR BRANCH_OF mallory BRANCH_ID 66)
  pull_request(14 :1001 k "k\n" BY off ID 55)
  commit(1002 heads/master :1001)
  put(d "of master\n")
  put(f "f\n") # what 7 brought
  pull_request(16 :1002 o "o\n" BY alice ID 11 BRANCH_OF carol BRANCH_ID 33)
  pull_request(17 :1002 p "p\n" BY ghost ID 10137)
  pull_request(18 :1002 q "q\n" BY ghost ID 10137)
  foreach(number IN ITEMS 947 949 965) # those of docs/development/COMMANDS.md
    pull_request(${number} :1002 "file${number}" "of ${number}\n")
  endforeach()
  file(MAKE_DIRECTORY "${UPSTREAM}")
  git(_ "${UPSTREAM}" init --quiet --bare --initial-branch=master --template=)
  publish()
endfunction()

# ---- The checkout ----

# Makes the person's checkout, with a commit and a new file of the person, who trusts the authors <...>.
function(_make_checkout)
  scfa_with_reads(reads)
  foreach(path IN LISTS reads)
    cmake_path(GET path PARENT_PATH folder)
    file(COPY "${SOURCE}/${path}" DESTINATION "${CHECKOUT}/${folder}")
  endforeach()
  write("${CHECKOUT}/.gitignore" "/build/\n/tmp/\n")
  # git takes these settings over. A signature would make another commit of the same set.
  set(settings "[commit]\ngpgSign = true\n[gpg]\nprogram = \"${WORK}/none\"\n[scfa]\n")
  foreach(author IN LISTS ARGN)
    string(APPEND settings "trust = ${author}\n")
  endforeach()
  write("${WORK}/template/config" "${settings}")
  git(_ "${CHECKOUT}" init --quiet --initial-branch=mine "--template=${WORK}/template")
  git(_ "${CHECKOUT}" add --all)
  git(_ "${CHECKOUT}" -c commit.gpgSign=false commit --quiet --message "work of the person")
  write("${CHECKOUT}/mine" "not committed\n")
endfunction()

# ---- What is asked ----

# Runs `scfa <words>` in the checkout; sets STATUS and TEXT.
function(scfa)
  scfa_ask(text WHY "what this line does" EACH_END_BECAUSE "the test looks at it" COMMAND ${SCFA_START} -- ${ARGN}
    WORKING_DIRECTORY "${CHECKOUT}" ERROR_VARIABLE errors)
  set(STATUS "${text_END}" PARENT_SCOPE)
  set(TEXT "${text}\n${errors}" PARENT_SCOPE)
endfunction()

# Says what does not hold. The number is a property: a variable would be lost behind a function that asks something.
function(wrong what)
  message("WRONG: ${what}")
  get_property(count GLOBAL PROPERTY WITH_WRONG)
  math(EXPR count "${count} + 1")
  set_property(GLOBAL PROPERTY WITH_WRONG ${count})
endfunction()

# Says whether <what> holds: the last command ended with <status>, and its text has each of <...>, or not when `!` is
# before it.
function(expect what status)
  set(why "")
  if(NOT STATUS EQUAL status)
    string(APPEND why " status ${STATUS} instead of ${status};")
  endif()
  foreach(part IN LISTS ARGN)
    string(REGEX REPLACE "^!" "" bare "${part}")
    string(FIND "${TEXT}" "${bare}" at)
    if(part MATCHES "^!" AND NOT at EQUAL -1)
      string(APPEND why " has '${bare}';")
    elseif(NOT part MATCHES "^!" AND at EQUAL -1)
      string(APPEND why " lacks '${bare}';")
    endif()
  endforeach()
  if(why STREQUAL "")
    message("ok: ${what}")
    return()
  endif()
  wrong("${what}:${why} it said:\n${TEXT}")
endfunction()

# Says whether <what> holds: <is> is <should>.
function(same what is should)
  set(STATUS 0)
  set(TEXT "<${is}>")
  expect("${what}" 0 "<${should}>")
endfunction()

# Says whether <what> holds: <path> is there, with <there> ON, or is not.
function(there_is what there path)
  set(is OFF)
  if(EXISTS "${path}")
    set(is ON)
  endif()
  same("${what}" "${is}" "${there}")
endfunction()

# Like scfa(), and says whether git was started at most <most> times for it, by git itself too: on Windows each start
# costs, and nobody notices a function that asks once more.
function(scfa_with_few_gits most)
  delete("${WORK}/gits")
  file(MAKE_DIRECTORY "${WORK}/gits")
  set(ENV{GIT_TRACE2_EVENT} "${WORK}/gits") # each git writes a file of its own there
  scfa(${ARGN})
  unset(ENV{GIT_TRACE2_EVENT})
  set(STATUS "${STATUS}" PARENT_SCOPE)
  set(TEXT "${TEXT}" PARENT_SCOPE)
  file(GLOB gits "${WORK}/gits/*")
  list(LENGTH gits count)
  string(REPLACE ";" " " line "${ARGN}")
  if(count GREATER 0 AND NOT count GREATER ${most})
    message("ok: `scfa ${line}` starts git ${count} times, not more than ${most}")
    return()
  endif()
  set(starts "")
  foreach(file IN LISTS gits)
    file(STRINGS "${file}" start REGEX "\"event\":\"start\"")
    string(REGEX REPLACE "^.*\"argv\":" "" start "${start}")
    string(APPEND starts "\n  ${start}")
  endforeach()
  wrong("`scfa ${line}` starts git ${count} times, and ${most} are enough:${starts}")
endfunction()

# ---- The beginning and the end ----

# Makes the repositories of the part whose script calls it, in <WORK>/<its name>. The person has named the authors <...>
# with --trust before, each "<id>/<name>". Sets UPSTREAM, CHECKOUT, TRIAL, the folder of `with`, SOURCE, this checkout,
# and SCFA_START, the beginning of each command. Ends the script without an error, with "skipped: ", where git is too
# old.
function(begin_part)
  scfa_ask(version WHY "which git is here" ENDS 0 COMMAND git --version)
  string(REGEX MATCH "[0-9]+\\.[0-9.]*[0-9]" version "${version}")
  if(version VERSION_LESS 2.38)
    message("skipped: `with` needs git 2.38 or newer, this is ${version}")
    cmake_language(EXIT 0)
  endif()
  if(NOT DEFINED WORK)
    scfa_fault(script-place FOUND "no fixture folder was given"
      NEEDED "a folder for the fixture" NEXT "Pass -DWORK with the fixture folder")
  endif()
  cmake_path(GET CMAKE_SCRIPT_MODE_FILE STEM part)
  cmake_path(APPEND WORK "${part}")
  cmake_path(ABSOLUTE_PATH WORK NORMALIZE)
  if(EXISTS "${WORK}" AND NOT EXISTS "${WORK}/made-by-with.cmake")
    scfa_fault(file-stays FOUND "${WORK} belongs to another program"
      NEEDED "a fixture folder made by this test" NEXT "Choose an unused fixture folder")
  endif()
  cmake_path(GET WORK PARENT_PATH fixture_parent)
  if(EXISTS "${WORK}")
    scfa_made("${WORK}")
    scfa_delete("${WORK}" IN "${fixture_parent}" WHY "the previous fixture must be gone before another is made")
  endif()
  file(MAKE_DIRECTORY "${WORK}")
  scfa_made("${WORK}")
  write("${WORK}/made-by-with.cmake" "")
  file(REAL_PATH "${WORK}" WORK)
  set(UPSTREAM "${WORK}/upstream")
  set(CHECKOUT "${WORK}/my [a] checkout") # a pattern for file(GLOB) would take the brackets for its own
  cmake_path(SET SOURCE NORMALIZE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../../..")
  # Nothing of the person's own settings: no signature, no hook, no other name for master.
  set(ENV{GIT_CONFIG_GLOBAL} "${WORK}/made-by-with.cmake")
  set(ENV{GIT_CONFIG_NOSYSTEM} 1)
  foreach(name IN ITEMS AUTHOR COMMITTER)
    set(ENV{GIT_${name}_NAME} test)
    set(ENV{GIT_${name}_EMAIL} test@localhost)
  endforeach()
  unset(ENV{SCFA_WITH})
  unset(ENV{SCFA_COMMAND})
  unset(ENV{SCFA_INSIDE})
  set(ENV{SCFA_OUTPUT} quiet)
  set(ENV{SCFA_TOOLS_READY} given) # its commands are to fetch nothing
  _make_upstream()
  _make_checkout(${ARGN})
  foreach(name IN ITEMS WORK UPSTREAM CHECKOUT SOURCE)
    set(${name} "${${name}}" PARENT_SCOPE)
  endforeach()
  set(TRIAL "${CHECKOUT}-with" PARENT_SCOPE)
  set(SCFA_START "${CMAKE_COMMAND}" "-DSCFA_UPSTREAM=file://${UPSTREAM}" "-DSCFA_GITHUB_API=file://${WORK}/api"
    -P cmake/launch/scfa.cmake PARENT_SCOPE)
  set_property(GLOBAL PROPERTY WITH_WRONG 0)
endfunction()

# Ends the script with an error when anything did not hold.
function(end_part)
  get_property(wrong GLOBAL PROPERTY WITH_WRONG)
  message("${wrong} wrong")
  if(NOT "${wrong}" EQUAL 0)
    scfa_fault(test-part FOUND "${wrong} checks of scfa with pull requests failed"
      NEEDED "each fixture assertion to pass" NEXT "Read the failing assertions above")
  endif()
endfunction()
