// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: the performance panel's pointer decisions and the press they act on.
// Which hit a press takes, what its release may still do, and what a closing, a focus loss or a new layout
// does to a press already taken. Choices and arithmetic alone, in the pixels of the picture, as in
// PerformancePlace.h: PerformancePanel.cpp owns the lock, the drawn hits, the preferences and the screen,
// PerformancePanelPlace.h owns the place, its drag and pending write beside the press below, and
// PerformanceHooks.h owns the closed panel's fast path over the same token.
// How it is used and measured: https://github.com/Draiget/scfa-re/blob/master/docs/playing/PERFORMANCE_PANEL.md

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <optional>
#include <span>

#include "moho/render/PerformancePanelPlace.h"

namespace moho::perfpanel
{
  /**
   * What the panel's one taken left press may still do. One state, so no two facts can disagree: nothing is
   * taken (None), a press is taken and may still act (Valid), or a press is taken whose action a closing, a
   * focus loss or a measurement reset has ended (Invalid) while its matching release is still the panel's.
   * Ownership is durable: only the matching release, a genuinely new left press, or a measurement reset's
   * release ends it. Validity is not: ending it is at once, and a later showing does not give it back.
   */
  enum class GestureState : std::uint8_t
  {
    None,
    Valid,
    Invalid,
  };

  /**
   * The taken press itself, shared between the window thread that takes it and the frame that may end its
   * validity or its ownership. One atomic word: the closed panel reads it without a lock.
   */
  struct GestureOwner
  {
    std::atomic<GestureState> state{GestureState::None};

    /**
     * Takes the press, or takes it anew: a genuinely new left press supersedes an obsolete ownership whose
     * release never came, and the new press is valid from here.
     */
    void Take() noexcept
    {
      state.store(GestureState::Valid, std::memory_order_relaxed);
    }

    /**
     * Ends what the taken press may do; its release stays the panel's.
     */
    void Invalidate() noexcept
    {
      GestureState expected = GestureState::Valid;
      static_cast<void>(state.compare_exchange_strong(expected, GestureState::Invalid, std::memory_order_relaxed));
    }

    /**
     * Ends the taken press and answers what it was, in the one exchange that ends it.
     */
    [[nodiscard]] GestureState Release() noexcept
    {
      return state.exchange(GestureState::None, std::memory_order_relaxed);
    }

    [[nodiscard]] bool Owns() const noexcept
    {
      return state.load(std::memory_order_relaxed) != GestureState::None;
    }

    [[nodiscard]] bool Valid() const noexcept
    {
      return state.load(std::memory_order_relaxed) == GestureState::Valid;
    }

    [[nodiscard]] GestureState State() const noexcept
    {
      return state.load(std::memory_order_relaxed);
    }
  };

  /**
   * One snapshot of the panel's console state, read from the word in one load: shown or closed, the large
   * form or the small one, and the revision every actual change spends. Two equal revisions are the same
   * state; a newer revision has passed through every change since, including one that came back.
   */
  struct PanelState
  {
    bool shown = false;
    bool large = false;
    std::uint64_t revision = 0;
    std::uint64_t word = 0;

    [[nodiscard]] bool operator==(const PanelState&) const noexcept = default;
  };

  class PanelStateView;

  /**
   * The panel's one console word: shown, the large form and the revision, in a single private atomic word
   * every thread may read and the named console changes may turn by compare-and-swap alone. No thread
   * ever waits for the panel's lock to open, close or resize the panel; the owner embodies a newer
   * revision at its next entry (PanelPointer::Reconcile). Setting the value already standing changes
   * nothing and spends no revision, and the named change then answers the exact snapshot it observed.
   * The word must stay lock-free on every target the engine builds for. Engine code outside the panel
   * holds only the read-only PanelStateView below, never this word: no write stands reachable through it.
   */
  struct PanelStateWord
  {
    [[nodiscard]] static constexpr PanelState Decode(
      const std::uint64_t word
    ) noexcept
    {
      return {(word & 1u) != 0, (word & 2u) != 0, word >> 2, word};
    }

