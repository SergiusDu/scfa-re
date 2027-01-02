// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

// Counters stand in for measurement and drawing; the mouse decisions are production's own seam
// (PerformancePointer.h), driven directly. The engine's files are read for a way round the hooks.

#include "moho/render/PerformanceHooks.h"
#include "moho/render/PerformancePanelPlace.h"

#include <filesystem>
#include <fstream>
#include <cstdint>
#include <iterator>
#include <mutex>
#include <string>
#include <vector>

#include "../CppText.h"

#include <gtest/gtest.h>

namespace
{
  int gCalls = 0;
  int gDraws = 0;
  bool gRequested = false;
  int gClicks = 0;
  int gPlaceSaves = 0;
  int gPlaceForgets = 0;
  bool gStoreWroteUnderLock = false;
  bool gStoreReadUnderLock = false;
  std::uint64_t gLayoutGeneration = 0;

  using namespace moho::perfpanel;

  // The panel as last drawn, in each case: one tab hit at (10, 10), the grip at (20, 20). The decisions
  // over these hits are production's (PerformancePointer.h); this harness only stands where the panel's
  // lock, drawn hits and preference writes stand, and applies what the seam answers.
  constexpr Corner kDrawnCorner{1490.0f, 8.0f};
  constexpr Size kDrawnPanel{520.0f, 400.0f};
  constexpr Size kDrawnScreen{1920.0f, 1080.0f};
  PanelPointer gPress;
  PanelStateWord gPanelStateWord;

  /**
   * The lock this harness offers the seam operations in place of the panel's lock. It counts its own
   * holding, so the store below can say whether a read or a write of the place ran under it: no store
   * write of the panel may wait for a file under that lock.
   */
  struct CountingMutex
  {
    std::mutex mutex;
    int held = 0;
  };

  class CountingGuard
  {
  public:
    explicit CountingGuard(
      CountingMutex& counting
    )
      : mCounting(counting)
      , mLock(counting.mutex)
    {
      ++mCounting.held;
    }

    ~CountingGuard()
    {
      --mCounting.held;
    }

    CountingGuard(const CountingGuard&) = delete;
    CountingGuard& operator=(const CountingGuard&) = delete;

  private:
    CountingMutex& mCounting;
    std::unique_lock<std::mutex> mLock;
  };

  CountingMutex gCountingMutex;

  CountingGuard LockCountingMutex(
    CountingMutex& mutex
  )
  {
    return CountingGuard(mutex);
  }

  /**
   * The counting store the harness offers the place owner: production's writes (a dragged place saved, a
   * pending place saved, a measurement reset's place, a forgotten place) land here through the seam
   * operations and the real owner, so the counters count the owner's writes over this harness's store, and
   * each read and write records whether the harness's lock stood held at it.
   */
  class CountingPlaceStore final : public PlaceStore
  {
  public:
    [[nodiscard]] std::optional<Place> Read() override
    {
      gStoreReadUnderLock = gStoreReadUnderLock || gCountingMutex.held > 0;
      return std::nullopt;
    }

    void Keep(
      const std::optional<Place> place
    ) override
    {
      gStoreWroteUnderLock = gStoreWroteUnderLock || gCountingMutex.held > 0;
      if (place) {
        ++gPlaceSaves;
      } else {
        ++gPlaceForgets;
      }
    }
  };
  CountingPlaceStore gPlaceStore;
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
   * Applies one seam outcome as PerformancePanel.cpp applies it after its lock: the place part is the one
   * production operation (ApplyMousePlaceOutcome in PerformancePointer.h) over this harness's lock and
   * store, a clicked tab fires here, and the cross and the arrow turn the word by the one swap against the
   * snapshot this release read.
   */
  void ApplyOutcome(
    const MouseOutcome& outcome,
    const PanelState snapshot
  )
  {
    ApplyMousePlaceOutcome(
      outcome, gPress, gGestureOwner, snapshot, gLayoutGeneration, gPlaceStore, gCountingMutex, LockCountingMutex
    );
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
    // Production's deferred owner itself (SavePendingPlace in PerformancePointer.h), over this harness's
    // lock and store: embody the snapshot, take the pending place under the lock, write it once outside.
    static_cast<void>(
      SavePendingPlace(gPress, gGestureOwner, snapshot, gPlaceStore, gCountingMutex, LockCountingMutex)
    );
    if (!snapshot.shown && !gRequested) {
      static_cast<void>(gPress.SavePlace(gPlaceStore, gPress.ResetAll())); // as production's measurement reset
    }
  }

