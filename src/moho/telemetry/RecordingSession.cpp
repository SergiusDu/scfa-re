// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/telemetry/RecordingSession.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <memory>
#include <thread>
#include <utility>

#include "moho/console/CConCommand.h"
#include "moho/misc/ReplaySource.h"
#include "moho/misc/SessionReplayIdentity.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/sim/CWldSession.h"
#include "moho/sim/DesyncRecorder.h"
#include "moho/sim/FafGameVersion.h"
#include "moho/sim/ReplayTimeline.h"
#include "moho/telemetry/PerformanceRecording.h"
#include "platform/Process.h"
#include "platform/Window.h"
#include "scfa/core/diagnostics/BuildInfo.h"
#include "scfa/core/utils/Logging.h"
#include "scfa/gal/Device.hpp"
#include "update/Utf8Path.h"

namespace moho::perfpanel::telemetry
{
  namespace
  {
    using Clock = std::chrono::steady_clock;

    RecordingSampleSchedule sRecordingSchedule;
    [[clang::no_destroy]] std::unique_ptr<PerformanceRecording> sRecording;
    bool sStopRecordingAfterSample = false;
    const CWldSession* sRecordedSession = nullptr;
    std::optional<RecordingPosition::Replay> sRecordedReplay;
    Clock::time_point sRecordingStarted;
    std::uint64_t sRecordingFileSerial = 0;
    std::string sRecordingPath;
    std::string sRecordingStatus;
    std::string sRecordingStatusHead;
    std::string sRecordingStatusDetail;
    bool sRecordingFailed = false;

    void SetRecordingStatus(
      std::string head,
      std::string detail = {}
    )
    {
      sRecordingStatusHead = std::move(head);
      sRecordingStatusDetail = std::move(detail);
      sRecordingStatus = sRecordingStatusHead;
      if (!sRecordingStatusDetail.empty()) {
        sRecordingStatus += ": " + sRecordingStatusDetail;
      }
    }

    [[nodiscard]] std::filesystem::path NextRecordingPath(
      std::error_code& error
    )
    {
      fa::vector<fa::string> logArgs;
      const auto logs = CFG_GetArgOption("/log", 1, &logArgs) && !logArgs.empty()
        ? PathFromUtf8(logArgs.front().c_str()).parent_path()
        : std::filesystem::path("logs");
      const auto now = std::chrono::system_clock::now().time_since_epoch();
      const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
      const std::string file = "Performance-" + std::to_string(milliseconds) + "-" +
        std::to_string(platform::process::CurrentProcessId()) + "-" + std::to_string(++sRecordingFileSerial) +
        ".scfaperf";
      return std::filesystem::absolute(logs / "performance-recordings" / file, error);
    }

    [[nodiscard]] const char* RecordingFailureText(
      const RecordingFileFailure failure
    ) noexcept
    {
      switch (failure) {
      case RecordingFileFailure::Open:
        return "Cannot open the file";
      case RecordingFileFailure::Write:
        return "Cannot append";
      case RecordingFileFailure::Close:
        return "Cannot close the file";
      case RecordingFileFailure::InvalidPayload:
        return "Invalid metrics";
      case RecordingFileFailure::Sequence:
        return "Unexpected sequence";
      case RecordingFileFailure::Stopped:
        return "Writer stopped";
      case RecordingFileFailure::QueueFull:
        return "The recording queue is full";
      case RecordingFileFailure::ThreadStart:
        return "Cannot start the writer thread";
      case RecordingFileFailure::Collection:
        return "Cannot collect the final sample";
      }
      return "Unknown recording error";
    }

    [[nodiscard]] std::optional<RecordingPosition::Replay> RecordedReplay()
    {
      auto replay = CurrentSessionReplayIdentity();
      auto onlineId = CDesyncRecorder::OnlineGameId();
      if (!replay) {
        if (!onlineId.empty()) {
          return RecordingPosition::Replay{"relay", {}, std::move(onlineId)};
        }
        return std::nullopt;
      }
      switch (replay->kind) {
      case SessionReplayKind::LocalFile: {
        // Added in our engine implementation (issue #1473): this performance file keeps this match's replay.
        // The recording stays the reference in the samples; the copy is owed at sink close, even when this
        // recording stops during play. The companion name is planned now, shared by every later recording of
        // this match in this folder; it promises no file.
        std::optional<std::string> companionName;
        if (replay->recording && !sRecordingPath.empty()) {
          companionName = replay->recording->RequestPreservation(PathFromUtf8(sRecordingPath));
        }
        return RecordingPosition::Replay{
          "localFile", std::move(replay->source), std::move(onlineId), std::move(companionName)
        };
      }
      case SessionReplayKind::Relay:
        return RecordingPosition::Replay{"relay", {}, std::move(onlineId)};
      case SessionReplayKind::Viewer:
        if (SCFA_IsLiveReplayStream(replay->source)) {
          // A live viewer's own source carries the game id; the host and a watcher's name in it never stand in a
          // recording. `/savereplay`'s id, when there is one, stands as it did.
          if (onlineId.empty()) {
            onlineId = std::string(SCFA_LiveReplayGameId(replay->source));
          }
          return RecordingPosition::Replay{"viewer", {}, std::move(onlineId)};
        }
        return RecordingPosition::Replay{"viewer", std::move(replay->source), std::move(onlineId)};
      }
      return std::nullopt;
    }

