// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the one owner of the place the player gives the performance panel: its
// current place, its drag, the place a cancelled drag reached (pending, for the deferred owner) and every write
// of them to the store. PanelPointer holds this owner beside the press it decides on, so one action is
// represented once; PerformancePanelPlace.cpp offers the preferences as the real store at the adapter boundary,
// and the tests offer their own store in its place. The console command ren_PerformancePanelReset only asks
// (PerformancePanelPlace.cpp, issue #1496): ClaimReset below is the claim, and the one production operation in
// PerformancePointer.h (ApplyClaimedPlaceReset there) ends the old press under the caller's lock before it
// forgets through Forget here, outside that lock.
// The owner holds no lock of its own: the caller holds the panel's lock for every state change, so placement,
// press and layout generation move together under that one lock, and the tests hold their own lock or call
// serially. A store write takes as long as a file takes, so it never runs under that lock: the caller first
// takes the place to write as a snapshot under the lock (a PlaceSnapshot: the place and the generation it was
// taken at, after the taking itself), then writes that snapshot through Save here, outside the lock. Save
// refuses a snapshot whose generation is no longer the owner's: a reset (ClearAll) between taking and saving
// cannot resurrect the forgotten place through a stale snapshot, whichever entry holds it. The first read of
// the store likewise stands outside the lock: NeedsRead and Generation say under the lock whether a read is
// owed and at what generation, the caller reads, and Adopt installs that read under the lock only where the
// generation still stands and nothing was read or reset meanwhile.

#include <atomic>
#include <cstdint>
#include <optional>
#include <utility>

#include "moho/render/PerformancePlace.h"

namespace moho::perfpanel
{
  /**
   * ren_PerformancePanelReset was called, on any thread, and the window's has not done it yet.
   */
  inline constinit std::atomic<bool> gPlaceResetAsked{false};

  /**
   * Where the place outlives the game.
   */
  class PlaceStore
  {
  public:
    virtual ~PlaceStore() = default;
    [[nodiscard]] virtual std::optional<Place> Read() = 0;
    /**
     * Nothing: the store forgets the place.
     */
    virtual void Keep(std::optional<Place> place) = 0;
  };

  /**
   * The preferences as a place store: the one application-only adapter between the owner and the file, defined
   * in PerformancePanelPlace.cpp beside the command that asks. Tests that link the engine observe it on a real
   * preferences object there; the seam tests offer their own store in its place.
   */
  [[nodiscard]] PlaceStore& PreferredPlaceStore();

  /**
   * A place taken under the caller's lock, with the generation it was taken at: the value a later Save writes,
   * refused where a state change since (a reset above all) has moved the generation on.
   */
  struct PlaceSnapshot
  {
    std::optional<Place> place;
    std::uint64_t generation = 0;
  };

  /**
   * The panel's place and drag, state only: the caller holds the panel's lock in production (through
   * PanelPointer under sHitsMutex) and its own lock or serial calls in the tests, so no second lock order
   * stands. Every other thread asks by gPlaceResetAsked above, which waits for nothing.
   */
  class PanelPlace
  {
  public:
    /**
     * Where the player has put the panel; nothing: it finds its place itself. The first call reads the store.
     * For a serial caller (the tests): production's first draw reads outside the lock instead, through
     * NeedsRead, Generation and Adopt below.
     */
    [[nodiscard]] std::optional<Place> Get(
      PlaceStore& store
    )
    {
      if (!std::exchange(mRead, true)) {
        mPlace = store.Read();
      }
      return mPlace;
    }

    /**
     * True before the store was ever read for this owner: the first place is still owed by the store.
     */
    [[nodiscard]] bool NeedsRead() const noexcept
    {
      return !mRead;
    }

    /**
     * The generation a read outside the lock was taken at, for Adopt.
     */
    [[nodiscard]] std::uint64_t Generation() const noexcept
    {
      return mGeneration;
    }

    /**
     * Installs a place read outside the lock, where nothing read, reset or moved the place since that read
     * began (the generation still stands and the store was not read meanwhile). False: the read is dropped and
     * the place stands as it stands now, so a reset that landed during the read is not undone by it.
     */
    [[nodiscard]] bool Adopt(
      const std::optional<Place> place,
      const std::uint64_t generationAtRead
    ) noexcept
    {
      if (mRead || generationAtRead != mGeneration) {
        return false;
      }
      mPlace = place;
      mRead = true;
      return true;
    }

    /**
     * The place now, without reading the store.
     */
    [[nodiscard]] std::optional<Place> Current() const noexcept
    {
      return mPlace;
    }