  // Production's measured reset itself (ApplyClaimedPlaceReset in PerformancePointer.h), over this
  // harness's counting lock, its layout generation counter and its store: the claim, the press ending
  // under the lock and the forget outside it are the production operation's, not this harness's copy.
  void measured::ResetPlace(
    const PanelState snapshot
  )
  {
    if (
      ApplyClaimedPlaceReset(
        gPress, gGestureOwner, snapshot, gLayoutGeneration, gPlaceStore, gCountingMutex, LockCountingMutex
      )
    ) {
      ++gCalls;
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
    ApplyPlaceReset(snapshot); // as production: an asked reset first, before any hit is decided here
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
    {
      bool needsRead = false;
      std::uint64_t placeGeneration = 0;
      {
        const CountingGuard guard(gCountingMutex);
        static_cast<void>(gPress.Reconcile(snapshot, gGestureOwner));
        needsRead = gPress.PlaceNeedsRead();
        placeGeneration = gPress.PlaceGeneration();
      }
      if (needsRead) {
        // As production's first draw: the store read stands outside the lock, adopted under it only
        // where the generation still stands. The counting store records a read under the lock.
        const std::optional<Place> read = gPlaceStore.Read();
        const CountingGuard guard(gCountingMutex);
        static_cast<void>(gPress.AdoptPlace(read, placeGeneration));
      }
    }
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
    gPlaceForgets = 0;
    gStoreWroteUnderLock = false;
    gStoreReadUnderLock = false;
    gLayoutGeneration = 0;
    EXPECT_EQ(gCountingMutex.held, 0) << "the previous case left the counting lock held";
    static_cast<void>(gPlaceResetAsked.exchange(false, std::memory_order_acq_rel));
    static_cast<void>(gGestureOwner.Release());
    // The press stands fresh by assignment, as at base: reconciled revision, unread store and hits all
    // start over, so no case can pass on a previous case's standing. No write is counted for it.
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
    // Every text below is read with its comments blanked out, positions kept: a commented-out call
    // satisfies no check here, so planting a fault as a comment turns the same checks red as deleting it.
    const auto read = [](const char* path) {
      std::ifstream file(path, std::ios::binary);
      std::string text{std::istreambuf_iterator<char>(file), {}};
      cpp_text::Reader pieces(text);
      while (const std::optional<cpp_text::Piece> piece = pieces.Next()) {
        if (piece->kind == cpp_text::Kind::Comment) {
          const std::string::size_type at = static_cast<std::string::size_type>(piece->whole.data() - text.data());
          text.replace(at, piece->whole.size(), piece->whole.size(), ' ');
        }
      }
      return text;
    };
    // One production call read as its named tokens: the callee, then '(' and each named argument
    // with only whitespace between them. Pinned clang-format wraps both calls this test names
    // across lines (PerformancePanel.cpp:1667,1714), so requiring '(' and the first argument
    // together reports a standing call as lost. The file's whitespace is never erased: a wrong,
    // omitted or glued argument still matches nothing. These texts arrive comment-blanked by
    // `read` above, so a commented-out call stands here as blank, exactly as a deleted one does.
    const auto callBeginsWith = [](const std::string& text, const std::vector<std::string>& tokens) {
      const auto isSpace = [](const char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
      };
      const auto isIdentifier = [](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
      };
      for (std::string::size_type at = text.find(tokens.front()); at != std::string::npos;
           at = text.find(tokens.front(), at + 1)) {
        if (at > 0 && isIdentifier(text[at - 1])) {
          continue;
        }
        std::string::size_type pos = at;
        bool matches = true;
        for (const std::string& token : tokens) {
          while (pos < text.size() && isSpace(text[pos])) {
            ++pos;
          }
          if (text.compare(pos, token.size(), token) != 0) {
            matches = false;
            break;
          }
          pos += token.size();
          if (isIdentifier(token.front()) && pos < text.size() && isIdentifier(text[pos])) {
            matches = false;
            break;
          }
        }
        if (matches) {
          return true;
        }
      }
      return false;
    };
    const std::vector<std::string> claimedResetCall{
      "ApplyClaimedPlaceReset", "(", "sPress", ",", "gGestureOwner", ",", "snapshot", ","
    };
    const std::vector<std::string> mouseOutcomeCall{"ApplyMousePlaceOutcome", "(", "outcome", ",", "sPress", ","};
    // This control stands against itself first, as the place-writing spellings below do: the one
    // line and the wrapped spelling of each call answer, and a wrong, omitted, glued or absent
    // argument refuses.
    EXPECT_TRUE(callBeginsWith("ApplyClaimedPlaceReset(sPress, gGestureOwner, snapshot, x)", claimedResetCall))
      << "the one-line spelling of the measured reset is the call this test names";
    EXPECT_TRUE(
      callBeginsWith("ApplyClaimedPlaceReset(\n      sPress, gGestureOwner, snapshot, x\n    )", claimedResetCall)
    ) << "the wrapped spelling of the measured reset is the same call";
    EXPECT_FALSE(callBeginsWith("ApplyClaimedPlaceReset(sPress, gGestureOwner, other, x)", claimedResetCall))
      << "a wrong third argument is not the measured reset";
    EXPECT_FALSE(callBeginsWith("ApplyClaimedPlaceReset(sPress, gGestureOwner)", claimedResetCall))
      << "an omitted snapshot argument is not the measured reset";
    EXPECT_FALSE(callBeginsWith("ApplyClaimedPlaceReset(sPress2, gGestureOwner, snapshot, x)", claimedResetCall))
      << "a glued first argument is not the press this call names";
    EXPECT_TRUE(callBeginsWith("ApplyMousePlaceOutcome(outcome, sPress, x)", mouseOutcomeCall))
      << "the one-line spelling of the mouse outcome is the call this test names";
    EXPECT_TRUE(callBeginsWith("ApplyMousePlaceOutcome(\n      outcome, sPress, x\n    )", mouseOutcomeCall))
      << "the wrapped spelling of the mouse outcome is the same call";
    EXPECT_FALSE(callBeginsWith("ApplyMousePlaceOutcome(other, sPress, x)", mouseOutcomeCall))
      << "a wrong first argument is not the mouse outcome";
    EXPECT_FALSE(callBeginsWith("ApplyMousePlaceOutcome(outcome)", mouseOutcomeCall))
      << "an omitted press argument is not the mouse outcome";
    EXPECT_FALSE(callBeginsWith("void measured::ResetPlace() {}", claimedResetCall))
      << "no call stands where the reset body is empty";
    const std::string panel = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePanel.cpp");
    const std::string hooks = read(SCFA_SOURCE_DIR "/src/moho/render/PerformanceHooks.h");
    const std::string seam = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePointer.h");
    const std::string placeHeader = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePanelPlace.h");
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
    EXPECT_TRUE(panel.contains("SavePendingPlace(sPress, gGestureOwner, snapshot"))
      << "the frame sync saves a pending place through the seam operation, over the panel's lock and the real store";
    EXPECT_TRUE(seam.contains("pending = press.TakePendingPlace();"))
      << "the seam operation takes the pending snapshot under the caller's lock, as the deferred place owner";
    EXPECT_TRUE(seam.contains("return press.SavePlace(store, pending);"))
      << "and writes that snapshot through the owner outside the lock, refused where stale";
    EXPECT_FALSE(panel.contains("PlaceOwner()"))
      << "the panel reaches the place owner only named through the press, never handed the owner itself";
    for (const char* const lockSpelling :
         {"std::mutex", "std::recursive_mutex", "std::shared_mutex", "std::timed_mutex", "std::lock_guard", "mMutex"}) {
      EXPECT_FALSE(placeHeader.contains(lockSpelling))
        << lockSpelling << ": the owner holds no lock beside the panel lock";
      EXPECT_FALSE(seam.contains(lockSpelling)) << lockSpelling << ": the seam holds no lock beside the caller's";
    }
    const std::string::size_type mouseAt = panel.find("bool opened::Mouse(");
    ASSERT_NE(mouseAt, std::string::npos);
    const std::string::size_type resetInMouseAt = panel.find("ApplyPlaceReset(snapshot);", mouseAt);
    const std::string::size_type pressAt = panel.find("sPress.Mouse(", mouseAt);
    ASSERT_NE(resetInMouseAt, std::string::npos);
    ASSERT_NE(pressAt, std::string::npos);
    EXPECT_LT(resetInMouseAt, pressAt)
      << "a shown mouse message does an asked reset before any hit is decided there";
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
    EXPECT_TRUE(panel.contains("SavePendingPlace(sPress, gGestureOwner, snapshot"))
      << "the pending-place reconciliation reuses the sampling snapshot";
    EXPECT_TRUE(panel.contains("ApplyPlaceReset(snapshot)"))
      << "an asked reset reuses the one snapshot its entry was handed";
    EXPECT_TRUE(placeHeader.contains("gPlaceResetAsked.exchange(false, std::memory_order_acq_rel)"))
      << "the place owner claims the ask exactly once, exchange first";
    EXPECT_TRUE(seam.contains("PanelPlace::ClaimReset()"))
      << "the one operation claims the ask exactly once before it applies it";
    const std::string::size_type resetPlaceAt = panel.find("void measured::ResetPlace(");
    const std::string::size_type sampleAt = panel.find("void measured::Sample(", resetPlaceAt);
    ASSERT_NE(resetPlaceAt, std::string::npos);
    ASSERT_NE(sampleAt, std::string::npos);
    EXPECT_TRUE(callBeginsWith(panel.substr(resetPlaceAt, sampleAt - resetPlaceAt), claimedResetCall))
      << "the panel's measured reset is that operation over the panel's lock and generation";
    EXPECT_TRUE(seam.contains("PanelPlace::Forget(store);"))
      << "the operation forgets through the owner, over the store its caller offers";
    EXPECT_TRUE(panel.contains("PreferredPlaceStore()"))
      << "the panel offers the preferences adapter at every place write it makes";
    {
      // The one operation's own order, read in the seam where it stands: the press ends under the
      // caller's lock, the lock's block closes, and only then does the store forget. (The counting lock
      // and store in the cases below witness the same order at runtime.)
      const std::string::size_type resetAt = seam.find("void ApplyPlaceResetNow(");
      ASSERT_NE(resetAt, std::string::npos);
      const std::string::size_type pressEndsAt = seam.find("press.ResetPlace();", resetAt);
      const std::string::size_type generationAt = seam.find("++layoutGeneration;", resetAt);
      const std::string::size_type forgetAt = seam.find("PanelPlace::Forget(store);", resetAt);
      ASSERT_NE(pressEndsAt, std::string::npos);
      ASSERT_NE(generationAt, std::string::npos);
      ASSERT_NE(forgetAt, std::string::npos);
      EXPECT_LT(pressEndsAt, generationAt) << "the press ends before the layout generation moves on";
      EXPECT_LT(generationAt, forgetAt) << "the old press ends before the store forgets the place";
      EXPECT_TRUE(seam.substr(generationAt, forgetAt - generationAt).contains("}"))
        << "the forget stands after the lock's block closes, never under the lock";
      // The first draw's read: needs and generation are taken under the lock, the store is read outside
      // it, and the read is adopted under the lock again at the generation it was taken at, with the
      // layout generation read in that same lock.
      const std::string::size_type drawAt = panel.find("void opened::Draw(");
      ASSERT_NE(drawAt, std::string::npos);
      const std::string::size_type lockAt = panel.find("const std::lock_guard lock(sHitsMutex);", drawAt);
      const std::string::size_type needsAt = panel.find("PlaceNeedsRead()", drawAt);
      const std::string::size_type readAt = panel.find("PreferredPlaceStore().Read()", drawAt);
      const std::string::size_type adoptAt = panel.find("AdoptPlace(read, placeGeneration)", drawAt);
      const std::string::size_type drawnGenerationAt = panel.find("generation = sLayoutGeneration;", adoptAt);
      ASSERT_NE(lockAt, std::string::npos);
      ASSERT_NE(needsAt, std::string::npos);
      ASSERT_NE(readAt, std::string::npos);
      ASSERT_NE(adoptAt, std::string::npos);
      ASSERT_NE(drawnGenerationAt, std::string::npos);
      EXPECT_LT(lockAt, needsAt) << "whether a read is owed is taken under the panel lock";
      EXPECT_LT(needsAt, readAt) << "the store read itself stands outside that lock";
      EXPECT_LT(readAt, adoptAt) << "the read is adopted only after it was taken";
      EXPECT_LT(adoptAt, drawnGenerationAt)
        << "the drawn place and its generation are settled in the adopting lock, from the one snapshot";
    }
    const std::string::size_type heldByLimitAt = panel.find("void measured::HeldByLimit", mouseAt);
    ASSERT_NE(heldByLimitAt, std::string::npos);
    EXPECT_TRUE(callBeginsWith(panel.substr(mouseAt, heldByLimitAt - mouseAt), mouseOutcomeCall))
      << "a shown mouse message applies its place outcome through the one operation, with the real store";
    EXPECT_TRUE(seam.contains("press.SavePlace(store, *outcome.savePlaceNow)"))
      << "a valid let-go saves through that operation, with the real store";
    EXPECT_TRUE(panel.contains("SavePlace(PreferredPlaceStore(), moved)"))
      << "a measurement reset saves through the owner, with the real store";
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
    // Every spelling of writing the place, refused in the same slice: a focus reset that saves, forgets
    // or keeps through any of them is this check's fault case, each plant named here against itself.
    const std::vector<const char*> placeWrites{
      "PreferredPlaceStore",
      ".Save(",
      ".Forget(",
      ".Keep(",
      "SavePendingPlace(",
      "SavePlace(",
      "ApplyPlaceResetNow(",
      "ApplyClaimedPlaceReset(",
      "ApplyMousePlaceOutcome("
    };
    const auto writesThePlace = [&placeWrites](const std::string& slice) {
      for (const char* const spelling : placeWrites) {
        if (slice.contains(spelling)) {
          return true;
        }
      }
      return false;
    };
    for (const char* const spelling : placeWrites) {
      EXPECT_TRUE(writesThePlace(std::string("x ") + spelling + " y"))
        << spelling << " must be refused in the slice below";
    }
    EXPECT_FALSE(writesThePlace(gestures)) << "closing, showing and focus reset write no place, in any spelling";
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
    const std::string::size_type resetAt = finish.find("ApplyPlaceReset(snapshot);");
    const std::string::size_type flushAt = finish.find("SavePendingPlace(sPress, gGestureOwner, snapshot");
    const std::string::size_type finalizedAt = finish.find("telemetry::FinishRecording();");
    ASSERT_NE(resetAt, std::string::npos);
    ASSERT_NE(flushAt, std::string::npos);
    ASSERT_NE(finalizedAt, std::string::npos);
    EXPECT_TRUE(finish.contains("const PanelState snapshot = Snapshot();"))
      << "Finish, with no entry snapshot of its own, takes a fresh one and passes it to both";
    EXPECT_LT(resetAt, flushAt) << "Finish does an asked reset before the pending place is saved";
    EXPECT_LT(flushAt, finalizedAt)
      << "Finish flushes a pending dragged place before the recording is finished";
    EXPECT_TRUE(panel.contains("moved = sPress.ResetAll();")) << "a measurement reset keeps a dragged place";
  }

  TEST(
    PerformanceHooks,
    ArmedRecordingBindsOnlyRealPlayingAndEarlyStopEndsItEmpty
  )
  {
    // Every text below is read with its comments blanked out, positions kept, as in the test above.
    const auto read = [](const char* path) {
      std::ifstream file(path, std::ios::binary);
      std::string text{std::istreambuf_iterator<char>(file), {}};
      cpp_text::Reader pieces(text);
      while (const std::optional<cpp_text::Piece> piece = pieces.Next()) {
        if (piece->kind == cpp_text::Kind::Comment) {
          const std::string::size_type at = static_cast<std::string::size_type>(piece->whole.data() - text.data());
          text.replace(at, piece->whole.size(), piece->whole.size(), ' ');
        }
      }
      return text;
    };
    const auto region = [](const std::string& text, const char* begin, const char* end) {
      const std::string::size_type at = text.find(begin);
      EXPECT_NE(at, std::string::npos) << begin << " stands in the text this test reads";
      const std::string::size_type past = at == std::string::npos ? at : text.find(end, at);
      EXPECT_NE(past, std::string::npos) << end << " stands after " << begin;
      return at == std::string::npos || past == std::string::npos ? std::string{} : text.substr(at, past - at);
    };

    const std::string session = read(SCFA_SOURCE_DIR "/src/moho/telemetry/adapters/session/RecordingSession.cpp");
    const std::string panel = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePanel.cpp");
    const std::string frame = read(SCFA_SOURCE_DIR "/src/moho/app/WSupComFrame.cpp");
    const std::string core = read(SCFA_SOURCE_DIR "/src/moho/sim/CWldSessionCore.cpp");
    const std::string control = read(SCFA_SOURCE_DIR "/src/moho/sim/WldSessionControl.cpp");
    const std::string versionFacts = read(SCFA_SOURCE_DIR "/src/moho/sim/FafGameVersion.cpp");

    // The one bind site: a real Playing session, never the menu backdrop, never once stop is latched. The
    // replaced-session close still stands first, and the absent replay reference is settled at bind
    // (assigned from RecordedReplay, which answers nullopt) without holding it. Options that never settled
    // bind as a settled absence: the scenario is assigned once when the session is made, so waiting for
    // them would wait for ever, and its classification is retained by the world owner on the session at
    // that making, read here as a field — never repeated per bind attempt, never cached by address in
    // this adapter. A replay binds by its role, its header's menu flag or not.
    const std::string update = region(session, "void UpdateRecording(", "bool HasRecording()");
    const std::string::size_type bindAt = update.find("sRecordedSession = session;");
    ASSERT_NE(bindAt, std::string::npos);
    EXPECT_TRUE(session.contains("session->mScenarioMatch != EWldSessionMatch::MenuBattle"))
      << "every Playing session but the menu backdrop may bind, by the classification the world owner retained";
    EXPECT_TRUE(session.contains("session->IsReplay")) << "a playable replay binds by its role, menu flag or not";
    EXPECT_FALSE(session.contains("sClassifiedSession"))
      << "no classification is cached by a session address in this adapter";
    EXPECT_FALSE(session.contains("EWldSessionMatch::RealMatch")) << "no settled-options gate holds the bind";
    EXPECT_LT(update.find("SessionMayBind(session)"), bindAt) << "eligibility stands before the bind it guards";
    std::size_t classifyReads = 0;
    for (std::size_t at = session.find("ClassifySessionScenario("); at != std::string::npos;
         at = session.find("ClassifySessionScenario(", at + 1)) {
      ++classifyReads;
    }
    EXPECT_EQ(classifyReads, 0U)
      << "the adapter classifies nothing: the session's retained kind is read, so eligibility never repeats a Lua read";
    EXPECT_TRUE(core.contains("mScenarioMatch = ClassifySessionScenario(mScenarioInfo);"))
      << "the world owner classifies once, when the session takes its scenario";
    EXPECT_LT(core.find("mScenarioInfo = parsedScenario;"), core.find("mScenarioMatch = ClassifySessionScenario("))
      << "the retained kind is classified from the scenario the session itself parsed";
    EXPECT_FALSE(session.contains("SCFA_GetSessionVersionFacts("))
      << "no record action reads the process-global version facts; the session's own facts arrive by value";
    EXPECT_FALSE(session.contains("SCFA_SessionVersionFactsFor("))
      << "no helper stands between the recorder and the session's own facts";
    EXPECT_TRUE(update.contains("sRecordedVersionFacts = session->mVersionFacts;"))
      << "the bind copies this very session's own facts, once, by value";
    EXPECT_LT(bindAt, update.find("session->mVersionFacts"))
      << "the session stands before its own facts are copied";
    EXPECT_TRUE(core.contains("mVersionFacts = sessionInfo.mVersionFacts;"))
      << "the session constructor copies its setup's facts by value, so they freeze at acceptance and die with the session";
    EXPECT_TRUE(control.contains("sessionInfo->mVersionFacts = SCFA_BeginSession(*sessionInfo)"))
      << "each begin stamps its facts on its own start's setup, early and ordinary alike";
    EXPECT_TRUE(control.contains("sessionInfo->mVersionFacts = SCFA_GetSessionVersionFacts();"))
      << "beside an embedded player the window owner stamps the accepted facts its in-process "
         "player's begin selected, by value at creation — the one transfer path, never a telemetry re-read";
    EXPECT_FALSE(control.contains("SCFA_AssignSessionVersionFacts"))
      << "no process-wide binding is assigned for the accepted session; its setup carries the facts";
    EXPECT_FALSE(control.contains("SCFA_ClearSessionVersionFacts"))
      << "no teardown clear stands beside the session: its facts go with it as members";
    EXPECT_FALSE(control.contains("sEarlySim.versionFacts"))
      << "an early begin stamps the pending setup a load given up drops, never a side carrier";
    EXPECT_FALSE(versionFacts.contains("sAcceptedSession"))
      << "no process-wide accepted-session cache stands beside the session that owns its facts";
    EXPECT_FALSE(versionFacts.contains("sAcceptedFacts"))
      << "no process-wide accepted-facts cache stands beside the session that owns its facts";
    const std::string start = region(session, "void StartRecording(", "void ReportRecording(");
    EXPECT_TRUE(start.contains("RecordingMountedOutcome::NotReadYet"))
      << "a header begun with no eligible match held says NotReadYet";
    EXPECT_TRUE(start.contains("SessionMayBind(session)"))
      << "the header takes an observation only from an eligible match";
    EXPECT_TRUE(start.contains("session->mVersionFacts"))
      << "the header's observation is the owned facts of the match at the start, read nowhere else";
    EXPECT_TRUE(update.contains("!sStopRecordingAfterSample")) << "a latched stop refuses the bind";
    EXPECT_TRUE(update.contains("!sRecordedSession && sStopRecordingAfterSample"))
      << "a stop pressed while armed-unbound ends the file in the update, empty";
    EXPECT_LT(update.find("sRecordedSession != session"), bindAt)
      << "a different session still closes the bound recording first";
    EXPECT_LT(bindAt, update.find("sRecordedReplay = RecordedReplay();"))
      << "the replay reference is fixed at bind, absent reference included";

    // Stop is one command, latched before the bind attempt of the same request — and no command
    // updates the session itself: Stop, Status and CopyPath only latch or report, so none of them
    // can close a bound cut before the last-sample owner (the app pass, the teardown entry, or
    // exit) has run. The Start case alone updates, to bind at once.
    const std::string request = region(session, "void RequestRecordingAction(", "void UpdateRecording(");
    EXPECT_TRUE(request.contains("action == RecordingAction::Stop && RecordingAcceptsSamples()"));
    EXPECT_LT(request.find("sStopRecordingAfterSample = true;"), request.find("UpdateRecording(session,"))
      << "the stop latch stands before the first update of its own request";
    const std::string::size_type stopCase = request.find("case RecordingAction::Stop:");
    ASSERT_NE(stopCase, std::string::npos);
    EXPECT_EQ(request.find("UpdateRecording(", stopCase), std::string::npos)
      << "Stop, CopyPath and Status update nothing: Stop before the app pass cannot close the "
         "recording ahead of its final sample, and asking changes no state";
    EXPECT_TRUE(request.contains("Could not copy the path"))
      << "a failed copy is told in the panel's status detail, not only in the log";
    EXPECT_TRUE(request.contains("sStopRecordingAfterSample ? \"stopping \""))
      << "status during a latched stop says stopping, though the writer still accepts the final";

    // The owner itself refuses every offer from any session but the bound one, before its schedule,
    // latch or writer move, and a consumed offer keeps the moment its decision was planned with.
    const std::string submit = region(session, "void SubmitRecordingSample(", "void FinishRecording()");
    const std::string::size_type refusedAt = submit.find("session != sRecordedSession");
    ASSERT_NE(refusedAt, std::string::npos) << "a foreign or absent source is refused";
    EXPECT_LT(refusedAt, submit.find("CompleteAttempt(decision)"))
      << "the refusal stands before the schedule moves";
    EXPECT_LT(refusedAt, submit.find("sRecording->Stop()")) << "an unrelated final offer stops nothing";
    EXPECT_TRUE(submit.contains("const bool bound = RecordingAcceptsSamples();"))
      << "no sample is taken before acceptance, whichever matching caller offers";
    EXPECT_TRUE(submit.contains("sFinalOfferPreserved = false;"))
      << "the final submit clears the preserved mark that held the replaced-session close";
    EXPECT_TRUE(session.contains("void PreserveFinalOffer("))
      << "the panel that preserves the outgoing final marks it in the adapter";
    EXPECT_FALSE(submit.contains("Clock::now()"))
      << "the persisted elapsed counts from the decision's moment, never a second reading";
    EXPECT_TRUE(submit.contains("decision.moment - sRecordingStartedNanoseconds"))
      << "the persisted elapsed is counted from the same integer reading that planned the sample";
    EXPECT_TRUE(submit.contains("WireSelectedBy(sRecordedVersionFacts.selectedBy)"))
      << "samples carry the selected-by retained at the bind, never a re-read";
    EXPECT_TRUE(submit.contains("sRecordedVersionFacts.mounted.outcome"))
      << "samples carry the mounted outcome retained at the bind, fallback apart from any read value";
    EXPECT_FALSE(submit.contains("mVersionFacts"))
      << "no sample re-reads the session's facts; the bind's copy stands through a seek";
    EXPECT_FALSE(session.contains("SCFA_GetSessionGameVersion(")) << "the adapter reads no session version itself";
    EXPECT_FALSE(session.contains("SCFA_GetGameDataVersion("))
      << "the adapter reads no mounted version itself; its header copy is the retained fact";
    EXPECT_TRUE(update.contains("Restart(now ? *now : RecordingNowNanoseconds())"))
      << "the bind counts the pass reading its caller passed, shared with the plan of that pass";

    // The adapter reads the steady clock in exactly one place, so bind, plan, completion and the
    // persisted elapsed of a sample cannot disagree by a second observation.
    std::size_t adapterClockReads = 0;
    for (std::size_t at = session.find("Clock::now()"); at != std::string::npos;
         at = session.find("Clock::now()", at + 1)) {
      ++adapterClockReads;
    }
    EXPECT_EQ(adapterClockReads, 1U) << "one steady-clock reading place in the session adapter";

    // The app pass owns the bind, the due offers and the finals — the matched bound session alone —
    // and program exit invents no final sample for an armed file that never bound. Paint keeps the
    // history, the drawing and the dump, and offers nothing.
    const std::string drive = region(panel, "void DriveRecordingSession()", "void Finish() noexcept");
    EXPECT_TRUE(drive.contains("telemetry::RecordsSession(playing)"))
      << "the due and final offers reach only the bound Playing session";
    EXPECT_TRUE(drive.contains("telemetry::RecordingIsFinal(playing)"))
      << "the latched Stop and game-over decide the final in the app pass";
    EXPECT_TRUE(drive.contains("telemetry::PlanRecordingSample(now, false)"))
      << "the due decision of the pass counts the pass's one reading";
    EXPECT_TRUE(drive.contains("TakeFinalRecordingSample(playing, now)"))
      << "Stop and game-over save in the same app pass that decides them, paint or not";
    EXPECT_TRUE(drive.contains("PreserveFinalRecordingSample(active, now)"))
      << "a bound session the world left keeps its final whole for the submit after the drain";
    EXPECT_TRUE(drive.contains("telemetry::UpdateRecording(playing, now)"))
      << "the bind counts the same pass reading as the offers of the pass";
    std::size_t driveClockReads = 0;
    for (std::size_t at = drive.find("RecordingNowNanoseconds()"); at != std::string::npos;
         at = drive.find("RecordingNowNanoseconds()", at + 1)) {
      ++driveClockReads;
    }
    EXPECT_EQ(driveClockReads, 1U) << "one recorder reading per app pass, taken only while a recording exists";
    const std::string sample = region(panel, "void measured::Sample(", "void opened::Draw(");
    EXPECT_FALSE(sample.contains("SubmitRecordingSample(")) << "paint offers no recorder sample";
    EXPECT_FALSE(sample.contains("PlanRecordingSample(")) << "paint plans no recorder sample";
    EXPECT_FALSE(sample.contains("RecordingNowNanoseconds()")) << "paint reads no recorder clock";
    EXPECT_FALSE(sample.contains("UpdateRecording("))
      << "paint does not own the session update; the app pass drives it";
    EXPECT_TRUE(sample.contains("!telemetry::RecordsSession(session)"))
      << "while hidden, only a bound recording keeps measuring; armed and draining start no metric work";
    const std::string detach =
      region(panel, "void DetachFromSessionListenerLane(", "void RegisterPanelSessionListener()");
    EXPECT_TRUE(detach.contains("SubmitPreservedFinal(session, true)"))
      << "the teardown callback submits the preserved final after the drain";
    EXPECT_TRUE(detach.contains("TakeFinalRecordingSample(session, telemetry::RecordingNowNanoseconds(), true, false)"))
      << "a prompt teardown with nothing preserved collects its final there, outgoing, with no "
         "network observation arranged on the shut-down driver";
    EXPECT_TRUE(control.contains("DoTeardownCallbacks(WLD_GetOnTeardownCallbacks())"))
      << "the world teardown entry that dispatches the listener after its drain stands";
    const std::string app = read(SCFA_SOURCE_DIR "/src/moho/app/CScApp.cpp");
    EXPECT_TRUE(app.contains("perfpanel::DriveRecordingSession()"))
      << "the main loop drives the recorder after the world frame";
    EXPECT_TRUE(panel.contains("void DriveRecordingSession()")) << "the panel entry the app pass calls";
    EXPECT_LT(app.find("perfpanel::DriveRecordingSession()"), app.find("device->Refresh()"))
      << "the drive stands before the minimized skip that takes the paint away";
    const std::string finish = region(panel, "void Finish() noexcept", "void RequestDump(");
    EXPECT_TRUE(finish.contains("telemetry::RecordsSession(active)"));
    EXPECT_TRUE(finish.contains("SubmitPreservedFinal(active, false)"))
      << "exit submits the preserved outgoing final instead of collecting a second one";
    EXPECT_TRUE(finish.contains("TakeFinalRecordingSample(active, telemetry::RecordingNowNanoseconds())"));
    EXPECT_FALSE(finish.contains("PlayingSession()")) << "exit takes no fallback sample from an unbound session";
    EXPECT_TRUE(session.contains("SetRecordingStatus(\"Waiting for a match\")"))
      << "armed but unbound says it waits, not that it records";
    EXPECT_TRUE(session.contains("SetRecordingStatus(\"Recording\")"))
      << "the bind itself takes the recording status";
    EXPECT_TRUE(session.contains("SetRecordingStatus(\"Saved with no match\")"))
      << "a file that ends with no match bound is named, not a plain save";

    // One passive classification, shared with the quit question: the core reads the option, the frame and
    // the recorder ask it, and neither holds a second reader. The launch-text site before a session exists
    // is a different input and stays.
    EXPECT_TRUE(core.contains("\"ScfaMenuBattle\"")) << "the session core is the one live reader";
    EXPECT_TRUE(frame.contains(
      "ClassifySessionScenario(session->GetScenarioInfo()) != moho::EWldSessionMatch::MenuBattle"))
      << "the quit question asks the shared classification";
    EXPECT_FALSE(frame.contains("\"ScfaMenuBattle\""));
    EXPECT_FALSE(panel.contains("ScfaMenuBattle"));
    EXPECT_FALSE(session.contains("ScfaMenuBattle"));
    EXPECT_TRUE(control.contains("SCFA_LaunchOptionOn")) << "the pre-session launch-text predicate stays";
  }

  /**
   * The cut itself: one owner captures the reading and its position together at the pre-drain
   * source, and the sink after the drain files the captured tick and segment, never a re-read.
   * The positions are the world's applied facts — the tick the beats had applied, the epoch the
   * applied jumps reached, the generation of the sim behind them — so a seek asked for but not
   * applied, a failed restart, and a client pass in between all file under the showing sim, and
   * the post-drain facts stand apart as the closing observation. Behavior of the applied
   * transitions themselves is driven in NetRobustnessTests; that these calls stand at the
   * boundaries named in the contract is this guard's whole claim, and a real match's ticks
   * remain the hosted packet's to show.
   */
  TEST(
    PerformanceHooks,
    RecordingCutCapturesItsPositionBeforeTheDrain
  )
  {
    const auto read = [](const char* path) {
      std::ifstream file(path, std::ios::binary);
      std::string text{std::istreambuf_iterator<char>(file), {}};
      cpp_text::Reader pieces(text);
      while (const std::optional<cpp_text::Piece> piece = pieces.Next()) {
        if (piece->kind == cpp_text::Kind::Comment) {
          const std::string::size_type at = static_cast<std::string::size_type>(piece->whole.data() - text.data());
          text.replace(at, piece->whole.size(), piece->whole.size(), ' ');
        }
      }
      return text;
    };
    const auto region = [](const std::string& text, const char* begin, const char* end) {
      const std::string::size_type at = text.find(begin);
      EXPECT_NE(at, std::string::npos) << begin << " stands in the text this test reads";
      const std::string::size_type past = at == std::string::npos ? at : text.find(end, at);
      EXPECT_NE(past, std::string::npos) << end << " stands after " << begin;
      return at == std::string::npos || past == std::string::npos ? std::string{} : text.substr(at, past - at);
    };
    const auto countOf = [](const std::string& text, const char* what) {
      std::size_t count = 0;
      for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1)) {
        ++count;
      }
      return count;
    };

