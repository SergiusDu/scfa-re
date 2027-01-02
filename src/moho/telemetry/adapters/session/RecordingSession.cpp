// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/telemetry/adapters/session/RecordingSession.h"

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
#include "moho/telemetry/adapters/file/PerformanceRecording.h"
#include "moho/telemetry/core/reading/PerformanceReadingValues.h"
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
    bool sFinalOfferPreserved = false;
    std::optional<CapturedRecordingSample> sClosingObservation;
    SScfaSessionVersionFacts sRecordedVersionFacts;
    std::optional<RecordingPosition::Replay> sRecordedReplay;
    RecordingSampleSchedule::SteadyNanoseconds sRecordingStartedNanoseconds = 0;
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

    /**
     * Whether this Playing session may bind: every match but the launcher's menu backdrop battle, and
     * every replay, whose header may carry the menu flag of the game it recorded. The world owner
     * classified the scenario once when the session was made and retained it on the session, so this
     * asks the session itself: no Lua read repeats here, and a later session at a reused address
     * carries its own kind. Options that never settled are a settled absence here, as at the quit
     * question: the session is a match, and its absent options hold no bind back.
     */
    [[nodiscard]] bool SessionMayBind(
      const CWldSession* const session
    )
    {
      return session->IsReplay || session->mScenarioMatch != EWldSessionMatch::MenuBattle;
    }

    [[nodiscard]] RecordingSelectedBy WireSelectedBy(
      const SScfaSessionVersionFacts::SelectedBy selectedBy
    ) noexcept
    {
      switch (selectedBy) {
      case SScfaSessionVersionFacts::SelectedBy::ConsoleOverride:
        return RecordingSelectedBy::ConsoleOverride;
      case SScfaSessionVersionFacts::SelectedBy::Replay:
        return RecordingSelectedBy::Replay;
      case SScfaSessionVersionFacts::SelectedBy::GameData:
        return RecordingSelectedBy::GameData;
      case SScfaSessionVersionFacts::SelectedBy::GameDataFallback:
        return RecordingSelectedBy::GameDataFallback;
      case SScfaSessionVersionFacts::SelectedBy::NotSelectedHere:
        return RecordingSelectedBy::NotSelectedHere;
      }
      return RecordingSelectedBy::NotSelectedHere;
    }

    [[nodiscard]] RecordingMountedOutcome WireMountedOutcome(
      const SScfaMountedGameData::Outcome outcome
    ) noexcept
    {
      switch (outcome) {
      case SScfaMountedGameData::Outcome::Value:
        return RecordingMountedOutcome::Value;
      case SScfaMountedGameData::Outcome::NoFileSystem:
        return RecordingMountedOutcome::NoFileSystem;
      case SScfaMountedGameData::Outcome::FileNotFound:
        return RecordingMountedOutcome::FileNotFound;
      case SScfaMountedGameData::Outcome::FileNotReadable:
        return RecordingMountedOutcome::FileNotReadable;
      case SScfaMountedGameData::Outcome::NotParseable:
        return RecordingMountedOutcome::NotParseable;
      case SScfaMountedGameData::Outcome::NotReadConsoleChose:
        return RecordingMountedOutcome::NotReadConsoleChose;
      case SScfaMountedGameData::Outcome::NotReadForThisMatch:
        return RecordingMountedOutcome::NotReadForThisMatch;
      case SScfaMountedGameData::Outcome::NotReadYet:
        return RecordingMountedOutcome::NotReadYet;
      }
      return RecordingMountedOutcome::NotReadForThisMatch;
    }

    void ClearFinishedRecording() noexcept
    {
      sRecordedSession = nullptr;
      sFinalOfferPreserved = false;
      sClosingObservation.reset();
      sRecordedVersionFacts = SScfaSessionVersionFacts{};
      sRecordedReplay.reset();
      sStopRecordingAfterSample = false;
      sRecording.reset();
    }

    /**
     * The closing observation of a final submit: the session's facts as they stand at that
     * submit — after the teardown drain on the detach path, before it nowhere else — kept
     * apart from the sample's captured position, which it never overwrites. The file's End
     * has no field for it in this format; the full format's closing facts own that home
     * (30ca2d sections 4.4 and 4.6), and until then it stands as the adapter's own record
     * of what the drain added.
     */
    void NoteClosingObservation(
      const CWldSession* const session,
      const std::uint32_t presentSerial,
      const bool outgoingReplay
    ) noexcept
    {
      sClosingObservation = CaptureRecordingSample(session, presentSerial, outgoingReplay);
    }

    void ReportRecordingFinished()
    {
      const auto failure = sRecording->Error();
      const bool bound = sRecordedSession != nullptr;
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
      } else if (bound) {
        SetRecordingStatus("Saved");
        ReportRecording("saved ", sRecordingPath);
      } else {
        SetRecordingStatus("Saved with no match");
        ReportRecording("saved with no match ", sRecordingPath);
      }
    }

    void StartRecording(
      const CWldSession* const session,
      const unsigned logicalProcessors,
      const RecordingSampleRate rate,
      const RecordingSampleSchedule::SteadyNanoseconds startedNanoseconds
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
        // The header's mounted observation is the one already owned for an eligible match standing at
        // this start, read from that session's own facts; with none held it stands at `NotReadYet`.
        // No version is read here, and a fallback never stands as the header's read value.
        RecordingBuild build{
          .engineCommit = std::string(scfa::diag::BuildCommit()),
          .engineBuild = std::string(scfa::diag::BuildIdentity()),
          .engineDirty = scfa::diag::BuildDirty(),
          .logicalProcessors =
            logicalProcessors != 0 ? logicalProcessors : std::max(1u, std::thread::hardware_concurrency()),
          .metricsSamplePercent = rate.Percent(),
        };
        build.mountedOutcome = RecordingMountedOutcome::NotReadYet;
        if (session != nullptr && SessionMayBind(session)) {
          const SScfaSessionVersionFacts facts = session->mVersionFacts;
          if (facts.selectedBy != SScfaSessionVersionFacts::SelectedBy::NotSelectedHere) {
            build.mountedOutcome = WireMountedOutcome(facts.mounted.outcome);
            if (facts.mounted.outcome == SScfaMountedGameData::Outcome::Value) {
              build.dataVersion = facts.mounted.value;
              build.mountedValue = facts.mounted.value;
            } else if (facts.mounted.IsFailure()) {
              build.mountedFallback = facts.mounted.fallback;
            }
          }
        }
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
        sRecordingStartedNanoseconds = startedNanoseconds;
        sRecordingSchedule.Reset(rate);
        sRecordingFailed = false;
        SetRecordingStatus("Waiting for a match");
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
    // One reading for this request, taken only on the Start path that starts a file: the same
    // reading starts the file and binds the session. No other case reads the clock.
    std::optional<RecordingSampleSchedule::SteadyNanoseconds> passNow;
    const auto recordingNow = [&]() {
      if (!passNow) {
        passNow = RecordingNowNanoseconds();
      }
      return *passNow;
    };
    if (action == RecordingAction::Stop && RecordingAcceptsSamples()) {
      // Latched before any bind attempt of this request: a stop pressed while armed over the menu
      // backdrop ends the empty file and can never bind the session that starts next. The cut
      // itself is taken by its owner — the app pass, the teardown entry, or exit — never here:
      // this request updates no session, so it cannot close a bound recording ahead of the final
      // sample that owner has yet to take, however the world stands at the press.
      sStopRecordingAfterSample = true;
      SetRecordingStatus("Stopping");
    }
    switch (action) {
    case RecordingAction::Start:
      // The one updating case: report a finished predecessor first (its cut is already taken and
      // filed, so reporting closes nothing owed), then start and bind on this request's reading.
      UpdateRecording(session, passNow);
      if (!sRecording) {
        StartRecording(session, logicalProcessors, rate.value_or(RecordingSampleRate{}), recordingNow());
        UpdateRecording(session, passNow);
      }
      break;
    case RecordingAction::Stop:
      break; // latched above: the app pass takes a bound final sample, an unbound file ends in its update
    case RecordingAction::CopyPath:
      if (!sRecordingPath.empty() && !platform::window::SetClipboardText(sRecordingPath.c_str())) {
        SetRecordingStatus(sRecordingStatusHead, "Could not copy the path");
        ReportRecording("could not copy path ", sRecordingPath);
      }
      break;
    case RecordingAction::Status:
      ReportRecording(
        sStopRecordingAfterSample ? "stopping "
                                  : RecordingAcceptsSamples() ? "recording "
                                    : sRecording ? "stopping "
                                                 : "off ",
        sRecordingPath
      );
      break;
    }
  }

  void UpdateRecording(
    const CWldSession* const session,
    const std::optional<RecordingSampleSchedule::SteadyNanoseconds> now
  )
  {
    if (
      RecordingAcceptsSamples() && sRecordedSession && sRecordedSession != session && !sFinalOfferPreserved
    ) {
      sRecording->Stop();
    }
    if (sRecording && sRecording->IsFinished()) {
      ReportRecordingFinished();
    }
    if (RecordingAcceptsSamples() && !sRecordedSession && sStopRecordingAfterSample) {
      sRecording->Stop(); // stopped before any real session bound: the file ends clean and empty
    } else if (
      RecordingAcceptsSamples() && session && !sRecordedSession && !sStopRecordingAfterSample &&
      SessionMayBind(session)
    ) {
      // The first real Playing session. An absent replay reference is settled here as no reference: it
      // never holds the bind. The match's version facts are copied once, by value, from this very
      // session's own facts, so a background begin or a later session can never stand for it, and a
      // replay seek in it changes nothing. The bind itself takes the recording status.
      sRecordedSession = session;
      sClosingObservation.reset();
      sRecordedVersionFacts = session->mVersionFacts;
      sRecordingSchedule.Restart(now ? *now : RecordingNowNanoseconds());
      sRecordedReplay = RecordedReplay();
      SetRecordingStatus("Recording");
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

  void PreserveFinalOffer(
    const bool preserved
  ) noexcept
  {
    sFinalOfferPreserved = preserved;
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

  std::string_view RecordingStatusHead() noexcept
  {
    return sRecordingStatusHead;
  }

  std::string_view RecordingStatusDetail() noexcept
  {
    return sRecordingStatusDetail;
  }

  bool RecordingFailed() noexcept
  {
    return sRecordingFailed;
  }

  RecordingSampleSchedule::SteadyNanoseconds RecordingNowNanoseconds() noexcept
  {
    return static_cast<RecordingSampleSchedule::SteadyNanoseconds>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch()).count()
    );
  }

  RecordingSampleSchedule::Decision PlanRecordingSample(
    const RecordingSampleSchedule::SteadyNanoseconds now,
    const bool final
  ) noexcept
  {
    return sRecordingSchedule.Plan(now, final);
  }

  CapturedRecordingSample CaptureRecordingSample(
    const CWldSession* const session,
    const std::uint32_t presentSerial,
    const bool outgoingReplay
  ) noexcept
  {
    CapturedRecordingSample captured;
    captured.presentSerial = presentSerial;
    if (session != nullptr) {
      captured.gameTick = session->mGameTick;
      captured.playingReplay = session->IsReplay;
      if (session->IsReplay) {
        captured.replaySegment =
          (outgoingReplay ? REPLAY_OutgoingSeekEpoch() : REPLAY_SeekEpoch()) + 1U;
        captured.replayGeneration =
          outgoingReplay ? REPLAY_OutgoingSimGeneration() : REPLAY_SimGeneration();
      }
    }
    return captured;
  }

  void SubmitRecordingSample(
    const CWldSession* const session,
    const std::uint32_t presentSerial,
    const RecordingSampleSchedule::Decision decision,
    Reading* const reading,
    const bool keepReading,
    const bool final,
    const bool finalCollectionFailed,
    const bool outgoingReplay
  )
  {
    // An immediate offer is collected and filed in one pass, with no drain between: capture
    // here, in that same pass, and file through the one captured path below.
    SubmitCapturedRecordingSample(
      session,
      decision,
      reading,
      keepReading,
      final,
      finalCollectionFailed,
      CaptureRecordingSample(session, presentSerial, outgoingReplay),
      outgoingReplay
    );
  }

  void SubmitCapturedRecordingSample(
    const CWldSession* const session,
    const RecordingSampleSchedule::Decision decision,
    Reading* const reading,
    const bool keepReading,
    const bool final,
    const bool finalCollectionFailed,
    const CapturedRecordingSample capture,
    const bool outgoingReplay
  )
  {
    // A foreign or absent source is refused before any recorder state moves: an unrelated final offer
    // must not stop, complete or unlatch the bound session's recording.
    if (session == nullptr || session != sRecordedSession) {
      return;
    }
    const bool bound = RecordingAcceptsSamples();
    if (reading && bound) {
      // The persisted elapsed counts from the decision's own moment: the reading that planned this
      // offer, taken before collection. A later reading here would file the sample in the interval
      // collection ended in, and a caller's second reading must never stand beside the decision's.
      // The tick and segment are the capture's own: taken with the reading, before any drain that
      // stands between this submit and its collection, and read nowhere here.
      const auto elapsedNs = decision.moment > sRecordingStartedNanoseconds
        ? static_cast<std::uint64_t>(decision.moment - sRecordingStartedNanoseconds)
        : 0U;
      RecordingPosition position{
        .elapsedNs = elapsedNs,
        .session = 1U,
        .replaySegment = capture.replaySegment,
        .gameTick = capture.gameTick,
        .presentSerial = capture.presentSerial > 0 ? std::optional(capture.presentSerial) : std::nullopt,
        .replay = sRecordedReplay,
        .gameVersion = sRecordedVersionFacts.selectedBy == SScfaSessionVersionFacts::SelectedBy::NotSelectedHere
          ? 0
          : sRecordedVersionFacts.selectedGameVersion,
        .selectedBy = WireSelectedBy(sRecordedVersionFacts.selectedBy),
        .mountedOutcome = WireMountedOutcome(sRecordedVersionFacts.mounted.outcome),
        .mountedValue = sRecordedVersionFacts.mounted.outcome == SScfaMountedGameData::Outcome::Value
          ? sRecordedVersionFacts.mounted.value
          : 0,
        .mountedFallback = sRecordedVersionFacts.mounted.IsFailure() ? sRecordedVersionFacts.mounted.fallback : 0,
        .playingReplay = capture.playingReplay,
      };
      if (keepReading) {
        (void)sRecording->Submit(*reading, std::move(position));
      } else {
        (void)sRecording->Submit(std::move(*reading), std::move(position));
      }
    }
    sRecordingSchedule.CompleteAttempt(decision);
    if (final) {
      // The closing observation stands apart from the filed capture: what the drain added to
      // the session since the capture is noted here, at the submit that follows it, and filed
      // nowhere as the sample's tick. A collection that failed filed nothing above, so the
      // unclean stop below is its only final act — bounded, noexcept work from here on.
      NoteClosingObservation(session, capture.presentSerial, outgoingReplay);
      sStopRecordingAfterSample = false;
      sFinalOfferPreserved = false;
      if (bound && finalCollectionFailed) {
        sRecording->StopUnclean({RecordingFileFailure::Collection, 0, {}});
      } else if (bound) {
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
