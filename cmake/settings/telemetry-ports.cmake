# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# The only headers by which the engine reaches the game's telemetry, and by which the analysis of its recordings reaches
# the engine. The architecture check (telemetry-includes) refuses each other one, and a header here that nobody
# includes. It judges as soon as src/moho/telemetry has a file.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#modules-of-the-game
#
#   scfa_telemetry_port(<source of the engine> <header of the telemetry>...)
#   scfa_telemetry_analysis_header(<header of the engine>...)

scfa_telemetry_port(src/moho/render/PerformancePanel.cpp
  src/moho/telemetry/Capture.h
  src/moho/telemetry/RecordingSession.h)
scfa_telemetry_port(src/moho/render/PerformancePresentation.h
  src/moho/telemetry/PerformanceReading.h)
scfa_telemetry_port(src/moho/render/PerformanceDumpJson.cpp
  src/moho/telemetry/PerformanceJson.h
  src/moho/telemetry/PerformanceJsonFields.h)

scfa_telemetry_analysis_header(
  src/online/Json.h
  src/platform/PlatformDefines.h
  src/platform/Process.h
  src/update/Utf8Path.h)
