# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The rules of the build: each has a name, by which its fault, its exceptions, its test and this row are found.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
#   scfa_rule(<name>
#     BORDER <layer, or all>     the layers between which it stands
#     HOME text|run              who sees it: cmake/base/tools/rules, or the function that stops when it runs
#     PAGE <page>#<section>      in docs/development/build
#     REASON "<what goes wrong without it>")
#
# A rule comes with its test in tests/launch: a clean case, and each planted fault refused by this very name.

# ---- Files ----

scfa_rule(file-owner BORDER all HOME text PAGE "README.md#layers"
  REASON "a file that lies in no layer is found by nobody, and soon has company")
scfa_rule(source-place BORDER all HOME text PAGE "README.md#layers"
  REASON "a source beside the folders belongs to nothing, and the next one is put beside it")
scfa_rule(form-name BORDER all HOME text PAGE "CHECKS.md#form-of-a-file"
  REASON "a name of another kind says nothing of the layer, and two spellings hide one from a search")
scfa_rule(form-head BORDER all HOME text PAGE "CHECKS.md#form-of-a-file"
  REASON "who opens the file has to know what it answers for, and where the design says so")
scfa_rule(form-kind BORDER all HOME text PAGE "CHECKS.md#form-of-a-file"
  REASON "work at file level runs in an order that nobody wrote down, and once for each folder that includes the file")
scfa_rule(form-constant BORDER all HOME text PAGE "CHECKS.md#form-of-a-file"
  REASON "a variable of a module is empty for every folder but the first that included it, and nobody is told")
scfa_rule(form-length BORDER all HOME text PAGE "CHECKS.md#form-of-a-file"
  REASON "a file of this length answers for more than one thing")

# ---- Uses ----

scfa_rule(layer-upwards BORDER all HOME text PAGE "README.md#layers"
  REASON "a layer that hangs on one above it can be changed, tried and read only together with it")
scfa_rule(path-computed BORDER all HOME text PAGE "README.md#layers"
  REASON "a path that a variable makes hides which file is used, so no check of the layers sees it")
scfa_rule(cmake-least BORDER all HOME text PAGE "README.md#what-it-is-for"
  REASON "parts of one build would accept different releases of CMake, or follow different policies")

scfa_rule(files-judged BORDER all HOME run PAGE "README.md#phases"
  REASON "a build that is described wrongly is found out by its results, much later and by somebody else")
scfa_rule(app-whole BORDER launch HOME run PAGE "CHECKS.md#checks"
  REASON "Gradle packs what it finds and says nothing of the rest, so a player would be the first to see that the app does not start")
scfa_rule(cache-used BORDER cache HOME run PAGE "MARKS_AND_RECORD.md#caches"
  REASON "a build whose compiler goes past the cache is right, only slow, so every check stays green")

# ---- Old ways ----

scfa_rule(way-path BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "some modes of get_filename_component ask the disk and others only the text, and nobody sees which")
scfa_rule(way-folder BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "in a project that takes this one in, these are the folders of that other project")
scfa_rule(way-link BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "without the word each user of the target gets the library too, and nobody sees it")
scfa_rule(way-empty BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "a variable that is not there is compared by its own name, so a question for \"\" is false without a word")
scfa_rule(way-flag BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "only another system has no such variable, so its configure alone stops, minutes after a push")
scfa_rule(way-find BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "what was not found is an empty name, and the fault comes up where it is used")
scfa_rule(way-macro BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "a macro changes the variables of its caller, and its arguments are no variables")
scfa_rule(way-option BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "an option for a folder reaches each target that comes later, also a library's, and none that came before")
scfa_rule(way-list BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "a source that comes or goes is no change of the build, so an old plan is built")
scfa_rule(way-silence BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "what CMake warns of today is a fault that somebody looks for tomorrow")
scfa_rule(way-skip BORDER all HOME text PAGE "CHECKS.md#old-ways"
  REASON "ctest counts a test that is left out as passed, and only the word \"skipped: \" names it to the check that asks for its reason")

# ---- Marks ----

scfa_rule(bare-command BORDER all HOME text PAGE "MARKS_AND_RECORD.md#marks"
  REASON "what is made without its marks cannot be explained afterwards, and its fault is passed by")
scfa_rule(mark-missing BORDER all HOME text PAGE "MARKS_AND_RECORD.md#marks"
  REASON "a thing that does not say what it is for is kept for ever, as nobody dares to take it out")
scfa_rule(mark-empty BORDER all HOME text PAGE "MARKS_AND_RECORD.md#marks"
  REASON "a mark that says nothing passes for one that was thought about")