    const std::string session = read(SCFA_SOURCE_DIR "/src/moho/telemetry/adapters/session/RecordingSession.cpp");
    const std::string panel = read(SCFA_SOURCE_DIR "/src/moho/render/PerformancePanel.cpp");
    const std::string control = read(SCFA_SOURCE_DIR "/src/moho/sim/WldSessionControl.cpp");
    const std::string timeline = read(SCFA_SOURCE_DIR "/src/moho/sim/ReplayTimeline.cpp");
    const std::string listener = read(SCFA_SOURCE_DIR "/src/moho/sim/ISessionListener.h");
    const std::string app = read(SCFA_SOURCE_DIR "/src/moho/app/CScApp.cpp");

    // Capture is the one live read, in the adapter that owns the bind: the session's applied tick
    // and the timeline's applied epoch and generation, outgoing only for a capture made after
    // the teardown reset. The captured submit builds its position from that capture alone.
    const std::string capture =
      region(session, "CapturedRecordingSample CaptureRecordingSample(", "void SubmitRecordingSample(");
    EXPECT_TRUE(capture.contains("session->mGameTick")) << "the captured tick is the session's applied tick";
    EXPECT_TRUE(capture.contains("REPLAY_SeekEpoch()")) << "the captured segment counts applied jumps";
    EXPECT_TRUE(capture.contains("REPLAY_OutgoingSeekEpoch()"))
      << "only a capture taken after the reset reads the outgoing epoch";
    EXPECT_TRUE(capture.contains("REPLAY_SimGeneration()")) << "the captured generation is the applied sim's";
    const std::string captured =
      region(session, "void SubmitCapturedRecordingSample(", "void FinishRecording()");
    EXPECT_FALSE(captured.contains("mGameTick"))
      << "the deferred submit re-reads no tick: the capture taken before the drain stands";
    EXPECT_FALSE(captured.contains("REPLAY_SeekEpoch"))
      << "the deferred submit re-reads no epoch, requested or applied";
    EXPECT_FALSE(captured.contains("REPLAY_OutgoingSeekEpoch"))
      << "the deferred submit re-reads no outgoing epoch either";
    EXPECT_TRUE(captured.contains("capture.gameTick")) << "the filed tick is the captured one";
    EXPECT_TRUE(captured.contains("capture.replaySegment")) << "the filed segment is the captured one";
    EXPECT_TRUE(captured.contains("NoteClosingObservation(session, capture.presentSerial, outgoingReplay)"))
      << "the post-drain facts are noted apart, at the final submit, never over the capture";
    EXPECT_TRUE(session.contains("sClosingObservation = CaptureRecordingSample(session, presentSerial, outgoingReplay);"))
      << "the closing observation is captured at that submit, as its own fact";
    const std::string plain = region(session, "void SubmitRecordingSample(", "void SubmitCapturedRecordingSample(");
    EXPECT_TRUE(plain.contains("CaptureRecordingSample(session, presentSerial, outgoingReplay)"))
      << "an immediate submit captures in its own pass, moments after its collection, with no drain between";
    EXPECT_TRUE(plain.contains("SubmitCapturedRecordingSample(")) << "one submit path files every sample";

