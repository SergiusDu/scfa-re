// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Counters stand in for measurement and drawing; the mouse decisions are production's own seam
// (PerformancePointer.h), driven directly. The engine's files are read for a way round the hooks.

#include "moho/render/PerformanceHooks.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace
{
  int gCalls = 0;
  int gDraws = 0;
  bool gRequested = false;
  int gClicks = 0;
  int gPlaceSaves = 0;

  using namespace moho::perfpanel;

  // The panel as last drawn, in each case: one tab hit at (10, 10), the grip at (20, 20). The decisions
  // over these hits are production's (PerformancePointer.h); this harness only stands where the panel's
  // lock, drawn hits and preference writes stand, and applies what the seam answers.
  constexpr Corner kDrawnCorner{1490.0f, 8.0f};
  constexpr Size kDrawnPanel{520.0f, 400.0f};
  constexpr Size kDrawnScreen{1920.0f, 1080.0f};
  PanelPointer gPress;
  PanelStateWord gPanelStateWord;
  std::vector<Hit> gTestHits;

  void ResetTestHits()
  {
    gTestHits = {
      Hit{5.0f, 5.0f, 15.0f, 15.0f, 0},
      Hit{15.0f, 15.0f, 25.0f, 25.0f, Hit::kGrip},
      Hit{25.0f, 25.0f, 35.0f, 35.0f, Hit::kCross},
      Hit{35.0f, 35.0f, 45.0f, 45.0f, Hit::kSize},
    };
  }

  /**
   * Applies one seam outcome as PerformancePanel.cpp applies it after its lock: a place to write now is
   * written, a reset clears the press's place after embodying the word's newest revision, a clicked
   * tab fires, and the cross and the arrow turn the word by the one swap against the snapshot this
   * release read.
   */
  void ApplyOutcome(
    const MouseOutcome& outcome,
    const PanelState snapshot
  )
  {
    if (outcome.savePlaceNow) {
      ++gPlaceSaves;
    }
    if (outcome.resetPlace) {
      static_cast<void>(gPress.Reconcile(Snapshot(), gGestureOwner));
      gPress.ResetPlace();
    }
    if (outcome.clickedTab) {
      if (*outcome.clickedTab == Hit::kCross) {
        static_cast<void>(gPanelStateWord.CloseFrom(snapshot));
      } else if (*outcome.clickedTab == Hit::kSize) {
        static_cast<void>(gPanelStateWord.ResizeFrom(snapshot));
      } else {
        ++gClicks;
      }
    }
  }
} // namespace

namespace moho::perfpanel
{
  // Locally owned stand-in for the panel's global read-only view of the word owned above, which only
  // its named changes and its own clicks turn.
  PanelStateView gPanelStateView{gPanelStateWord.View()};
  int ren_PerformancePanelTab = 0;
  GestureOwner gGestureOwner;

  void InvalidateGesture() noexcept
  {
    gGestureOwner.Invalidate();
  }

  void CancelGesture() noexcept
  {
    static_cast<void>(gPress.Reconcile(Snapshot(), gGestureOwner));
    ApplyFocusLost(gPress, gGestureOwner);
  }

  // The named changes here are the word changes alone, as in production: they touch neither the press
  // nor the drawn hits. The owner embodies a newer revision at its next entry (Reconcile).
  PanelState SetVisible(
    const bool shown
  ) noexcept
  {
    return ApplyVisibility(gPanelStateWord, shown);
  }

  PanelState ToggleVisible() noexcept
  {
    return ApplyToggleVisibility(gPanelStateWord);
  }

  PanelState SetPanelLarge(
    const bool large
  ) noexcept
  {
    return ApplyPanelLarge(gPanelStateWord, large);
  }

  PanelState TogglePanelLarge() noexcept
  {
    return ApplyTogglePanelLarge(gPanelStateWord);
  }

  PanelState ToggleLargePanel() noexcept
  {
    return ApplyToggleLarge(gPanelStateWord);
  }

  void measured::Sample(
    const PanelState snapshot
  )
  {
    ++gCalls;
    if (snapshot.shown || gRequested) {
      scfa::gal::gFrameCounters.on = true;
    } else {
      scfa::gal::gFrameCounters = {};
    }
    if (!snapshot.shown) {
      InvalidateGesture(); // as in production: hidden ends validity, not ownership
      static_cast<void>(gPress.Reconcile(snapshot, gGestureOwner));
      gPress.BecameHidden();
    }
    {
      // As production's deferred owner: embody the snapshot this sampling was handed, then the pending
      // place once.
      static_cast<void>(gPress.Reconcile(snapshot, gGestureOwner));
      if (const std::optional<Place> pending = gPress.TakePendingPlace()) {
        ++gPlaceSaves;
      }
    }
    if (!snapshot.shown && !gRequested) {
      if (gPress.ResetAll()) {
        ++gPlaceSaves; // as production's measurement reset
      }
    }
  }

  void measured::HeldByLimit() noexcept
  {
    ++gCalls;
  }

  void measured::FrameStart() noexcept
  {
    ++gCalls;
  }

  bool opened::Mouse(
    const unsigned message,
    const float x,
    const float y,
    const PanelState snapshot
  )
  {
    ++gCalls;
    const MouseOutcome outcome = gPress.Mouse(
      message, x, y, gTestHits, kDrawnCorner, kDrawnPanel, kDrawnScreen, gGestureOwner, snapshot
    );
    ApplyOutcome(outcome, snapshot);
    return outcome.consumed;
  }

  void opened::Draw(
    CD3DPrimBatcher*,
    float,
    float,
    const PanelState snapshot
  )
  {
    ++gCalls;
    ++gDraws;
    static_cast<void>(gPress.Reconcile(snapshot, gGestureOwner));
    ResetTestHits(); // as production: drawing rebuilds the hits for this snapshot's showing
    if (Snapshot().revision == snapshot.revision) {
      gPress.PublishedHits();
    } else {
      // As production: a word that turned during the draw publishes nothing for the stale revision.
      static_cast<void>(gPress.Reconcile(Snapshot(), gGestureOwner));
    }
  }
} // namespace moho::perfpanel

namespace
{
  using namespace moho::perfpanel;

