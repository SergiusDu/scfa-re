# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The rules of the build: each has a name, by which its fault, its exceptions, its test and this row are found.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#
#   scfa_rule(<name>
#     BORDER <layer, or all>     the layers between which it stands
#     HOME text|run              who sees it: tools/project-rules, or the function that stops when it runs
#     PAGE <page>#<section>      in docs/development/build
#     REASON "<what goes wrong without it>")
#
# A rule comes with its test in tests/launch: a clean case, and each planted fault refused by this very name.
# BuildRules.TheRootOnlyOrdersTheLayers checks that the root configure delegates the work of each phase.

scfa_rule(name-duplicate BORDER all HOME text PAGE "CHECKS.md#specific-names"
  REASON "a search gives several things when their names agree")
scfa_rule(name-neighbour-prefix BORDER all HOME text PAGE "CHECKS.md#specific-names"
  REASON "neighbours whose names differ only by an ending are hard to tell apart")
scfa_rule(name-empty-word BORDER all HOME text PAGE "CHECKS.md#specific-names"
  REASON "an empty word gives no clue about the duty of the thing")
scfa_rule(include-capitals BORDER all HOME text PAGE "CHECKS.md#letters-of-an-include"
  REASON "a disk of Linux finds a header by the letters of its file alone, and the headers of Windows have small ones")

# ---- Modules of the game ----

scfa_rule(shared-input-includes BORDER all HOME text PAGE "CHECKS.md#modules-of-the-game"
  REASON "the input core is the same on every system and is tested without a window as long as it includes neither")
scfa_rule(native-input-owner BORDER all HOME text PAGE "CHECKS.md#modules-of-the-game"
  REASON "a click or key that is read past the input module is lost to its order, its recording and its tests")
scfa_rule(telemetry-includes BORDER all HOME text PAGE "CHECKS.md#modules-of-the-game"
  REASON "what records the speed of the game must not reach into it, or it changes what it measures")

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

# BuildRules.DispatchDoesNotHideALayerUse checks both the dispatch target and the finding at its call site.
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

# ---- Checks ----

scfa_rule(check-regex BORDER all HOME text PAGE "CHECKS.md#how-a-check-reads"
  REASON "a regular expression reads every text anew for each rule, and takes a comment for the thing that it speaks of")

