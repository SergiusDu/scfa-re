# The performance recording's reader: the translation units that read a recording, in the inspector and in the
# recorder file tests alike. Paths are relative to the repository root; whoever includes this file prepends the
# root. The tree's way for a list that several builds compile is such a sources.cmake beside its files, as
# src/remote/sources.cmake and src/platform/sdl/scripted-input/sources.cmake stand.
set(SCFA_PERFORMANCE_READER_SOURCES
  tools/performance/adapters/file/Recording.cpp
  tools/performance/adapters/file/TypedFrameInput.cpp
  tools/performance/adapters/file/TypedRecording.cpp
  tools/performance/core/CameraTimeline.cpp
  tools/performance/core/FrameStages.cpp
  tools/performance/core/JsonFields.cpp
  tools/performance/core/Peaks.cpp
  tools/performance/core/Selection.cpp
  src/online/Json.cpp
)
