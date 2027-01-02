# telemetry <recording.scfaperf> [inspector options]: reads a local performance recording
#
# Group:     Look for faults
# For:       Finding latency stages, performance peaks and recording gaps by game tick.
# Runs:      The recording inspector, built incrementally with the local C++ toolchain.
# Arguments: The recording path is relative to the current directory or absolute:
#            a .scfaperf file, or a .jsonl file of a preview build.
#            Select records with --session, --replay-segment, --from-tick,
#            --to-tick, --from-sequence, --to-sequence, --input-id or --menu.
#            Use --limit for sample count and --peaks for the extremes of each
#            metric. Only a preview .jsonl file holds the traces for
#            --frame-stages (recompute frame timings), --camera-bin (GPU work by
#            camera distance), --input-id and the input latency in --peaks.
#            For inspector usage, run scfa telemetry -- --help.
# Example:   scfa telemetry "logs/performance-recordings/Performance-123.scfaperf" --from-tick 120
# Time:      The inspector builds on first use and reads the recording once.
# Results:   Selected records and a summary as JSON Lines on standard output.
# Exit:      The inspector's status or the status of building it.

# Detect malformed flags before building the inspector. Its parser owns the values and their combinations.
function(_scfa_telemetry_check_arguments)
  if(ARGC EQUAL 0)
    scfa_refuse(telemetry "Give the path to a local performance recording.")
  endif()
  set(wants_value "")
  foreach(word IN LISTS ARGN)
    if(wants_value)
      if(word MATCHES "^--" OR word STREQUAL "${SCFA_EMPTY}")
        scfa_refuse(telemetry "${wants_value} needs a value.")
      endif()
      set(wants_value "")
    elseif(word STREQUAL "--" OR word STREQUAL "--help" OR word STREQUAL "-h")
      return()
    else()
      string(REGEX REPLACE "=.*$" "" name "${word}")
      if(name MATCHES "^--(session|replay-segment|from-tick|to-tick|from-sequence|to-sequence|input-id)$"
          OR name MATCHES "^--(limit|peaks|camera-bin|menu|frame-stages)$")
        get_property(takes GLOBAL PROPERTY "SCFA_FLAG_${name}")
        if(takes AND word STREQUAL name)
          set(wants_value "${name}")
        elseif(takes AND word STREQUAL "${name}=")
          scfa_refuse(telemetry "${name} needs a value.")
        elseif(NOT takes AND NOT word STREQUAL name)
          scfa_refuse(telemetry "${name} takes no value.")
        endif()
      endif()
    endif()
  endforeach()
  if(wants_value)
    scfa_refuse(telemetry "${wants_value} needs a value.")
  endif()
endfunction()

function(scfa_telemetry)
  set(arguments ${ARGV} ${SCFA_HANDED_ON})
  _scfa_telemetry_check_arguments(${arguments})

  set(build "${SCFA_ROOT}/tools/performance/Build.cmake")
  scfa_program(scfa_performance_recording program)
  set(program "${SCFA_ROOT}/build/performance-tool/${program}")

  if(SCFA_DRY_RUN)
    scfa_pack(build "${build}")
    scfa_run("" cmake -P "${build}")
  else()
    execute_process(COMMAND "${CMAKE_COMMAND}" -P "${build}"
      RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT status STREQUAL "0")
      message("${output}${error}")
      scfa_exit("${status}")
    endif()
  endif()

  scfa_pack(directory "${CMAKE_CURRENT_BINARY_DIR}")
  scfa_pack(program "${program}")
  scfa_run("" cmake -E chdir "${directory}" "${program}" ${arguments})
endfunction()