scfa_rule(guide-paste-block BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a command copied from the guide must run as it is printed")
scfa_rule(guide-command BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "an example can only help when its command and test actually exist")
scfa_rule(guide-rule-name BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "the name and index are the first things a reader sees of a rule")
scfa_rule(guide-rule-guard BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a rule without a working guard stands on paper only")
scfa_rule(guide-rule-shape BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a short rule with working links can be found and followed")
scfa_rule(guide-link-target BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a link to a file or heading that is gone leaves the reader without what the page promised")
scfa_rule(guide-source-copy BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a list copied from the build is wrong after the next change there, and readers believe it")
scfa_rule(guide-test-plant BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a check that looks in the wrong place can always pass")
scfa_rule(guide-tool-version BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "a copied release or digest stays behind after the catalog is raised")
scfa_rule(guide-tool-row-word BORDER all HOME text PAGE "CHECKS.md#document-rules"
  REASON "the guide can only refer to fields that the tool catalog has")
scfa_rule(workflow-yaml BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a workflow the checker cannot read could hide a fault from every workflow rule")
scfa_rule(workflow-log-guard BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a job that stops before its first log would end with a misleading error from the step that reads it")
scfa_rule(workflow-script-lint BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a second file filter or a different command makes GitHub check different scripts from scfa check")
scfa_rule(workflow-cache-stores BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "unbudgeted cache entries can evict entries a check needs")
scfa_rule(workflow-cache-mode BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a job needs a cache mode that fits what it reads or saves")
scfa_rule(workflow-compiled-cache BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "compiled code belongs to the build that checked it and must not reach releases or replay checks")
scfa_rule(workflow-cache-keys BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "the default branch alone saves entries, and readers and writers need the same keys and paths")
scfa_rule(workflow-build-filter BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a workflow's path filter must include the build files and scripts it reads")
scfa_rule(workflow-direct-build BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a build in a workflow would have different settings and order from the same check on a contributor's machine")
scfa_rule(workflow-entry-paths BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "an obsolete or missing entry point breaks a workflow when it runs")
scfa_rule(workflow-command-names BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "invalid workflow command names, modes and parts break jobs that may run only at release")
scfa_rule(workflow-command-triggers BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "changes to a launcher must start the workflow that tests the command")
scfa_rule(workflow-download-retries BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "transient network errors must not stop a workflow download")
scfa_rule(workflow-composite-folders BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a composite action starts CMake in its own checkout and uses the job checkout for its outputs")
scfa_rule(workflow-unfinished-comments BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a workflow comment that leaves work for later must link its issue")
scfa_rule(workflow-suppression-reasons BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a workflow's local linter suppression must explain why it is needed")
scfa_rule(workflow-tool-values BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "workflow tool values and actions come from the registered sources and agreed pins")
scfa_rule(workflow-chosen-containers BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a workflow that builds a chosen commit must use the container from that commit")
scfa_rule(workflow-tool-order BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a job must install its tools before relying on the runner's copies")
scfa_rule(workflow-start-before-checkout BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a job that has not fetched the repository finds none of its files, and a nightly job tells nobody")
scfa_rule(workflow-check-start BORDER all HOME text PAGE "CHECKS.md#conditions-of-workflows"
  REASON "a check that cannot be tried in a fork is tried in a pull request, where all others wait for it")
scfa_rule(workflow-privileged-start BORDER all HOME text PAGE "CHECKS.md#conditions-of-workflows"
  REASON "fork jobs must not use privileged inputs, and benchmark workers execute compared builds without writing rights or secrets")
scfa_rule(workflow-fork-guide BORDER all HOME text PAGE "CHECKS.md#conditions-of-workflows"
  REASON "a contributor looks for a workflow to try a change with, and finds none or one that starts nothing")
scfa_rule(workflow-branch-input BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a run that somebody starts for a branch would build another commit, and its green line says nothing about the branch")
scfa_rule(workflow-check-guard BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a fault in a workflow, guide or script goes unseen until somebody else's pull request fails")
scfa_rule(workflow-test-names BORDER all HOME text PAGE "CHECKS.md#workflow-rules"
  REASON "a job that starts no test finds no fault")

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
scfa_rule(mode-warnings BORDER settings HOME text PAGE "CHECKS.md#old-ways"
  REASON "a build mode that only shows a warning lets it pass until somebody runs a stricter mode")
scfa_rule(compiler-not-pinned BORDER all HOME run PAGE "CHECKS.md#checks"
  REASON "a program by another compiler has other faults than everybody else's, and the build fails far from the cause")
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
scfa_rule(commit-reach BORDER all HOME run PAGE "SIMULATION_AND_RELEASE.md#tests-and-the-engine"
  REASON "each program with the commit in it is linked again after every commit, and its tests run again with nothing new to say")
scfa_rule(made-files BORDER all HOME run PAGE "MARKS_AND_RECORD.md#only-what-changed"
  REASON "a file is compiled against an old one, or before it is there, and only a clean build shows it")

# ---- The rules themselves ----

scfa_rule(exception-needless BORDER all HOME text PAGE "README.md#one-source"
  REASON "a row that nothing needs lets the next fault of its kind pass")
scfa_rule(rule-untested BORDER all HOME text PAGE "CHECKS.md#checks"
  REASON "a rule that was never seen to refuse anything may refuse nothing")
scfa_rule(rule-coverage BORDER all HOME text PAGE "CHECKS.md#rule-coverage"
  REASON "a reduction in protection needs a reason that names the exact change")
scfa_rule(exception-for-new-code BORDER all HOME text PAGE "CHECKS.md#exceptions-for-new-code"
  REASON "whoever may excuse his own new code obeys no rule at all, and the lists for old code grow for ever")

# ---- The rows of the options ----

scfa_rule(benchmark-question BORDER settings HOME run PAGE "proof/benchmarking-two-builds.md#states-and-events"
  REASON "a benchmark that asks nothing gives a number that somebody believes")
scfa_rule(benchmark-builds BORDER launch HOME run PAGE "proof/benchmarking-two-builds.md#how-it-works"
  REASON "two builds that differ in more than the question were timed before, and told as a result")
scfa_rule(option-row BORDER settings HOME run PAGE "OPTION_ROWS.md#a-row"
  REASON "an option without its reason and its proof is changed by the next one who does not know them")
scfa_rule(option-effect BORDER settings HOME run PAGE "OPTION_ROWS.md#how-it-works"
  REASON "an option that is accepted can still do nothing, or do it to code that it must leave alone")
scfa_rule(option-page BORDER settings HOME run PAGE "OPTION_ROWS.md#how-it-works"
  REASON "a page that is not as its rows tells a reader what no build does")
scfa_rule(option-change BORDER settings HOME run PAGE "OPTION_ROWS.md#the-proof-and-its-options"
  REASON "a choice that was proved once goes, and nobody is told that the new one was never tried")

scfa_rule(call-upwards BORDER all HOME text PAGE "README.md#layers"
  REASON "a call can use a function from a higher layer even when another file loaded it")
scfa_rule(target-upwards BORDER all HOME targets PAGE "README.md#layers"
  REASON "a target or a build product that takes one from above makes the lower layer depend on the higher one")
scfa_rule(dispatch-computed BORDER all HOME text PAGE "README.md#layers"
  REASON "a command assembled at run time can hide a use that the text cannot check")
scfa_rule(global-owner BORDER all HOME text PAGE "README.md#layers"
  REASON "the meaning of a global property changes with whichever file writes it last")
# BuildRules.ConfigureChecksTargetEdges exercises the target graph built during configure.
# BuildRules.TargetsAndPropertiesHaveLayersAndOwners checks both target and global-property ownership.

scfa_rule_change(cmake-least KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(file-owner KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(layer-upwards KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(path-computed KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(rule-untested KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(source-place KIND "scope narrowed"
  DETAIL "tree (((((((((((((((cmake/** + tools/project-rules/**) + (*.cmake + *CMakeLists.txt)) + root preset manifest) + ((Unix launcher + Windows launcher) + PowerShell launcher)) + launch/**) + .github/workflows/**) + .github/actions/**) + **/Dockerfile) + **/Dockerfile.*) - dependencies/**) & ((((*.cmake + *CMakeLists.txt) + ((cmake/** + tools/project-rules/**) & ((*.cpp + *.h) + *.sh))) + *.sh) + root preset manifest)) + ((tools/project-rules/** & ((*.cpp + *.h) + ((((((((*.cc + *.cxx) + *.hpp) + *.hh) + *.hxx) + *.inl) + *.inc) + *.ipp) + *.tpp))) + ((((cmake/** + tests/launch/**) + tests/plan/**) + tools/plan/**) & (*.cpp + *.h)))) + GitHub ownership manifest) + cache stores table) + ((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML)))) + resolved CMake includes and preset references"
  BECAUSE "The shared tree inventory also reads workflow entry sources and Git attributes")
scfa_rule_change(workflow-cache-mode KIND "scope narrowed"
  DETAIL "tree (((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML))) + cache stores table) + compiled-cache producer and consumer commands"
  BECAUSE "The joined workflow policies add script entry sources and Git attributes")
scfa_rule_change(workflow-cache-stores KIND "scope narrowed"
  DETAIL "tree (((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML))) + cache stores table) + compiled-cache producer and consumer commands"
  BECAUSE "The joined workflow policies add script entry sources and Git attributes")
scfa_rule_change(workflow-compiled-cache KIND "scope narrowed"
  DETAIL "tree (((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML))) + cache stores table) + compiled-cache producer and consumer commands"
  BECAUSE "The joined workflow policies add script entry sources and Git attributes")
scfa_rule_change(workflow-script-lint KIND "scope narrowed"
  DETAIL "tree (((.github/workflows/* & (*.yaml + *.yml)) + (GitHub action manifest (YAML) + GitHub action manifest (YML))) + cache stores table) + compiled-cache producer and consumer commands"
  BECAUSE "The joined workflow policies add script entry sources and Git attributes")
