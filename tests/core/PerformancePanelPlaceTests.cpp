// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The panel's place owner and the registered command ren_PerformancePanelReset (src/moho/render/
// PerformancePanelPlace.h, its save and forget through a store; .cpp, the command that only asks and the
// preferences adapter), with the console itself and a store that writes down what it is asked. The owner's
// own contract is proven here at its layer; the panel's wiring of claim, press ending and forget is the one
// operation in PerformancePointer.h, driven against the press in tests/render/PerformanceHooksTests.cpp.

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include <gtest/gtest.h>

#include "moho/console/CConCommand.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/render/PerformanceHooks.h"
#include "moho/render/PerformancePanelPlace.h"
#include "moho/render/PerformancePointer.h"
#include "scfa/core/containers/String.h"

namespace
{
  using namespace moho::perfpanel;

  constexpr Size kPanel{260.0f, 80.0f};
  constexpr Size kScreen{1920.0f, 1080.0f};
  constexpr const char* kCommand = "ren_PerformancePanelReset";

  class Notes final : public PlaceStore
  {
  public:
    [[nodiscard]] std::optional<Place> Read() override
    {
      calls += "read ";
      if (during) {
        during();
      }
      return kept;
    }

    void Keep(
      const std::optional<Place> place
    ) override
    {
      calls += place ? "keep " : "forget ";
      kept = place;
    }

    std::string calls;
    std::optional<Place> kept;
    std::function<void()> during;
  };

  /**
   * No ask stands: the one fixture reset of the ask, by exchange, so a leaked ask cannot hide behind a
   * plain assignment racing the command thread's store.
   */
  void ClearAsk()
  {
    static_cast<void>(gPlaceResetAsked.exchange(false, std::memory_order_acq_rel));
  }

  /**
   * The command on a thread of its own, as a script of the simulation calls it, while the caller holds a
   * hostile lock: it returns within a bounded count of yields, by no wall clock, and the thread is joined
   * before this returns. Where it does not return, `releaseHostile` (the caller's unlock) runs first, so the
   * join cannot wait on the lock the caller still holds, and the answer is still false.
   */
  template <typename ReleaseHostile>
  [[nodiscard]] bool CommandReturns(
    ReleaseHostile&& releaseHostile
  )
  {
    std::atomic<bool> done{false};
    std::thread worker([&done] {
      moho::CON_Execute(kCommand);
      done.store(true, std::memory_order_release);
    });
    for (int yields = 0; yields < 10000 && !done.load(std::memory_order_acquire); ++yields) {
      std::this_thread::yield();
    }
    const bool returned = done.load(std::memory_order_acquire);
    if (!returned) {
      releaseHostile();
    }
    worker.join();
    return returned;
  }

  /**
   * Stands for the panel's lock at this layer: the guard the seam operation makes over it.
   */
  std::mutex gResetMutex;

  std::lock_guard<std::mutex> LockResetMutex(
    std::mutex& mutex
  )
  {
    return std::lock_guard<std::mutex>(mutex);
  }

  /**
   * The mouse takes the panel at its corner, moves it `to` pixels left and down, and lets go: a valid
   * let-go's snapshot is written through the owner, as the panel writes it.
   */
  void DragBy(
    PanelPlace& place,
    PlaceStore& store,
    const float to
  )
  {
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(1000.0f - to, 20.0f + to, kPanel, kScreen);
    static_cast<void>(place.Save(store, place.EndDragValid()));
  }

  /**
   * The owner's reset at the owner's layer: claim the ask, clear the place in memory (which refuses every
   * snapshot taken before it), then forget it in the store. The panel's wiring of this beside its press is
   * ApplyClaimedPlaceReset in PerformancePointer.h, driven in ItsOwnThreadPutsItBackOnce below and in the
   * hooks tests.
   */
  void ResetAsked(
    PanelPlace& place,
    PlaceStore& store
  )
  {
    if (PanelPlace::ClaimReset()) {
      place.ClearAll();
      PanelPlace::Forget(store);
    }
  }

  TEST(
    PerformancePanelPlace,
    TheCommandOnlyAsksOnceAndDoesNotReset
  )
  {
    ClearAsk();
    {
      // The preferences lock stands in for the lock a reset done by the command itself would take to
      // write the forgotten place: the ask must return while another thread holds it, and the ask must
      // still stand afterwards, for the window thread to do the reset once.
      std::unique_lock<std::recursive_mutex> preferences(moho::USER_PreferencesLock());
      ASSERT_TRUE(
        CommandReturns([&preferences] {
        preferences.unlock();
      })
      ) << kCommand
        << " waited for the preferences lock";
      EXPECT_TRUE(gPlaceResetAsked.exchange(false, std::memory_order_acq_rel))
        << "the ask stands: the command did not perform the reset itself";
      ASSERT_TRUE(
        CommandReturns([&preferences] {
        preferences.unlock();
      })
      ) << kCommand
        << " waited for the preferences lock on its second ask too";
      ASSERT_TRUE(
        CommandReturns([&preferences] {
        preferences.unlock();
      })
      ) << kCommand
        << " waited for the preferences lock on its third ask too";
      EXPECT_TRUE(gPlaceResetAsked.exchange(false, std::memory_order_acq_rel)) << "repeated asks hold one reset";
      EXPECT_FALSE(gPlaceResetAsked.exchange(false, std::memory_order_acq_rel)) << "and that one claim spends it";
    }
  }