    // The panel keeps the capture with its reading: collected and captured together at the first
    // pre-drain sighting, submitted whole after the drain, collected nowhere twice.
    const std::string preserved = region(panel, "struct PreservedFinal", "std::optional<PreservedFinal> sPreservedFinal;");
    EXPECT_TRUE(preserved.contains("telemetry::CapturedRecordingSample captured;"))
      << "the preserved final carries its immutable position beside its reading";
    const std::string preserve =
      region(panel, "void PreserveFinalRecordingSample(", "bool SubmitPreservedFinal(");
    EXPECT_LT(preserve.find("CollectRecordingReading("), preserve.find("telemetry::CaptureRecordingSample("))
      << "the reading is collected, then its position captured, in the same pass";
    EXPECT_TRUE(preserve.contains("telemetry::PreserveFinalOffer(true);"))
      << "the adapter's replaced-session close waits behind the preserved capture";
    const std::string submitPreserved =
      region(panel, "bool SubmitPreservedFinal(", "class PanelSessionListener");
    EXPECT_TRUE(submitPreserved.contains("telemetry::SubmitCapturedRecordingSample("))
      << "the teardown submit files the captured final";
    EXPECT_FALSE(submitPreserved.contains("telemetry::CaptureRecordingSample("))
      << "the teardown submit captures nothing anew";

