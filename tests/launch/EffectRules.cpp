// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Each configure tries the options of cmake/settings with its compiler and linker, and looks whether they have their
// effect (cmake/options/try-settings.cmake). It plants an option that is missing at each run; here is that nobody
// switches the look off, nor the check of the math functions that the simulation calls
// (cmake/engine/gates/MathCalls.h).
#include "Rules.h"
#include "TextWords.h"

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

  constexpr const char* kHandlers =
    "the compiler could copy the instructions of the Lua interpreter into each other: the game runs as before, only "
    "slower";

  const std::vector<Need> kNeeds{
    {"cmake/engine/lua-handler-sizes.cmake",
     "scfa_check_lua_handler_sizes",
     "scfa_step",
     {"AFTER", "${program}"},
     kHandlers},
    {"cmake/engine/lua-handler-sizes.cmake",
     "scfa_check_lua_handler_sizes",
     "set_property",
     {"LINK_DEPENDS", "${script}"},
     "after an edit there a program that is linked already would not be looked at again"},
    {"cmake/engine/lua-handler-sizes.cmake", "", "if", {"size", "GREATER", "most"}, kHandlers},
    {"cmake/programs/headless.cmake", "scfa_add_headless", "scfa_check_lua_handler_sizes", {"headless"}, kHandlers},
    {"cmake/programs/server.cmake", "scfa_add_server", "scfa_check_lua_handler_sizes", {"server"}, kHandlers},
    {"cmake/programs/client.cmake", "scfa_add_client", "scfa_check_lua_handler_sizes", {"scfa_client"}, kHandlers},
    {"cmake/engine/gates/x87-registers.cmake",
     "scfa_check_x87_registers",
     "add_custom_command",
     {"TARGET", "${program}", "POST_BUILD"},
     kRegisters},
    {"cmake/engine/gates/x87-registers.cmake",
     "scfa_check_x87_registers",
     "set_property",
     {"LINK_DEPENDS", "${script}", "${reader}"},
     "after an edit there a program that is linked already would not be looked at again"},
    {"cmake/engine/gates/x87-registers.cmake", "", "if", {"NOT", "results", "STREQUAL", "0;1"}, kRegisters},
    {"cmake/engine/gates/x87-registers.cmake", "", "message", {"FATAL_ERROR", "*SCFA_X87*"}, kRegisters},
    {"cmake/programs/headless.cmake",
     "_scfa_finish_headless_on_windows",
     "scfa_check_x87_registers",
     {"headless"},
     kRegisters},
    {"cmake/programs/windows-client.cmake",
     "scfa_add_windows_client",
     "scfa_check_x87_registers",
     {"scfa_main"},
     kRegisters},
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
    {"cmake/options/apply-settings.cmake",
     "scfa_apply_compiler_and_linker_settings",
     "include",
     {"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/try-settings.cmake"},
     kSlow},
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
    {kTry,
     "_scfa_try_settings",
     "scfa_library_is_a_part_of_the_game",
     {"${with_the_row}", "${without_the_row}"},
     "the C++ library could be left out of what the linker optimizes: the game runs as before, only slower"},
    {kTry,
     "_scfa_try_settings",
     "scfa_library_has_the_processor_of_the_game",
     {"${SCFA_PROCESSOR_USED}"},
     "the C++ library could be made for another processor than the game"},
    {"cmake/deps/cxx-library/make-once-for-windows.cmake",
     "_scfa_make_llvm_project",
     "scfa_judge_configure_of_the_cxx_library",
     {"${what}", "${answers}"},
     "in a folder with a blank in its name LLVM would take each answer for a no, and make other math functions"},
    {"cmake/deps/cxx-library/runtime-sources.cmake",
     "scfa_runtime_patches",
     "set",
     {"patches", "*/folder-with-a-blank.patch"},
     "the library is made without the folder-with-a-blank patch, and a folder with a blank in its name breaks it"},
    {"cmake/deps/cxx-library/runtime-sources.cmake",
     "scfa_runtime_patches",
     "list",
     {"PREPEND", "patches", "*/windows-runtime.patch"},
     "the Windows library is made without its runtime patch, only slower, on every system that makes it"},
    {"cmake/deps/cxx-library/make-once-for-windows.cmake",
     "_scfa_make_cxx_library",
     "scfa_look_at_finished_cxx_library",
     {"${made}", "${layer}", "${work}", "${system}", "${triple}"},
     "a library that differs from computer to computer, or traces each throw, would go into every game"},
    {"cmake/programs/headless.cmake", "scfa_add_headless", "scfa_check_start_order", {"headless"}, kOrder},
    {"cmake/programs/server.cmake", "scfa_add_server", "scfa_check_start_order", {"server"}, kOrder},
    {"cmake/programs/client.cmake", "scfa_add_client", "scfa_check_start_order", {"scfa_client"}, kOrder},
    {"cmake/programs/live-headless.cmake",
     "scfa_add_headless_live",
     "scfa_check_start_order",
     {"headless_live"},
     kOrder},
    {"cmake/programs/windows-client.cmake", "scfa_add_windows_client", "scfa_check_start_order", {"scfa_main"}, kOrder},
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
     "elseif",
     {"NOT", "${control_call};unused", "STREQUAL", "kept_unused"},
     "the unused code could disappear from the fixture before the linker checks it"},
    {kTry,
     "_scfa_try_settings",
     "if",
     {"dropped", "AND", "NOT", "row|drop-unused", "IN_LIST", "exchanged"},
     "Apple's linker drops unused code by itself beside bitcode, so that the row could lose its effect unseen"},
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

  /**
   * Programs that link the simulation and are for the project alone. Every other one is for players and servers.
   */
  constexpr const char* kForUsAlone =
    R"(scfa_\w+_tests|scfa-sim-link|scfa_(server_probe|netbench|registration_dump(_sim)?|terrain_check)|\$\{\w+\})";

  /**
   * The programs that players and servers run, each with the file that describes it.
   */
  const std::vector<std::pair<const char*, const char*>> kGames{
    {"cmake/programs/server.cmake", "server"},
    {"cmake/programs/headless.cmake", "headless"},
    {"cmake/programs/client.cmake", "scfa_client"},
    {"cmake/programs/live-headless.cmake", "headless_live"},
    {"cmake/programs/windows-client.cmake", "scfa_main"},
  };

  /**
   * Windows executables that do not link the macOS allocation wrappers.
   */
  const std::set<std::string> kOnWindowsAlone{"scfa_main", "headless_live"};

  /**
   * Whether `command` links the simulation: by its name, or by a list that a function scfa_<name>_engine has given.
   */
  bool LinksSimulation(
    const Commands& commands,
    const Command& command
  )
  {
    const bool byName = std::ranges::any_of(command.words, [](const Word& word) {
      return word.text.contains("scfa_sim") || word.text.contains("scfa_engine");
    });
    constexpr std::string_view start = "scfa_";
    constexpr std::string_view end = "_engine";
    return byName || std::ranges::any_of(commands, [&](const Command& other) {
      return other.function == command.function && other.name.size() > start.size() + end.size() &&
        other.name.starts_with(start) && other.name.ends_with(end) && Line(command).contains("${" + other.At(0) + "}");
    });
  }

  /**
   * The programs that players or servers run and that go without the look at their order or their math functions.
   */
  Breaches GamesWithoutAnEffectCheck(
    const Texts& texts
  )
  {
    Breaches breaches;
    const Commands inEntry = CommandsOf({*texts.find(kEntry)}, ".*");
    const Command* const math = FindCommand(inEntry, "", "^scfa_add_libm_gate ");
    std::set<std::string> games;
    for (const auto& [file, text] : texts) {
      std::string_view name = file;
      const bool programs = Take(name, "cmake/programs/") && name.ends_with(".cmake") && !name.contains('/');
      if (!programs && file != "src/CMakeLists.txt") {
        continue;
      }
      const Commands commands = CommandsOf({{file, text}}, ".*");
      for (const Command& command : commands) {
        const std::string name = command.At(0);
        if (
          command.name != "target_link_libraries" || !LinksSimulation(commands, command) ||
          std::regex_match(name, std::regex(kForUsAlone)) ||
          FindCommand(
            commands, command.function, "^(add_executable|scfa_target|scfa_shipped_program) " + name + "( |$)"
          ) == nullptr ||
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
          file.starts_with("cmake/") && !kOnWindowsAlone.contains(name) &&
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
      GamesWithoutAnEffectCheck,
      Planted(Checkout(), kEntry, " scfa_client server headless_live)", " scfa_client headless_live)"),
      server,
      "math functions"
    );
    ExpectFound(
      GamesWithoutAnEffectCheck,
      Planted(Checkout(), kEntry, " server headless_live)", " server)"),
      "cmake/programs/live-headless.cmake",
      "math functions"
    );
    ExpectFound(
      GamesWithoutAnEffectCheck,
      Planted(Checkout(), kEntry, "headless scfa_main scfa_client", "headless scfa_client"),
      "cmake/programs/windows-client.cmake",
      "scfa_main links the simulation without the check of its math"
    );
    Texts more = Checkout();
    more[headless] += "\nadd_executable(scfa_new a.cpp)\ntarget_link_libraries(scfa_new PRIVATE scfa_sim)\n";
    ExpectFound(GamesWithoutAnEffectCheck, more, headless, "scfa_new");
    more = Checkout();
    more[headless] += "\nscfa_shipped_program(scfa_shipped FOR \"a\" SOURCES "
                      "a.cpp)\ntarget_link_libraries(scfa_shipped PRIVATE scfa_sim)\n";
    ExpectFound(GamesWithoutAnEffectCheck, more, headless, "scfa_shipped");
  }

  TEST(
    EffectRules,
    TheSettingsAreTriedAtEachConfigure_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }
} // namespace
