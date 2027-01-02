// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: see the header.

#include "moho/render/PerformancePanelPlace.h"

#include <mutex>

#include "lua/LuaObject.h"
#include "moho/console/CConCommand.h"
#include "moho/console/CConFunc.h"
#include "moho/misc/StartupHelpers.h"

namespace moho::perfpanel
{
  namespace
  {
    // A script of the simulation can call this too, so it only asks: the reset waits for a lock and writes a file.
    CConFunc gCConFunc_ren_PerformancePanelReset(
      "ren_PerformancePanelReset",
      "Puts the performance panel back to its own place, after it was moved by the dots beside its arrow. So does a "
      "double click on the dots.",
      [](const fa::vector<fa::string>&) {
        gPlaceResetAsked.store(true, std::memory_order_release);
      }
    );

    constexpr const char* kPlacePreference = "Windows.PerformancePanel";
    constexpr const char* kPlaceRightPreference = "Windows.PerformancePanel.right";
    constexpr const char* kPlaceTopPreference = "Windows.PerformancePanel.top";

    /**
     * The preferences as the place owner's store: the one adapter between the place and the file. It stands
     * here, in a file the engine-linked tests link, not in PerformancePanel.cpp, which no test links, so a
     * test can observe keep, read and forget on a real preferences object of its own.
     */
    class PreferredPlace final : public PlaceStore
    {
    public:
      [[nodiscard]] std::optional<Place> Read() override
      {
        IUserPrefs* const prefs = USER_GetPreferences();
        return prefs == nullptr
          ? std::nullopt
          : PlaceFrom(prefs->GetNumber(kPlaceRightPreference, -1.0f), prefs->GetNumber(kPlaceTopPreference, -1.0f));
      }

      /**
       * Writes the place at once, as the interface does with its options: a game that crashes keeps it too.
       */
      void Keep(
        const std::optional<Place> place
      ) override
      {
        IUserPrefs* const prefs = USER_GetPreferences();
        if (prefs == nullptr) {
          return;
        }
        if (place) {
          prefs->SetNumber(kPlaceRightPreference, place->right);
          prefs->SetNumber(kPlaceTopPreference, place->top);
        } else {
          const std::lock_guard<std::recursive_mutex> lock(USER_PreferencesLock()); // the nil is of its Lua state
          LuaPlus::LuaObject nothing;
          nothing.AssignNil(static_cast<LuaPlus::LuaState*>(prefs->GetState()));
          prefs->SetObject(kPlacePreference, &nothing);
        }
        USER_SavePreferences();
      }
    };

    PreferredPlace sPreferredPlace;
  } // namespace

  PlaceStore& PreferredPlaceStore()
  {
    return sPreferredPlace;
  }
} // namespace moho::perfpanel
