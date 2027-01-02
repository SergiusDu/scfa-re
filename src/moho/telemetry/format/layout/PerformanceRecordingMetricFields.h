// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Inside the performance recorder only (cmake/ScfaPerformanceRecordingSchema.cmake).
#ifndef SCFA_PERFORMANCE_RECORDER_INSIDE
#error "An inner header of the performance recorder: use moho/telemetry/adapters/session/RecordingSession.h, or add there what you need."
#endif

// Optional field, inspector key, native value, availability or fallback cause.
// The inspector consumes the first two columns; the writer consumes all four.
#define SCFA_RECORDING_READING_FIELDS(field)                                                                           \
  field(fps, "fps", source.fps, Cause::NoFrameInLastSecond)                                                            \
    field(fps_low, "fpsLow", source.fpsLow, Cause::FewerFramesThanRule) field(                                         \
      displayed_fps,                                                                                                   \
      "displayedFps",                                                                                                  \
      source.displayedFps,                                                                                             \
      source.usageIntervalObserved ? Cause::DisplayDoesNotTell : UsageCause(source)                                    \
    ) field(speed, "speedRatio", source.speed, source.inGame ? Cause::NoPaceThen : Cause::NoSession)                   \
      field(speed_target, "speedTargetRatio", Known(source.speedTarget, source.inGame), Cause::NoSession) field(       \
        cpu_share, "cpuShare", source.cpuShare, UsageCause(source)                                                     \
      ) field(cpu_cores, "cpuCores", source.cpuCores, UsageCause(source))                                              \
        field(cores, "cores", Known(source.cores, source.cores != 0), UsageCause(source)) field(                       \
          others_share, "othersShare", source.othersShare, UsageCause(source)                                          \
        ) field(all_share, "allShare", source.allShare, UsageCause(source))                                            \
          field(gpu_share, "gpuShare", source.gpuShare, DeviceCause(source)) field(                                    \
            gpu_ms, "gpuMs", source.gpuMs, DeviceCause(source)                                                         \
          ) field(memory, "memoryBytes", Known(source.memory, source.memory != 0), UsageCause(source))                 \
            field(                                                                                                     \
              memory_total, "memoryTotalBytes", Known(source.memoryTotal, source.memoryTotal != 0), UsageCause(source) \
            ) field(video_memory, "videoMemoryBytes", source.videoMemory, DeviceCause(source))                         \
              field(                                                                                                   \
                video_memory_total,                                                                                    \
                "videoMemoryTotalBytes",                                                                               \
                Known(source.videoMemoryTotal, source.videoMemoryTotal != 0),                                          \
                DeviceCause(source)                                                                                    \
              )                                                                                                        \
                field(                                                                                                 \
                  frame_limit, "frameLimitFps", Known(source.frameLimit, source.frameLimit > 0), Cause::NoFrameLimit   \
                ) field(frame_ms, "frameMs", source.frameMs, Cause::NoFrameInLastSecond)                               \
                  field(work_ms, "workMs", Known(source.workMs, measuredWaits), noWaits) field(                        \
                    limit_wait_ms, "limitWaitMs", Known(source.limitWaitMs, measuredFrame), Cause::NoFrameInLastSecond \
                  ) field(display_wait_ms, "displayWaitMs", Known(source.displayWaitMs, measuredWaits), noWaits)       \
                    field(card_wait_ms, "cardWaitMs", Known(source.cardWaitMs, measuredWaits), noWaits) field(         \
                      longest_ms, "longestMs", Known(source.longestMs, source.frameInWindow), Cause::NoFrameInWindow   \
                    )                                                                                                  \
                      field(                                                                                           \
                        longest_work_ms,                                                                               \
                        "longestWorkMs",                                                                               \
                        Known(source.longestWorkMs, source.waitsTold&& source.frameInWindow),                          \
                        source.waitsTold ? Cause::NoFrameInWindow : Cause::RendererDoesNotTellWaits                    \
                      )

#define SCFA_RECORDING_SCENE_FIELDS(field)                                                                             \
  field(width, "widthPixels", Known(source.width, source.width > 0), Cause::NoPictureSize)                             \
    field(height, "heightPixels", Known(source.height, source.height > 0), Cause::NoPictureSize)                       \
      field(world_share, "worldShare", Known(source.worldShare), Cause::ValueNotFinite)                                \
        field(draw_calls, "drawCalls", Known(source.drawCalls, source.drawsObserved), Cause::NoFrameDrawnYet)          \
          field(triangles, "triangles", Known(source.triangles, source.drawsObserved), Cause::NoFrameDrawnYet)

#define SCFA_RECORDING_PLAYER_FIELDS(field)                                                                            \
  field(speed, "speedRatio", Known(source.speed), Cause::ValueNotFinite)                                               \
    field(ping_ms, "pingMs", Known(source.pingMs, source.pingMs >= 0), pingCause)                                      \
      field(loss_percent, "lossPercent", Known(source.lossPercent, source.lossPercent >= 0), lossCause)                \
        field(relayed, "relayed", Known(source.relayed, source.linked), linkCause)                                     \
          field(steam, "steam", Known(source.steam, source.linked), linkCause)                                         \
            field(behind, "stepsBehind", Known(source.behind, !source.here), Cause::ThisComputer)                      \
              field(resends, "resends", Known(source.resends, source.linked), linkCause)

