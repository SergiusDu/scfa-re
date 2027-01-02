// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>

namespace scfa::performance
{
  enum class PeakOrder
  {
    High,
    Low
  };

  struct PeakMetric
  {
    const char* metric;
    const char* stage;
    const char* unit;
    std::array<const char*, 4> path;
    PeakOrder order = PeakOrder::High;
    bool signedValue = false;
  };

  inline constexpr std::array kPeakMetrics = {
    PeakMetric{"frame", "averageDuration", "ms", {"frameMs"}},
    PeakMetric{"frame", "recentLongestDuration", "ms", {"longestMs"}},
    PeakMetric{"frame", "averageWork", "ms", {"workMs"}},
    PeakMetric{"frame", "averageGpuWork", "ms", {"gpuMs"}},
    PeakMetric{"cpu", "coresInUse", "cores", {"cpuCores"}},
    PeakMetric{"simulation", "speed", "ratio", {"speedRatio"}},
    PeakMetric{"simulation", "lowestSpeed", "ratio", {"speedRatio"}, PeakOrder::Low},

    PeakMetric{"frame", "lowestFps", "fps", {"fps"}, PeakOrder::Low},
    PeakMetric{"frame", "lowestOnePercentFps", "fps", {"fpsLow"}, PeakOrder::Low},
    PeakMetric{"frame", "lowestDisplayedFps", "fps", {"displayedFps"}, PeakOrder::Low},
    PeakMetric{"frame", "recentLongestWork", "ms", {"longestWorkMs"}},
    PeakMetric{"frame", "frameLimitWait", "ms", {"limitWaitMs"}},
    PeakMetric{"frame", "displayWait", "ms", {"displayWaitMs"}},
    PeakMetric{"frame", "graphicsCardWait", "ms", {"cardWaitMs"}},
    PeakMetric{"frame", "lowestConfiguredFpsLimit", "fps", {"frameLimitFps"}, PeakOrder::Low},
    PeakMetric{"gpu", "busyShare", "ratio", {"gpuShare"}},
    PeakMetric{"cpu", "gameShare", "ratio", {"cpuShare"}},
    PeakMetric{"cpu", "otherProcessesShare", "ratio", {"othersShare"}},
    PeakMetric{"cpu", "totalShare", "ratio", {"allShare"}},
    PeakMetric{"simulation", "targetSpeed", "ratio", {"speedTargetRatio"}},
    PeakMetric{"memory", "processUsage", "bytes", {"memoryBytes"}},
    PeakMetric{"memory", "videoUsage", "bytes", {"videoMemoryBytes"}},
    PeakMetric{"render", "drawCalls", "calls", {"scene", "drawCalls"}},
    PeakMetric{"render", "primitives", "primitives", {"scene", "triangles"}},
    PeakMetric{"render", "worldScale", "ratio", {"scene", "worldShare"}},

    PeakMetric{"network", "sampleRtt", "ms", {"scene", "net", "last", "pingMs"}},
    PeakMetric{"network", "jitter", "ms", {"scene", "net", "jitterMs"}},
    PeakMetric{"network", "receivedPacketRate", "packets/s", {"scene", "net", "receivedPacketsPerSecond"}},
    PeakMetric{"network", "sentPacketRate", "packets/s", {"scene", "net", "sentPacketsPerSecond"}},
    PeakMetric{"network", "resendRate", "packets/s", {"scene", "net", "resendsPerSecond"}},
    PeakMetric{"network", "redundantCopyRate", "packets/s", {"scene", "net", "copiesPerSecond"}},
    PeakMetric{"network", "serverByteRate", "bytes/s", {"scene", "net", "bytesPerSecond"}},
    PeakMetric{"network", "readySteps", "steps", {"scene", "net", "last", "readySteps"}},
    PeakMetric{"network", "stepsAwaitingOrders", "steps", {"scene", "net", "last", "comingSteps"}},
    PeakMetric{"network", "queuedSteps", "steps", {"scene", "net", "last", "queuedSteps"}},
    PeakMetric{"network", "interpolationDepth", "steps", {"scene", "net", "last", "depthSteps"}, PeakOrder::High, true},
    PeakMetric{"network", "interpolationTarget", "steps", {"scene", "net", "last", "targetSteps"}},
    PeakMetric{"network", "serverRtt", "ms", {"scene", "server", "pingMs"}},
    PeakMetric{"network", "serverPacketLoss", "percent", {"scene", "server", "lossPercent"}},
    PeakMetric{"network", "serverViewLatenessP95", "ms", {"scene", "server", "late95Ms"}},
    PeakMetric{"network", "predictionCorrectionMean", "map units", {"scene", "server", "correctionMeanMapUnits"}},
  };
} // namespace scfa::performance
