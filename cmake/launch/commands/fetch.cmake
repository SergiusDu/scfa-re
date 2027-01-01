# fetch: brings the build tools and libraries that this checkout names
#
# Group:     Get the newest version
# For:       Being ready before you need it, such as before a journey without a
#            network. Each command that builds does the same by itself, and
#            `update` ends with it.
# Runs:      Fetches what is older here than its row in
#            cmake/settings/tools.cmake and the libraries of the game.
#            Windows also fetches MinGW-w64 and the pinned LLVM source. A newer tool of
#            yours stays in use. Nothing goes into the system, and no
#            administrator is asked: the tools are in the cache that all your
#            checkouts share (`health` shows it).
#            Xcode has an installer of its own.
# Arguments: --dry-run says what it would fetch.
# Example:   scfa fetch
# Time:      Depends on which tools and libraries are already in the shared cache.
# Results:   The folders of the tools, for a build with plain cmake.
# Exit:      0, or 1 when something could not be fetched.

include("${SCFA_ROOT}/cmake/launch/fetch.cmake")

function(scfa_fetch)
  if(ARGC)
    scfa_refuse(fetch "fetch takes no arguments, not ${ARGV0}.")
  endif()
  scfa_run_shown("" cmake -P cmake/deps/dependencies.cmake)
  scfa_build_tools(tools)
  if(COMMAND scfa_system_extra_fetch_tools)
    scfa_system_extra_fetch_tools(extra)
    list(APPEND tools ${extra})
  endif()
  scfa_bring_tools(folders wrong ON "ALL cmake" ${tools})
  foreach(folder IN LISTS folders)
    scfa_print("${folder}")
  endforeach()
  if(wrong) # what was brought before this look is not what the rows ask for
    list(JOIN wrong "\n" wrong)
    if(SCFA_DRY_RUN)
      scfa_print("Would fetch:\n${wrong}")
    else()
      message("Still missing:\n${wrong}")
      scfa_exit(1)
    endif()
  endif()
  list(LENGTH folders count)
  scfa_did("the dependencies and ${count} tools, each at its pinned version")
endfunction()
