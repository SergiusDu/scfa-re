# Makes an entry of the shared cache, for scfa_cache_store:
# https://github.com/Draiget/scfa-re/blob/master/cmake/cache/cache.cmake
#
#   cmake -DFOLDER=<folder> -DNAMES=<names in it> -DMADE=<where to make it> -DENTRY=<its place> -P cmake/cache/store.cmake

# Engine addition: https://github.com/Draiget/scfa-re/issues/641
include("${CMAKE_CURRENT_LIST_DIR}/../base/least.cmake" NO_POLICY_SCOPE NO_DIAGNOSTIC_SCOPE)

include("${CMAKE_CURRENT_LIST_DIR}/../base/files/delete.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/files/glob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../base/run/run.cmake")
foreach(name IN LISTS NAMES)
  set(parent "${MADE}/files/${name}")
  cmake_path(GET parent PARENT_PATH parent)
  file(COPY "${FOLDER}/${name}" DESTINATION "${parent}")
endforeach()

# What the copies have to be, not what they are. The digest of these lines in the last one tells whether all are there.
scfa_glob_pattern(pattern "${MADE}/files")
file(GLOB_RECURSE names RELATIVE "${MADE}/files" "${pattern}/*")
set(sums "")
foreach(name IN LISTS names)
  file(SHA256 "${FOLDER}/${name}" sum)
  string(APPEND sums "${sum}  ${name}\n")
endforeach()
string(SHA256 sum "${sums}")
string(APPEND sums "${sum}\n")
file(WRITE "${MADE}/SHA256SUMS" "${sums}")
file(READ "${MADE}/SHA256SUMS" have)
if(NOT have STREQUAL sums) # file(WRITE) does not say so
  message(FATAL_ERROR "the disk is full")
endif()

if(NOT CMAKE_HOST_WIN32) # what a system gives to new folders can let a group write
  scfa_run(WHY "no other user can write into the cache" COMMAND chmod -R go-w "${MADE}")
endif()
cmake_path(GET ENTRY PARENT_PATH dir)
cmake_path(GET dir PARENT_PATH dir) # of the cache
scfa_delete_made(kept "${dir}" "${ENTRY}")
if(NOT kept)
  scfa_move(kept "${MADE}" "${ENTRY}")
endif()
if(kept)
  message(FATAL_ERROR "${kept}")
endif()
