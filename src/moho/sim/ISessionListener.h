// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class CWldSession;

  class ISessionListener
  {
  public:
    /**
     * Subscribes the listener to the new session's broadcaster; the session
     * loader passes the active session.
     */
    virtual void AttachToSessionListenerLane(CWldSession* session) = 0;

    /**
     * Unsubscribes the listener when the session is torn down.
     */
    virtual void DetachFromSessionListenerLane(CWldSession* session) = 0;

    /**
     * Added in our engine implementation: hears that this session's teardown is about to drain
     * its driver's last syncs, while the session and driver still stand. Listeners that keep a
     * fact of the session as it stands take it here; the detach above follows the drain.
     */
    virtual void BeforeSessionTeardownDrain(
      CWldSession*
    )
    {}
  };
} // namespace moho
