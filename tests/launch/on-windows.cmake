# What only a real Windows shows about the commands of scfa-re: names that cmd and PowerShell read in their own
# way, programs that hold a folder, the registry, junctions, the link cache. The tests beside this file give the commands
# made-up answers of Windows; here Windows itself answers. .github/workflows/windows-commands.yml runs it:
#
#   cmake -P tests/launch/on-windows.cmake
#
# It needs LLVM (LLVM_ROOT), Visual Studio's libraries, Git and Ninja, and puts a few MB into <TEMP>\scfa-re-on-windows.
# It says for each line below whether it holds, and fails after the last one when any does not.
#
# It is for a machine of its own, not for a developer's: it starts and ends programs. on-each-system.cmake beside it types
# the command itself, after `path`.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/run/run.cmake")

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH SOURCE)
cmake_path(GET SOURCE PARENT_PATH SOURCE)
if(NOT CMAKE_HOST_WIN32)
  scfa_fault(script-place FOUND "This runs on Windows only."
    NEEDED "a run on Windows, where cmd, PowerShell and junctions answer"
    NEXT "Run it on Windows")
endif()
file(TO_CMAKE_PATH "$ENV{TEMP}/scfa-re-on-windows" WORK)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(TO_CMAKE_PATH "$ENV{LLVM_ROOT}/bin" LLVM)
# scfa starts this, and the commands below are to see what a person's terminal has: none of its marks.
scfa_run(WHY "which marks of ours this terminal already has" COMMAND "${CMAKE_COMMAND}" -E environment OUTPUT_VARIABLE marks)
string(REGEX MATCHALL "(^|\n)SCFA_[A-Z_]+=" marks "${marks}")
foreach(mark IN LISTS marks)
  string(REGEX REPLACE "[=\n]" "" mark "${mark}")
  unset(ENV{${mark}})
endforeach()
set(WRONG 0)

# Says whether <what> holds: <text> has to match <pattern>.
function(expect what text pattern)
  if("${text}" MATCHES "${pattern}")
    message("ok: ${what}")
  else()
    message("WRONG: ${what}\n  expected: ${pattern}\n  got: ${text}")
    set_property(GLOBAL APPEND_STRING PROPERTY SCFA_WRONG_WINDOWS_LINES "\n${what}\n  expected: ${pattern}\n  got: ${text}")
    math(EXPR number "${WRONG} + 1")
    set(WRONG ${number} PARENT_SCOPE)
  endif()
endfunction()

# ---- A checkout in a folder with every character that a shell reads ----
# The user's own name brings the space and the letters of another alphabet; the others are in names that people give.

set(name "a b & Co! 100% ^x (1) [1] Иван")
set(CHECKOUT "${WORK}/${name}/re")
scfa_run(WHY "clone the checkout for the Windows cases" COMMAND git clone --quiet --shared --no-checkout "${SOURCE}" "${CHECKOUT}")
scfa_run(WHY "check out the commands in the cloned checkout" COMMAND git -C "${CHECKOUT}" checkout --quiet HEAD -- launch cmake scfa scfa.cmd CMakePresets.json
  tools/release/windows README.md .gitattributes .github)

file(TO_NATIVE_PATH "${CHECKOUT}/scfa.cmd" file)
set(ENV{SCFA_TRIAL} "${file}")
foreach(shell powershell pwsh)
  foreach(words "help" "--dry-run build release" "clean --dry-run")
    scfa_ask(text WHY "whether ${shell} runs a command of the test in the long folder name"
      EACH_END_BECAUSE "expect looks at the status and at what was said"
      COMMAND ${shell} -NoProfile -NonInteractive -Command
      "& $env:SCFA_TRIAL ${words}; exit $LASTEXITCODE" ERROR_VARIABLE shell_error)
    set(status "${text_END}")
    set(text "${text}${shell_error}")
    expect("${shell} runs `${words}` in ${name}" "${status} ${text}" "^0 ")
  endforeach()
endforeach()
foreach(page 437 866 932 1251 65001)
  scfa_ask(text WHY "whether clean.cmd runs in cmd at this code page"
    EACH_END_BECAUSE "expect looks at the status and at what was said"
    COMMAND cmd /d /c "chcp ${page} > nul & launch\\windows\\clean.cmd < nul"
    WORKING_DIRECTORY "${CHECKOUT}" ERROR_VARIABLE clean_error)
  set(status "${text_END}")
  set(text "${text}${clean_error}")
  expect("clean.cmd in cmd, code page ${page}" "${status} ${text}" "^0 ")
endforeach()