  /**
   * One frame as the engine makes it, with the mouse moved. A move is never the panel's.
   */
  bool Frame()
  {
    NoteHeldByLimit();
    NoteFrameStart();
    {
      const scfa::gal::DisplayWaitScope wait;
    }
    Sync();
    const bool taken = OnMouse(kMouseMove, 1.0f, 1.0f);
    Draw(nullptr, 1920.0f, 1080.0f);
    return taken;
  }

  void ResetHarness()
  {
    // The fixture reset turns the stand-in word by its named changes alone, as production does; the
    // revision only ever moves forward.
    static_cast<void>(gPanelStateWord.SetShown(false));
    static_cast<void>(gPanelStateWord.SetLarge(false));
    ren_PerformancePanelTab = 0;
    scfa::gal::gFrameCounters = {};
    gCalls = 0;
    gDraws = 0;
    gRequested = false;
    gClicks = 0;
    gPlaceSaves = 0;
    static_cast<void>(gGestureOwner.Release());
    gPress = PanelPointer{};
    ResetTestHits();
  }

  /**
   * The large panel shown, sampled and drawn, so its hits stand published, as in play.
   */
  void OpenLargePanel()
  {
    ToggleLargePanel();
    Sync();
    Draw(nullptr, 1920.0f, 1080.0f);
  }

