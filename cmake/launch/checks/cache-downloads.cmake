include_guard()
# What GitHub's caches of downloads hold: every file that a configure fetches, for each system.
function(scfa_run_check_recipe)
scfa_check_job(windows)
scfa_check_only_asked("it only fills GitHub's cache")
scfa_check_needs(SYSTEM windows)
scfa_check_run(cmake "-DSCFA_DEPENDENCIES_BUT=FX11;vulkan;zlib" -P cmake/deps/dependencies.cmake)
scfa_check_job(linux)
scfa_check_only_asked("it only fills GitHub's cache")
scfa_check_run(cmake -DSCFA_DEPENDENCIES_OF_ALL=ON "-DSCFA_DEPENDENCIES_BUT=dxsdk;FX11;vulkan;zlib"
  -P cmake/deps/dependencies.cmake)
endfunction()