    void ClearFinishedRecording() noexcept
    {
      sRecordedSession = nullptr;
      sRecordedReplay.reset();
      sStopRecordingAfterSample = false;
      sRecording.reset();
    }

    void ReportRecordingFinished()
    {
      const auto failure = sRecording->Error();
      ClearFinishedRecording();
      sRecordingFailed = failure.has_value();
      if (failure) {
        SetRecordingStatus(
          RecordingFailureText(failure->cause), failure->system ? failure->system.message() : std::string{}
        );
        ReportRecording(
          "stopped at record ",
          std::to_string(failure->sequence) + ": " + sRecordingPath + " (" + sRecordingStatus + ")"
        );
      } else {
        SetRecordingStatus("Saved");
        ReportRecording("saved ", sRecordingPath);
      }
    }

    void StartRecording(
      const unsigned logicalProcessors,
      const RecordingSampleRate rate
    )
    {
      sRecordingPath.clear();
      try {
        std::error_code error;
        auto path = NextRecordingPath(error);
        sRecordingFailed = true;
        if (error) {
          SetRecordingStatus("Cannot resolve the output folder", error.message());
          ReportRecording("", sRecordingStatus);
          return;
        }
        sRecordingPath = PathToUtf8(path);
        RecordingBuild build{
          .engineCommit = std::string(scfa::diag::BuildCommit()),
          .engineBuild = std::string(scfa::diag::BuildIdentity()),
          .engineDirty = scfa::diag::BuildDirty(),
          .dataVersion = SCFA_GetGameDataVersion(),
          .logicalProcessors =
            logicalProcessors != 0 ? logicalProcessors : std::max(1u, std::thread::hardware_concurrency()),
          .metricsSamplePercent = rate.Percent(),
        };
        scfa::gal::DeviceRuntimeInfo graphics{};
        if (auto* device = scfa::gal::Device::GetInstance(); device && device->GetRuntimeInfo(graphics)) {
          build.graphics = RecordingBuild::Graphics{
            .api = graphics.api.c_str(),
            .adapter = graphics.adapter.c_str(),
            .driver = graphics.driverVersion.c_str(),
            .featureLevel = graphics.featureLevel.c_str(),
            .swapChain = graphics.swapChain.c_str(),
            .vendorId = graphics.vendorId,
            .deviceId = graphics.deviceId,
            .dedicatedBytes = graphics.dedicatedVideoMemory,
            .sharedBytes = graphics.sharedSystemMemory,
            .softwareRenderer = graphics.softwareRenderer,
          };
        }
        sRecording = std::make_unique<PerformanceRecording>(std::move(path), std::move(build));
        sRecordingStarted = Clock::now();
        sRecordingSchedule.Reset(rate);
        sRecordingFailed = false;
        SetRecordingStatus("Recording");
        ReportRecording("started ", sRecordingPath);
      } catch (const std::exception& error) {
        sRecordingFailed = true;
        SetRecordingStatus("Cannot start", error.what());
        ReportRecording("", sRecordingStatus);
      }
    }
  } // namespace

  void ReportRecording(
    const char* message,
    const std::string& detail
  )
  {
    CON_Printf("Performance recording: %s%s", message, detail.c_str());
    scfa::Logf("Performance recording: %s%s", message, detail.c_str());
  }

