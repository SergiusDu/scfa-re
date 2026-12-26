// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Each configure tries the options of cmake/settings with its compiler and linker, and looks whether they have their
// effect (cmake/options/try-settings.cmake). It plants an option that is missing at each run; here is that nobody
// switches the look off, nor the check of the math functions that the simulation calls
// (cmake/engine/gates/MathCalls.h).
#include "Rules.h"

namespace
{
  using namespace rules;

  constexpr const char* kTry = "cmake/options/try-settings.cmake";
  constexpr const char* kEntry = "CMakeLists.txt";
  constexpr const char* kLibm = "cmake/engine/gates/libm.cmake";
  constexpr const char* kSlow = "an option that does nothing is seen by nobody: the game runs as before, only slower";

  constexpr const char* kOrder =
    "the static initializers could run in another order than on other systems, and the players would leave each "
    "other's game";

  constexpr const char* kMath =
    "the simulation could call the system's sin or cos, which are not the same on every system, and the players would "
    "leave each other's game";

  constexpr const char* kMemory =
    "C++'s library on a Mac could take memory from the engine and give it to the system, which ends the game";

  constexpr const char* kRegisters =
    "a 32-bit game on a Mac with Apple silicon could compute with a wrong register, and its player would leave the "
    "others' game";

  const std::vector<Need> kNeeds{
    {"cmake/engine/gates/x87-registers.cmake",
     "scfa_check_x87_registers",
     "add_custom_command",
     {"TARGET", "${program}", "POST_BUILD"},
     kRegisters},
    {"cmake/engine/gates/x87-registers.cmake",
     "scfa_check_x87_registers",
     "set_property",
     {"LINK_DEPENDS", "${script}", "$<TARGET_FILE:scfa_x87_registers>"},
     "after an edit there a program that is linked already would not be looked at again"},
    {"cmake/engine/gates/x87-registers.cmake", "", "if", {"NOT", "results", "STREQUAL", "0;1"}, kRegisters},
    {"cmake/engine/gates/x87-registers.cmake", "", "message", {"FATAL_ERROR", "*SCFA_X87*"}, kRegisters},
    {"src/CMakeLists.txt", "", "scfa_check_x87_registers", {"headless"}, kRegisters},
    {"src/CMakeLists.txt", "", "scfa_check_x87_registers", {"scfa_main"}, kRegisters},
    {kEntry, "", "scfa_check_x87_registers", {"scfa_x87_block_tests"}, kRegisters},
    {"cmake/engine/memory-functions.cmake",
     "scfa_check_memory_functions",
     "add_custom_command",
     {"TARGET", "${program}", "POST_BUILD"},
     kMemory},
    {"cmake/engine/memory-functions.cmake",
     "scfa_check_memory_functions",
     "set_property",
     {"LINK_DEPENDS", "${script}"},
     "after an edit there a program that is linked already would not be looked at again"},
    {"cmake/engine/memory-functions.cmake",
     "scfa_check_memory_functions",
     "set",
     {"object", "*$<TARGET_OBJECTS:scfa_sim>*"},
     "a test has the engine as one archive, so a look among the inputs of its link finds nothing and stops each "
     "release "
     "for a Mac"},
    {"cmake/engine/memory-functions.cmake", "", "if", {"NOT", "shown", "STREQUAL", "defined"}, kMemory},
    {"cmake/programs/tools.cmake",
     "scfa_add_simulation_tools",
     "scfa_check_memory_functions",
     {"scfa_registration_dump_sim"},
     kMemory},
    {kEntry, "", "scfa_check_memory_functions", {"scfa_library_memory_tests"}, kMemory},
    {"cmake/launch/release/macos.cmake",
     "scfa_release_pack",
     "scfa_run_logged",
     {"cmake", "--build", "${build}", "--target", "scfa_library_memory_tests"},
     kMemory},
    {"cmake/launch/release/macos.cmake",
     "scfa_release_pack",
     "scfa_run_logged",
     {"${build}/scfa_library_memory_tests"},
     kMemory},
    {kEntry, "", "scfa_add_libm_gate", {"headless", "scfa_client", "server"}, kMath},
    {kLibm, "scfa_add_libm_gate", "foreach", {"program", "IN", "LISTS", "ARGN"}, kMath},
    {kLibm, "scfa_add_libm_gate", "list", {"APPEND", "programs", "${program}"}, kMath},
    {kLibm, "scfa_add_libm_gate", "scfa_need_math_check", {"scfa_sim_libm_gate", "${programs}"}, kMath},
    {"cmake/options/apply-settings.cmake", "", "include", {"${CMAKE_CURRENT_LIST_DIR}/try-settings.cmake"}, kSlow},
    {kTry, "", "_scfa_try_settings", {}, kSlow},
    {kTry,
     "_scfa_try_settings",
     "_scfa_try_run",
     {"wrong", "call", "square", "library", "c", "call_without", "square_without", "first", "second"},
     "an option that the compiler does not know would be left out without a word"},
    {kTry,
     "_scfa_try_settings",
     "_scfa_try_run",
     {"wrong", "link", "link_without", "link_order", "link_turned"},
     "an option that the linker does not know would be left out without a word"},
    {kTry, "_scfa_try_settings", "if", {"NOT", "found", "STREQUAL", "direct"}, kSlow},
    {"cmake/programs/headless.cmake", "scfa_add_headless", "scfa_check_start_order", {"headless"}, kOrder},
    {"cmake/programs/server.cmake", "scfa_add_server", "scfa_check_start_order", {"server"}, kOrder},
    {"cmake/programs/client.cmake", "scfa_add_client", "scfa_check_start_order", {"scfa_client"}, kOrder},
    {"src/CMakeLists.txt", "", "scfa_check_start_order", {"headless"}, kOrder},
    {"src/CMakeLists.txt", "", "scfa_check_start_order", {"scfa_main"}, kOrder},
    {"cmake/engine/start-order.cmake",
     "scfa_check_start_order",
     "add_custom_command",
     {"TARGET", "${program}", "POST_BUILD"},
     kOrder},
    {"cmake/engine/start-order.cmake", "", "elseif", {"wrong"}, kOrder},
    {"cmake/engine/start-order.cmake", "", "foreach", {"phase", "early", "ordinary"}, kOrder},
    {"cmake/engine/start-order.cmake",
     "scfa_check_start_order",
     "set_property",
     {"LINK_DEPENDS", "*cmake/engine/start-order.cmake"},
     "after an edit there a program that is linked already would not be looked at again"},
    {kTry,
     "_scfa_try_settings",
     "elseif",
     {"NOT", "without", "STREQUAL", "indirect"},
     "the look could be blind, and would find every option right"},
    {kTry,
     "_scfa_try_settings",
     "if",
     {"NOT", "order", "STREQUAL", "First;Second", "OR", "NOT", "turned", "STREQUAL", "Second;First"},
     kOrder},
  };

