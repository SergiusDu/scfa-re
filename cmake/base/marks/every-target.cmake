include_guard(GLOBAL)
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What each target of the build gets, those of the libraries too: an option that changes the layout of a type, a runtime or
# the form of the objects has to be the same in all that is linked into one program. CMake's commands for a folder reach
# only what is added after them and below them, and nobody sees at a target where it has them from.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#old-ways
#
#   scfa_every_target(COMPILE_OPTIONS "-ffile-compilation-dir=.")   notes it, at whatever place
#   scfa_give_every_target()                                       the last lines of a project: each target gets all of it

# Notes <word>... for each target: COMPILE_OPTIONS, COMPILE_DEFINITIONS, LINK_OPTIONS, LINK_DIRECTORIES or
# LINK_LIBRARIES. They stand before the target's own, in the order in which they were noted.
function(scfa_every_target kind)
  set_property(GLOBAL APPEND PROPERTY SCFA_EVERY_TARGET_${kind} ${ARGN})
endfunction()

# Sets <out> to what was noted until now.
function(scfa_of_every_target out kind)
  get_property(words GLOBAL PROPERTY SCFA_EVERY_TARGET_${kind})
  set(${out} "${words}" PARENT_SCOPE)
endfunction()

# Sets <out> to all targets of <folder> and below it that compile or link something.
function(_scfa_compiled_targets out folder)
  set(found "")
  get_property(targets DIRECTORY "${folder}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(type MATCHES "^(EXECUTABLE|(STATIC|SHARED|MODULE|OBJECT)_LIBRARY)$")
      list(APPEND found ${target})
    endif()
  endforeach()
  get_property(below DIRECTORY "${folder}" PROPERTY SUBDIRECTORIES)
  foreach(each IN LISTS below)
    _scfa_compiled_targets(more "${each}")
    list(APPEND found ${more})
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

function(scfa_give_every_target)
  _scfa_compiled_targets(targets "${CMAKE_CURRENT_SOURCE_DIR}")
  foreach(kind IN ITEMS COMPILE_OPTIONS COMPILE_DEFINITIONS LINK_OPTIONS LINK_DIRECTORIES LINK_LIBRARIES)
    scfa_of_every_target(words ${kind})
    if(words STREQUAL "")
      continue()
    endif()
    foreach(target IN LISTS targets)
      get_target_property(type ${target} TYPE)
      if(kind STREQUAL "LINK_LIBRARIES" AND NOT type MATCHES "^(EXECUTABLE|(SHARED|MODULE)_LIBRARY)$")
        continue() # an archive would hand them on to whoever links it
      endif()
      get_property(own TARGET ${target} PROPERTY ${kind})
      set_property(TARGET ${target} PROPERTY ${kind} ${words} ${own})
    endforeach()
  endforeach()
endfunction()