    [[nodiscard]] static constexpr std::uint64_t Encode(
      const bool shown,
      const bool large,
      const std::uint64_t revision
    ) noexcept
    {
      return (revision << 2) | (large ? 2u : 0u) | (shown ? 1u : 0u);
    }

    [[nodiscard]] PanelState Load() const noexcept
    {
      return Decode(mBits.load(std::memory_order_relaxed));
    }

    /**
     * The read-only external view of this word, for the engine hooks: snapshots and the two bits, one
     * load at a time, and no named change reachable through it.
     */
    [[nodiscard]] PanelStateView View() const noexcept;

    [[nodiscard]] bool Shown() const noexcept
    {
      return Load().shown;
    }

    [[nodiscard]] bool Large() const noexcept
    {
      return Load().large;
    }

    /**
     * Closes the panel by the one strong compare-and-swap against the exact word its release read: the
     * large form and shown stand as that snapshot had them, the revision goes up by one. A word that
     * moved since refuses, and the newer showing stands untouched.
     */
    bool CloseFrom(
      const PanelState expected
    ) noexcept
    {
      if (!expected.shown) {
        return false;
      }
      std::uint64_t current = expected.word;
      return mBits.compare_exchange_strong(
        current, Encode(false, expected.large, expected.revision + 1), std::memory_order_acq_rel,
        std::memory_order_relaxed
      );
    }

    /**
     * Turns the large form by the one strong compare-and-swap against the exact word its release read.
     * A word that moved since refuses, and the newer state stands untouched.
     */
    bool ResizeFrom(
      const PanelState expected
    ) noexcept
    {
      std::uint64_t current = expected.word;
      return mBits.compare_exchange_strong(
        current, Encode(expected.shown, !expected.large, expected.revision + 1), std::memory_order_acq_rel,
        std::memory_order_relaxed
      );
    }

    PanelState SetShown(
      const bool target
    ) noexcept
    {
      return Change([target](PanelState state) {
        state.shown = target;
        return state;
      });
    }

    PanelState ToggleShown() noexcept
    {
      return Change([](PanelState state) {
        state.shown = !state.shown;
        return state;
      });
    }

    PanelState SetLarge(
      const bool target
    ) noexcept
    {
      return Change([target](PanelState state) {
        state.large = target;
        return state;
      });
    }

    PanelState ToggleLarge() noexcept
    {
      return Change([](PanelState state) {
        state.large = !state.large;
        return state;
      });
    }

    /**
     * Shift+F11 in one change of both bits: the large window on the chosen tab, the small panel
     * expanded to it, or the large window closed. One revision however many bits move.
     */
    PanelState ToggleLargePanel() noexcept
    {
      return Change([](PanelState state) {
        state.shown = !(state.shown && state.large);
        state.large = true;
        return state;
      });
    }

  private:
    /**
     * The named console changes: compare-and-swap until the one change lands (or the value already
     * stands, which spends no revision). `next` decides both bits from the state the swap reads. The
     * answer is the snapshot this change itself produced: from the successful swap's own word, or, when
     * the value already stood, the exact word observed standing. No reread follows, so a change another
     * thread lands right after cannot stand behind this answer.
     */
    template <typename Next>
    PanelState Change(
      Next&& next
    ) noexcept
    {
      std::uint64_t current = mBits.load(std::memory_order_relaxed);
      for (;;) {
        const PanelState state = Decode(current);
        const PanelState wanted = next(state);
        if (wanted.shown == state.shown && wanted.large == state.large) {
          return state;
        }
        const std::uint64_t desired = Encode(wanted.shown, wanted.large, state.revision + 1);
        if (mBits.compare_exchange_weak(
              current, desired, std::memory_order_acq_rel, std::memory_order_relaxed
            )) {
          return Decode(desired);
        }
      }
    }

    std::atomic<std::uint64_t> mBits{0};
  };

