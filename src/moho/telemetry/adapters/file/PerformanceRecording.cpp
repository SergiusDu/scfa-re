// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/telemetry/adapters/file/PerformanceRecording.h"

#include <array>
#include <atomic>
#include <new>
#include <thread>
#include <type_traits>
#include <utility>

#include "moho/telemetry/core/reading/PerformanceReadingValues.h"

namespace moho::perfpanel
{
  struct PerformanceRecording::State
  {
    struct Sample
    {
      Reading reading;
      RecordingPosition position;
    };
    static_assert(std::is_nothrow_move_constructible_v<Sample>);
    static_assert(std::atomic<std::uint64_t>::is_always_lock_free);

    static constexpr std::size_t kSlots = 8;
    static constexpr std::uint64_t kClosed = std::uint64_t{1} << 63;
    static constexpr std::uint64_t kSequenceMask = kClosed - 1;

    const std::filesystem::path path;
    std::array<Sample, kSlots> slots{};
    // The window publishes a prefix and its stop bit together, so an empty writer can wait on one word.
    std::atomic<std::uint64_t> published{0};
    std::atomic<std::uint64_t> released{0};
    std::optional<RecordingFileError> rejected;
    std::optional<RecordingFileError> error;
    std::atomic<bool> finished{false};
    std::thread writer;

    State(
      std::filesystem::path output,
      RecordingBuild metadata,
      std::function<void()> beforeOpen
    )
      : path(std::move(output))
    {
      try {
        writer = std::thread([this, metadata = std::move(metadata), beforeOpen = std::move(beforeOpen)] {
          Write(metadata, beforeOpen);
        });
      } catch (const std::system_error& failure) {
        Complete(RecordingFileError{RecordingFileFailure::ThreadStart, 0, failure.code()});
      }
    }

    ~State()
    {
      Finish();
    }

    void Finish() noexcept
    {
      Stop();
      if (writer.joinable()) {
        writer.join();
      }
    }

    void Stop() noexcept
    {
      const auto current = published.load(std::memory_order_relaxed);
      if ((current & kClosed) == 0) {
        published.store(current | kClosed, std::memory_order_release);
        published.notify_one();
      }
    }

    void StopUnclean(
      const RecordingFileError cause
    ) noexcept
    {
      const auto current = published.load(std::memory_order_relaxed);
      if ((current & kClosed) != 0 || finished.load(std::memory_order_acquire)) {
        return; // the writer already owns the end: what it holds stands
      }
      if (!rejected) {
        rejected = RecordingFileError{cause.cause, (current & kSequenceMask) + 1, cause.system};
      }
      Stop();
    }

    void Complete(
      std::optional<RecordingFileError> failure
    ) noexcept
    {
      error = failure;
      finished.store(true, std::memory_order_release);
    }

    template <typename Source>
    bool Submit(
      Source&& reading,
      RecordingPosition&& position
    )
    {
      const auto current = published.load(std::memory_order_relaxed);
      if ((current & kClosed) != 0 || finished.load(std::memory_order_acquire)) {
        return false;
      }

      const auto sequence = current + 1;
      if (current == kSequenceMask) {
        rejected = RecordingFileError{RecordingFileFailure::Sequence, sequence, {}};
        Stop();
        return false;
      }
      if (current - released.load(std::memory_order_acquire) == kSlots) {
        rejected = RecordingFileError{RecordingFileFailure::QueueFull, sequence, {}};
        Stop();
        return false;
      }

      try {
        slots[current % kSlots] = {std::forward<Source>(reading), std::move(position)};
      } catch (const std::bad_alloc&) {
        rejected =
          RecordingFileError{RecordingFileFailure::Write, sequence, std::make_error_code(std::errc::not_enough_memory)};
        Stop();
        return false;
      }
      published.store(sequence, std::memory_order_release);
      published.notify_one();
      return true;
    }

    void Write(
      const RecordingBuild& metadata,
      const std::function<void()>& beforeOpen
    ) noexcept
    {
      std::uint64_t sequence = 0;
      try {
        std::error_code directoryError;
        if (const auto directory = path.parent_path(); !directory.empty()) {
          (void)std::filesystem::create_directories(directory, directoryError);
          if (directoryError) {
            Complete(RecordingFileError{RecordingFileFailure::Open, 0, directoryError});
            return;
          }
        }

        if (beforeOpen) {
          beforeOpen();
        }
        auto file = PerformanceRecordingFile::Open(path, metadata);
        if (!file) {
          Complete(file.error());
          return;
        }

        for (;;) {
          const auto available = published.load(std::memory_order_acquire);
          if (sequence == (available & kSequenceMask)) {
            if ((available & kClosed) != 0) {
              break;
            }
            published.wait(available, std::memory_order_relaxed);
            continue;
          }

          Sample sample = std::move(slots[sequence % kSlots]);
          // Keep the active sample on this worker while the window can reuse the slot.
          released.store(++sequence, std::memory_order_release);
          if (const auto written = file->Append(sequence, sample.reading, sample.position); !written) {
            Complete(written.error());
            return;
          }
        }

        sequence = rejected ? rejected->sequence : sequence;
        const auto terminal = file->Finish(sequence, !rejected);
        Complete(terminal ? rejected : std::optional{terminal.error()});
      } catch (const std::bad_alloc&) {
        Complete(
          RecordingFileError{RecordingFileFailure::Write, sequence, std::make_error_code(std::errc::not_enough_memory)}
        );
      } catch (const std::system_error& failure) {
        Complete(RecordingFileError{RecordingFileFailure::Write, sequence, failure.code()});
      } catch (...) {
        Complete(RecordingFileError{RecordingFileFailure::InvalidPayload, sequence, {}});
      }
    }
  };

  PerformanceRecording::PerformanceRecording(
    std::filesystem::path path,
    RecordingBuild build,
    std::function<void()> beforeOpen
  )
    : mState(std::make_unique<State>(std::move(path), std::move(build), std::move(beforeOpen)))
  {}

  PerformanceRecording::~PerformanceRecording() = default;

  bool PerformanceRecording::Submit(
    const Reading& reading,
    RecordingPosition position
  )
  {
    return mState->Submit(reading, std::move(position));
  }

  bool PerformanceRecording::Submit(
    Reading&& reading,
    RecordingPosition position
  )
  {
    return mState->Submit(std::move(reading), std::move(position));
  }

  void PerformanceRecording::Stop() noexcept
  {
    mState->Stop();
  }

  void PerformanceRecording::StopUnclean(
    const RecordingFileError cause
  ) noexcept
  {
    mState->StopUnclean(cause);
  }

  void PerformanceRecording::Finish() noexcept
  {
    mState->Finish();
  }

  bool PerformanceRecording::IsAccepting() const noexcept
  {
    return !IsFinished() && (mState->published.load(std::memory_order_relaxed) & State::kClosed) == 0;
  }

  bool PerformanceRecording::IsFinished() const noexcept
  {
    return mState->finished.load(std::memory_order_acquire);
  }

  std::optional<RecordingFileError> PerformanceRecording::Error() const noexcept
  {
    return IsFinished() ? mState->error : std::nullopt;
  }

  const std::filesystem::path& PerformanceRecording::Path() const noexcept
  {
    return mState->path;
  }
} // namespace moho::perfpanel