  TEST(
    PerformanceHooks,
    AClosedPanelIsNeverCalled
  )
  {
    SetVisible(false);
    gCalls = 0;
    for (int frame = 0; frame < 1000; ++frame) {
      EXPECT_FALSE(Frame());
    }
    EXPECT_EQ(gCalls, 0);
    EXPECT_EQ(scfa::gal::gFrameCounters.displayWaitMs, 0.0f) << "the renderer counts nothing either";

    // The counters do count, so the zero above means something. A move is never the panel's, in
    // production or here: the game goes on following the mouse.
    SetVisible(true);
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 3) << "sampling enables counting at the first render, then mouse and drawing";
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 8) << "the timing hooks count as well from the next frame";

    SetVisible(false);
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 11) << "closing is seen by the sampler once";
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 11);
  }

  TEST(
    PerformanceHooks,
    ARequestedReadingCountsWithThePanelClosed
  )
  {
    SetVisible(false);
    scfa::gal::gFrameCounters = {};
    gCalls = 0;
    gDraws = 0;

    gRequested = true;
    scfa::gal::gFrameCounters.on = true;
    EXPECT_FALSE(Frame());
    EXPECT_TRUE(scfa::gal::gFrameCounters.on);
    EXPECT_EQ(gCalls, 3) << "sample the frame and count frame-limit wait, without drawing or mouse handling";
    EXPECT_EQ(gDraws, 0);

    gRequested = false;
    EXPECT_FALSE(Frame());
    EXPECT_FALSE(scfa::gal::gFrameCounters.on);
    EXPECT_EQ(gCalls, 6) << "the sampler ends collection";
    gCalls = 0;
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 0);
    EXPECT_EQ(scfa::gal::gFrameCounters.displayWaitMs, 0.0f);
  }

  TEST(
    PerformanceHooks,
    ShiftF11ShowsTheLargePanelOnTheChosenTab
  )
  {
    struct Case
    {
      bool panel;
      bool large;
      int tab;
      bool shown;
    };
    // Closed, small and large forms, on the tab at the start of a session (0 Overview), a tab chosen in the
    // middle (2 CPU) and the last tab (4 Network). The showing never changes the tab; the large form is shown
    // after every press but the one that closes it.
    constexpr Case cases[] = {
      {false, false, 0, true},
      {false, true, 2, true},
      {false, false, 2, true},
      {true, false, 2, true},
      {true, true, 0, false},
      {true, true, 2, false},
      {true, true, 4, false},
    };
    for (const Case& testCase : cases) {
      static_cast<void>(gPanelStateWord.SetShown(testCase.panel));
      static_cast<void>(gPanelStateWord.SetLarge(testCase.large));
      ren_PerformancePanelTab = testCase.tab;
      const std::uint64_t before = Snapshot().revision;
      ToggleLargePanel();
      EXPECT_EQ(Shown(), testCase.shown)
        << "panel " << testCase.panel << ", large " << testCase.large << ", tab " << testCase.tab;
      EXPECT_TRUE(Large()) << "tab " << testCase.tab;
      EXPECT_EQ(Snapshot().revision, before + 1)
        << "both bits turn together in one revision: panel " << testCase.panel << ", large " << testCase.large;
      EXPECT_EQ(ren_PerformancePanelTab, testCase.tab) << "the chosen tab survives the shortcut";
    }
    SetVisible(false);
    SetPanelLarge(false);
    ren_PerformancePanelTab = 0;
  }

  TEST(
    PerformanceHooks,
    APairedPressStaysPairedWhenThePanelCloses
  )
  {
    struct Case
    {
      bool grip;
      bool cleanup;
      bool reopen;
    };
    // A tab press (grip false, hit at 10,10) and a grip drag (grip true, hit at 20,20), each closed by the
    // Shift+F11 transition with the release before a hidden frame, after it, and after an immediate reopen
    // with and without that frame. The panel owns the release in every row and fires nothing from the
    // cancelled press; a fresh visible gesture of the same kind still works afterwards, once drawn again.
    constexpr Case cases[] = {
      {false, false, false},
      {false, true, false},
      {false, true, true},
      {false, false, true},
      {true, false, false},
      {true, true, false},
      {true, true, true},
      {true, false, true},
    };
    for (const Case& testCase : cases) {
      ResetHarness();
      OpenLargePanel();
      const float at = testCase.grip ? 20.0f : 10.0f;
      const int clicks = gClicks;
      EXPECT_TRUE(OnMouse(kLeftButtonDown, at, at)) << "grip " << testCase.grip;
      if (testCase.grip) {
        static_cast<void>(OnMouse(kMouseMove, at + 4.0f, at + 4.0f));
      }
      ToggleLargePanel();
      EXPECT_FALSE(Shown()) << "grip " << testCase.grip;
      if (testCase.cleanup) {
        Sync(); // a hidden frame before the release arrives
      }
      if (testCase.reopen) {
        ToggleLargePanel();
      }
      EXPECT_TRUE(OnMouse(kLeftButtonUp, at, at)) << "paired release leaked to the game: grip " << testCase.grip
                                                  << ", cleanup " << testCase.cleanup << ", reopen " << testCase.reopen;
      EXPECT_EQ(gClicks, clicks) << "no control fires from the cancelled press: grip " << testCase.grip;
      Sync(); // the next owner entry embodies the revision the closed release left alone
      EXPECT_FALSE(gPress.DragActive())
        << "the closing embodied by this entry cancels the drag: grip " << testCase.grip;
      EXPECT_FALSE(gPress.PressedTab().has_value())
        << "and ends the visual press: grip " << testCase.grip;
      EXPECT_FALSE(OnMouse(kLeftButtonUp, at, at)) << "the pairing ends with its release: grip " << testCase.grip;

      if (!Shown()) {
        ToggleLargePanel();
      }
      Draw(nullptr, 1920.0f, 1080.0f); // this showing's layout published, as in play
      EXPECT_TRUE(OnMouse(kLeftButtonDown, at, at)) << "a fresh press is taken again: grip " << testCase.grip;
      EXPECT_TRUE(OnMouse(kLeftButtonUp, at, at)) << "a fresh release completes: grip " << testCase.grip;
      EXPECT_EQ(gClicks, testCase.grip ? clicks : clicks + 1);
    }
  }

  TEST(
    PerformanceHooks,
    AVisibleClickAndGripDragStillWork
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    EXPECT_FALSE(OnMouse(kMouseMove, 24.0f, 24.0f)) << "a move is the game's, even while dragging";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceSaves, 1) << "the valid grip release writes its dragged place";
    EXPECT_EQ(gClicks, 1);
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "a second release owns nothing";
  }

  TEST(
    PerformanceHooks,
    FocusResetKeepsTheReleasePairedAndANewPressSupersedes
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    CancelGesture();
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "the old release stays the panel's after a focus loss";
    EXPECT_EQ(gClicks, 0) << "but fires nothing";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "and the pairing ends with it";
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);

    // A genuinely new press on a hit supersedes the obsolete ownership and is valid itself.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    CancelGesture();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f)) << "the next press on the hit supersedes";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 2);

    // Focus loss while closed keeps the pairing through a reopen.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    ToggleLargePanel();
    CancelGesture();
    ToggleLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "close and focus loss together keep the pairing";
    EXPECT_EQ(gClicks, 2);
  }

  TEST(
    PerformanceHooks,
    AHiddenOwnedPressPassesUnrelatedMessages
  )
  {
    // No new press has come: ordinary hidden messages pass untouched, and the matching release is paired.
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    ToggleLargePanel();
    Sync(); // the frame sync embodies the closing revision
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "closing ends the visual press at that entry";
    const int calls = gCalls;
    EXPECT_FALSE(OnMouse(kMouseMove, 10.0f, 10.0f));
    EXPECT_EQ(gCalls, calls) << "the closed panel is not called for unrelated messages";
    EXPECT_TRUE(gGestureOwner.Owns()) << "a hidden move does not touch the pairing";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "the matching release is still the panel's";
    EXPECT_EQ(gCalls, calls) << "the hidden release never enters the panel: no hit scan for it";
    EXPECT_FALSE(gGestureOwner.Owns()) << "the hidden release ends the pairing";
    EXPECT_EQ(gClicks, 0);

    // A genuinely new press while hidden reaches the game and drops the obsolete ownership, so the
    // game's own release is not taken for the panel's.
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    ToggleLargePanel();
    EXPECT_TRUE(gGestureOwner.Valid())
      << "the word change alone has not embodied yet, so the token it supersedes is still valid";
    const int hiddenCalls = gCalls;
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 10.0f, 10.0f)) << "a hidden new press is the game's";
    EXPECT_EQ(gCalls, hiddenCalls) << "without entering the panel";
    EXPECT_FALSE(gGestureOwner.Owns()) << "it superseded the obsolete ownership";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "the game's release reaches the game";
    EXPECT_EQ(gClicks, 0);
  }

  TEST(
    PerformanceHooks,
    AHideAndShowThroughSetVisibleBeforeAFrameCancelsThePress
  )
  {
    // The console's closing and showing, with no frame between them: both go through SetVisible, as the
    // shortcut does, so the showing cannot give the cancelled press its action back.
    for (const bool grip : {false, true}) {
      ResetHarness();
      OpenLargePanel();
      const float at = grip ? 20.0f : 10.0f;
      EXPECT_TRUE(OnMouse(kLeftButtonDown, at, at));
      if (grip) {
        static_cast<void>(OnMouse(kMouseMove, at + 4.0f, at + 4.0f));
      }
      SetVisible(false);
      EXPECT_EQ(gPlaceSaves, 0) << "the word change writes no place: grip " << grip;
      SetVisible(true);
      EXPECT_TRUE(OnMouse(kLeftButtonUp, at, at)) << "the matching release is still the panel's: grip " << grip;
      EXPECT_EQ(gClicks, 0) << "no control fires from the cancelled press: grip " << grip;
      EXPECT_EQ(gPlaceSaves, 0) << "nor does its release write the place: grip " << grip;
      EXPECT_FALSE(gPress.DragActive())
        << "the closing embodied by this release cancels the drag: grip " << grip;
      EXPECT_FALSE(gPress.PressedTab().has_value()) << "and ends the visual press: grip " << grip;
      EXPECT_EQ(gPress.HasPendingPlace(), grip)
        << "the reached place stands pending for the deferred owner: grip " << grip;
      Sync();
      EXPECT_EQ(gPlaceSaves, grip ? 1 : 0)
        << "the frame sync writes the cancelled drag's place, exactly once: grip " << grip;
      Draw(nullptr, 1920.0f, 1080.0f);
      EXPECT_TRUE(OnMouse(kLeftButtonDown, at, at));
      EXPECT_TRUE(OnMouse(kLeftButtonUp, at, at));
      EXPECT_EQ(gClicks, grip ? 0 : 1);
      EXPECT_EQ(gPlaceSaves, grip ? 1 : 0) << "a fresh press writes no second place: grip " << grip;
    }
  }

  TEST(
    PerformanceHooks,
    AClosingKeepsADraggedPlaceExactlyOnce
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    ToggleLargePanel();
    EXPECT_EQ(gPlaceSaves, 0) << "the shortcut writes no place";
    const int calls = gCalls;
    EXPECT_FALSE(OnMouse(kMouseMove, 20.0f, 20.0f));
    EXPECT_EQ(gCalls, calls) << "a hidden move is not the panel's and ends nothing";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gCalls, calls) << "the hidden release releases the token without entering the panel";
    EXPECT_EQ(gPlaceSaves, 0) << "and without writing the place";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync embodies the closing and writes the reached place";
    EXPECT_FALSE(gPress.DragActive()) << "the embodied closing cancels the drag";
    EXPECT_FALSE(gPress.HasPendingPlace());
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "exactly once";
  }

  TEST(
    PerformanceHooks,
    AFocusResetCancelsTheDragAndTheFrameSyncKeepsItsPlace
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    CancelGesture();
    EXPECT_EQ(gPlaceSaves, 0) << "the focus reset writes no place";
    EXPECT_FALSE(gPress.DragActive()) << "but cancels the drag at once";
    EXPECT_TRUE(gPress.HasPendingPlace()) << "the reached place waits for the deferred owner";
    EXPECT_FALSE(OnMouse(kMouseMove, 24.0f, 24.0f)) << "a shown move is the game's";
    EXPECT_EQ(gPlaceSaves, 0) << "and no shown message writes the place either";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync writes it";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "exactly once";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "the old release stays paired after a focus loss";
    EXPECT_EQ(gClicks, 0);
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "and the pairing ends with it";
  }

  TEST(
    PerformanceHooks,
    ACloseSeenByTheSamplerEndsThePress
  )
  {
    // The word turned by a named change; the sampler is the next owner entry that embodies it closed.
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    SetVisible(false);
    Sync();
    EXPECT_FALSE(gPress.HitsLive()) << "the sampler strands the drawn hits of the closed showing";
    SetVisible(true);
    SetPanelLarge(true);
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "the release is still the panel's";
    EXPECT_EQ(gClicks, 0) << "but the press it ends was already closed";
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);
  }

  TEST(
    PerformanceHooks,
    ANeverOpenedPanelIsBypassedForEveryMouseMessage
  )
  {
    ResetHarness();
    for (const unsigned message : {kLeftButtonDown, kLeftButtonDoubleClick, kMouseMove, kLeftButtonUp}) {
      EXPECT_FALSE(OnMouse(message, 10.0f, 10.0f));
    }
    EXPECT_EQ(gCalls, 0) << "a panel that was never opened is never called";
    EXPECT_EQ(gClicks, 0);
  }

  TEST(
    PerformanceHooks,
    AReleaseWithoutAPanelPressReachesTheGame
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "open, but the press was the game's";
    ToggleLargePanel();
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "closed, and the panel never pressed";
    EXPECT_EQ(gClicks, 0);
  }

  TEST(
    PerformanceHooks,
    ReopeningStrandsTheOldHitsAndTheCancelledDrag
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);

    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    const std::optional<Place> reached = gPress.CurrentPlace();
    ASSERT_TRUE(reached.has_value());
    ToggleLargePanel(); // close, on the word alone
    ToggleLargePanel(); // reopen, before any drawing of this showing
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 10.0f, 10.0f)) << "a press on the stale layout reaches the game";
    EXPECT_FALSE(gPress.HitsLive())
      << "no hit of the earlier showing is live once this entry embodies the reopening";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "and owns nothing to pair with";
    EXPECT_FALSE(OnMouse(kMouseMove, 28.0f, 20.0f)) << "the held press's move is the game's";
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->right, reached->right) << "the cancelled drag moves nothing after reopening";
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->top, reached->top);

    Draw(nullptr, 1920.0f, 1080.0f); // this showing's layout published
    EXPECT_TRUE(gPress.HitsLive());
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the deferred owner writes the reached place once";
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 2);
  }

  TEST(
    PerformanceHooks,
    NextNewPressAfterFocusLossSupersedesByMissAndByHit
  )
  {
    ResetHarness();
    OpenLargePanel();
    // By miss: the new press is the game's, the obsolete ownership is gone, its release reaches the game.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    CancelGesture();
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 500.0f, 500.0f)) << "the next press misses every hit";
    EXPECT_FALSE(gGestureOwner.Owns()) << "and drops the obsolete ownership";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 500.0f, 500.0f)) << "its release reaches the game";
    EXPECT_EQ(gClicks, 0);

    // By hit on the grip: the new drag is valid, its release writes the latest place once, and the
    // pending older place is superseded rather than written after it.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 22.0f, 22.0f));
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->right, 1492.0f / 1920.0f);
    CancelGesture();
    EXPECT_TRUE(gPress.HasPendingPlace());
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f)) << "the next press on the grip supersedes";
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceSaves, 1) << "the valid release writes the latest place once";
    EXPECT_FALSE(gPress.HasPendingPlace()) << "the pending older place was superseded by that write";
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->right, 1494.0f / 1920.0f);
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "and nothing writes it again";
  }

  TEST(
    PerformanceHooks,
    AFormChangeEndsThePressButKeepsItsReachedPlacePending
  )
  {
    ResetHarness();
    OpenLargePanel();
    SetPanelLarge(false); // the small form, before any press, drawn as in play below
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(gGestureOwner.Valid());
    SetPanelLarge(true); // an actual form change under a valid tab press, on the word alone
    EXPECT_TRUE(Large()) << "the form itself turns at once";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "the matching release is consumed";
    EXPECT_EQ(gClicks, 0) << "and fires nothing";
    EXPECT_FALSE(gPress.HitsLive()) << "the hits of the old form are stale once embodied";
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "and the visual press ends at that entry";
    EXPECT_FALSE(gGestureOwner.Owns()) << "and ends the pairing";

    // The form already standing is no change: a valid press under it stays valid and clicks.
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    SetPanelLarge(true);
    EXPECT_TRUE(gPress.HitsLive()) << "no change keeps the published hits live";
    EXPECT_TRUE(gGestureOwner.Valid()) << "and keeps the press valid";
    ASSERT_TRUE(gPress.PressedTab().has_value());
    EXPECT_EQ(*gPress.PressedTab(), 0);
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);

    // A grip drag the form change ends keeps the place it reached pending, written once by the frame sync.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    SetPanelLarge(false);
    EXPECT_EQ(gPlaceSaves, 0) << "the form change writes no place";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_FALSE(gPress.DragActive()) << "the form change embodied here cancels the drag";
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "and ends the visual press";
    EXPECT_EQ(gPlaceSaves, 0) << "nor does the consumed release";
    EXPECT_TRUE(gPress.HasPendingPlace()) << "the reached place is still pending after it";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync writes it once";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "and not again";

    // Expanding the small panel by Shift+F11 is the same actual change under a valid press.
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    ToggleLargePanel();
    EXPECT_TRUE(Shown());
    EXPECT_TRUE(Large());
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "its matching release is consumed";
    EXPECT_EQ(gClicks, 1) << "and fires nothing";
    EXPECT_FALSE(gPress.HitsLive());
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "expanding embodied here ends the visual press";
  }

  TEST(
    PerformanceHooks,
    ANewPressMissingEveryHitSupersedesAValidPress
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(gGestureOwner.Valid()) << "the press this new press replaces is still valid";
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 500.0f, 500.0f)) << "a press missing every hit is the game's";
    EXPECT_FALSE(gGestureOwner.Owns()) << "and the valid ownership it superseded is gone";
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "and its visual press with it";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 500.0f, 500.0f)) << "its matching release stays the game's";
    EXPECT_EQ(gClicks, 0);

    // Control: an ordinary valid press and release still click.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);

    // A valid grip drag superseded by a miss keeps its reached place pending, written once afterwards.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 500.0f, 500.0f));
    EXPECT_FALSE(gGestureOwner.Owns());
    EXPECT_FALSE(gPress.DragActive()) << "the superseded drag ends at once";
    EXPECT_FALSE(gPress.PressedTab().has_value());
    EXPECT_TRUE(gPress.HasPendingPlace()) << "the place it reached stands pending";
    EXPECT_EQ(gPlaceSaves, 0) << "the miss writes no place";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 500.0f, 500.0f)) << "the game's release is not taken for the panel's";
    EXPECT_EQ(gPlaceSaves, 0);
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync writes the reached place once";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1);
  }

  TEST(
    PerformanceHooks,
    AnUnmovedGripReleaseKeepsThePendingPlaceForOneSave
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    CancelGesture(); // the reached place stands pending, unwritten
    EXPECT_EQ(gPlaceSaves, 0);
    EXPECT_TRUE(gPress.HasPendingPlace());
    EXPECT_FALSE(gGestureOwner.Valid());

    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f)) << "a fresh grip press supersedes the focus loss";
    EXPECT_TRUE(gGestureOwner.Valid());
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "its unmoved release is the panel's";
    EXPECT_EQ(gPlaceSaves, 0) << "and writes no place itself";
    EXPECT_TRUE(gPress.HasPendingPlace()) << "the previously moved place is still pending";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync writes it exactly once";
    EXPECT_FALSE(gPress.HasPendingPlace());
    Sync();
    EXPECT_EQ(gPlaceSaves, 1);

    // Control: a moved valid grip release writes its place at once, and leaves nothing pending.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 28.0f, 28.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceSaves, 2) << "the moved release writes at once";
    EXPECT_FALSE(gPress.HasPendingPlace());
    Sync();
    EXPECT_EQ(gPlaceSaves, 2) << "and nothing writes it again";

    // Control: an unmoved grip release with nothing pending writes nothing at all.
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceSaves, 2);
    Sync();
    EXPECT_EQ(gPlaceSaves, 2);
  }

  TEST(
    PerformanceHooks,
    APlaceReachedBeforeClosingIsSavedWhileRecordingHidden
  )
  {
    // gRequested stands for a dump or recording holding the measurement: no measurement reset runs, and
    // the frame sync's deferred owner still writes the pending place.
    ResetHarness();
    OpenLargePanel();
    gRequested = true;
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    ToggleLargePanel();
    EXPECT_EQ(gPlaceSaves, 0) << "the closing writes nothing";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the frame sync writes it while the hidden panel is recording";
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "exactly once";
    gRequested = false;
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "the later reset writes nothing more";
  }

  TEST(
    PerformanceHooks,
    ConsoleToggleFlipsOnlyTheVisibility
  )
  {
    ResetHarness();
    ren_PerformancePanelTab = 3;
    SetPanelLarge(true);
    ToggleVisible();
    EXPECT_TRUE(Shown());
    EXPECT_TRUE(Large()) << "the console toggle leaves the form standing";
    EXPECT_EQ(ren_PerformancePanelTab, 3) << "and the chosen tab";
    ToggleVisible();
    EXPECT_FALSE(Shown());
    EXPECT_TRUE(Large());
    EXPECT_EQ(ren_PerformancePanelTab, 3);
  }

  TEST(
    PerformanceHooks,
    SameValueAssignmentKeepsTheRevision
  )
  {
    ResetHarness();
    OpenLargePanel();
    const PanelState standing = Snapshot();
    SetVisible(standing.shown);
    SetPanelLarge(standing.large);
    EXPECT_EQ(Snapshot(), standing) << "setting the values already standing spends no revision";
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    SetVisible(true);
    SetPanelLarge(true);
    EXPECT_EQ(Snapshot(), standing) << "and no revision under a held press either";
    EXPECT_TRUE(gGestureOwner.Valid()) << "so the held press stays valid";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);
    SetVisible(false);
    EXPECT_EQ(Snapshot().revision, standing.revision + 1) << "an actual change spends exactly one";
    SetVisible(false);
    EXPECT_EQ(Snapshot().revision, standing.revision + 1) << "repeating it spends no more";
  }

  TEST(
    PerformanceHooks,
    NamedWritesAnswerTheSnapshotTheyProduced
  )
  {
    // A locally owned word, turned by its named changes alone: each answers the snapshot its own
    // change produced, so a caller reporting that change never rereads a later one.
    PanelStateWord word;
    const PanelStateView view = word.View();
    EXPECT_EQ(view.Load(), word.Load()) << "the read-only view reads the same word";

    const PanelState shown = word.SetShown(true);
    EXPECT_TRUE(shown.shown && !shown.large) << "the showing change answers the state it made";
    EXPECT_EQ(shown.revision, 1) << "in the one revision it spent";
    EXPECT_EQ(view.Load(), shown) << "and the view reads that same snapshot";

    const PanelState standing = word.SetShown(true);
    EXPECT_EQ(standing, shown)
      << "setting the value already standing answers the exact snapshot observed, revision included";

    const PanelState hidden = word.ToggleShown();
    EXPECT_FALSE(hidden.shown) << "the toggle answers the flip its own swap made";
    EXPECT_EQ(hidden.revision, shown.revision + 1);

    const PanelState large = ApplyToggleLarge(word);
    EXPECT_TRUE(large.shown && large.large) << "the named panel change answers both bits it made";
    EXPECT_EQ(view.Load(), large);
  }

  TEST(
    PerformanceHooks,
    RevisionCloseReopenBeforeOwnerObservationEndsThePress
  )
  {
    for (const bool grip : {false, true}) {
      ResetHarness();
      OpenLargePanel();
      const float at = grip ? 20.0f : 10.0f;
      EXPECT_TRUE(OnMouse(kLeftButtonDown, at, at));
      if (grip) {
        static_cast<void>(OnMouse(kMouseMove, at + 4.0f, at + 4.0f));
      }
      const PanelState before = Snapshot();
      SetVisible(false);
      SetVisible(true);
      EXPECT_EQ(Snapshot().revision, before.revision + 2)
        << "close and reopen before any owner entry spend two revisions: grip " << grip;
      EXPECT_TRUE(Snapshot().shown && Snapshot().large == before.large)
        << "and the bits stand where they stood: grip " << grip;
      EXPECT_TRUE(gGestureOwner.Valid())
        << "the word alone has not embodied anything yet: grip " << grip;
      EXPECT_TRUE(OnMouse(kLeftButtonUp, at, at))
        << "this entry embodies both revisions and still owns the release: grip " << grip;
      EXPECT_EQ(gClicks, 0) << "and fires nothing: grip " << grip;
      EXPECT_EQ(gPress.HasPendingPlace(), grip)
        << "the reached place stands pending for the deferred owner: grip " << grip;
      EXPECT_FALSE(gPress.HitsLive()) << "and the hits strand until produced under this revision: grip " << grip;
      Sync();
      EXPECT_EQ(gPlaceSaves, grip ? 1 : 0) << "the frame sync writes the pending place once: grip " << grip;
      Draw(nullptr, 1920.0f, 1080.0f);
      EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
      EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
      EXPECT_EQ(gClicks, 1) << "a fresh press works under the new revision: grip " << grip;
    }
  }

  TEST(
    PerformanceHooks,
    FormChangeBackBeforeOwnerObservationEndsThePress
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    const PanelState before = Snapshot();
    SetPanelLarge(false);
    SetPanelLarge(true);
    EXPECT_EQ(Snapshot().revision, before.revision + 2)
      << "the form changed and back spends two revisions before any owner entry";
    EXPECT_TRUE(Large()) << "and stands in the large form again";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "this entry embodies both and owns the release";
    EXPECT_EQ(gClicks, 0) << "and fires nothing";
    EXPECT_FALSE(gPress.PressedTab().has_value()) << "the visual press ended at this entry";
    EXPECT_FALSE(gPress.HitsLive()) << "and the hits strand until produced under this revision";
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1) << "a fresh press works under the new revision";
  }

  TEST(
    PerformanceHooks,
    ClosedNewDownSupersedesAValidToken
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    SetVisible(false); // the word alone: nothing has embodied the closing yet
    ASSERT_TRUE(gGestureOwner.Valid()) << "the token this press supersedes is valid, not ended";
    const int calls = gCalls;
    EXPECT_FALSE(OnMouse(kLeftButtonDown, 10.0f, 10.0f)) << "a new press while closed is the game's";
    EXPECT_EQ(gCalls, calls) << "without entering the panel";
    EXPECT_FALSE(gGestureOwner.Owns()) << "and the valid ownership it superseded is gone";
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f)) << "its matching release reaches the game";
    EXPECT_EQ(gClicks, 0);
    ToggleLargePanel();
    EXPECT_FALSE(OnMouse(kLeftButtonUp, 10.0f, 10.0f))
      << "after a reopen the game's release still owns nothing of the panel's";
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 10.0f, 10.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 10.0f, 10.0f));
    EXPECT_EQ(gClicks, 1);
  }

  TEST(
    PerformanceHooks,
    OwnerClickSwapFromItsReleaseSnapshot
  )
  {
    ResetHarness();
    OpenLargePanel();
    const PanelState opened = Snapshot();
    ASSERT_TRUE(opened.shown && opened.large);
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 30.0f, 30.0f)) << "the cross takes its press";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 30.0f, 30.0f));
    EXPECT_FALSE(Shown()) << "the cross closed the panel";
    EXPECT_TRUE(Large()) << "and kept the form its release read";
    EXPECT_EQ(Snapshot().revision, opened.revision + 1) << "in the one swap of that release";
    EXPECT_EQ(gClicks, 0) << "the cross is no tab click";
    Sync();
    EXPECT_FALSE(gPress.HitsLive()) << "the next owner entry embodies the closing from a fresh snapshot";

    ToggleLargePanel();
    Draw(nullptr, 1920.0f, 1080.0f);
    const std::uint64_t beforeSize = Snapshot().revision;
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 40.0f, 40.0f)) << "the arrow takes its press";
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 40.0f, 40.0f));
    EXPECT_FALSE(Large()) << "the arrow folded the panel to the small form";
    EXPECT_TRUE(Shown()) << "and kept the showing its release read";
    EXPECT_EQ(Snapshot().revision, beforeSize + 1) << "in the one swap of that release";

    const PanelState stale = Snapshot();
    ToggleLargePanel(); // a newer showing than the stale snapshot read
    const PanelState newer = Snapshot();
    EXPECT_EQ(newer.revision, stale.revision + 1);
    EXPECT_FALSE(gPanelStateWord.CloseFrom(stale)) << "a stale close swap refuses";
    EXPECT_FALSE(gPanelStateWord.ResizeFrom(stale)) << "a stale resize swap refuses";
    EXPECT_EQ(Snapshot(), newer) << "and the newer showing stands untouched, revision included";
    SetVisible(false);
    const PanelState hidden = Snapshot();
    EXPECT_FALSE(gPanelStateWord.CloseFrom(hidden)) << "closing a closed panel from its snapshot changes nothing";
    EXPECT_EQ(Snapshot(), hidden);
  }

  TEST(
    PerformanceHooks,
    ProductionStartsOnOverviewAndShiftF11TogglesTheLargePanel
  )
  {
    const auto read = [](const char* path) {
      std::ifstream file(path, std::ios::binary);
      return std::string{std::istreambuf_iterator<char>(file), {}};
    };
    const std::string panel = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePanel.cpp");
    const std::string hooks = read(SCFA_SOURCE_DIR "/src/moho/render/PerformanceHooks.h");
    const std::string seam = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePointer.h");
    const std::string viewport = read(SCFA_SOURCE_DIR "/src/moho/app/WD3DViewport.cpp");
    EXPECT_TRUE(panel.contains("int ren_PerformancePanelTab = 0;"))
      << "production starts on tab 0, Overview, not on a tab this harness chose";
    EXPECT_TRUE(panel.contains("0 Overview (default)"));
    EXPECT_TRUE(hooks.contains("PanelState ToggleLargePanel() noexcept;"))
      << "the Shift+F11 named write answers the snapshot it produced";
    EXPECT_TRUE(panel.contains("ApplyToggleLarge(gPanelStateWord"))
      << "the Shift+F11 transition's decisions are the seam's, which this harness calls";
    EXPECT_TRUE(viewport.contains("moho::perfpanel::ToggleLargePanel();"))
      << "the Shift+F11 branch reaches the same toggle this harness calls";
    EXPECT_TRUE(viewport.contains("EventType::FocusLost"))
      << "the viewport's focus reset reaches the same cancellation this harness calls";
    EXPECT_TRUE(viewport.contains("perfpanel::CancelGesture();"));
    EXPECT_FALSE(viewport.contains("ToggleNetwork")) << "the old Network-forcing dispatch is gone";
    EXPECT_FALSE(panel.contains("ToggleNetwork"));
    EXPECT_FALSE(hooks.contains("ToggleNetwork"));

    // One state word owns shown and the form: each console form reaches it as an action, the shortcut
    // takes it, and neither the word changes nor a focus reset writes a place.
    const std::string conHeader = read(SCFA_SOURCE_DIR "/src/moho/console/CConCommand.h");
    const std::string conSource = read(SCFA_SOURCE_DIR "/src/moho/console/CConCommand.cpp");
    EXPECT_TRUE(panel.contains("BoolConVarAction::Toggle"))
      << "the console toggle reaches the word change as a toggle, not a value read before it";
    EXPECT_TRUE(panel.contains("SetVisible(false).shown"))
      << "assignments reach the one word change and answer the bit its snapshot produced";
    EXPECT_TRUE(panel.contains("ToggleVisible().shown"))
      << "the toggle answers the showing its own swap flipped to";
    EXPECT_TRUE(panel.contains("SetPanelLarge(false).large"));
    EXPECT_TRUE(panel.contains("TogglePanelLarge().large"));
    EXPECT_TRUE(panel.contains("sPress.Mouse(")) << "production mouse decisions are the seam's";
    EXPECT_TRUE(panel.contains("sPress.TakePendingPlace()")) << "the frame sync is the deferred place owner";
    EXPECT_TRUE(panel.contains("gPanelStateWord.CloseFrom(snapshot)"))
      << "the cross turns the exact word its release read, in one strong swap";
    EXPECT_TRUE(panel.contains("gPanelStateWord.ResizeFrom(snapshot)"))
      << "the arrow turns the exact word its release read, in one strong swap";
    EXPECT_TRUE(panel.contains("&ShownValue")) << "the shown convar reads the word through its accessor";
    EXPECT_TRUE(panel.contains("&LargeValue")) << "the large convar reads the word through its accessor";
    EXPECT_TRUE(conHeader.contains("mOnBoolChange"));
    EXPECT_TRUE(conHeader.contains("bool (*mOnBoolChange)(BoolConVarAction)"))
      << "the callback carries the parsed action and answers the value its change produced";
    EXPECT_FALSE(conHeader.contains("void (*mOnBoolChange)"))
      << "no void callback stands whose caller must reread the value after it";
    EXPECT_TRUE(conHeader.contains("BoolConVarAction")) << "the callback carries the parsed action";
    EXPECT_TRUE(conHeader.contains("mReadBool")) << "the callback-backed bool carries its reader";
    EXPECT_TRUE(conHeader.contains("bool BoolValue() const noexcept"))
      << "one bool accessor serves the parser, the Lua query and the metadata capture";
    EXPECT_TRUE(conSource.contains("HandleBoolConVarCommand(args, mName, mValue, mOnBoolChange, mReadBool);"))
      << "the shared bool parser tells the callback and reads through the reader, without a second parser";
    EXPECT_TRUE(conSource.contains("const bool toggled = apply(BoolConVarAction::Toggle);"))
      << "the no-argument toggle takes the value its own application returned";
    EXPECT_TRUE(conSource.contains("toggled ? \"on\" : \"off\""))
      << "and prints that returned value, never a reread";
    EXPECT_TRUE(conSource.contains("flag %s is %s")) << "show still prints through the getter";
    const std::string desync = read(SCFA_SOURCE_DIR "/src/moho/sim/DesyncRecorder.cpp");
    const std::string luaQueries = read(SCFA_SOURCE_DIR "/src/moho/sim/UserLuaQueries.cpp");
    EXPECT_TRUE(desync.contains("asBool->BoolValue()"))
      << "the switches capture reads a callback-backed bool through the accessor, not its pointer";
    EXPECT_TRUE(luaQueries.contains("flag->BoolValue()"))
      << "the Lua console-variable query reads a callback-backed bool through the accessor, not its pointer";
    EXPECT_TRUE(seam.contains("std::atomic<GestureState>")) << "the gesture is one typed state";
    EXPECT_FALSE(seam.contains("std::atomic<bool>")) << "no two flags that can disagree";
    EXPECT_TRUE(seam.contains("std::atomic<std::uint64_t>::is_always_lock_free"))
      << "the state word's lock-free assertion names the class constant";
    EXPECT_FALSE(seam.contains("is_always_lock_free()"))
      << "the constant is not called as a function";
    EXPECT_TRUE(seam.contains("class PanelStateView"))
      << "the read-only external view stands beside the word";
    EXPECT_TRUE(seam.contains("std::atomic<std::uint64_t> mBits{0};"))
      << "the packed word is private to its owner";
    EXPECT_FALSE(seam.contains("std::atomic<std::uint64_t> bits{0};"))
      << "no public packed word stands for an external holder to store through";
    EXPECT_TRUE(seam.contains("PanelState Change("))
      << "the named changes answer the snapshot they produced";
    EXPECT_TRUE(seam.contains("PanelState SetShown("));
    EXPECT_FALSE(hooks.contains("extern PanelStateWord"))
      << "the engine hooks hold no writable word";
    EXPECT_TRUE(hooks.contains("extern PanelStateView gPanelStateView"))
      << "the engine hooks hold the read-only view alone";
    EXPECT_FALSE(hooks.contains("gPanelStateWord"))
      << "no hook reaches the word itself";
    EXPECT_TRUE(hooks.contains("PanelState SetVisible("))
      << "the console's named writes answer their snapshots at the hooks too";
    EXPECT_TRUE(hooks.contains("measured::Sample(snapshot)"))
      << "Sync passes its one snapshot through the sampling";
    EXPECT_TRUE(hooks.contains("void Sample(PanelState snapshot);"));
    EXPECT_TRUE(panel.contains("SavePendingPlace(snapshot)"))
      << "the pending-place reconciliation reuses the sampling snapshot";
    EXPECT_TRUE(panel.contains("SavePendingPlace(Snapshot())"))
      << "Finish, with no entry snapshot of its own, takes a fresh one";
    EXPECT_TRUE(seam.contains("ClosedPanelMouse")) << "the closed mouse decision is the seam's";
    EXPECT_TRUE(hooks.contains("ClosedPanelMouse(message, gGestureOwner)"))
      << "the closed fast path is the seam's decision over the token alone";
    EXPECT_FALSE(hooks.contains("extern bool ren_PerformancePanel"))
      << "no exported plain shown flag stands beside the word";
    EXPECT_FALSE(hooks.contains("extern bool ren_PerformancePanelLarge"))
      << "no exported plain large flag stands beside the word";
    EXPECT_FALSE(hooks.contains("static_cast<void>(opened::Mouse"))
      << "a hidden release is not routed through the drawn hits";
    const std::string::size_type gestureAt = panel.find("void InvalidateGesture() noexcept");
    const std::string::size_type finishAt = panel.find("void Finish() noexcept");
    ASSERT_NE(gestureAt, std::string::npos);
    ASSERT_NE(finishAt, std::string::npos);
    const std::string gestures = panel.substr(gestureAt, finishAt - gestureAt);
    EXPECT_TRUE(gestures.contains("ApplyFocusLost(sPress, gGestureOwner)"))
      << "a focus reset cancels drag and validity through the seam";
    EXPECT_FALSE(gestures.contains("SavePlace")) << "closing, showing and focus reset write no place";
    const std::string::size_type setAt = panel.find("PanelState SetVisible(");
    ASSERT_NE(setAt, std::string::npos);
    const std::string wordChanges = panel.substr(setAt, finishAt - setAt);
    EXPECT_FALSE(wordChanges.contains("sHitsMutex"))
      << "the console flag callbacks and the shortcut never take the panel lock";
    EXPECT_TRUE(wordChanges.contains("ApplyToggleLarge(gPanelStateWord)"))
      << "Shift+F11 turns both bits on the word alone";
    const std::string::size_type finishEndAt = panel.find("\n  }", finishAt);
    ASSERT_NE(finishEndAt, std::string::npos);
    const std::string finish = panel.substr(finishAt, finishEndAt - finishAt);
    EXPECT_FALSE(finish.contains("void RequestDump("))
      << "the slice ends at Finish's outer closing line, not inside the next function";
    const std::string::size_type flushAt = finish.find("SavePendingPlace(Snapshot())");
    const std::string::size_type finalizedAt = finish.find("telemetry::FinishRecording();");
    ASSERT_NE(flushAt, std::string::npos);
    ASSERT_NE(finalizedAt, std::string::npos);
    EXPECT_LT(flushAt, finalizedAt)
      << "Finish flushes a pending dragged place before the recording is finished";
    EXPECT_TRUE(panel.contains("moved = sPress.ResetAll();")) << "a measurement reset keeps a dragged place";
  }

  /**
   * The words by which a file of the engine goes round the hooks; empty: it does not.
   */
  [[nodiscard]] std::string WayRound(
    const std::string& text
  )
  {
    for (const char* const words :
         {"render/PerformancePanel.h",
          "render/PerformanceReading.h",
          "render/PerformanceNetwork.h",
          "render/PerformancePlace.h",
          "render/PerformancePointer.h",
          "opened::",
          "measured::"}) {
      if (text.contains(words)) {
        return words;
      }
    }
    return {};
  }

  TEST(
    PerformanceHooks,
    TheEngineKnowsOnlyTheHooks
  )
  {
    EXPECT_NE(WayRound("#include \"moho/render/PerformancePanel.h\"\n"), "");
    EXPECT_NE(WayRound("moho::perfpanel::opened::Draw(batcher, 1, 1);"), "");
    EXPECT_NE(WayRound("moho::perfpanel::measured::Sample();"), "");
    EXPECT_EQ(WayRound("#include \"moho/render/PerformanceHooks.h\"\n"), "");

    int users = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(SCFA_SOURCE_DIR "/src")) {
      const std::filesystem::path& path = entry.path();
      const std::string ending = path.extension().string();
      if (
        (ending != ".cpp" && ending != ".h" && ending != ".hpp" && ending != ".mm") ||
        path.filename().string().starts_with("Performance")
      ) {
        continue;
      }
      std::ifstream file(path, std::ios::binary);
      const std::string text{std::istreambuf_iterator<char>(file), {}};
      EXPECT_EQ(WayRound(text), "") << path
                                    << " goes round src/moho/render/PerformanceHooks.h, which keeps a closed panel "
                                    << "from costing anything";
      users += text.contains("PerformanceHooks.h") ? 1 : 0;
    }
    EXPECT_GE(users, 3) << "the hooks are no longer found, so this test looks at nothing";
  }
} // namespace