    // Collection arranges a current network observation in the app pass that collects, or the
    // reading's network stands absent with its cause — never a stale sample filed as current,
    // and never a frame invented for a pass that painted nothing.
    const std::string collect = region(panel, "void CollectRecordingReading(", "void TakeFinalRecordingSample(");
    EXPECT_LT(collect.find("SampleNet(nowSeconds)"), collect.find("RefreshReading(nowSeconds, true);"))
      << "a due network observation is taken before the reading is collected";
    EXPECT_TRUE(collect.contains("NetHistory::IsDue(sLastNet, nowSeconds)"))
      << "the observation is due-sampled on the history's own beat, shared with the paint pass";
    EXPECT_FALSE(collect.contains("History::kBeat")) << "no usage beat is fabricated here";
    const std::string drive = region(panel, "void DriveRecordingSession()", "void Finish() noexcept");
    EXPECT_TRUE(drive.contains("static_assert(History::kBeat == RecordingSampleSchedule::kTraceDrainSeconds);"))
      << "the shared beat stands again, now in the app pass that owns the due decision";

    // The world owner notifies before its drain: at teardown entry the session and driver still
    // stand and the epoch is unreset, so a prompt teardown captures its final there; the
    // existing post-drain detach then submits it. Signal order is unchanged otherwise.
    const std::string beforeDrainDecl = region(listener, "virtual void BeforeSessionTeardownDrain(", ")");
    EXPECT_TRUE(beforeDrainDecl.contains("CWldSession*"))
      << "the pre-drain notice is a lane of the existing listener, taking the session by its type";
    EXPECT_FALSE(beforeDrainDecl.contains("session"))
      << "the empty default names no unused parameter: the pinned Linux warnings stop the build on one";
    EXPECT_LT(control.find("DoTeardownCallbacksBeforeDrain(WLD_GetOnTeardownCallbacks())"),
              control.find("REPLAY_StartNext(NextReplay())"))
      << "the notice stands before the epoch reset and the drain";
    EXPECT_LT(control.find("REPLAY_StartNext(NextReplay())"),
              control.find("DoTeardownCallbacks(WLD_GetOnTeardownCallbacks())"))
      << "the post-drain detach still submits after the drain";
    const std::string beforeDrain =
      region(panel, "void BeforeSessionTeardownDrain(", "void DetachFromSessionListenerLane(");
    EXPECT_TRUE(beforeDrain.contains("PreserveFinalRecordingSample(session,"))
      << "the panel listener captures the bound session's final at that notice";