  void RequestRecordingAction(
    const RecordingAction action,
    const CWldSession* const session,
    const unsigned logicalProcessors,
    const std::optional<RecordingSampleRate> rate
  )
  {
    UpdateRecording(session);
    switch (action) {
    case RecordingAction::Start:
      if (!sRecording) {
        StartRecording(logicalProcessors, rate.value_or(RecordingSampleRate{}));
        UpdateRecording(session);
      }
      break;
    case RecordingAction::Stop:
      if (RecordingAcceptsSamples()) {
        sStopRecordingAfterSample = true;
        SetRecordingStatus("Stopping");
      }
      break;
    case RecordingAction::CopyPath:
      if (!sRecordingPath.empty() && !platform::window::SetClipboardText(sRecordingPath.c_str())) {
        ReportRecording("could not copy path ", sRecordingPath);
      }
      break;
    case RecordingAction::Status:
      ReportRecording(RecordingAcceptsSamples() ? "recording " : sRecording ? "stopping " : "off ", sRecordingPath);
      break;
    }
  }

  void UpdateRecording(
    const CWldSession* const session
  )
  {
    if (RecordingAcceptsSamples() && sRecordedSession && sRecordedSession != session) {
      sRecording->Stop();
    }
    if (sRecording && sRecording->IsFinished()) {
      ReportRecordingFinished();
    }
    if (RecordingAcceptsSamples() && session && !sRecordedSession) {
      sRecordedSession = session;
      sRecordingSchedule.Restart();
      sRecordedReplay = RecordedReplay();
    }
  }

  bool HasRecording() noexcept
  {
    return sRecording != nullptr;
  }

  bool RecordingAcceptsSamples() noexcept
  {
    return sRecording && sRecording->IsAccepting();
  }

  bool RecordsSession(
    const CWldSession* const session
  ) noexcept
  {
    return session != nullptr && sRecordedSession == session && RecordingAcceptsSamples();
  }

  bool RecordingIsFinal(
    const CWldSession* const session
  ) noexcept
  {
    return sStopRecordingAfterSample || (session && session->IsGameOver);
  }

  const std::string& RecordingPath() noexcept
  {
    return sRecordingPath;
  }

  const std::string& RecordingStatus() noexcept
  {
    return sRecordingStatus;
  }

  std::string RecordingStatusText(
    const Words& say
  )
  {
    std::string text = say(sRecordingStatusHead);
    if (!sRecordingStatusDetail.empty()) {
      text += ": " + sRecordingStatusDetail;
    }
    return text;
  }

  bool RecordingFailed() noexcept
  {
    return sRecordingFailed;
  }

  RecordingSampleSchedule::Decision PlanRecordingSample(
    const double now,
    const bool final
  ) noexcept
  {
    return sRecordingSchedule.Plan(now, final);
  }

  void SubmitRecordingSample(
    const CWldSession* const session,
    const std::uint32_t presentSerial,
    const double now,
    const RecordingSampleSchedule::Decision decision,
    Reading* const reading,
    const bool keepReading,
    const bool final,
    const bool finalCollectionFailed,
    const bool outgoingReplay
  )
  {
    if (reading) {
      const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - sRecordingStarted);
      const auto tick = session ? std::optional(session->mGameTick) : std::nullopt;
      const std::uint64_t replaySegment =
        session && session->IsReplay ? (outgoingReplay ? REPLAY_OutgoingSeekEpoch() : REPLAY_SeekEpoch()) + 1U : 0U;
      RecordingPosition position{
        .elapsedNs = static_cast<std::uint64_t>(elapsed.count()),
        .session = session ? 1U : 0U,
        .replaySegment = replaySegment,
        .gameTick = tick,
        .presentSerial = presentSerial > 0 ? std::optional(presentSerial) : std::nullopt,
        .replay = sRecordedReplay,
        .gameVersion = session ? SCFA_GetSessionGameVersion() : 0,
        .playingReplay = session && session->IsReplay,
      };
      if (keepReading) {
        (void)sRecording->Submit(*reading, std::move(position));
      } else {
        (void)sRecording->Submit(std::move(*reading), std::move(position));
      }
    }
    sRecordingSchedule.CompleteAttempt(now, decision);
    if (final) {
      sStopRecordingAfterSample = false;
      if (finalCollectionFailed) {
        sRecording->StopUnclean({RecordingFileFailure::Collection, 0, {}});
      } else {
        sRecording->Stop();
      }
    }
  }

  void FinishRecording() noexcept
  {
    if (sRecording) {
      sRecording->Finish();
      try {
        ReportRecordingFinished();
      } catch (const std::exception& error) {
        std::fprintf(stderr, "Performance recording: cannot report completion: %s\n", error.what());
      }
    }
  }
} // namespace moho::perfpanel::telemetry
