// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Checks that no object of the simulation is compiled with a file of a module that is closed to it.
//
//   scfa_simulation_includes posix <build> <commands of Ninja> <sources> <objects> <record>
//   scfa_simulation_includes windows <build> <commands of Ninja> <sources> <folder of the sources>
//                                    <folder of the target> <objects> <record>
//     records which command makes each object, before one of them runs.
//   scfa_simulation_includes compiled --build <folder> --commands <record> --closed <folder>... [--graph <file>]
//     reads what the compiler has read for each of them.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#what-the-simulation-was-compiled-with
#include "compiled-files/check-compiled-files.h"
#include "configured-commands/configured-commands.h"

#include <iostream>
#include <stdexcept>

namespace scfa::simulation_includes
{
  namespace
  {
    template <class Character>
    CompiledFilesQuestion ReadQuestion(
      const int count,
      Character* const* const arguments
    )
    {
      CompiledFilesQuestion question;
      for (int index = 2; index < count; index += 2) {
        const auto flag = ToUtf8(fs::path(arguments[index]));
        if (index + 1 >= count) {
          throw std::runtime_error("missing path for " + flag);
        }
        const fs::path value(arguments[index + 1]);
        if (flag == "--build" && question.build.empty()) {
          question.build = fs::canonical(value);
        } else if (flag == "--commands" && question.commands.empty()) {
          question.commands = fs::canonical(value);
        } else if (flag == "--graph" && question.graph.empty()) {
          question.graph = fs::absolute(value);
        } else if (flag == "--closed" && value.is_absolute()) {
          question.closed.push_back(PathKey(fs::weakly_canonical(value))); // it may not be there yet
        } else {
          throw std::runtime_error("unknown or duplicate argument " + flag);
        }
      }
      if (question.build.empty() || question.commands.empty() || question.closed.empty()) {
        throw std::runtime_error("expected --build, --commands and absolute --closed paths");
      }
      if (!question.graph.empty()) {
        const auto graph = PathKey(fs::weakly_canonical(question.graph));
        if (
          graph == PathKey(fs::weakly_canonical(question.build / ".ninja_deps")) || graph == PathKey(question.commands)
        ) {
          throw std::runtime_error("the graph output must be separate from its inputs");
        }
      }
      return question;
    }

    template <class Character>
    void RecordCommands(
      const std::string& system,
      const int count,
      Character* const* const arguments
    )
    {
      if ((system != "posix" || count != 7) && (system != "windows" || count != 9)) {
        throw std::runtime_error("expected posix, windows or compiled, and the paths that it takes");
      }
      const auto build = fs::canonical(arguments[2]);
      const NinjaCompileCommands answer(ToUtf8(fs::path(arguments[3])), ReadFile(arguments[3]));
      const auto commands = system == "posix" ? PosixCommands(build, arguments[4], arguments[5], answer.Rows())
                                              : WindowsCommands(
                                                  build,
                                                  fs::weakly_canonical(arguments[5]),
                                                  fs::weakly_canonical(arguments[6]),
                                                  arguments[4],
                                                  arguments[7],
                                                  answer.Rows()
                                                );
      WriteWhole(fs::absolute(arguments[count - 1]), CompileCommandsRecord(commands));
    }

    template <class Character>
    int Run(
      const int count,
      Character* const* const arguments
    )
    {
      try {
        const auto what = count > 1 ? ToUtf8(fs::path(arguments[1])) : "";
        if (what != "compiled") {
          RecordCommands(what, count, arguments);
          return 0;
        }
        const auto question = ReadQuestion(count, arguments);
        const auto checked = CheckCompiledFiles(question);
        std::cout << "Architecture guard: " << checked.objects << " simulation objects and " << checked.precompiled
                  << " precompiled headers have read " << checked.files << " files, and none that is closed to them\n";
        for (const auto& folder : question.closed) {
          if (!fs::exists(folder)) {
            std::cout << "A rule is off: simulation-includes is off until " << ToUtf8(folder) << " is there\n";
          }
        }
        return 0;
      } catch (const std::exception& error) {
        std::cerr << "Architecture guard, includes of the simulation: " << error.what() << '\n';
        return 1;
      }
    }
  } // namespace
} // namespace scfa::simulation_includes

#if defined(_WIN32)
int wmain(
  int count,
  wchar_t** arguments
)
#else
int main(
  int count,
  char** arguments
)
#endif
{
  return scfa::simulation_includes::Run(count, arguments);
}
