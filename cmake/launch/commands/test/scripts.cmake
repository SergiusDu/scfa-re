# test <how> scripts: looks for faults in scripts and workflows
#
# Group:     Look for faults
# For:       A change to a script, a workflow or Python. A fault there shows
#            on another system, or when something fails that no test makes
#            fail. `test` and `check` run this by themselves after such
#            a change.
# Runs:      The linters and formatters that cmake/launch/linters names for the
#            kinds of the changed files, and only those. The first run fetches
#            them into the shared cache. Then the rules of the build, over all of
#            its files: layers, form and marks (docs/development/build/CHECKS.md).
#            Their program is made once, and needs a compiler for C++23.
# Arguments: --all   every file, not only the changed ones
# Example:   scfa test release scripts
# Time:      Seconds; with --all up to a minute.
# Results:   Each finding, with its file and line, the reason and what to do. `format` corrects the layout.
# Exit:      0 when nothing was found and every program ran, else 1.

include("${SCFA_ROOT}/cmake/launch/lint.cmake")
include("${SCFA_ROOT}/cmake/launch/rules.cmake")

# A part of `test`.
list(APPEND SCFA_TEST_PARTS scripts)
set(SCFA_TEST_FINDER_scripts scfa_changed_for_lint)

# Sets <broken> to ON when a file breaks a rule of the build.
function(scfa_rules_of_this_checkout broken)
  if(SCFA_DRY_RUN)
    scfa_print("> git ls-files -z --cached --others --exclude-standard | architecture-guard changed <checkout>")
    set(${broken} OFF PARENT_SCOPE)
    return()
  endif()
  scfa_build_preset_field(dev configurePreset preset)
  scfa_configure_preset_field("${preset}" toolchainFile toolchain)
  scfa_ask_rules(broke "${SCFA_ROOT}" "${SCFA_ROOT}/${toolchain}" OFF)
  if(NOT broke)
    scfa_did("the rules of the build")
  endif()
  set(${broken} "${broke}" PARENT_SCOPE)
endfunction()

function(scfa_test_scripts)
  set(all "")
  if("${ARGV}" STREQUAL "--all")
    set(all ALL)
  elseif(ARGC GREATER 0)
    scfa_refuse("test scripts" "test scripts takes --all or nothing, not ${ARGV}.")
  endif()
  # The linters come first: they need no compiler, and the command stops where the program of the rules has none.
  scfa_lint(right left_out ${all})
  if(left_out)
    message("Not run:\n${left_out}")
  endif()
  scfa_rules_of_this_checkout(broken)
  if(left_out OR broken OR NOT right)
    scfa_exit(1)
  endif()
endfunction()