    // A record command captures an owed final before the adapter acts, so its own path can never
    // close the cut ahead of the last-sample owner.
    const std::string requestPanel = region(panel, "void RequestRecording(", "void InvalidateGesture()");
    EXPECT_LT(requestPanel.find("CaptureOwedFinalBeforeRecordingAction();"),
              requestPanel.find("telemetry::RequestRecordingAction("))
      << "the owed final is captured before any record command acts";
    const std::string owed = region(panel, "void CaptureOwedFinalBeforeRecordingAction()", "void RequestRecording(");
    EXPECT_TRUE(owed.contains("PlayingSession() != active")) << "only a bound session already left is owed";
    EXPECT_TRUE(owed.contains("PreserveFinalRecordingSample(active,")) << "the owed final is captured whole";

    // Normal exit requests its cut before teardown, through the same owner; the hard exit joins
    // nothing and requests nothing.
    EXPECT_LT(app.find("perfpanel::Finish();"), app.find("moho::WLD_Teardown();"))
      << "program exit finishes the recording before the world teardown drains";
    const std::string hardExit = region(app, "void EndWithoutTheRest()", "void EndWithoutTheLoad()");
    EXPECT_FALSE(hardExit.contains("perfpanel::Finish")) << "the hard exit joins no writer";
    EXPECT_FALSE(hardExit.contains("DriveRecordingSession")) << "the hard exit drives no pass";