# Only what the commands made goes, and never through a junction.
function(junction link target)
  file(TO_NATIVE_PATH "${link}" link)
  file(TO_NATIVE_PATH "${target}" target)
  set(ENV{SCFA_TRIAL_LINK} "${link}")
  set(ENV{SCFA_TRIAL_TARGET} "${target}")
  scfa_run(WHY "make a junction for the clean cases"
    COMMAND powershell -NoProfile -NonInteractive -Command
    "New-Item -ItemType Junction -Path $env:SCFA_TRIAL_LINK -Target $env:SCFA_TRIAL_TARGET" OUTPUT_QUIET)
endfunction()
file(WRITE "${WORK}/else/logs/mine" "mine")
file(COPY "${WORK}/else/logs" DESTINATION "${WORK}/else/marked")
file(WRITE "${WORK}/else/logs/.scfa-re-made" "of another checkout")
file(WRITE "${CHECKOUT}/tmp/perf/mine" "mine")
set(SCFA_ROOT "${CHECKOUT}")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/files/delete.cmake")
file(WRITE "${CHECKOUT}/tmp/release/made" "by a command")
scfa_mark(failed "${CHECKOUT}/tmp/release")
file(COPY "${CHECKOUT}/tmp/release/" DESTINATION "${CHECKOUT}/tmp/coverage")
file(WRITE "${CHECKOUT}/tmp/replays.kept-abcd1234/mine" "mine")
junction("${CHECKOUT}/tmp/release/link" "${WORK}/else/marked")
scfa_ask(text WHY "what clean says of what it did not make"
  EACH_END_BECAUSE "expect looks at the status and at what was said"
  COMMAND cmd /d /c "scfa.cmd clean" WORKING_DIRECTORY "${CHECKOUT}" ERROR_VARIABLE clean_error)
set(status "${text_END}")
set(text "${text}${clean_error}")
expect("clean keeps what it did not make, and says so" "${status} ${text}" "^1 .*tmp/perf: nothing in it says")
expect("clean keeps a copy of what it made" "${text}" "tmp/coverage: its mark is of another folder")
expect("clean tells of what was put aside" "${text}" "tmp/replays.kept-abcd1234: .*If nobody needs them: cmake -E rm")
set(there "")
foreach(file "${CHECKOUT}/tmp/perf/mine" "${CHECKOUT}/tmp/coverage/made"
    "${WORK}/else/marked/logs/mine" "${CHECKOUT}/tmp/release")
  if(EXISTS "${file}")
    list(APPEND there ON)
  else()
    list(APPEND there OFF)
  endif()
endforeach()
expect("clean deletes its own folder, and no file behind a junction in it" "${there}" "^ON;ON;ON;OFF$")
file(REMOVE_RECURSE "${CHECKOUT}/tmp")
junction("${CHECKOUT}/tmp" "${WORK}/else")
scfa_ask(text WHY "what clean says of a junction in place of tmp"
  EACH_END_BECAUSE "expect looks at the status and at what was said"
  COMMAND cmd /d /c "scfa.cmd clean" WORKING_DIRECTORY "${CHECKOUT}" ERROR_VARIABLE clean_error)
set(status "${text_END}")
set(text "${text}${clean_error}")
expect("clean stops at a junction in place of tmp" "${status} ${text}" "^1 .*tmp/logs: it is behind the link")
if(EXISTS "${WORK}/else/logs/mine")
  set(text "there")
endif()
expect("and the files behind it stay" "${text}" "^there$")
file(REMOVE "${CHECKOUT}/tmp")

file(MAKE_DIRECTORY "${WORK}/a;b")
file(READ "${SOURCE}/scfa.cmd" script)
string(REPLACE "\n" "\r\n" script "${script}")
file(WRITE "${WORK}/a;b/scfa.cmd" "${script}")
scfa_ask(text WHY "what help says of a folder with a semicolon"
  EACH_END_BECAUSE "expect looks at the status and at what was said"
  COMMAND cmd /d /c "scfa.cmd help" WORKING_DIRECTORY "${WORK}/a;b" ERROR_VARIABLE help_error)
set(status "${text_END}")
set(text "${text}${help_error}")
expect("a folder with a semicolon gets its reason" "${status} ${text}" "^1 .*semicolon")

# ---- health ----

function(health out)
  scfa_ask(text WHY "what health says of the shared cache"
    EACH_END_BECAUSE "the caller looks at the status and at what was said"
    COMMAND cmd /d /c "scfa.cmd health --verbose" WORKING_DIRECTORY "${SOURCE}" ERROR_VARIABLE health_error)
  set(status "${text_END}")
  set(text "${text}${health_error}")
  set(${out} "${status} ${text}" PARENT_SCOPE)
