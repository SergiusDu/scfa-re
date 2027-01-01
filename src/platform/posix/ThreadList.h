// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace platform::posix
{
  template <class Id>
  struct ThreadList
  {
    std::vector<Id> ids;
    bool whole = false; ///< whether no thread is missing, as far as the system tells
  };

  /**
   * The ids of all threads of a process, from a list of the kernel that can end too early.
   *
   * When the thread at which Linux stands in /proc/self/task ends in that moment, the list ends there, without an error
   * and without the threads behind it (`next_tid` in https://github.com/torvalds/linux/blob/v7.0/fs/proc/base.c): one
   * list in a hundred while others end. So a list counts as whole only when both hold, and is read again otherwise:
   * - It has as many threads as there were before it.
   * - Each thread in it still lives after it. One that ends leaves the count a moment before the list, so a list that
   *   ends at it can have as many.
   *
   * `count` gives the number of threads, or 0 where the system doesn't say it; `read` gives the list; `lives` says
   * whether a thread is still there. The thread that ends can stand half taken down for a moment, and several lists in
   * a row end at it. A list that stays the same for `patience` readings is returned and not called whole: a system
   * that counts in another way would keep the caller here for ever, and one that takes the processor away from the
   * thread that ends can do it for that long. An empty list is never whole, as the caller is a thread itself.
   */
  template <class Id, class Count, class Read, class Lives>
  [[nodiscard]] ThreadList<Id> WholeThreadList(
    const Count& count,
    const Read& read,
    const Lives& lives,
    const std::size_t patience = 1000
  )
  {
    std::vector<Id> before;
    for (std::size_t same = 0;;) {
      const std::size_t threads = count();
      std::vector<Id> ids = read();
      if (!ids.empty() && ids.size() >= threads && std::ranges::all_of(ids, lives)) {
        return {std::move(ids), true};
      }
      same = ids == before ? same + 1 : 0;
      if (same >= patience) {
        return {std::move(ids), false};
      }
      before = std::move(ids);
    }
  }
} // namespace platform::posix