  /**
   * The read-only external view of the panel's one console word, the only handle engine code outside
   * the panel holds: one snapshot at a time (Load), or the one bit asked for (Shown, Large), and no
   * write of any kind reachable through it. The word itself, owner-held, turns only by its named
   * changes above.
   */
  class PanelStateView
  {
  public:
    explicit PanelStateView(
      const std::atomic<std::uint64_t>& bits
    ) noexcept
      : mBits(bits)
    {}

    [[nodiscard]] PanelState Load() const noexcept
    {
      return PanelStateWord::Decode(mBits.load(std::memory_order_relaxed));
    }

    [[nodiscard]] bool Shown() const noexcept
    {
      return Load().shown;
    }

    [[nodiscard]] bool Large() const noexcept
    {
      return Load().large;
    }

  private:
    const std::atomic<std::uint64_t>& mBits;
  };

  inline PanelStateView PanelStateWord::View() const noexcept
  {
    return PanelStateView{mBits};
  }

  static_assert(
    std::atomic<std::uint64_t>::is_always_lock_free,
    "the performance panel's state word must be lock-free on every target architecture"
  );

  // winuser.h's window message values for the mouse; this header stays free of windows.h, as the network
  // panel's messages are. PerformancePanel.cpp pins each value to the platform's macro.
  inline constexpr unsigned kMouseMove = 0x0200;
  inline constexpr unsigned kLeftButtonDown = 0x0201;
  inline constexpr unsigned kLeftButtonUp = 0x0202;
  inline constexpr unsigned kLeftButtonDoubleClick = 0x0203;

  /**
   * What a press can hit: a tab, or a key. Drawn by PerformancePanel.cpp, which publishes each showing's
   * hits here through PanelPointer::PublishedHits; until then no hit of that showing can be taken.
   */
  struct Hit
  {
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
    int tab = kCross;
    static constexpr int kCross = -1;
    static constexpr int kNext = -2; ///< on a small screen one name stands for all tabs, and goes on to the next
    static constexpr int kSize = -3; ///< the arrow: large or small
    static constexpr int kGrip = -4; ///< the dots: the panel moves with the mouse
    static constexpr int kStartRecording = -5;
    static constexpr int kCopyRecordingPath = -6;
    static constexpr int kStopRecording = -7;

    [[nodiscard]] bool Has(
      const float x,
      const float y
    ) const noexcept
    {
      return x >= left && x < right && y >= top && y < bottom;
    }
  };

  /**
   * What one mouse message did, for the caller at the edge to apply: consume the message or let the game
   * see it, fire a clicked tab or key, reset the place, or write a dragged place now. A place reached by a
   * drag that a closing or a focus loss cancelled is not written here: it stands pending in the place
   * owner (PerformancePanelPlace.h), for the deferred owner (the frame sync) to write exactly once.
   */
  struct MouseOutcome
  {
    bool consumed = false;
    std::optional<int> clickedTab;
    bool resetPlace = false;
    std::optional<PlaceSnapshot> savePlaceNow;
  };

  /**
   * The visual press behind the token: the hit it holds, and the place owner (PerformancePanelPlace.h)
   * that holds its drag, the place last reached and any pending write. One instance, behind the panel's
   * lock in production and alone in the tests, so the mouse decisions are the production decisions. A
   * closing, a showing, a focus loss and a new layout end the visual press and any drag at once; the
   * place a drag had already reached is kept pending in the owner, to be written once by the deferred
   * owner, and no hit is taken until PublishedHits for the current showing.
   */
  class PanelPointer
  {
  public:
    /**
     * The owner's turn to embody one passed snapshot: a revision this press has not embodied yet ends
     * the taken press's validity and its visual press and drag once, however the bits returned since
     * (closed and shown again, the form changed and back), keeps the place a drag had reached pending
     * and the matching release paired, and strands the drawn hits until this revision's own are
     * published. The revision embodied already standing changes and ends nothing, so a repeated entry
     * cannot end a press its player is still holding. Answers whether the snapshot was new.
     */
    bool Reconcile(
      const PanelState snapshot,
      GestureOwner& owner
    ) noexcept
    {
      if (snapshot.revision <= mReconciledRevision) {
        return false;
      }
      mReconciledRevision = snapshot.revision;
      owner.Invalidate();
      CancelPress();
      mHitsLive = false;
      return true;
    }