endfunction()
health(text)
expect("health finds that the shared cache can be written" "${text}" "ok: the cache that all checkouts share")
file(MAKE_DIRECTORY "${WORK}/100% b")
file(TO_NATIVE_PATH "${WORK}/100% b" folder)
set(temp "$ENV{TEMP}")
set(ENV{TEMP} "${folder}")
health(text)
set(ENV{TEMP} "${temp}")
expect("health names a TEMP that LLVM cannot use" "${text}" "ERROR: the compiler cannot use a folder with a %")

# ---- Programs that run ----

set(SCFA_ROOT "${SOURCE}")
set(SCFA_HOST windows-x64)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/steps.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/systems/windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/launch/commands/update.cmake")

# Starts <command>, PowerShell's words for Start-Process, and sets <out> to the number of the process.
function(start out command)
  scfa_ask(id WHY "the number of the process that was started"
    ENDS 0 COMMAND powershell -NoProfile -NonInteractive -Command
    "(Start-Process -PassThru -WindowStyle Hidden ${command}).Id")
  set(${out} "${id}" PARENT_SCOPE)
endfunction()
function(stop id)
  scfa_ask(_ WHY "the program of the test is to end" EACH_END_BECAUSE "it may have ended by itself"
    COMMAND powershell -NoProfile -NonInteractive -Command
    "Stop-Process -Force -Id ${id}; Wait-Process -Id ${id} -ErrorAction SilentlyContinue" ERROR_QUIET)
endfunction()

set(folder "${WORK}/${name}/build")
file(MAKE_DIRECTORY "${folder}")
file(TO_NATIVE_PATH "${folder}" native)
set(ENV{SCFA_TRIAL} "${native}")
scfa_program_in("${folder}" who)
expect("nobody works in a free folder" "[${who}]" "^\\[\\]$")
start(id "ping -ArgumentList '-t','127.0.0.1' -WorkingDirectory ([WildcardPattern]::Escape($env:SCFA_TRIAL))")
scfa_program_in("${folder}" who)
expect("a program that works in the folder is seen" "[${who}]" "a program that works in it")
scfa_program_in("${folder}" who BUILDS)
expect("one that does not build there stops no build, as a terminal" "[${who}]" "^\\[\\]$")
stop(${id})
# A Ninja whose command was ended: PowerShell, which starts it, has ended before anybody looks.
file(COPY_FILE "${CMAKE_COMMAND}" "${WORK}/ninja.exe")
file(TO_NATIVE_PATH "${WORK}/ninja.exe" native)
set(ENV{SCFA_NINJA} "${native}")
start(id "$env:SCFA_NINJA -ArgumentList '-E','sleep','100000' -WorkingDirectory ([WildcardPattern]::Escape($env:SCFA_TRIAL))")
scfa_program_in("${folder}" who BUILDS)
expect("a Ninja that outlived its command stops the next build" "[${who}]" "^\\[ninja [(]process ${id}[)]\\]$")
stop(${id})
scfa_program_in("${folder}" who BUILDS)
expect("and no longer after its end" "[${who}]" "^\\[\\]$")
set(left "")
foreach(variable SCFA_FROM SCFA_TO SCFA_FOLDER)
  if(DEFINED ENV{${variable}})
    list(APPEND left ${variable})
  endif()
endforeach()
expect("and leaves no variable to the configure behind it" "[${left}]" "^\\[\\]$")
scfa_program_in("${folder}" who)
expect("and is seen no longer after its end" "[${who}]" "^\\[\\]$")

scfa_game_in_use(who)
expect("neither the game nor FAF's client runs" "[${who}]" "^\\[\\]$")
start(id "powershell -ArgumentList '-NoProfile','-Command','Start-Sleep 100000 # com.faforever.client.Main'")
scfa_game_in_use(who)
expect("FAF's client is seen by its command line" "${who}" "^FAF's client runs$")
stop(${id})

# ---- The game's launcher ----