  TEST(
    PerformancePanelPlace,
    TheCommandWaitsForNoLockAndWritesNothing
  )
  {
    ClearAsk();
    Notes store;
    store.kept = Place{0.5f, 0.25f};
    PanelPlace place;
    std::unique_lock<std::recursive_mutex> preferences(moho::USER_PreferencesLock());
    bool returned = false;
    store.during = [&] { // the store's read runs here, as the panel's first read runs in play
      returned = CommandReturns([&preferences] {
        preferences.unlock();
      });
    };
    ASSERT_TRUE(place.Get(store).has_value());
    EXPECT_TRUE(returned) << kCommand << " waited for the preferences lock";
    EXPECT_TRUE(gPlaceResetAsked.load(std::memory_order_acquire));
    EXPECT_EQ(store.calls, "read ");
    EXPECT_TRUE(place.Get(store).has_value()) << "the panel stays until its own thread puts it back";
  }

  TEST(
    PerformancePanelPlace,
    ItsOwnThreadPutsItBackOnce
  )
  {
    ClearAsk();
    Notes store;
    store.kept = Place{0.5f, 0.25f};
    // The window thread's operation itself, over the press: the real command above asks, this applies.
    PanelPointer press;
    GestureOwner owner;
    std::uint64_t generation = 0;
    EXPECT_FALSE(ApplyClaimedPlaceReset(press, owner, PanelState{}, generation, store, gResetMutex, LockResetMutex));
    EXPECT_EQ(store.calls, "") << "nobody asked";

    // Asked for twice, before the panel was ever drawn: one reset, and the old place is not read after it.
    moho::CON_Execute(kCommand);
    moho::CON_Execute(kCommand);
    EXPECT_TRUE(ApplyClaimedPlaceReset(press, owner, PanelState{}, generation, store, gResetMutex, LockResetMutex));
    EXPECT_FALSE(ApplyClaimedPlaceReset(press, owner, PanelState{}, generation, store, gResetMutex, LockResetMutex));
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_EQ(generation, 1u);
    EXPECT_FALSE(press.CurrentPlace().has_value());
    EXPECT_FALSE(press.PlaceNeedsRead());
  }

  TEST(
    PerformancePanelPlace,
    ADragAfterTheResetCounts
  )
  {
    ClearAsk();
    Notes store;
    PanelPlace place;
    DragBy(place, store, 100.0f);
    ASSERT_TRUE(store.kept.has_value());
    const float first = store.kept->right;

    moho::CON_Execute(kCommand);
    ResetAsked(place, store);
    DragBy(place, store, 200.0f);
    EXPECT_EQ(store.calls, "keep forget keep ");
    ASSERT_TRUE(store.kept.has_value());
    EXPECT_LT(store.kept->right, first);
  }

  TEST(
    PerformancePanelPlace,
    AResetEndsTheDrag
  )
  {
    ClearAsk();
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    place.ClearAll();
    PanelPlace::Forget(store); // at the owner's layer: cleared in memory, then forgotten in the store
    place.Move(800.0f, 220.0f, kPanel, kScreen);
    static_cast<void>(place.Save(store, place.EndDragValid()));
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_FALSE(place.Get(store).has_value());
  }

  TEST(
    PerformancePanelPlace,
    AClickOnTheHandleKeepsNothing
  )
  {
    Notes store;
    PanelPlace place;
    DragBy(place, store, 0.0f);
    EXPECT_EQ(store.calls, "");
  }

  /**
   * A drag cancelled before its let-go (a focus loss in play): the place it reached is the deferred
   * owner's, written once by Save of its taken snapshot and never again.
   */
  TEST(
    PerformancePanelPlace,
    APendingPlaceIsSavedOnce
  )
  {
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    place.CancelDrag();
    ASSERT_TRUE(place.HasPending());
    EXPECT_EQ(store.calls, "") << "a cancelled drag writes nothing yet";
    EXPECT_TRUE(place.Save(store, place.TakePending()));
    EXPECT_EQ(store.calls, "keep ");
    ASSERT_TRUE(store.kept.has_value());
    EXPECT_FLOAT_EQ(store.kept->right, 910.0f / 1920.0f);
    EXPECT_FLOAT_EQ(store.kept->top, 110.0f / 1080.0f);
    EXPECT_FALSE(place.HasPending());
    EXPECT_TRUE(place.Save(store, place.TakePending()));
    EXPECT_EQ(store.calls, "keep ") << "and nothing writes it again";
  }

