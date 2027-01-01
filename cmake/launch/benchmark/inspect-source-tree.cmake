include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#
# Git's tree and attribute answers are safe to ask for before a checkout or configure.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
include("${CMAKE_CURRENT_LIST_DIR}/../../base/long-lists.cmake")

function(scfa_benchmark_inspect_source_tree out side tree)
  set(source "")
  math(EXPR programs "${programs} + 1")
  scfa_ask(entries WHY "the names, modes and object identities of the frozen tree"
    EACH_END_BECAUSE "a missing tree or subtree is a source-admission fault"
    COMMAND git -c core.quotePath=false ls-tree -rt --full-tree "--format=%(objectmode)%x09%(objectname)%x09%(path)%x09." "${tree}"
    WORKING_DIRECTORY "${SCFA_ROOT}" ERROR_QUIET)
  if(NOT entries_END STREQUAL "0")
    scfa_benchmark_record_fault(source-tree "${side}" "${tree}" "git ls-tree exited ${entries_END}" "a readable tree"
      "restore missing Git objects")
  else()
    scfa_pack(rows "${entries}")
    string(REPLACE "\n" ";" rows "${rows}")
    set(patches "")
    foreach(row IN LISTS rows)
      if(NOT row MATCHES "^([0-9]+)\t([0-9a-f]+)\t(.*)\t[.]$")
        continue()
      endif()
      set(mode "${CMAKE_MATCH_1}")
      set(object "${CMAKE_MATCH_2}")
      set(path "${CMAKE_MATCH_3}")
      if(mode STREQUAL "040000" AND path STREQUAL "src")
        set(source "${object}")
      elseif(path MATCHES "^dependencies/patches/.+[.]patch$")
        list(APPEND patches "${path}")
      endif()
      string(TOLOWER "${path}" folded)
      if(DEFINED path_at_${folded})
        scfa_unpack(other_path "${path_at_${folded}}")
        scfa_unpack(original_path "${path}")
        scfa_benchmark_record_fault(path-case "${side}" "${tree}" "${other_path} and ${original_path}"
          "distinct paths on case-insensitive filesystems" "rename one path and update its references")
      else()
        set(path_at_${folded} "${path}")
      endif()
    endforeach()
    set(paths "")
    foreach(path IN LISTS patches)
      scfa_unpack(path "${path}")
      string(REPLACE ";" "\\;" path "${path}")
      list(APPEND paths "${path}")
    endforeach()
    while(paths)
      scfa_take_part(arguments paths)
      math(EXPR programs "${programs} + 1")
      scfa_ask(attributes WHY "Git must keep dependency patches byte-exact on every checkout"
        EACH_END_BECAUSE "unreadable attributes prevent patch admission"
        COMMAND git -c core.quotePath=false check-attr "--source=${tree}" text -- ${arguments}
        WORKING_DIRECTORY "${SCFA_ROOT}" ERROR_QUIET)
      if(NOT attributes_END STREQUAL "0")
        scfa_benchmark_record_fault(patch-line-endings "${side}" "${tree}" "Git attributes unavailable" "byte-exact patch inputs"
          "check the tree and its .gitattributes")
      else()
        scfa_pack(attributes "${attributes}")
        string(REPLACE "\n" ";" attributes "${attributes}")
        foreach(attribute IN LISTS attributes)
          if(NOT attribute MATCHES ": text: unset$")
            scfa_unpack(attribute "${attribute}")
            scfa_benchmark_record_fault(patch-line-endings "${side}" "${tree}" "${attribute}" "the patch's Git text attribute unset"
              "mark the patch -text and commit its original bytes")
          endif()
        endforeach()
      endif()
    endwhile()
  endif()
  set(${out} "${source}" PARENT_SCOPE)
  foreach(field IN ITEMS programs faults fault_count)
    set(${field} "${${field}}" PARENT_SCOPE)
  endforeach()
endfunction()