file(WRITE "${WORK}/words.c" "#include <stdio.h>
int main(int c, char** v) { for (int i = 1; i < c; ++i) printf(\"<%s>\", v[i]); return 5; }
")
file(MAKE_DIRECTORY "${WORK}/${name}/game")
scfa_run(WHY "compile the probe that prints its arguments"
  COMMAND "${LLVM}/clang-cl.exe" /nologo words.c /Fewords.exe WORKING_DIRECTORY "${WORK}" OUTPUT_QUIET)
file(COPY_FILE "${WORK}/words.exe" "${WORK}/${name}/game/words.exe")
set(data "${WORK}/faf [1] & 100% !")
file(WRITE "${data}/bin/init_faf.lua" "-- made up\n")
file(WRITE "${data}/gamedata/lua.nx2" "made up")
file(MAKE_DIRECTORY "${data}/fa/gamedata")
file(TO_NATIVE_PATH "${data}/fa" folder)
string(REPLACE "\\" "\\\\" folder "${folder}")
file(WRITE "${data}/fa_path.lua" "fa_path = \"${folder}\"\n")
file(TO_NATIVE_PATH "${data}" folder)
set(ENV{SCFA_DATA_DIR} "${folder}")
set(local "$ENV{LOCALAPPDATA}")
file(TO_NATIVE_PATH "${WORK}/${name}/local" folder)
set(ENV{LOCALAPPDATA} "${folder}")
scfa_ask(text WHY "what the game's launcher starts the probe with"
  EACH_END_BECAUSE "expect looks at the status and at what was said"
  COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../../tools/release/windows/scfa-launch.cmake" -- --program "${WORK}/${name}/game/words.exe" --
  /windowed "a b" "" "y;z" "c\\d\\" "q\"q" "100%PATH%" ERROR_VARIABLE launch_error)
set(status "${text_END}")
set(text "${text}${launch_error}")
expect("the game gets every option as it was typed, and its status comes back" "${status} ${text}"
  "^5 </init><.*/bin/init_faf\\.lua></windowed><a b><><y;z><c\\\\d\\\\><q\"q><100%PATH%>$")
file(GLOB_RECURSE linked "${WORK}/${name}/local/scfa-re/init/lua.nx2")
string(REGEX REPLACE "[[*?]" "[\\0]" pattern "${WORK}/${name}/local")
file(GLOB linked "${pattern}/scfa-re/init/*/gamedata/lua.nx2")
expect("the game data of a folder with such a name is linked" "${linked}" "lua\\.nx2$")

# The same folder as another computer would name it.
string(REGEX REPLACE "^([A-Za-z]):/" "//localhost/\\1$/" shared "${data}/fa")
string(REPLACE "/" "\\\\" folder "${shared}")
file(WRITE "${data}/fa_path.lua" "fa_path = \"${folder}\"\n")
scfa_ask(text WHY "where the launcher finds Forged Alliance on another computer" ENDS 0
  COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../../tools/release/windows/scfa-launch.cmake" -- --show ERROR_VARIABLE show_error)
set(text "${text}${show_error}")
expect("Forged Alliance on another computer is found" "${text}" "Forged Alliance: //localhost/")
set(ENV{LOCALAPPDATA} "${local}")

# ---- The linker's cache ----
# ThinLTO in the small: whatever is in the cache, the program is the one of a link without it, and nothing stops the link.

set(folder "${WORK}/lto")
file(WRITE "${folder}/one.cpp" "int two(int); int one(int n) { int s = 0; for (int i = 0; i < n; ++i) s += two(i); return s; }\n")
file(WRITE "${folder}/two.cpp" "int two(int n) { return n * n + 7; }\n")
file(WRITE "${folder}/main.cpp" "#include <string>\nint one(int); int main(int argc, char**) { return one(argc) + static_cast<int>(std::to_string(argc).size()); }\n")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/deps/cxx-library/make-once-for-windows.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/toolchains/windows-clang-common.cmake")
scfa_prepare_windows_stack_of_the_game(x64)
scfa_windows_toolchain(x64)
separate_arguments(cxx UNIX_COMMAND "${CMAKE_CXX_FLAGS_INIT}")
separate_arguments(linker UNIX_COMMAND "${CMAKE_EXE_LINKER_FLAGS_INIT}")
set(driver ${CMAKE_CXX_COMPILER} "--target=${CMAKE_CXX_COMPILER_TARGET}" "--sysroot=${CMAKE_SYSROOT}" -O2 -flto=thin)
scfa_run(WHY "make the link-cache probe with the game's Windows compiler and headers"
  COMMAND ${driver} ${cxx} -c one.cpp two.cpp main.cpp WORKING_DIRECTORY "${folder}")
set(link ${driver} ${linker} -Wl,--no-insert-timestamp -o game.exe one.o two.o main.o)
scfa_run(WHY "make the reference image without the link cache" COMMAND ${link} WORKING_DIRECTORY "${folder}")
file(SHA256 "${folder}/game.exe" plain)
set(cache "${folder}/the cache")
function(link_cached what pattern)
  file(REMOVE "${folder}/game.exe")
  scfa_ask(text WHY "whether the link stands through the link cache"
    EACH_END_BECAUSE "link_cached looks at the status, the program and what was said"
    COMMAND "${CMAKE_COMMAND}" "-DSCFA_LINK_CACHE=${cache}" -DSCFA_LINK_SYSTEM=Windows
    -DSCFA_STARTS_ELSEWHERE=paths-of-the-link -P "${CMAKE_CURRENT_LIST_DIR}/../../cmake/cache/link-cached.cmake" --
    ${link} ${ARGN} WORKING_DIRECTORY "${folder}" ERROR_VARIABLE link_error)
  set(status "${text_END}")
  set(text "${text}${link_error}")
  set(game "no program")
  if(EXISTS "${folder}/game.exe")
    file(SHA256 "${folder}/game.exe" game)
  endif()
  string(REPLACE "${plain}" "the same" game "${game}")
  expect("${what}" "${status}, ${game}, ${text}" "${pattern}")
  set(WRONG ${WRONG} PARENT_SCOPE)
endfunction()
link_cached("the program is the same with an empty cache" "^0, the same, $")
file(GLOB parts "${cache}/llvmcache-*")
expect("the parts are in the cache" "${parts}" "llvmcache-")
link_cached("and with a full one" "^0, the same, $")
foreach(part IN LISTS parts)
  file(WRITE "${part}" "damaged")
endforeach()
link_cached("damaged parts do not stop a link" "^0, the same, Linked without ")
link_cached("and are gone after it" "^0, the same, $")
file(REMOVE_RECURSE "${cache}")
file(WRITE "${cache}" "a file where the cache should be")
link_cached("a cache that cannot be made does not stop a link" "^0, the same, Linked without ")
file(REMOVE "${cache}")
link_cached("a missing object stops the link, with the linker's words" "^1, no program, .*nowhere\\.obj" nowhere.obj)
scfa_write("${folder}/broken.cpp" WHY "prove that a source error still fails the link when the cache is empty"
  CONTENT "int missing_game_fixture(); __declspec(dllexport) int game_fixture() { return missing_game_fixture(); }")
scfa_run(WHY "compile the source with an undefined reference for the link-cache test"
  COMMAND ${driver} ${cxx} -c broken.cpp WORKING_DIRECTORY "${folder}")
link_cached("an undefined reference in the source stops the link" "^1, no program, .*missing_game_fixture" broken.o)

# ---- The sampler ----

file(WRITE "${WORK}/busy.c" [=[
#include <stdio.h>
#include <windows.h>
__declspec(noinline) void Work(void) {
  ULONGLONG end = GetTickCount64() + 3000; volatile int n = 0; while (GetTickCount64() < end) ++n; }
int main(int argc, char** argv) {
  for (int at = 1; at < argc; ++at) printf("[%s]", argv[at]);
  fflush(stdout); Work(); return 7; }
]=])
scfa_run(WHY "compile the busy probe for the sampler"
  COMMAND "${LLVM}/clang-cl.exe" /nologo /Zi busy.c /Febusy.exe WORKING_DIRECTORY "${WORK}" OUTPUT_QUIET)
scfa_run(WHY "build the sampler of the test" COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_LIST_DIR}/../../tools/sampler/build-sampler.cmake")
set(sampler "${SOURCE}/build/sampler-tool/scfa_sampler")
scfa_ask(text WHY "whether the sampler ends with the busy program and its status" ENDS 7
  COMMAND "${sampler}" run "${WORK}/report.txt" "${WORK}/busy.exe" "a b" "" "c\\" ERROR_VARIABLE sampler_error)
set(status "${text_END}")
set(text "${text}${sampler_error}")
file(READ "${WORK}/report.txt" report)
expect("the sampler ends with the program, with its status and its samples" "${status} ${report}"
  "^7 .*\n== main: [0-9]+ samples.*% Work\n")
expect("the program gets its options as they are" "${text}" "^\\[a b\\]\\[\\]\\[c\\\\\\]")
scfa_run(WHY "ask the sampler who calls a function" COMMAND "${sampler}" callers "${WORK}/report.folded" main Work OUTPUT_VARIABLE text)
expect("and it says who calls a function" "${text}" "^Work: .* % of it: main\n$")

if(WRONG GREATER 0)
  get_property(lines GLOBAL PROPERTY SCFA_WRONG_WINDOWS_LINES)
  scfa_fault(test-inputs FOUND "${WRONG} of these do not hold:${lines}"
    NEEDED "every line of this file holding on Windows"
    NEXT "Cure what the lines above say does not hold")
endif()