    /**
     * The mouse takes the panel by its handle at (`x`, `y`). A drag this take supersedes leaves the place it
     * had reached pending, as a cancelled drag does, instead of dropping it.
     */
    void Take(
      const float x,
      const float y,
      const Corner corner
    )
    {
      if (mDrag && mDrag->Moved()) {
        mPendingPlace = mPlace;
      }
      mDrag.emplace(x, y, corner);
      ++mGeneration;
    }

    void Move(
      const float x,
      const float y,
      const Size panel,
      const Size screen
    )
    {
      if (!mDrag) {
        return;
      }
      if (const std::optional<Place> place = mDrag->To(x, y, panel, screen)) {
        mPlace = place;
      }
      ++mGeneration;
    }

    [[nodiscard]] bool DragActive() const noexcept
    {
      return mDrag.has_value();
    }

    /**
     * The held press lets go while still valid: the place its drag reached, to be written by Save; nothing
     * where the drag moved nothing. That place supersedes a pending older one, and the drag ends either way.
     */
    [[nodiscard]] PlaceSnapshot EndDragValid() noexcept
    {
      std::optional<Place> moved;
      if (mDrag && mDrag->Moved()) {
        moved = mPlace;
        mPendingPlace.reset();
      }
      mDrag.reset();
      ++mGeneration;
      return {moved, mGeneration};
    }

    /**
     * The drag ends without a valid let-go (a closing, a focus loss, a new layout, a superseding press):
     * the place it had reached stays pending for the deferred owner, and the drag ends.
     */
    void CancelDrag() noexcept
    {
      if (!mDrag) {
        return;
      }
      if (mDrag->Moved()) {
        mPendingPlace = mPlace;
      }
      mDrag.reset();
      ++mGeneration;
    }

    [[nodiscard]] bool HasPending() const noexcept
    {
      return mPendingPlace.has_value();
    }

    /**
     * The deferred owner's snapshot: the pending place, taken now so the caller can write it outside the
     * lock exactly once; nothing after it.
     */
    [[nodiscard]] PlaceSnapshot TakePending() noexcept
    {
      const std::optional<Place> pending = mPendingPlace;
      mPendingPlace.reset();
      ++mGeneration;
      return {pending, mGeneration};
    }

    /**
     * A measurement reset's turn: the place to write now is answered, the dragged place where a drag still
     * stands moved, else the pending one a cancelled drag left. Writing it is Save's; the drag and the
     * pending place end here, and the current place stands.
     */
    [[nodiscard]] PlaceSnapshot TakeMovedOrPending() noexcept
    {
      const std::optional<Place> moved = mDrag && mDrag->Moved() ? mPlace : mPendingPlace;
      mPendingPlace.reset();
      mDrag.reset();
      ++mGeneration;
      return {moved, mGeneration};
    }

    /**
     * Place, drag and pending place gone in memory; nothing is written. The press beside this owner is the
     * caller's to end, and forgetting the place in the store is Forget's, after that press has ended. The
     * store stands read afterwards: the forgotten place is the place, and Get does not read it again. The
     * generation moves on, so a snapshot taken before this clear is refused by Save from here.
     */
    void ClearAll() noexcept
    {
      mDrag.reset();
      mPlace.reset();
      mPendingPlace.reset();
      mRead = true;
      ++mGeneration;
    }

    /**
     * A place decided by the caller (a valid let-go, a pending snapshot, a measurement reset) written, where
     * there is one. The caller has already taken it under the panel's lock; this write runs outside it. False:
     * the snapshot is stale, the generation moved on since it was taken, and nothing was written.
     */
    [[nodiscard]] bool Save(
      PlaceStore& store,
      const PlaceSnapshot& snapshot
    ) const
    {
      if (snapshot.generation != mGeneration) {
        return false;
      }
      if (snapshot.place) {
        store.Keep(snapshot.place);
      }
      return true;
    }

    /**
     * The store forgets the place. No state of the owner stands behind this write, so it is static: the caller
     * calls it after ending the old press and clearing the state (ClearAll, which refuses stale snapshots).
     */
    static void Forget(
      PlaceStore& store
    )
    {
      store.Keep(std::nullopt);
    }

    /**
     * Claims an asked reset, exactly once. True: this call claimed it; the caller now ends the old press and
     * clears the place under the panel's lock, then forgets through Forget outside it.
     */
    [[nodiscard]] static bool ClaimReset() noexcept
    {
      return gPlaceResetAsked.exchange(false, std::memory_order_acq_rel);
    }

  private:
    std::optional<Drag> mDrag;
    std::optional<Place> mPlace;
    std::optional<Place> mPendingPlace;
    bool mRead = false; // mPlace is what the store says, or newer
    std::uint64_t mGeneration = 0; // bumped by every state change that takes or supersedes a place snapshot
  };
} // namespace moho::perfpanel
