// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: where the engine meets the performance panel (ren_PerformancePanel).
//
// GUARDED(speed): the engine includes this header of the panel and no other. With the panel closed and no
//   dump or recording asked for, nothing is called, counted, kept or drawn. The frame sync takes one
//   snapshot of the state word and passes that same snapshot to the sampling, an asked-for reset of the
//   panel's own place and the pending-place reconciliation, so one entry never decides on two states. The
//   other hooks check one snapshot
//   of the state word, and the closed mouse path decides over that snapshot and the gesture token alone:
//   no lock, no hit scan.
//   - Why: these places are passed with every frame or mouse move.
//   - Evidence:
//   https://github.com/Draiget/scfa-re/blob/master/docs/playing/PERFORMANCE_PANEL.md#how-it-is-measured
//   - Guard: tests/render/PerformanceHooksTests.cpp puts counters in the panel's place (closed: no call) and reads who
//     includes what.
//   - To change it: a new place gets its inline function here, its counter there and its row on that page.
//
// The renderer and the timing hooks share gFrameCounters.on. PACE_KeepRecentTicks mirrors it on the sim thread.
// The pointer decisions behind opened::Mouse stand in PerformancePointer.h, which this header includes:
// the tests drive that seam directly instead of standing a second mouse in the panel's place.

#include <atomic>

#include "scfa/gal/FrameCounters.h"

#include "moho/render/PerformancePointer.h"

namespace moho
{
  class CD3DPrimBatcher;
}

namespace moho::perfpanel
{
  /**
   * The panel's one console word (shown, the large form, the revision), owned by the panel and written
   * only by its named changes and its own clicks. Everyone else holds only this read-only view of it:
   * Snapshot, Shown and Large, one load at a time, and no write reachable through it.
   */
  extern PanelStateView gPanelStateView;

  /**
   * One snapshot of the console state, read in one load. Each hook below takes exactly one and passes
   * it on, so one entry never decides on two states.
   */
  [[nodiscard]] inline PanelState Snapshot() noexcept
  {
    return gPanelStateView.Load();
  }

  /**
   * The panel is open, in the snapshot this read takes.
   */
  [[nodiscard]] inline bool Shown() noexcept
  {
    return Snapshot().shown;
  }

  /**
   * True: the large window with tabs, bars and graphs. False: the small one, which covers little of
   * the game, in the snapshot this read takes.
   */
  [[nodiscard]] inline bool Large() noexcept
  {
    return Snapshot().large;
  }

  // gPlaceResetAsked, the asked reset of the panel's own place, stands in PerformancePanelPlace.h,
  // which PerformancePointer.h includes; the claim on it is the place owner's (ClaimReset there), and the
  // applying of it is the one operation in PerformancePointer.h (ApplyClaimedPlaceReset there), which the
  // panel and the tests both call over the store each offers.

  extern GestureOwner gGestureOwner;

  /**
   * Ends the validity of the taken press; the token alone changes here. The visual press and any drag end
   * with it in the same step in the panel (a measurement reset, or the sampler seeing the panel closed),
   * which keeps a dragged place for the deferred owner. Nothing is written here.
   */
  void InvalidateGesture() noexcept;

  /**
   * The game window lost focus under a taken press: its validity and drag end at once, its ownership stays
   * until the matching release, which may still come to this window, or a genuinely new left press
   * supersedes it. A place the drag had reached stays pending for the deferred owner; nothing is written.
   */
  void CancelGesture() noexcept;

  namespace measured
  {
    void Sample(PanelState snapshot);
    void HeldByLimit() noexcept;
    void FrameStart() noexcept;
    void ResetPlace(PanelState snapshot);
  } // namespace measured

  namespace opened
  {
    [[nodiscard]] bool Mouse(unsigned message, float x, float y, PanelState snapshot);
    void Draw(CD3DPrimBatcher* batcher, float screenWidth, float screenHeight, PanelState snapshot);
  } // namespace opened

  /**
   * On the window's thread: does what ren_PerformancePanelReset asked for, whether the panel is open or not, over
   * the one snapshot the entry already took. The claim on `gPlaceResetAsked` is the measured reset's own, so one
   * ask is done once.
   */
  inline void ApplyPlaceReset(
    const PanelState snapshot
  )
  {
    if (gPlaceResetAsked.load(std::memory_order_relaxed)) [[unlikely]] {
      measured::ResetPlace(snapshot);
    }
  }

  /**
   * The same, for a caller that has no snapshot of its own (the program's end and a relaunch, beside their final
   * save): takes one here.
   */
  inline void ApplyPlaceReset()
  {
    ApplyPlaceReset(Snapshot());
  }

