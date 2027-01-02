// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_MACOS // Mach ports for exceptions

#include <mach/mach.h>
#include <spawn.h>

#include <system_error>
#include <thread>

/**
 * Takes the crashes of a program that is started with its attributes, and of all that this one starts.
 *
 * macOS shows a window and writes a report for each program that crashes. Some tests crash on purpose, to see what the
 * engine says then, so each run of the tests covered the screen of whoever ran them. A program asks the port for its
 * exceptions first, and its children inherit that port. Whoever answers "handled" there ends the matter: the program
 * dies by the same signal, ctest and the test see it, and the system's reporter is not asked.
 *
 * @note A null port in place of this one does not help: the kernel then asks the reporter after all.
 * @see `man posix_spawnattr_setexceptionports_np`, `<mach/exception_types.h>`
 */
class MacCrashTaker
{
public:
  /** Without one of these steps the tests run all the same, and a crash is reported as before. */
  MacCrashTaker()
  {
    const mach_port_t self = mach_task_self();
    mach_port_t port = MACH_PORT_NULL;
    if (
      posix_spawnattr_init(&mAttributes) != 0 ||
      mach_port_allocate(self, MACH_PORT_RIGHT_RECEIVE, &port) != KERN_SUCCESS ||
      mach_port_insert_right(self, port, port, MACH_MSG_TYPE_MAKE_SEND) != KERN_SUCCESS
    ) {
      return;
    }
    try {
      std::thread(Answer, port).detach(); // first: nobody may ask a port that nobody reads
    } catch (const std::system_error&) {
      return;
    }
    mReady = posix_spawnattr_setexceptionports_np(
               &mAttributes, EXC_MASK_CRASH | EXC_MASK_CORPSE_NOTIFY, port, kBehavior, THREAD_STATE_NONE
             ) == 0;
  }

  ~MacCrashTaker()
  {
    if (mAttributes != nullptr) {
      (void)posix_spawnattr_destroy(&mAttributes);
    }
  }

  MacCrashTaker(const MacCrashTaker&) = delete;
  MacCrashTaker& operator=(const MacCrashTaker&) = delete;

  /** For posix_spawn; null when crashes cannot be taken. */
  [[nodiscard]] const posix_spawnattr_t* Attributes() const
  {
    return mReady ? &mAttributes : nullptr;
  }

  static constexpr auto kBehavior = static_cast<exception_behavior_t>(EXCEPTION_DEFAULT | MACH_EXCEPTION_CODES);

private:
  struct Question
  {
    mach_msg_header_t head;
    unsigned char rest[4096]; ///< which thread, which program and why: larger than any of the kernel's messages
  };

  struct Handled
  {
    mach_msg_header_t head;
    NDR_record_t ndr;
    kern_return_t code;
  };

  static void Answer(
    const mach_port_t port
  )
  {
    for (;;) {
      Question question{};
      if (
        mach_msg(&question.head, MACH_RCV_MSG, 0, sizeof(question), port, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL) !=
        MACH_MSG_SUCCESS
      ) {
        continue;
      }
      Handled answer{};
      answer.head.msgh_bits = MACH_MSGH_BITS(MACH_MSGH_BITS_REMOTE(question.head.msgh_bits), 0);
      answer.head.msgh_size = sizeof(answer);
      answer.head.msgh_remote_port = question.head.msgh_remote_port;
      answer.head.msgh_id = question.head.msgh_id + 100; // as MIG numbers the answer to a question
      answer.ndr = NDR_record;
      answer.code = KERN_SUCCESS;
      const kern_return_t sent =
        mach_msg(&answer.head, MACH_SEND_MSG, sizeof(answer), 0, MACH_PORT_NULL, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);
      if (sent == MACH_MSG_SUCCESS) {
        question.head.msgh_remote_port = MACH_PORT_NULL; // the answer has used it up
      }
      mach_msg_destroy(&question.head); // the rights to the thread and the program
    }
  }

  posix_spawnattr_t mAttributes = nullptr;
  bool mReady = false;
};

#endif