    [[nodiscard]] std::uint64_t ReconciledRevision() const noexcept
    {
      return mReconciledRevision;
    }

    /**
     * The panel is closed: no hit of an earlier showing can be taken, and no press or drag survives, so
     * a held press cannot move the hidden panel, or fire after a reopen.
     */
    void BecameHidden() noexcept
    {
      CancelPress();
      mHitsLive = false;
    }

    /**
     * The window lost focus: the drag and the visual press end at once, the layout and its published hits
     * do not change, and the place already reached stays pending.
     */
    void LostFocus() noexcept
    {
      CancelPress();
    }

    /**
     * The layout changed under a showing (the large form): validity and the visual press end at once, so
     * its matching release is still the panel's but fires nothing, a place the drag had reached stands
     * pending, and its hits are stale until the next publishing.
     */
    void LayoutChanged(
      GestureOwner& owner
    ) noexcept
    {
      owner.Invalidate();
      CancelPress();
      mHitsLive = false;
    }

    /**
     * This showing's drawn hits stand in the caller's list now; they can be taken.
     */
    void PublishedHits() noexcept
    {
      mHitsLive = true;
    }

    [[nodiscard]] bool HitsLive() const noexcept
    {
      return mHitsLive;
    }

    /**
     * Where the place owner stands, reached only named the way production stands there: its current place,
     * its snapshots to save, the one read it still owes, claiming an asked reset, and the forget in the
     * store. The owner itself is not handed out: no caller changes its state without the lock this press
     * stands under, and no write runs without the snapshot its generation allows.
     */
    [[nodiscard]] std::optional<Place> CurrentPlace() const noexcept
    {
      return mPlaceOwner.Current();
    }

    [[nodiscard]] bool SavePlace(
      PlaceStore& store,
      const PlaceSnapshot& snapshot
    ) const
    {
      return mPlaceOwner.Save(store, snapshot);
    }

    static void ForgetPlace(
      PlaceStore& store
    )
    {
      PanelPlace::Forget(store);
    }

    [[nodiscard]] bool ClaimPlaceReset() const noexcept
    {
      return PanelPlace::ClaimReset();
    }

    [[nodiscard]] bool PlaceNeedsRead() const noexcept
    {
      return mPlaceOwner.NeedsRead();
    }

    [[nodiscard]] std::uint64_t PlaceGeneration() const noexcept
    {
      return mPlaceOwner.Generation();
    }

    [[nodiscard]] bool AdoptPlace(
      const std::optional<Place> place,
      const std::uint64_t generationAtRead
    ) noexcept
    {
      return mPlaceOwner.Adopt(place, generationAtRead);
    }

    /**
     * Back to the panel's own place in memory: place, press, drag and any pending write gone. Nothing is
     * written here; forgetting the place in the store is the place owner's Forget, after this press has ended.
     */
    void ResetPlace() noexcept
    {
      mPlaceOwner.ClearAll();
      mPressed.reset();
    }

    /**
     * The deferred owner's snapshot: the pending place a cancelled drag left, taken under the caller's lock
     * so the caller can write it outside the lock exactly once; nothing after it.
     */
    [[nodiscard]] PlaceSnapshot TakePendingPlace() noexcept
    {
      return mPlaceOwner.TakePending();
    }

    [[nodiscard]] std::optional<int> PressedTab() const noexcept
    {
      if (mPressed) {
        return mPressed->tab;
      }
      return std::nullopt;
    }

    [[nodiscard]] bool DragActive() const noexcept
    {
      return mPlaceOwner.DragActive();
    }