  /**
   * Before each rendered frame: sample the completed frame and reconcile changes in visibility, all
   * over the one snapshot this entry takes, passed to an asked-for reset first and then to the sampling, so its
   * gate, its embodying and its pending-place write decide on that snapshot alone.
   */
  inline void Sync()
  {
    const PanelState snapshot = Snapshot();
    ApplyPlaceReset(snapshot);
    if (scfa::gal::gFrameCounters.on || snapshot.shown) [[unlikely]] {
      measured::Sample(snapshot);
    }
  }

  /**
   * The frame rate limit holds the next frame back; called again and again until NoteFrameStart.
   */
  inline void NoteHeldByLimit() noexcept
  {
    if (scfa::gal::gFrameCounters.on) [[unlikely]] {
      measured::HeldByLimit();
    }
  }

  /**
   * The frame begins.
   */
  inline void NoteFrameStart() noexcept
  {
    if (scfa::gal::gFrameCounters.on) [[unlikely]] {
      measured::FrameStart();
    }
  }

  /**
   * A mouse message for the game window, at (`x`, `y`) of the picture, decided on the one snapshot this
   * entry takes. True: a tab or a key of the panel took it, and the game does not see it. All else of
   * the panel lets the mouse through, so that nothing under it is lost to the player. While the snapshot
   * shows the panel closed, ClosedPanelMouse decides over the gesture token alone: a new left press
   * supersedes the ownership it replaces, valid or already ended, and reaches the game; the release
   * that matches a taken press is the panel's and ends its ownership with no action; every other
   * message passes with no lock taken and no touch of the gesture. A closed panel that took no press
   * is never called at all.
   */
  [[nodiscard]] inline bool OnMouse(
    const unsigned message,
    const float x,
    const float y
  )
  {
    const PanelState snapshot = Snapshot();
    if (snapshot.shown) [[unlikely]] {
      return opened::Mouse(message, x, y, snapshot);
    }
    return ClosedPanelMouse(message, gGestureOwner);
  }

  /**
   * Draws the panel on a screen of this size, in pixels, as the one snapshot this entry takes shows it.
   */
  inline void Draw(
    CD3DPrimBatcher* const batcher,
    const float screenWidth,
    const float screenHeight
  )
  {
    const PanelState snapshot = Snapshot();
    if (snapshot.shown) [[unlikely]] {
      opened::Draw(batcher, screenWidth, screenHeight, snapshot);
    }
  }

  /**
   * Shows or closes the panel: a compare-and-swap on the state word, from any thread, never waiting for
   * the panel's lock. The console's assignments and the shortcut reach the panel only here (and in
   * ToggleVisible and ToggleLargePanel below), and setting the value already standing changes nothing.
   * What follows, the owner embodies at its next entry: a newer revision than its press has embodied
   * ends a taken press's validity and drag once, even when a showing follows before that entry, keeps
   * the place a cancelled drag reached for the deferred owner, and strands the drawn hits until this
   * revision's own layout is published. No preference is written here: a place a cancelled drag had
   * reached is written once by the frame sync. Each named change below answers the snapshot it itself
   * produced (its successful swap's word, or the exact word it observed already standing), so the
   * console reports the state its own change made, never a value reread after it.
   */
  PanelState SetVisible(bool shown) noexcept;

  /**
   * The console's toggle form: flips the visibility in the same word change, taken when it runs.
   */
  PanelState ToggleVisible() noexcept;

  /**
   * Sets the large form on the word. An actual change is embodied by the owner at its next entry as a
   * new layout under a showing, whose hits go stale until published.
   */
  PanelState SetPanelLarge(bool large) noexcept;

  /**
   * The console's toggle form for the large form.
   */
  PanelState TogglePanelLarge() noexcept;

  /**
   * Shift+F11: shows the large window on the tab already chosen (Overview until the player chooses
   * another), expands the small panel to it, or closes the large window when it is shown, both bits in
   * one revision. The chosen tab is never changed here, so it is kept while the panel is closed and
   * comes back with the next showing.
   */
  PanelState ToggleLargePanel() noexcept;

  /**
   * One app pass of the recorder, called from the main loop after the world frame, painted or not: the
   * bind, the due offers, the Stop and game-over final, and a bound session the world has left (whose
   * final reading the teardown callback submits after the drain) all stand here, on the one clock
   * reading of the pass. With no recording asked for, it asks no session and reads no clock.
   */
  void DriveRecordingSession();

  /**
   * The game ends: an asked-for reset of the panel's own place is applied first, then a place a cancelled
   * drag had reached is flushed, before the recording is finished and the preferences saved, and a file that
   * ren_PerformanceDump has begun is written to its end while the log still stands.
   */
  void Finish() noexcept;
} // namespace moho::perfpanel
