// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "function-spelling.h"
#include "System.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <utility>

/**
 * The simulation calls no `sin`, `pow` and the like of the system outside a reviewed list.
 *
 * GUARDED(sim-parity): every function of the simulation's objects that calls one, or takes its address, is in
 *   tests/linux/libm_allowlist.txt.
 *
 * - Why: each system's library rounds them in its own way, so the players would leave each other's game. The simulation
 *   computes them with legacy/math/X87Math.h.
 * - Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#how-the-gates-run
 * - Guard: the planted object of tests/linux/LibmGatePlanted.cpp, in each look, and tests/launch/GateTests.cpp.
 * - To change it: every call of the planted object must still be refused, and an object that changed must be looked at.
 *
 * An object is looked at once. What it calls is kept under the digest of its bytes, whatever its name and its time are,
 * and the list is compared with all that is kept, so a changed list needs no object. Another program, tool or target
 * makes all that is kept worthless.
 *
 * A static initialiser counts like any other function: the simulation reads its constants in every beat. An address in
 * data has no function and is refused, and so is a symbol that no relocation explains.
 *
 * On Windows the objects of the game are looked at, those of its programs without a window among them. The list is the
 * same: a function has one name there and here, but for types of the standard library, which have a line each. On x86 a
 * line of `sinf` allows `sin` too, which the headers make of it there.
 *
 * Not seen: a second call of the same symbol in a function that the list names, as an entry allows the function as a
 * whole, and a call with constant arguments where the compiler puts in the result that it computed itself.
 */
namespace scfa::gates::math
{
  /**
   * The symbol, and the function that calls it, as a demangler writes it.
   */
  using Call = std::pair<std::string, std::string>;
  using Calls = std::set<Call>;

  /**
   * The function of an address that stands in data.
   */
  inline constexpr std::string_view kInData = "(an address in data)";
  /**
   * The function of a symbol that is named and never used.
   */
  inline constexpr std::string_view kUnexplained = "(no call or address found)";

  /**
   * What a check is asked.
   */
  struct Question
  {
    /**
     * This program: another one looks at everything again.
     */
    std::string program;
    /**
     * The tools of the compiler's own release: only they read the objects of ThinLTO.
     */
    std::string nm;
    std::string objdump;
    /**
     * clang itself: its Windows twin `clang-cl` takes no intermediate code.
     */
    std::string compiler;
    /**
     * The compiler's target, "" for the host.
     */
    std::string target;
    /**
     * The file with the reviewed calls.
     */
    std::string allowed;
    /**
     * The object of tests/linux/LibmGatePlanted.cpp, and those of the simulation.
     */
    std::string planted;
    Words objects;
    /**
     * The file that keeps what the objects call.
     */
    std::string facts;
  };

  /**
   * What a check found.
   */
  struct Answer
  {
    /**
     * How many objects were looked at, the planted one included. The others had not changed.
     */
    std::size_t looked = 0;
    /**
     * The calls that nobody reviewed, a line for each.
     */
    Words refused;
  };

  /**
   * Whether the C library has a function of this name whose result differs between systems.
   */
  [[nodiscard]] bool IsMathFunction(std::string_view symbol);

  /**
   * What an object of machine code is, and so how it spells a name of C: Linux and Android; Apple; Windows with 64 and
   * with 32 bits.
   */
  enum class ObjectForm : std::uint8_t
  {
    Elf,
    MachO,
    Coff,
    CoffX86
  };

  /**
   * The calls in what `llvm-objdump -dr --no-show-raw-insn -C` and `llvm-objdump -r` print of one object.
   *
   * @param nameAt the function at an address of a Mach-O object, where Apple's assembler has a label of its own.
   */
  [[nodiscard]] Calls CallsIn(
    std::string_view disassembly, std::string_view relocations, ObjectForm form,
    const std::function<std::string(std::string_view address)>& nameAt
  );

  /**
   * @throws Failure when an object could not be looked at, or when the check no longer sees what is planted.
   */
  [[nodiscard]] Answer Check(System& system, const Question& question);
} // namespace scfa::gates::math
