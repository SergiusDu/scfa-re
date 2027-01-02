# Prints the program of each test in a folder whose programs are not built, in every form in which CMake writes a test.
# For the test PartRules.ATestWhoseProgramDidNotBuildIsNamed.
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/launcher.cmake")
cmake_path(SET SCFA_ROOT NORMALIZE "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SCFA_HOST linux-x64)
include("${SCFA_ROOT}/cmake/launch/steps.cmake")
file(WRITE "${WORK}/CTestTestfile.cmake"
  "add_test([=[one]=] \"/b/one_tests\" \"--x\")\nadd_test(\"two\" \"/b/two_tests\")\nadd_test(three \"/b/three_tests\")\n"
  "set_tests_properties(\"two\" PROPERTIES LABELS \"Sim\")\nsubdirs(\"below\")\n")
file(WRITE "${WORK}/below/CTestTestfile.cmake" "add_test([=[four]=] \"/b/four_tests\")\n"
  "add_test([=[five]=] \"/b/testwatch/scfa_test_end\" \"/b/five_tests\" \"--x\")\n")
_scfa_programs_of_tests(all "${WORK}")
message("${all}")
