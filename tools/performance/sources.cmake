# The performance recording's reader: the translation units that read a recording, in the inspector and in the
# recorder file tests alike. Paths are relative to the repository root; whoever includes this file prepends the
# root. The tree's way for a list that several builds compile is such a sources.cmake beside its files, as
# src/remote/sources.cmake and src/platform/sdl/scripted-input/sources.cmake stand.
set(SCFA_PERFORMANCE_READER_SOURCES
  tools/performance/CameraTimeline.cpp
  tools/performance/FrameStages.cpp
  tools/performance/JsonFields.cpp
  tools/performance/Peaks.cpp
  tools/performance/Recording.cpp
  tools/performance/TypedFrameInput.cpp
  tools/performance/TypedRecording.cpp
  src/online/Json.cpp
)