    [[nodiscard]] bool HasPendingPlace() const noexcept
    {
      return mPlaceOwner.HasPending();
    }

    /**
     * A measurement reset's turn: the visual press and drag end, the hits go stale, and the place to write
     * now is answered: the dragged place where a drag still stands, else the pending one a cancelled drag
     * left. Writing it is the caller's; clearing here keeps the write exactly once.
     */
    [[nodiscard]] PlaceSnapshot ResetAll() noexcept
    {
      const PlaceSnapshot moved = mPlaceOwner.TakeMovedOrPending();
      mPressed.reset();
      mHitsLive = false;
      return moved;
    }

    /**
     * One mouse message at (`x`, `y`) in the picture's pixels, against the caller's published hits and the
     * panel as last drawn (`corner`, `panel`, `screen`), embodying the one passed `snapshot` first: a
     * newer revision than this press has embodied ends its validity, visual press and hits here, before
     * the message is decided. The token is the caller's GestureOwner beside
     * this press: both are updated together, under the caller's lock in production. A press no token owns
     * any more keeps no visual press either. A new left press supersedes the ownership it replaces,
     * whether it hits or misses: a hit is valid, a miss drops the prior ownership and reaches the game,
     * so the matching release of a miss is the game's too. A release the token owns is consumed whether
     * valid or ended, and fires only when valid, still over the hit it began on.
     */
    [[nodiscard]] MouseOutcome Mouse(
      const unsigned message,
      const float x,
      const float y,
      const std::span<const Hit>& hits,
      const Corner& corner,
      const Size& panel,
      const Size& screen,
      GestureOwner& owner,
      const PanelState snapshot
    ) noexcept
    {
      MouseOutcome outcome;
      static_cast<void>(Reconcile(snapshot, owner));
      if (!owner.Owns()) {
        CancelPress();
      }
      const std::optional<Hit> at = At(hits, x, y);
      switch (message) {
      case kLeftButtonDown:
      case kLeftButtonDoubleClick:
        if (!at) {
          static_cast<void>(owner.Release());
          CancelPress(); // a place the superseded drag had reached stands pending, never written here
          break; // the game's press, with the ownership it superseded gone
        }
        CancelPress(); // a press this one supersedes leaves its reached place pending, never written here
        owner.Take();
        mPressed = *at;
        outcome.consumed = true;
        if (at->tab == Hit::kGrip) {
          if (message == kLeftButtonDoubleClick) {
            outcome.resetPlace = true;
          } else {
            mPlaceOwner.Take(x, y, corner);
          }
        }
        break;
      case kMouseMove:
        if (mPlaceOwner.DragActive()) {
          if (owner.Valid()) {
            mPlaceOwner.Move(x, y, panel, screen);
          } else {
            CancelPress(); // the held press may do nothing any more, so it moves nothing
          }
        }
        break; // the game goes on following the mouse
      case kLeftButtonUp: {
        const GestureState gesture = owner.Release();
        if (gesture == GestureState::None) {
          break; // a press that the game took
        }
        outcome.consumed = true;
        const bool valid = gesture == GestureState::Valid;
        if (mPressed && mPressed->tab == Hit::kGrip) {
          if (valid) {
            if (const PlaceSnapshot dropped = mPlaceOwner.EndDragValid(); dropped.place) {
              outcome.savePlaceNow = dropped;
            }
          } else {
            mPlaceOwner.CancelDrag();
          }
          mPressed.reset();
        } else {
          if (valid && mPressed && at && at->tab == mPressed->tab) {
            outcome.clickedTab = at->tab;
          }
          mPressed.reset();
        }
        break;
      }
      default:
        break;
      }
      return outcome;
    }

  private:
    /**
     * The visual press ends now: no further movement reaches the panel, and a place the drag had already
     * reached stays pending for the deferred owner. The caller holds the lock and writes nothing here.
     */
    void CancelPress() noexcept
    {
      mPlaceOwner.CancelDrag();
      mPressed.reset();
    }

