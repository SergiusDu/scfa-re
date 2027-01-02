include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaPolicy.cmake" NO_POLICY_SCOPE)
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaSmallTool.cmake")

get_filename_component(_scfa_root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
scfa_small_tool(program scfa_performance_recording tools/performance "${_scfa_root}/build/performance-tool")
message(STATUS "${program}")
