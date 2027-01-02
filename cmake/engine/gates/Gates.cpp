// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The checks of a build that read many files, in one process for all of them on all processors.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers

/* The checks of a build that read many files: one process for all of them, on all processors. cmake/engine/gates/gates.cmake
 * builds it for the machine that builds, and starts it only when a file that it reads has changed.
 *
 *   scfa_gates math-calls   <name>=<value>...   MathCalls.h
 *   scfa_gates x87-includes <name>=<value>...   X87Includes.h
 *   scfa_gates canonical-link-paths           UTF-8 paths on standard input
 *
 * Of a pull request. cmake/engine/gates/check-sources.cmake builds and starts it, for the workflows and for `scfa check`:
 *
 *   scfa_gates platform-macros  root=<checkout> [file=<path> | base=<commit> head=<commit>]   platform-macro-check.h
 *   scfa_gates nothrow-new      root=<checkout> [file=<path> | base=<commit> head=<commit>]   nothrow-new-check.h
 *   scfa_gates shared-fields    root=<checkout> [file=<path> | base=<commit> head=<commit>]   shared-field-check.h
 *   scfa_gates license-line     root=<checkout> [file=<path>]                                 license-line-check.h
 *   scfa_gates faf-game root=<checkout> branches=<list>                               faf-game-version-check.h
 *
 * Ends with 0 when nothing is refused.
 */

#include "canonical-link-paths.h"
#include "faf-game-version-check.h"
#include "file-free-of-scanners.h"
#include "license-line-check.h"
#include "MathCalls.h"
#include "gate-options.h"
#include "host-system.h"
#include "nothrow-new-check.h"
#include "platform-macro-check.h"
#include "shared-field-check.h"
#include "source-file-lines.h"
#include "X87Includes.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <format>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace
{
  using scfa::gates::Failure;
  using scfa::gates::Words;

  /**
   * GitHub shows a line that begins so beside the place that it names.
   */
  bool OnGitHub()
  {
    const char* const actions = std::getenv("GITHUB_ACTIONS");
    return actions != nullptr && std::string_view(actions) == "true";
  }

  bool NothingFound(
    const scfa::gates::source::Finds& finds,
    const std::string& check,
    std::string_view help
  )
  {
    for (const scfa::gates::source::Find& find : finds) {
      std::cout << scfa::gates::source::Told(find, OnGitHub()) << '\n';
    }
    if (finds.empty()) {
      std::cout << check << ": nothing to fix\n";
    } else {
      std::cout << check << ": " << finds.size() << " to fix; " << help << '\n';
    }
    return finds.empty();
  }

  /**
   * The checks of a pull request, which read the sources: whether nothing is refused, or nothing when <check> is none.
   */
  std::optional<bool> PassesInSources(
    scfa::gates::System& system,
    const std::string& check,
    const scfa::gates::GateOptions& options
  )
  {
    namespace gates = scfa::gates;
    struct LineCheck
    {
      std::string_view name;
      const gates::source::LineRule& rule;
      const char* help;
    };
    const LineCheck lineChecks[] = {
      {"platform-macros", gates::platform_macros::Rule(), "src/platform/PlatformDefines.h lists the macros"},
      {"nothrow-new", gates::nothrow_new::Rule(), "cmake/engine/gates/nothrow-new-check.h says what to write instead"},
      {"shared-fields", gates::shared_fields::Rule(), "cmake/engine/gates/shared-field-check.h says why"},
    };
    if (const auto found = std::ranges::find(lineChecks, check, &LineCheck::name); found != std::end(lineChecks)) {
      const gates::source::Question question{
        .root = options.Get("root"),
        .file = options.GetOr("file", ""),
        .base = options.GetOr("base", ""),
        .head = options.GetOr("head", ""),
      };
      return NothingFound(gates::source::Check(system, found->rule, question), check, found->help);
    }
    if (check == "license-line") {
      return NothingFound(
        gates::license::Check(system, options.Get("root"), options.GetOr("file", "")),
        check,
        "cmake/engine/gates/license-line-check.h says where it stands"
      );
    }
    if (check == "faf-game") {
      const gates::faf_version::Answer answer =
        gates::faf_version::Check(system, options.Get("root"), gates::ListIn(system, options.Get("branches")));
      for (const std::string& line : answer.seen) {
        std::cout << line << '\n';
      }
      for (const std::string& line : answer.refused) {
        std::cout << (OnGitHub() ? "::error::" : "") << line << '\n';
      }
      return answer.refused.empty();
    }
    return std::nullopt;
  }

  /**
   * Looks, prints, and says whether nothing is refused.
   */
  bool Passes(
    scfa::gates::System& system,
    const std::string& check,
    const std::string& program,
    const scfa::gates::GateOptions& options
  )
  {
    Words refused;
    std::string passed;
    std::string title;
    if (check == "math-calls") {
      const scfa::gates::math::Question question{
        .program = program,
        .nm = options.Get("nm"),
        .objdump = options.Get("objdump"),
        .compiler = options.Get("compiler"),
        .target = options.GetOr("target", ""),
        .allowed = options.Get("allowed"),
        .planted = options.Get("planted"),
        .objects = scfa::gates::ListIn(system, options.Get("objects")),
        .facts = options.Get("facts"),
      };
      scfa::gates::math::Answer answer = scfa::gates::math::Check(system, question);
      refused = std::move(answer.refused);
      passed = std::format(
        "{} objects and the planted one, {} of them looked at: no unreviewed call of the system's math",
        question.objects.size(),
        answer.looked
      );
      title = std::format("calls of the system's math that {} does not name", question.allowed);
    } else if (check == "x87-includes") {
      const Words files = scfa::gates::ListIn(system, options.Get("files"));
      refused = scfa::gates::x87::Check(system, options.Get("root"), files);
      passed = std::format("{} sources include the software x87 as they should", files.size());
      title = "the layers of the software x87 (docs/development/X87_MATH.md, Compiler settings)";
    } else {
      throw Failure("there is no such check");
    }
    if (refused.empty()) {
      std::cout << check << ": " << passed << '\n';
      return true;
    }
    std::cout << check << ": " << title << ":\n";
    for (const std::string& line : refused) {
      std::cout << "  " << line << '\n';
    }
    return false;
  }
} // namespace

int main(
  int count,
  char** words
)
{
  const std::string check = count > 1 ? words[1] : "";
  try {
    if (check == "canonical-link-paths" && count == 2) {
      return scfa::gates::WriteCanonicalLinkPaths() ? 0 : 1;
    }
    scfa::gates::HostSystem system;
    const scfa::gates::GateOptions options(std::max(count - 2, 0), words + std::min(count, 2));
    const std::optional<bool> sources = PassesInSources(system, check, options);
    return sources.value_or(false) || (!sources && Passes(system, check, words[0], options)) ? 0 : 1;
  } catch (const std::exception& error) {
    std::cout << check << ": " << error.what() << '\n';
    return 1;
  }
}
