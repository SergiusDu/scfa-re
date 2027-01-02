include_guard(GLOBAL)
# Engine addition (dedicated-server plan WPR.21): scfa_math_dump, the difffuzz
# targets' own side linked against the engine's objects (README.md,
# "Cross-platform dump"). Included by cmake/programs/tools.cmake: on Windows on
# scfa_engine_whole, elsewhere on scfa_sim_whole, with SCFA_MATH_DUMP_ENGINE naming
# that target.
#
# Built with every build and checked right after it against
# tests/math_dump/golden.txt, retail's outputs (difffuzz --dump): the first two
# blocks per target (131,072 inputs, in parts side by side:
# check-after-build.cmake), and against
# tests/math_dump/retail_values.txt, retail's values for up to 64 inputs per
# target (difffuzz --values, plan WPL.26). The `math_dump_<n>` tests check all
# 1,000,000 inputs and the values.

function(scfa_add_math_dump)
  set(sources "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src")
  scfa_target(scfa_math_dump KIND EXECUTABLE FOR "prints what the engine's math gives for fixed inputs, to compare with retail"
    SOURCES "${sources}/dump_main.cpp" "${sources}/gen.cpp" "${sources}/targets_math.cpp" "${sources}/targets_sim.cpp"
      "${sources}/sdk_mirror.cpp" "${sources}/retail_absent.cpp")
  target_compile_definitions(scfa_math_dump PRIVATE DIFFFUZZ_ENGINE_LINKED)
  target_include_directories(scfa_math_dump PRIVATE "${sources}")
  target_link_libraries(scfa_math_dump PRIVATE ${SCFA_MATH_DUMP_ENGINE})

  set(golden "${PROJECT_SOURCE_DIR}/tests/math_dump/golden.txt")
  set(values "${PROJECT_SOURCE_DIR}/tests/math_dump/retail_values.txt")
  scfa_step(check-math-dump DOES "Checking the engine's math against retail (tests/math_dump/golden.txt, retail_values.txt)"
    BECAUSE "a build whose math differs from the original game plays another game than the other players"
    AFTER scfa_math_dump
    COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=$<TARGET_FILE:scfa_math_dump>" "-DGOLDEN=${golden}" "-DVALUES=${values}"
      -P "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/check-after-build.cmake")
  scfa_add_test_in_parts(math_dump 8 scfa_math_dump --check "${golden}" --values "${values}")
  foreach(part RANGE 1 8)
    scfa_test_reads(math_dump_${part} tests/math_dump)
  endforeach()
endfunction()
