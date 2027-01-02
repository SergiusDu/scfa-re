include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/ScfaPolicy.cmake" NO_POLICY_SCOPE)
set(_file "${CMAKE_CURRENT_BINARY_DIR}/performance-recording-cli-test.jsonl")
file(WRITE "${_file}" [=[{"type":"session","format":1,"metadata":{"build":"cli-fixture"}}
{"type":"sample","sequence":"2","raw":{"position":{"gameTick":15,"session":3},"metrics":{"frameMs":22.5}}}
{"type":"sample","sequence":"3","raw":{"position":{"gameTick":16,"session":3},"metrics":{}}}
{"type":"end","sequence":"3"}
]=])
execute_process(COMMAND "${INSPECTOR}" "${_file}" --from-tick 15 --to-tick=15 --session 3 --frame-stages
  RESULT_VARIABLE _valid OUTPUT_VARIABLE _out ERROR_VARIABLE _error)
if(NOT _valid EQUAL 0 OR NOT _out MATCHES [["matched":1]] OR NOT _out MATCHES [["emitted":1]]
    OR NOT _out MATCHES [["missingSamples":1]] OR NOT _out MATCHES [["inputFrameStages":]])
  message(FATAL_ERROR "Unexpected recording selection (${_valid}): ${_out}\n${_error}")
endif()
execute_process(COMMAND "${INSPECTOR}" "${_file}" --from-tick 15 --to-tick=15 --session 3 --peaks=1
  RESULT_VARIABLE _valid OUTPUT_VARIABLE _out ERROR_VARIABLE _error)
file(REMOVE "${_file}")
if(NOT _valid EQUAL 0 OR NOT _out MATCHES [["perMetricLimit":1]] OR NOT _out MATCHES [["value":22[.]5]]
    OR NOT _out MATCHES [["matched":1]] OR NOT _out MATCHES [["emitted":0]] OR _out MATCHES [["inputFrameStages":]])
  message(FATAL_ERROR "Unexpected recording peaks (${_valid}): ${_out}\n${_error}")
endif()
execute_process(COMMAND "${INSPECTOR}" recording.jsonl --peaks 11
  RESULT_VARIABLE _invalid OUTPUT_VARIABLE _out ERROR_VARIABLE _error)
if(NOT _invalid EQUAL 2 OR NOT _error MATCHES "--peaks count must be between 1 and 10")
  message(FATAL_ERROR "Peak report accepted an out-of-range cap: ${_invalid} ${_error}")
endif()
execute_process(COMMAND "${INSPECTOR}" recording.jsonl --menu --from-tick 1
  RESULT_VARIABLE _invalid OUTPUT_VARIABLE _out ERROR_VARIABLE _error)
if(NOT _invalid EQUAL 2 OR NOT _error MATCHES "--menu cannot be combined with a game tick range")
  message(FATAL_ERROR "Invalid options did not return a usage error: ${_invalid} ${_error}")
endif()

# The recordings of the game itself, which RecordingTests.cpp makes: a whole one, one with a wrong byte, and the one of a
# game that ended while it wrote.
set(_folder "${CMAKE_CURRENT_BINARY_DIR}/performance-recording-cli-test")
file(MAKE_DIRECTORY "${_folder}")
execute_process(COMMAND "${RECORDING_TESTS}" --write-recordings "${_folder}" COMMAND_ERROR_IS_FATAL ANY)
function(_read_typed name)
  execute_process(COMMAND "${INSPECTOR}" "${_folder}/${name}.scfaperf" ${ARGN}
    RESULT_VARIABLE _status OUTPUT_VARIABLE _out ERROR_VARIABLE _error)
  return(PROPAGATE _status _out _error)
endfunction()
_read_typed(whole --from-tick 16 --limit 5)
set(_whole "${_status} ${_out}${_error}")
_read_typed(whole --peaks=1)
set(_peaks "${_status} ${_out}${_error}")
_read_typed(damaged)
set(_damaged "${_status} ${_error}")
_read_typed(cut --limit 5)
set(_cut "${_status} ${_out}${_error}")
_read_typed(byte-after-end --limit 5)
set(_after_end "${_status} ${_out}${_error}")
# In the folder that this test has just made, so that no file of that name is there.
_read_typed(missing)
set(_missing "${_status} ${_out}${_error}")
file(REMOVE_RECURSE "${_folder}")
if(NOT _whole MATCHES "^0 " OR NOT _whole MATCHES [["gameTick":16]] OR NOT _whole MATCHES [["frameMs":30[.]5]]
    OR _whole MATCHES [["frameMs":22[.]5]] OR NOT _whole MATCHES [["matched":1]])
  message(FATAL_ERROR "Unexpected selection of a typed recording: ${_whole}")
endif()
if(NOT _peaks MATCHES "^0 " OR NOT _peaks MATCHES [["perMetricLimit":1]] OR NOT _peaks MATCHES [["value":30[.]5]])
  message(FATAL_ERROR "Unexpected peaks of a typed recording: ${_peaks}")
endif()
if(NOT _damaged MATCHES "^1 Performance recording: .*typed recording frame digest does not match at byte ")
  message(FATAL_ERROR "A damaged typed recording was not refused: ${_damaged}")
endif()
if(NOT _cut MATCHES "^0 " OR NOT _cut MATCHES "\"partial-tail\"" OR NOT _cut MATCHES [["frameMs":22[.]5]]
    OR _cut MATCHES [["frameMs":30[.]5]])
  message(FATAL_ERROR "The recording of a game that ended while it wrote was not read up to there: ${_cut}")
endif()
if(NOT _after_end MATCHES "^1 " OR NOT _after_end MATCHES [["status":"contradictory"]]
    OR NOT _after_end MATCHES [["damagedLine":5,]]
    OR NOT _after_end MATCHES "\nPerformance recording: frame 5: record follows the terminal record\n$"
    OR NOT _after_end MATCHES [["frameMs":22[.]5]] OR NOT _after_end MATCHES [["frameMs":30[.]5]])
  message(FATAL_ERROR "A byte after the end of a typed recording was not refused, or what stands before it is lost: "
    "${_after_end}")
endif()
if(NOT _missing MATCHES "^1 Performance recording: cannot open [^\n]*missing[.]scfaperf\n$")
  message(FATAL_ERROR "A recording that is not there was not reported by its name alone: ${_missing}")
endif()