scfa_rule(folder-in-test BORDER all HOME run PAGE "README.md#forms"
  REASON "a folder in the command of each file of a test lets no other checkout take one of them from the compiler cache")
scfa_rule(mark-private BORDER all HOME text PAGE "MARKS_AND_RECORD.md#marks"
  REASON "marks stand in logs and records that everybody can read")

# ---- What runs ----

scfa_rule(engine-order BORDER engine HOME run PAGE "SIMULATION_AND_RELEASE.md#tests-and-the-engine"
  REASON "a test with another order of static objects tries another engine than the one that plays")
scfa_rule(engine-thin BORDER engine HOME run PAGE "SIMULATION_AND_RELEASE.md#tests-and-the-engine"
  REASON "each link of a test on Windows reads a second copy of all objects, and nobody sees why it takes longer")
scfa_rule(engine-whole BORDER engine HOME run PAGE "SIMULATION_AND_RELEASE.md#tests-and-the-engine"
  REASON "an object that nothing names is left out of the program, and what it registers is missing without a word")
scfa_rule(engine-known BORDER engine HOME run PAGE "MARKS_AND_RECORD.md#tests"
  REASON "the job for the tests without the engine would compile all of it, and what fails there is seen only after that")
scfa_rule(plan-old BORDER all HOME run PAGE "README.md#phases"
  REASON "Ninja builds by an old plan without a word, and what comes out is not what the files say")
scfa_rule(options-of-this-computer BORDER engine HOME run PAGE "OPTION_ROWS.md#how-it-works"
  REASON "an option in a file of one computer gives other bits in the simulation there, and nobody is told")
scfa_rule(plan-warned BORDER all HOME run PAGE "README.md#phases"
  REASON "CMake ends well after a warning, no option of it makes an error of a plain one, and what only shows is passed by")
scfa_rule(script-place BORDER all HOME run PAGE "CHECKS.md#old-ways"
  REASON "CMake looks for variables that nobody has set only below the folder in which a script starts")
scfa_rule(warning-stops BORDER all HOME run PAGE "CHECKS.md#old-ways"
  REASON "CMake leaves the option out without a word for a tool that it does not know, and warnings pass from then on")
scfa_rule(program-end BORDER all HOME run PAGE "MARKS_AND_RECORD.md#failing-first-loud-seen"
  REASON "an end that nobody judged is a fault that is passed by")
scfa_rule(program-unjudged BORDER all HOME text PAGE "MARKS_AND_RECORD.md#failing-first-loud-seen"
  REASON "CMake goes on after a program that failed, with an empty answer that looks like a true one")
scfa_rule(command-silent BORDER launch HOME run PAGE "CHECKS.md#checks"
  REASON "who reads 0 and no word takes it for a check that has looked at something")
scfa_rule(file-stays BORDER all HOME run PAGE "MARKS_AND_RECORD.md#failing-first-loud-seen"
  REASON "what should be gone or new is taken for a result of this configure")
scfa_rule(test-inputs BORDER launch HOME run PAGE "MARKS_AND_RECORD.md#only-what-changed"
  REASON "a test that is left out in silence passes for one that ran")
scfa_rule(test-part BORDER all HOME run PAGE "MARKS_AND_RECORD.md#only-what-changed"
  REASON "`scfa test <how> <part>` stops at a test of which it cannot tell whose it is, before any test ran")
scfa_rule(made-files BORDER all HOME run PAGE "MARKS_AND_RECORD.md#only-what-changed"
  REASON "a file is compiled against an old one, or before it is there, and only a clean build shows it")

# ---- The rules themselves ----

scfa_rule(exception-needless BORDER all HOME text PAGE "README.md#one-source"
  REASON "a row that nothing needs lets the next fault of its kind pass")
scfa_rule(rule-untested BORDER all HOME text PAGE "CHECKS.md#checks"
  REASON "a rule that was never seen to refuse anything may refuse nothing")

# ---- The rows of the options ----

scfa_rule(option-row BORDER settings HOME run PAGE "OPTION_ROWS.md#a-row"
  REASON "an option without its reason and its proof is changed by the next one who does not know them")
scfa_rule(option-page BORDER settings HOME run PAGE "OPTION_ROWS.md#how-it-works"
  REASON "a page that is not as its rows tells a reader what no build does")
scfa_rule(option-change BORDER settings HOME run PAGE "OPTION_ROWS.md#the-proof-and-its-options"
  REASON "a choice that was proved once goes, and nobody is told that the new one was never tried")