  TEST(
    EffectRules,
    TheSettingsAreTriedAtEachConfigure
  )
  {
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kNeeds);
    });
  }

  /** Programs that link the simulation and are for the project alone. Every other one is for players and servers. */
  constexpr const char* kForUsAlone =
    R"(scfa_\w+_tests|scfa-sim-link|scfa_(server_probe|netbench|registration_dump(_sim)?|terrain_check)|\$\{\w+\})";

  /** The programs that players and servers run, each with the file that describes it. */
  const std::vector<std::pair<const char*, const char*>> kGames{
    {"cmake/programs/server.cmake", "server"},
    {"cmake/programs/headless.cmake", "headless"},
    {"cmake/programs/client.cmake", "scfa_client"},
    {"src/CMakeLists.txt", "server"},
    {"src/CMakeLists.txt", "headless"},
    {"src/CMakeLists.txt", "scfa_main"},
  };

  /** Whether `command` links the simulation: by its name, or by a list that a function scfa_<name>_engine has given. */
  bool LinksSimulation(
    const Commands& commands,
    const Command& command
  )
  {
    static const std::regex byName("scfa_(sim|engine)");
    static const std::regex list(R"(scfa_\w+_engine)");
    return command.Has(byName) || std::ranges::any_of(commands, [&](const Command& other) {
      return other.function == command.function && std::regex_match(other.name, list) &&
        Line(command).contains("${" + other.At(0) + "}");
    });
  }

  /** The programs that players or servers run and that go without the look at their order or their math functions. */
  Breaches GamesWithoutAnEffectCheck(
    const Texts& texts
  )
  {
    Breaches breaches;
    const Commands inEntry = CommandsOf({*texts.find(kEntry)}, ".*");
    const Command* const math = FindCommand(inEntry, "", "^scfa_add_libm_gate ");
    std::set<std::string> games;
    for (const auto& [file, text] : texts) {
      if (!std::regex_match(file, std::regex(R"(cmake/programs/[\w-]+\.cmake|src/CMakeLists\.txt)"))) {
        continue;
      }
      const Commands commands = CommandsOf({{file, text}}, ".*");
      for (const Command& command : commands) {
        const std::string name = command.At(0);
        if (
          command.name != "target_link_libraries" || !LinksSimulation(commands, command) ||
          std::regex_match(name, std::regex(kForUsAlone)) ||
          FindCommand(commands, command.function, "^add_executable " + name + "( |$)") == nullptr ||
          !games.insert(file + name).second
        ) {
          continue;
        }
        if (FindCommand(commands, command.function, "^scfa_check_start_order " + name + "$") == nullptr) {
          breaches.push_back(
            {file,
             command.line,
             name + " links the simulation without a look at its order",
             kOrder,
             "Write scfa_check_start_order(" + name + ") below it"}
          );
        }
        if (
          file.starts_with("cmake/") &&
          FindCommand(commands, command.function, "^scfa_check_memory_functions " + name + "$") == nullptr
        ) {
          breaches.push_back(
            {file,
             command.line,
             name + " links the simulation without a look at its operator new and delete",
             kMemory,
             "Write scfa_check_memory_functions(" + name + ") below it"}
          );
        }
        if (file.starts_with("cmake/") && (math == nullptr || !(" " + Line(*math) + " ").contains(" " + name + " "))) {
          breaches.push_back(
            {file,
             command.line,
             name + " links the simulation without the check of its math functions",
             kMath,
             "Add it to the programs of scfa_add_libm_gate in CMakeLists.txt"}
          );
        }
      }
    }
    for (const auto& [file, name] : kGames) {
      if (!games.contains(std::string(file) + name)) {
        breaches.push_back({file, 0, std::string(name) + " is no longer found", kOrder, "Read it anew here"});
      }
    }
    return breaches;
  }

  TEST(
    EffectRules,
    EachGameIsLookedAt
  )
  {
    ExpectKept(GamesWithoutAnEffectCheck);
  }

  TEST(
    EffectRules,
    EachGameIsLookedAt_FindsEachWithout
  )
  {
    const char* const headless = "cmake/programs/headless.cmake";
    const char* const server = "cmake/programs/server.cmake";
    const char* const client = "cmake/programs/client.cmake";
    for (const auto& [file, name] : kGames) {
      const std::string call = "scfa_check_start_order(" + std::string(name) + ")";
      ExpectFound(GamesWithoutAnEffectCheck, Planted(Checkout(), file, call, ""), file, "without a look at its order");
    }
    ExpectFound(
      GamesWithoutAnEffectCheck,
      Planted(Checkout(), client, "scfa_client PRIVATE ${engine}", "scfa_client PRIVATE ${objects}"),
      client,
      "scfa_client is no longer found"
    );
    for (const auto& [file, name] :
         {std::pair{server, "server"}, std::pair{headless, "headless"}, std::pair{client, "scfa_client"}}) {
      const std::string call = "scfa_check_memory_functions(" + std::string(name) + ")";
      ExpectFound(GamesWithoutAnEffectCheck, Planted(Checkout(), file, call, ""), file, "operator new");
    }
    ExpectFound(
      GamesWithoutAnEffectCheck, Planted(Checkout(), kEntry, " scfa_client server)", " scfa_client)"), server, "server"
    );
    Texts more = Checkout();
    more[headless] += "\nadd_executable(scfa_new a.cpp)\ntarget_link_libraries(scfa_new PRIVATE scfa_sim)\n";
    ExpectFound(GamesWithoutAnEffectCheck, more, headless, "scfa_new");
  }

  TEST(
    EffectRules,
    TheSettingsAreTriedAtEachConfigure_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }
} // namespace