    [[nodiscard]] std::optional<Hit> At(
      const std::span<const Hit>& hits,
      const float x,
      const float y
    ) const noexcept
    {
      if (!mHitsLive) {
        return std::nullopt;
      }
      const auto at = std::ranges::find_if(hits, [&](const Hit& hit) {
        return hit.Has(x, y);
      });
      if (at == hits.end()) {
        return std::nullopt;
      }
      return *at;
    }

    std::optional<Hit> mPressed;
    PanelPlace mPlaceOwner;
    bool mHitsLive = false;
    std::uint64_t mReconciledRevision = 0; ///< the newest revision this press has embodied, owner only
  };

  /**
   * The one production operation for putting the panel back to its own place, taken (claim aside) as the
   * caller's own doing on the window's thread: the deferred reset ApplyClaimedPlaceReset below claimed, or a
   * double click on the dots through ApplyMousePlaceOutcome. Under the caller's lock (made by `makeGuard`
   * over `mutex`: the panel's lock in production, the test's own in the tests) the snapshot is embodied, the
   * place is cleared with the drag's and any pending write (so no deferred write resurrects it, and a stale
   * snapshot of it is refused by the owner's generation), the token is invalidated so the held press can do
   * nothing more while its release stays the panel's, and the layout generation the caller keeps is bumped
   * so a drawing begun before the reset cannot publish hits of the place it undoes. The hits as last drawn
   * stand until the next draw publishes its own. Only then, outside the lock, does the store forget the
   * place, through the owner's Forget. The panel (PerformancePanel.cpp) and the tests drive this same
   * operation, over the store each offers.
   */
  template <typename Mutex, typename MakeGuard>
  void ApplyPlaceResetNow(
    PanelPointer& press,
    GestureOwner& owner,
    const PanelState snapshot,
    std::uint64_t& layoutGeneration,
    PlaceStore& store,
    Mutex& mutex,
    MakeGuard&& makeGuard
  )
  {
    {
      auto guard = makeGuard(mutex);
      static_cast<void>(press.Reconcile(snapshot, owner));
      press.ResetPlace();
      owner.Invalidate();
      ++layoutGeneration;
    }
    PanelPlace::Forget(store);
  }

  /**
   * Claims an asked reset (`ren_PerformancePanelReset`, on any thread) exactly once, and where the claim
   * landed applies it through ApplyPlaceResetNow above. False: nobody asked, or another entry claimed the
   * one ask first. The snapshot embodied is the caller's entry snapshot, passed through unchanged.
   */
  template <typename Mutex, typename MakeGuard>
  [[nodiscard]] bool ApplyClaimedPlaceReset(
    PanelPointer& press,
    GestureOwner& owner,
    const PanelState snapshot,
    std::uint64_t& layoutGeneration,
    PlaceStore& store,
    Mutex& mutex,
    MakeGuard&& makeGuard
  )
  {
    if (!PanelPlace::ClaimReset()) {
      return false;
    }
    ApplyPlaceResetNow(press, owner, snapshot, layoutGeneration, store, mutex, makeGuard);
    return true;
  }

  /**
   * The deferred owner of a place a cancelled drag had reached, written once: under the caller's lock the
   * caller's entry snapshot is embodied first, so a place the embodying itself kept pending is the one
   * taken, and the pending snapshot is taken there; outside the lock it is written through the owner, whose
   * generation refuses it where a reset landed between the taking and the write. The frame sync (and the
   * panel's end, with a fresh snapshot) is this operation's caller, never a visibility, focus or
   * hidden-dispatch step. Answers whether the snapshot was still current.
   */
  template <typename Mutex, typename MakeGuard>
  [[nodiscard]] bool SavePendingPlace(
    PanelPointer& press,
    GestureOwner& owner,
    const PanelState snapshot,
    PlaceStore& store,
    Mutex& mutex,
    MakeGuard&& makeGuard
  )
  {
    PlaceSnapshot pending;
    {
      auto guard = makeGuard(mutex);
      static_cast<void>(press.Reconcile(snapshot, owner));
      pending = press.TakePendingPlace();
    }
    return press.SavePlace(store, pending);
  }

