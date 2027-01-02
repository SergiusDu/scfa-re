# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What each function that makes something has to be told, and the bare commands that it stands for.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/MARKS_AND_RECORD.md#marks
#
#   scfa_marks(<function>
#     GIVEN <word>...            what stands behind these words must be given, and must say something
#     ONE_OF <word>...           one of these must be given
#     PLAIN <word>...            words behind which stands no sentence: files, programs, numbers
#     STANDS_FOR <command>...    CMake's own command, `file:WRITE` for file(WRITE ...). Nobody else calls it
#     LIES_IN <folder>)          where the function is, and its bare command with it

scfa_marks(scfa_target GIVEN FOR PLAIN KIND SOURCES
  STANDS_FOR add_executable add_library LIES_IN cmake/base/marks/)
scfa_marks(scfa_step GIVEN DOES BECAUSE ONE_OF IN AFTER PLAIN IN OUT AFTER COMMAND
  STANDS_FOR add_custom_command add_custom_target LIES_IN cmake/base/marks/)
scfa_marks(scfa_copy_step GIVEN DOES BECAUSE IN OUT PLAIN IN OUT LIES_IN cmake/base/marks/)
scfa_marks(scfa_step_each_time GIVEN DOES BECAUSE EACH_TIME COMMAND PLAIN OUT COMMAND LIES_IN cmake/base/marks/)
scfa_marks(scfa_plan_validation GIVEN DOES BECAUSE IN OUT COMMAND PLAIN IN OUT COMMAND)
scfa_marks(scfa_test GIVEN SOURCES ENGINE BREAKS PLAIN SOURCES ENGINE NEEDS READS
  STANDS_FOR add_test gtest_discover_tests LIES_IN cmake/base/marks/)
scfa_marks(scfa_test_again GIVEN OF BREAKS ARGUMENTS PLAIN OF ARGUMENTS
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_test_cases GIVEN OF BREAKS CASES PLAIN OF CASES
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_test_script GIVEN BREAKS ONE_OF PYTHON CMAKE PLAIN PYTHON CMAKE LABEL READS NEEDS ENVIRONMENT
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_test_cmake GIVEN COMMAND BREAKS READS PLAIN COMMAND READS NEEDS
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_test_module GIVEN FOR SOURCES PLAIN SOURCES
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_first_test GIVEN BREAKS BEFORE COMMAND PLAIN BEFORE COMMAND
  LIES_IN cmake/base/marks/)
scfa_marks(scfa_links_commit GIVEN BECAUSE
  LIES_IN cmake/engine/)
scfa_marks(scfa_run GIVEN WHY COMMAND PLAIN COMMAND
  STANDS_FOR execute_process LIES_IN cmake/base/run/)
scfa_marks(scfa_ask GIVEN WHY COMMAND ONE_OF ENDS EACH_END_BECAUSE PLAIN ENDS COMMAND
  STANDS_FOR execute_process LIES_IN cmake/base/run/)
scfa_marks(scfa_write GIVEN WHY CONTENT PLAIN CONTENT
  STANDS_FOR file:WRITE file:APPEND file:CONFIGURE configure_file LIES_IN cmake/base/files/)
scfa_marks(scfa_delete GIVEN WHY
  STANDS_FOR file:REMOVE file:REMOVE_RECURSE LIES_IN cmake/base/files/)
scfa_marks(scfa_instead GIVEN WANTED TAKEN RIGHT_BECAUSE
  STANDS_FOR message:WARNING message:AUTHOR_WARNING LIES_IN cmake/base/marks/)
scfa_marks(scfa_fault GIVEN FOUND NEEDED NEXT
  STANDS_FOR message:FATAL_ERROR message:SEND_ERROR LIES_IN cmake/base/marks/)