    // The seek stamps at their application boundaries only: requested in SeekTo, applied by the
    // first forward beat and by the restart's held beats, abandoned by a failed restart and by a
    // forward jump that applied nothing. The requested counter is gone.
    EXPECT_FALSE(timeline.contains("sReplaySeekEpoch")) << "no requested epoch stands to be misread";
    const std::string seekTo = region(timeline, "void REPLAY_SeekTo(", "EReplaySeekKind REPLAY_SeekKind(");
    EXPECT_TRUE(seekTo.contains("sAppliedSeek.Request(loadsKeyframe);"))
      << "an accepted jump is requested, with its kind, when it is accepted";
    EXPECT_FALSE(seekTo.contains("ApplyRestart")) << "no stamp is applied at request time";
    EXPECT_FALSE(seekTo.contains("ApplyForwardBeat")) << "no forward stamp is applied at request time";
    EXPECT_TRUE(region(timeline, "void REPLAY_SimRestarted(", "STIMap* REPLAY_CloneStartMap()")
                  .contains("sAppliedSeek.ApplyRestart();"))
      << "a restart stamps when its held beats were applied";
    EXPECT_TRUE(region(timeline, "void REPLAY_AfterFastForwardFrame(", "void REPLAY_StartNext(")
                  .contains("sAppliedSeek.ApplyForwardBeat(beatsApplied > 0);"))
      << "a forward jump stamps at its first applied beat";
    EXPECT_TRUE(region(timeline, "void EndSeek()", "void RequestRestart(")
                  .contains("sAppliedSeek.AbandonForward();"))
      << "a forward jump that applied nothing is abandoned with the seek";
    EXPECT_TRUE(region(timeline, "fa::auto_ptr<SWldSessionInfo> REPLAY_CreateRestartSession()",
                       "void REPLAY_PrepareSession(")
                  .contains("sAppliedSeek.AbandonRestart();"))
      << "a restart that made no session abandons its jump";
    const std::string startNext = region(timeline, "void REPLAY_StartNext(", "void REPLAY_NoteHeldTick(");
    EXPECT_TRUE(startNext.contains("sOutgoingReplaySeekEpoch = sAppliedSeek.epoch;"))
      << "the outgoing epoch is the applied one";
    EXPECT_TRUE(startNext.contains("sAppliedSeek.Reset();")) << "the next replay starts unrequested";
    EXPECT_EQ(countOf(timeline, "sAppliedSeek.Request("), 1U) << "one request site, in SeekTo";
  }

  /**
   * A scripted reset asked for while the panel is hidden: the cancelled drag's pending place is
   * forgotten by the frame sync before it samples, never written stale, its old release still is the
   * panel's and fires nothing, and a fresh drag afterwards still saves its own place.
   */
  TEST(
    PerformanceHooks,
    AnAskedResetWhileHiddenDiscardsTheCancelledDragsPlace
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    ASSERT_TRUE(gPress.DragActive());
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->right, 1494.0f / 1920.0f);
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->top, 12.0f / 1080.0f);
    CancelGesture();
    EXPECT_FALSE(gPress.DragActive()) << "the focus loss cancels the drag";
    EXPECT_TRUE(gPress.HasPendingPlace()) << "the reached place stands pending for the deferred owner";
    EXPECT_EQ(gPlaceSaves, 0);
    EXPECT_EQ(gPlaceForgets, 0);

    ToggleLargePanel(); // hidden, on the word alone
    scfa::gal::gFrameCounters.on = true;
    gPlaceResetAsked.store(true, std::memory_order_release);
    gPlaceResetAsked.store(true, std::memory_order_release);
    EXPECT_TRUE(gPress.HasPendingPlace()) << "an ask alone applies nothing yet";
    EXPECT_EQ(gPlaceSaves, 0);
    EXPECT_EQ(gPlaceForgets, 0);

    Sync();
    EXPECT_EQ(gPlaceForgets, 1) << "the asked reset is applied once, before sampling";
    EXPECT_EQ(gPlaceSaves, 0) << "no stale dragged place is written";
    EXPECT_FALSE(gStoreWroteUnderLock) << "the forget ran outside the panel's lock";
    EXPECT_FALSE(gPlaceResetAsked.load(std::memory_order_relaxed));
    EXPECT_FALSE(gPress.CurrentPlace().has_value());
    EXPECT_FALSE(gPress.HasPendingPlace());
    EXPECT_FALSE(gPress.DragActive());
    EXPECT_FALSE(scfa::gal::gFrameCounters.on) << "the hidden sampling ran, after the reset";
    Sync();
    EXPECT_EQ(gPlaceForgets, 1);
    EXPECT_EQ(gPlaceSaves, 0);

    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "the old release stays the panel's";
    EXPECT_EQ(gClicks, 0) << "and fires nothing";
    EXPECT_EQ(gPlaceSaves, 0) << "closed input touches no place in the store";
    EXPECT_EQ(gPlaceForgets, 1);
    EXPECT_FALSE(gGestureOwner.Owns()) << "and ends the pairing";

    ToggleLargePanel();
    Draw(nullptr, 1920.0f, 1080.0f);
    EXPECT_FALSE(gPress.CurrentPlace().has_value()) << "reopening resurrects no dragged place";
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 28.0f, 28.0f));
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceSaves, 1) << "a fresh drag after the reset saves its own place";
    EXPECT_EQ(gPlaceForgets, 1);
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->right, 1498.0f / 1920.0f);
    EXPECT_FLOAT_EQ(gPress.CurrentPlace()->top, 16.0f / 1080.0f);
    Sync();
    EXPECT_EQ(gPlaceSaves, 1) << "and nothing writes it again";
    EXPECT_FALSE(gStoreReadUnderLock) << "the first draw read the store outside the panel's lock";
    EXPECT_FALSE(gStoreWroteUnderLock);
  }

  /**
   * A double click on the grip, as the command's own words promise: the dragged place and the pending
   * write the superseded drag left are forgotten at once, the press can do nothing more, and its
   * release is still the panel's.
   */
  TEST(
    PerformanceHooks,
    ADoubleClickOnTheGripResetsThePlace
  )
  {
    ResetHarness();
    OpenLargePanel();
    EXPECT_TRUE(OnMouse(kLeftButtonDown, 20.0f, 20.0f));
    static_cast<void>(OnMouse(kMouseMove, 24.0f, 24.0f));
    ASSERT_TRUE(gPress.DragActive());
    ASSERT_TRUE(gPress.CurrentPlace().has_value());
    EXPECT_TRUE(OnMouse(kLeftButtonDoubleClick, 20.0f, 20.0f));
    EXPECT_EQ(gPlaceForgets, 1) << "the double click forgets the place";
    EXPECT_FALSE(gStoreWroteUnderLock) << "the forget ran outside the panel's lock";
    EXPECT_EQ(gPlaceSaves, 0) << "and writes no dragged place";
    EXPECT_FALSE(gPress.CurrentPlace().has_value());
    EXPECT_FALSE(gPress.HasPendingPlace()) << "the pending write the superseded drag left is forgotten with it";
    EXPECT_FALSE(gPress.DragActive());
    EXPECT_FALSE(gPress.PressedTab().has_value());
    EXPECT_TRUE(gGestureOwner.Owns()) << "its release stays the panel's";
    EXPECT_FALSE(gGestureOwner.Valid()) << "but the press may do nothing more";

    EXPECT_FALSE(OnMouse(kMouseMove, 28.0f, 28.0f)) << "a move of the ended press is inert";
    EXPECT_FALSE(gPress.CurrentPlace().has_value());
    EXPECT_TRUE(OnMouse(kLeftButtonUp, 20.0f, 20.0f)) << "the matching release is consumed";
    EXPECT_EQ(gClicks, 0) << "and fires nothing";
    EXPECT_EQ(gPlaceSaves, 0);
    EXPECT_EQ(gPlaceForgets, 1);
    Sync();
    EXPECT_EQ(gPlaceSaves, 0) << "the frame sync writes nothing the reset forgot";
    EXPECT_EQ(gPlaceForgets, 1);
  }

  /**
   * The command of the console, asked for on another thread: the next frame does it once, with the panel closed too.
   */
  TEST(
    PerformanceHooks,
    AnAskedResetIsDoneByTheNextFrame
  )
  {
    ResetHarness();
    gPlaceResetAsked.store(true, std::memory_order_release);
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 1) << "the reset is the one call of that frame";
    EXPECT_EQ(gPlaceForgets, 1);
    EXPECT_FALSE(scfa::gal::gFrameCounters.on) << "nothing is measured for it";
    EXPECT_FALSE(Frame());
    EXPECT_EQ(gCalls, 1);
    EXPECT_EQ(gPlaceForgets, 1);
  }

  /**
   * How many saves of the preferences in `text` come without a pending reset of the panel's place right before them.
   */
  [[nodiscard]] int SavesWithoutTheReset(
    const std::string& text
  )
  {
    const std::string save = "USER_SavePreferences();";
    int without = 0;
    for (std::size_t at = text.find(save); at != std::string::npos; at = text.find(save, at + 1)) {
      const std::string above = text.substr(0, text.rfind('\n', at)); // a save on the first line has itself above
      const std::size_t line = above.rfind('\n');                     // npos + 1 is 0: the first line
      without += above.substr(line + 1).contains("perfpanel::ApplyPlaceReset();") ? 0 : 1;
    }
    return without;
  }

  /**
   * Issue #1496: a reset that was asked for after the last frame is in the file all the same. These two files end the
   * game, and no test can run that.
   */
  TEST(
    PerformanceHooks,
    EverySaveAtTheEndHasTheAskedReset
  )
  {
    EXPECT_EQ(SavesWithoutTheReset("  a();\n  moho::USER_SavePreferences();\n"), 1);
    EXPECT_EQ(SavesWithoutTheReset("  moho::perfpanel::ApplyPlaceReset();\n  moho::USER_SavePreferences();\n"), 0);
    for (const char* const name : {"CScApp.cpp", "OnlineLauncher.cpp"}) {
      std::ifstream file(std::string(SCFA_SOURCE_DIR "/src/moho/app/") + name, std::ios::binary);
      const std::string text{std::istreambuf_iterator<char>(file), {}};
      EXPECT_TRUE(text.contains("USER_SavePreferences();")) << name << " no longer saves, so this looks at nothing";
      EXPECT_EQ(SavesWithoutTheReset(text), 0) << name;
    }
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
          "render/PerformancePanelPlace.h",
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