#define SCFA_RECORDING_SERVER_FIELDS(field)                                                                            \
  field(ping_ms, "pingMs", Known(source.pingMs, source.pingMs >= 0), Cause::NoLinkPingMeasurement)                     \
    field(loss_percent, "lossPercent", Known(source.lossPercent, source.lossPercent >= 0), Cause::NoServerObservation) \
      field(reconnects, "reconnects", Known(source.reconnects, source.linkObserved), Cause::NoServerObservation)       \
        field(late95_ms, "late95Ms", Known(source.late95Ms, source.latenessObserved), Cause::NoServerObservation)      \
          field(waited_seconds, "waitedSeconds", Known(source.waitedSeconds), Cause::ValueNotFinite) field(            \
            correction_mean,                                                                                           \
            "correctionMeanMapUnits",                                                                                  \
            Known(source.correctionMean, source.corrections != 0),                                                     \
            Cause::NoCorrectionYet                                                                                     \
          )

#define SCFA_RECORDING_LANE_FIELDS(field)                                                                              \
  field(bytes_per_second, "bytesPerSecond", Known(source.bytesPerSecond), Cause::ValueNotFinite)

#define SCFA_RECORDING_NET_COLUMNS_FIELDS(field)                                                                       \
  field(ping_ms, "pingMs", Known(source.pingMs, source.pingMs > 0), Cause::NoLinkPingMeasurement)                      \
    field(steps, "steps", Known(source.steps, source.stepsObserved), Cause::NoValueInColumn)

#define SCFA_RECORDING_NET_FIELDS(field)                                                                               \
  field(                                                                                                               \
    jitter_ms,                                                                                                         \
    "jitterMs",                                                                                                        \
    Known(source.jitterMs, source.jitterObserved),                                                                     \
    sampled ? Cause::NoAdjacentPingPair : Cause::NoNetSampleYet                                                        \
  )                                                                                                                    \
    field(                                                                                                             \
      received_per_second,                                                                                             \
      "receivedPacketsPerSecond",                                                                                      \
      Known(source.receivedPerSecond, source.rateObserved[1]),                                                         \
      peerRateCause                                                                                                    \
    )                                                                                                                  \
      field(                                                                                                           \
        sent_per_second, "sentPacketsPerSecond", Known(source.sentPerSecond, source.rateObserved[0]), peerRateCause    \
      )                                                                                                                \
        field(                                                                                                         \
          resends_per_second,                                                                                          \
          "resendsPerSecond",                                                                                          \
          Known(source.resendsPerSecond, source.rateObserved[2]),                                                      \
          peerRateCause                                                                                                \
        )                                                                                                              \
          field(                                                                                                       \
            copies_per_second, "copiesPerSecond", Known(source.copiesPerSecond, source.rateObserved[3]), peerRateCause \
          )                                                                                                            \
            field(                                                                                                     \
              bytes_per_second,                                                                                        \
              "bytesPerSecond",                                                                                        \
              Known(source.bytesPerSecond, source.rateObserved[4]),                                                    \
              serverRateCause                                                                                          \
            ) field(waits, "waits", Known(source.waits, sampled), Cause::NoNetSampleYet)                               \
              field(waited_seconds, "waitedSeconds", Known(source.waitedSeconds, sampled), Cause::NoNetSampleYet)      \
                field(                                                                                                 \
                  waits_since,                                                                                         \
                  "waitsSinceSeconds",                                                                                 \
                  Known(source.waitsSince, source.waitsSince > 0),                                                     \
                  sampled ? Cause::NobodyWaitedForNow : Cause::NoNetSampleYet                                          \
                )

#define SCFA_RECORDING_NET_SAMPLE_FIELDS(field)                                                                        \
  field(at_seconds, "atSeconds", Known(source.at, sampled), Cause::NoNetSampleYet) field(                              \
    ping_ms,                                                                                                           \
    "pingMs",                                                                                                          \
    Known(source.pingMs, source.pingMs > 0),                                                                           \
    sampled ? Cause::NoLinkPingMeasurement : Cause::NoNetSampleYet                                                     \
  ) field(sent_packets, "sentPackets", Known(source.sent, links), nativeCause)                                         \
    field(received_packets, "receivedPackets", Known(source.received, links), nativeCause)                             \
      field(resends, "resends", Known(source.resends, links), nativeCause)                                             \
        field(copies, "copies", Known(source.copies, links), nativeCause)                                              \
          field(step, "step", Known(source.step, steps), stepCause)                                                    \
            field(ready_steps, "readySteps", Known(source.ready, steps), stepCause)                                    \
              field(coming_steps, "comingSteps", Known(source.coming, steps), stepCause)                               \
                field(queued_steps, "queuedSteps", Known(source.queued, steps), stepCause)                             \
                  field(depth_steps, "depthSteps", Known(source.depth, server), serverCause)                           \
                    field(target_steps, "targetSteps", Known(source.target, server), serverCause)                      \
                      field(starved, "starved", Known(source.starved, server), serverCause)                            \
                        field(bytes, "bytes", Known(source.bytes, server), serverCause)