  /**
   * What a shown mouse message decided about the place, applied as PerformancePanel.cpp applies it after
   * its lock: a valid let-go's snapshot is saved through the owner, and a reset the message decided (a
   * double click on the dots) goes through ApplyPlaceResetNow above. The clicked tab itself is the
   * caller's to fire.
   */
  template <typename Mutex, typename MakeGuard>
  void ApplyMousePlaceOutcome(
    const MouseOutcome& outcome,
    PanelPointer& press,
    GestureOwner& owner,
    const PanelState snapshot,
    std::uint64_t& layoutGeneration,
    PlaceStore& store,
    Mutex& mutex,
    MakeGuard&& makeGuard
  )
  {
    if (outcome.savePlaceNow) {
      static_cast<void>(press.SavePlace(store, *outcome.savePlaceNow));
    }
    if (outcome.resetPlace) {
      ApplyPlaceResetNow(press, owner, snapshot, layoutGeneration, store, mutex, makeGuard);
    }
  }

  /**
   * One mouse message while the snapshot shows the panel closed, answered over the gesture token alone:
   * a new left press supersedes the ownership it replaces, valid or already ended, and reaches the
   * game; the release that matches an owned press is the panel's and ends the pairing with no action;
   * every other message passes and touches nothing. No lock and no hit scan belong to this decision.
   */
  inline bool ClosedPanelMouse(
    const unsigned message,
    GestureOwner& owner
  ) noexcept
  {
    if (message == kLeftButtonDown || message == kLeftButtonDoubleClick) {
      static_cast<void>(owner.Release());
      return false;
    }
    if (message != kLeftButtonUp) {
      return false;
    }
    return owner.Release() != GestureState::None;
  }

  /**
   * The named visibility change on the word alone, by compare-and-swap from any thread: setting the
   * value already standing spends no revision, so it cannot end a press its player is still holding.
   * The token's validity, the visual press and the hits follow when the owner embodies the new
   * revision at its next entry (PanelPointer::Reconcile). No preference is written here. Each named
   * change answers the snapshot it itself produced, so its caller reports that state, never a reread.
   */
  inline PanelState ApplyVisibility(
    PanelStateWord& state,
    const bool target
  ) noexcept
  {
    return state.SetShown(target);
  }

  /**
   * The console's toggle form, taken as a toggle by the word change itself, not as a value read
   * before it: the value it flips is the value standing when the swap runs.
   */
  inline PanelState ApplyToggleVisibility(
    PanelStateWord& state
  ) noexcept
  {
    return state.ToggleShown();
  }

  /**
   * Shift+F11's change of both bits in one revision: the large window on the tab already chosen, the
   * small panel expanded to it, or the large window closed. The chosen tab is never changed here.
   */
  inline PanelState ApplyToggleLarge(
    PanelStateWord& state
  ) noexcept
  {
    return state.ToggleLargePanel();
  }

  /**
   * The named form change on the word alone: an actual change spends a revision the owner embodies at
   * its next entry, ending the press it holds and stranding its hits until published again. Setting
   * the form already standing changes nothing, and a press it holds stays valid.
   */
  inline PanelState ApplyPanelLarge(
    PanelStateWord& state,
    const bool target
  ) noexcept
  {
    return state.SetLarge(target);
  }

  inline PanelState ApplyTogglePanelLarge(
    PanelStateWord& state
  ) noexcept
  {
    return state.ToggleLarge();
  }

  /**
   * The window lost focus: validity and drag end at once, ownership stays for the matching release, and
   * nothing is written. The caller holds the lock in production.
   */
  inline void ApplyFocusLost(
    PanelPointer& press,
    GestureOwner& owner
  ) noexcept
  {
    owner.Invalidate();
    press.LostFocus();
  }
} // namespace moho::perfpanel