  /**
   * A reset over a pending place (asked for while hidden in play): the pending write is forgotten with
   * the place, never written stale, and the store is not read again after it.
   */
  TEST(
    PerformancePanelPlace,
    AResetForgetsAPendingPlaceWithoutSavingIt
  )
  {
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    place.CancelDrag();
    ASSERT_TRUE(place.HasPending());
    place.ClearAll();
    PanelPlace::Forget(store);
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_FALSE(place.HasPending());
    EXPECT_FALSE(place.Get(store).has_value());
    EXPECT_EQ(store.calls, "forget ");
  }

  /**
   * A snapshot taken before a reset, written after it: refused by the generation, so the forgotten place
   * does not come back in the store while the owner itself stands cleared. A drag after the reset saves
   * its own fresh snapshot as before.
   */
  TEST(
    PerformancePanelPlace,
    AStaleSnapshotIsRefusedAfterAReset
  )
  {
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    place.CancelDrag();
    const PlaceSnapshot stale = place.TakePending();
    ASSERT_TRUE(stale.place.has_value());
    place.ClearAll();
    PanelPlace::Forget(store);
    EXPECT_FALSE(place.Save(store, stale)) << "the pre-reset snapshot writes nothing";
    EXPECT_EQ(store.calls, "forget ");
    EXPECT_FALSE(store.kept.has_value());
    DragBy(place, store, 100.0f);
    EXPECT_EQ(store.calls, "forget keep ");
    ASSERT_TRUE(store.kept.has_value());
    EXPECT_FLOAT_EQ(store.kept->right, 910.0f / 1920.0f);
  }

  /**
   * A take over a drag still standing: the place the superseded drag had reached stands pending for the
   * deferred owner, as a cancelled drag's does, instead of being dropped; the new drag's own valid let-go
   * supersedes it again.
   */
  TEST(
    PerformancePanelPlace,
    ATakeSupersedingADragKeepsItsReachedPlacePending
  )
  {
    Notes store;
    PanelPlace place;
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    place.Move(900.0f, 120.0f, kPanel, kScreen);
    ASSERT_TRUE(place.DragActive());
    place.Take(1000.0f, 20.0f, {1010.0f, 10.0f});
    EXPECT_TRUE(place.HasPending()) << "the superseded drag's reached place stands pending";
    const PlaceSnapshot ended = place.EndDragValid(); // the new drag moved nothing
    EXPECT_FALSE(ended.place.has_value());
    EXPECT_TRUE(place.Save(store, ended));
    EXPECT_EQ(store.calls, "") << "an unmoved let-go writes nothing";
    EXPECT_TRUE(place.Save(store, place.TakePending()));
    EXPECT_EQ(store.calls, "keep ");
    ASSERT_TRUE(store.kept.has_value());
    EXPECT_FLOAT_EQ(store.kept->right, 910.0f / 1920.0f);
    EXPECT_FLOAT_EQ(store.kept->top, 110.0f / 1080.0f);
  }

  /**
   * The preferences adapter itself, on a preferences file of this test's own: keep writes the place and
   * saves it at once, read answers it, forget nils the place's key and saves that at once, and read then
   * finds no place. The preferences path the test took is put back afterwards.
   */
  TEST(
    PerformancePanelPlace,
    ThePreferencesAdapterKeepsReadsAndForgets
  )
  {
    PlaceStore& store = PreferredPlaceStore();
    moho::IUserPrefs* const prefs = moho::USER_GetPreferences();
    ASSERT_NE(prefs, nullptr);
    const fa::string pathBefore = *prefs->GetStr2();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path folder =
      std::filesystem::temp_directory_path() / ("scfa-panel-place-" + std::to_string(stamp));
    std::filesystem::create_directories(folder);
    const std::filesystem::path file = folder / "Game.prefs";
    const fa::string path = scfa::STR_WideToUtf8(file.wstring().c_str());
    prefs->GetStr2()->assign(path, 0, fa::string::npos);

    const auto readFile = [&file] {
      std::ifstream in(file, std::ios::binary);
      return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    };

    store.Keep(Place{0.5f, 0.25f});
    EXPECT_NE(readFile().find("PerformancePanel"), std::string::npos) << readFile();
    const std::optional<Place> kept = store.Read();
    ASSERT_TRUE(kept.has_value()) << "the kept place reads back";
    EXPECT_FLOAT_EQ(kept->right, 0.5f);
    EXPECT_FLOAT_EQ(kept->top, 0.25f);

    store.Keep(std::nullopt);
    EXPECT_EQ(readFile().find("PerformancePanel"), std::string::npos) << readFile();
    EXPECT_FALSE(store.Read().has_value()) << "the forgotten place does not read back";
    EXPECT_FLOAT_EQ(prefs->GetNumber("Windows.PerformancePanel.right", -1.0f), -1.0f);

    prefs->GetStr2()->assign(pathBefore, 0, fa::string::npos);
    std::filesystem::remove_all(folder);
  }
} // namespace
