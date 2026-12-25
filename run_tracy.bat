@echo off
rem Starts the Tracy profiler, in the release that the game is built with: the row `tracy` of cmake/settings/tools.cmake.
rem What is not in tools\tracy yet, or is of another release, is fetched and compared with its digest.
where cmake >nul 2>&1 || (
  echo This needs CMake in PATH, which docs/development/BUILDING.md says how to get.
  exit /b 1
)
rem A script of ours starts in the checkout; the words of the caller may be paths from where he stands.
pushd "%~dp0"
cmake -P cmake\programs\tracy-profiler.cmake || (popd & exit /b 1)
popd
start "" "%~dp0tools\tracy\tracy-profiler.exe" %*
