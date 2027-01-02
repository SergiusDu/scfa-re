// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// `scfa benchmark` (cmake/launch/benchmark, tools/benchmark-report): it times no two builds that differ in more than
// was asked about, and gives no answer that the results do not hold.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#states-and-events
#include "benchmark-report/BuiltProgram.h"
#include "benchmark-report/FilesRead.h"
#include "benchmark-report/MachineCode.h"
#include "benchmark-report/ResultClosure.h"
#include "benchmark-report/PairedRatio.h"
#include "benchmark-report/ResultFile.h"
#include "Rules.h"

#include <algorithm>
#include <array>
#include <format>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

namespace
{
  using namespace benchmark_report;

  // What a machine writes that has measured two pairs of one part.
  std::string Result(
    const std::string_view first = "candidate",
    const std::string_view machine = "1"
  )
  {
    std::string text = "QUESTION|optimize=-O2\nWORK|library\n";
    for (const std::string_view build : {"baseline", "candidate"}) {
      for (const std::string_view fact : FactsOfABuild) {
        text += std::format("BUILD|{}|{}|1a2b\n", build, fact);
      }
    }
    return text + "MACHINE|linux-x64|A processor\nMEASURED-ON|" + std::string(machine) +
      "\nPAIR|pow|baseline|10.0|11.0\nPAIR|pow|" + std::string(first) + "|10.0|11.0\nEND|2\n";
  }

  std::string Without(
    std::string text,
    const std::string_view what
  )
  {
    const auto at = text.find(what);
    EXPECT_NE(at, std::string::npos) << what;
    return text.erase(at, what.size());
  }

  struct WindowsMapSample
  {
    std::string_view sections;
    std::string_view map;
    std::string_view instructions;
    std::string_view difference;
  };

  // Excerpts from the release LLD -Map, llvm-objdump -h and addressed disassembly of a ThinLTO pair.
  // main calls a noinline static private_calculation that adds a volatile operand. The other side XORs it.
  // https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/benchmarking-two-builds.md#the-finished-programs-side-by-side
  constexpr WindowsMapSample WindowsMaps[] = {
    {
      "  0 .text          00000cf6 0000000140001000 TEXT\n"
      "  3 .data          00000099 0000000140004000 DATA\n",
      "Address  Size     Align Out     In      Symbol\n"
      "00001000 00000cf6  4096 .text\n"
      "00001b30 0000001f    16         pair.exe.lto.pair.obj:(.text$main)\n"
      "00001b30 00000000     0                 main\n"
      "00001b30 00000000     0                 main\n"
      "00001b50 00000009    16         pair.exe.lto.pair.obj:(.text$private_calculation)\n"
      "00001b50 00000000     0                 private_calculation\n"
      "00004000 00000099  4096 .data\n"
      "00004038 00000004     4         pair.exe.lto.pair.obj:(.data$operand)\n"
      "00004038 00000000     0                 operand\n",
      "0000000140001000 <.text>:\n"
      "140001b30:     \tpushq\t%rbp\n"
      "140001b4a:     \tjmp\t0x140001b50 <.text+0xb50>\n"
      "140001b4f:     \tint3\n"
      "140001b50:     \tmovl\t%ecx, %eax\n"
      "140001b52:     \taddl\t0x24e0(%rip), %eax      # 0x140004038\n"
      "140001b58:     \tretq\n"
      "140001b59:     \tint3",
      "other        3       3 instructions  private_calculation",
    },
    {
      "  0 .text         00000a4e 00401000 TEXT\n"
      "  3 .data         0000005d 00404000 DATA\n",
      "Address  Size     Align Out     In      Symbol\r\n"
      "00001000 00000a4e  4096 .text\r\n"
      "00001980 00000014    16         pair.exe.lto.pair.obj:(.text$main)\r\n"
      "00001980 00000000     0                 _main\r\n"
      "00001980 00000000     0                 _main\r\n"
      "000019a0 00000009    16         pair.exe.lto.pair.obj:(.text$private_calculation)\r\n"
      "000019a0 00000000     0                 _private_calculation\r\n"
      "00004000 0000005d  4096 .data\r\n"
      "00004020 00000004     4         pair.exe.lto.pair.obj:(.data$operand)\r\n"
      "00004020 00000000     0                 _operand\r\n",
      "00401000 <.text>:\n"
      "  401980:      \tpushl\t%ebp\n"
      "  40198f:      \tjmp\t0x4019a0 <.text+0x9a0>\n"
      "  401994:      \tint3\n"
      "  4019a0:      \tmovl\t%ecx, %eax\n"
      "  4019a2:      \taddl\t0x404020, %eax\n"
      "  4019a8:      \tretl\n"
      "  4019a9:      \tint3",
      "other        3       3 instructions  _private_calculation",
    },
  };
} // namespace

TEST(
  BenchmarkRules,
  OneMachineDecidesNothing
)
{
  constexpr std::array far{0.7}; // twice the time
  EXPECT_EQ(JudgePart(far, 1).verdict, Verdict::NotDecided);
}

TEST(
  BenchmarkRules,
  SeveralMachinesDecide
)
{
  constexpr std::array slower{0.030, 0.031, 0.029, 0.030, 0.032, 0.028};
  constexpr std::array faster{-0.030, -0.031, -0.029, -0.030, -0.032, -0.028};
  constexpr std::array equal{0.001, -0.001, 0.002, -0.002, 0.001, -0.001};
  constexpr std::array apart{0.10, -0.12, 0.05, -0.07, 0.11, -0.06};
  EXPECT_EQ(JudgePart(slower, 1).verdict, Verdict::Slower);
  EXPECT_EQ(JudgePart(faster, 1).verdict, Verdict::Faster);
  EXPECT_EQ(JudgePart(equal, 1).verdict, Verdict::AsFast);
  EXPECT_EQ(JudgePart(apart, 1).verdict, Verdict::NotDecided);
}

/**
 * https://www.itl.nist.gov/div898/handbook/eda/section3/eda3672.htm
 */
TEST(
  BenchmarkRules,
  TheQuantilesAreThoseOfTheTables
)
{
  EXPECT_NEAR(StudentQuantile(0.025, 1), 12.706, 0.001);
  EXPECT_NEAR(StudentQuantile(0.025, 5), 2.571, 0.001);
  EXPECT_NEAR(StudentQuantile(0.025, 30), 2.042, 0.001);
}

TEST(
  BenchmarkRules,
  AResultThatIsNotWholeCountsForNothing
)
{
  EXPECT_EQ(ReadResultFile(Result()).fault, "");
  EXPECT_NE(ReadResultFile("").fault, "");
  EXPECT_NE(ReadResultFile(Without(Result(), "END|2\n")).fault, "");
  EXPECT_NE(ReadResultFile(Without(Result(), "PAIR|pow|baseline|10.0|11.0\n")).fault, "");
  EXPECT_NE(ReadResultFile(Without(Result(), "MACHINE|linux-x64|A processor\n")).fault, "");
  EXPECT_NE(ReadResultFile(Result() + "PAIR|pow|baseline|10.0|11.0\n").fault, "");
  for (const std::string_view fact : FactsOfABuild) {
    EXPECT_NE(ReadResultFile(Without(Result(), std::format("BUILD|candidate|{}|1a2b\n", fact))).fault, "") << fact;
  }
  EXPECT_NE(ReadResultFile(Without(Result(), "MEASURED-ON|1\n")).fault, "");
  EXPECT_NE(ReadResultFile(Without(Result(), "WORK|library\n")).fault, "");
  auto bar = Result();
  bar.replace(bar.find("optimize=-O2"), 12, "main against a|b");
  EXPECT_EQ(ReadResultFile(bar).fault, "") << "a branch with a bar in its name";
  EXPECT_EQ(ReadResultFile(bar).question, "main against a|b");
  EXPECT_NE(ReadResultFile(Result("baseline")).fault, "") << "one build came first more often";
  EXPECT_NE(ReadResultFile("QUESTION|optimize=-O1\n" + Result()).fault, "") << "two questions";
  EXPECT_NE(ReadResultFile("BUILD|baseline|program|ffff\n" + Result()).fault, "") << "two programs of one build";
  constexpr std::string_view original = "PAIR|pow|baseline|10.0|11.0\n";
  for (const std::string_view pair : {"PAIR|pow|baseline|0|1\n", "PAIR|pow|baseline|1|inf\n"}) {
    auto text = Result();
    text.replace(text.find(original), original.size(), pair);
    EXPECT_TRUE(ReadResultFile(text).fault.contains("has no time for both builds")) << pair;
  }
}

TEST(
  BenchmarkRules,
  ExtremeObservationsStillCount
)
{
  constexpr std::string_view original = "PAIR|pow|baseline|10.0|11.0\n";
  for (const std::string_view pair :
       {"PAIR|pow|baseline|1e-300|1e300\n", "PAIR|pow|baseline|1e300|1e-300\n", "PAIR|pow|baseline|1|1001\n"}) {
    auto text = Result();
    text.replace(text.find(original), original.size(), pair);
    const auto read = ReadResultFile(text);
    EXPECT_EQ(read.fault, "") << pair;
    EXPECT_EQ(read.parts.at("pow").pairs, 2u) << pair;
  }
}

TEST(
  BenchmarkRules,
  OneMachineTwiceIsNoSecondMachine
)
{
  const auto together = [](const std::string& one, const std::string& other) {
    const std::array files{ReadResultFile(one), ReadResultFile(other)};
    EXPECT_EQ(files[0].fault + files[1].fault, "");
    return WhyNotTogether(files);
  };
  EXPECT_EQ(together(Result("candidate", "1"), Result("candidate", "2")), "");
  auto twoPrograms = Result();
  twoPrograms.replace(twoPrograms.find("BUILD|candidate|program|1a2b"), 28, "BUILD|candidate|program|3c4d");
  EXPECT_FALSE(OneProgramTwice(ReadResultFile(twoPrograms)));
  EXPECT_TRUE(OneProgramTwice(ReadResultFile(Result()))) << "the control";
  EXPECT_NE(together(Result(), Result()), "");
  auto work = Result("candidate", "2");
  work.replace(work.find("WORK|library"), 12, "WORK|2817240");
  EXPECT_NE(together(Result(), work), "") << "another work";
  auto part = Result("candidate", "2");
  for (auto at = part.find("|pow|"); at != std::string::npos; at = part.find("|pow|")) {
    part.replace(at, 5, "|exp|");
  }
  EXPECT_NE(together(Result(), part), "") << "another part";
  auto program = Result("candidate", "2");
  program.replace(program.find("program|1a2b"), 12, "program|ffff");
  EXPECT_NE(together(Result(), program), "") << "another program";
}

namespace
{
  /**
   * One command as Ninja tells it.
   */
  std::string Told(
    const std::string_view output,
    const std::string_view source,
    const std::string_view words
  )
  {
    std::string command;
    for (const char letter : words) {
      command += letter == '"' || letter == '\\' ? std::string{'\\', letter} : std::string{letter};
    }
    return std::format(
      R"({{ "directory": "/b", "command": "{}", "file": "{}", "output": "{}" }})", command, source, output
    );
  }

  /**
   * A program of two objects, an assembler file and an archive, with what its compiler makes of the words.
   */
  SheetSide Program(
    const std::string_view words = "-O3 -flto=thin",
    const std::string_view linked = "one.o two.o x87.o libz.a"
  )
  {
    const std::string json = "[" +
      Told("one.o", "/c/src/one.cpp", std::format("/llvm/clang++ {} -c /c/src/one.cpp -o one.o", words)) + "," +
      Told("two.o", "/c/src/two.cpp", "/llvm/clang++ -O3 -flto=thin -c /c/src/two.cpp -o two.o") + "," +
      Told("x87.o", "/c/src/X87.S", "/llvm/clang -c /c/src/X87.S -o x87.o") + "," +
      Told("game", "one.o", std::format(": && /llvm/clang++ -O3 {} -o game && :", linked)) + "," +
      Told("checked.stamp", "", "/cmake -DBUILD=/b -P /c/check.cmake") + "]";
    const SideFolders folders{"/b", "/c"};
    auto commands = ReadProgramCommands(json, folders, false);
    EXPECT_TRUE(commands) << (commands ? "" : commands.error());
    std::string graph =
      "digraph ninja {\n\"0\" [label=\"game\"]\n\"1\" [label=\"link\", shape=ellipse]\n\"1\" -> \"0\"\n";
    int node = 2;
    for (const std::string_view file : {"one.o", "two.o", "x87.o", "checked.stamp"}) {
      graph += std::format(
        "\"{}\" [label=\"{}\"]\n\"{}\" -> \"1\" [arrowhead=none{}]\n",
        node,
        file,
        node,
        file == "checked.stamp" ? " style=dotted" : ""
      );
      ++node;
    }
    EXPECT_EQ(MarkWhatRunsBeside(commands.value(), graph, "game", folders, false), "");
    SheetSide side{std::move(commands.value()), {}};
    for (const auto& list : side.commands.lists) { // a driver that hands on every word but -Qdropped
      side.answers.emplace_back();
      for (const auto& word : list) {
        if (word.starts_with('-') && word != "-Qdropped") {
          side.answers.back().push_back(word);
        }
      }
    }
    return side;
  }

  std::string Said(
    const SheetVerdict& verdict
  )
  {
    std::string all;
    for (const auto& refusal : verdict.refusals) {
      all += refusal + "\n";
    }
    for (const auto& one : verdict.differences) {
      all += std::format(
        "{} {} {}\n",
        one.askedFor   ? "asked"
          : one.beside ? "beside"
                       : "REFUSED",
        one.text,
        one.example
      );
    }
    return all;
  }

  const Question kControl{};
  const Question kCode{Mode::Code, {"<checkout>/src/one.cpp"}, {}};
  const Question kOption{Mode::Options, {}, {{"optimize", {"-O3"}, {"-O2"}}}};
} // namespace

/**
 * Each of these had been timed once, and its number told as that of something else.
 */
TEST(
  BenchmarkRules,
  TheSheetStopsAtEachDifferenceThatNobodyAskedFor
)
{
  EXPECT_TRUE(CompareSides(Program(), Program(), kControl).refusals.empty())
    << Said(CompareSides(Program(), Program(), kControl));
  EXPECT_TRUE(CompareSides(Program(), Program(), kCode).refusals.empty());
  struct Plant
  {
    std::string_view what, words, linked, named;
  };
  for (const auto& [what, words, linked, named] : {
         Plant{"another level", "-O2 -flto=thin", "one.o two.o x87.o libz.a", "-O2"},
         Plant{"no whole-program optimization", "-O3", "one.o two.o x87.o libz.a", "-flto=thin"},
         Plant{
           "the stack protector",
           "-O3 -flto=thin -fstack-protector-strong",
           "one.o two.o x87.o libz.a",
           "-fstack-protector-strong"
         },
         Plant{"another order", "-flto=thin -O3", "one.o two.o x87.o libz.a", "what the build asks for"},
         Plant{"a definition", "-O3 -flto=thin -DX=1", "one.o two.o x87.o libz.a", "-DX=1"},
         Plant{"another library", "-O3 -flto=thin", "one.o two.o x87.o libng.a", "libng.a"},
         Plant{
           "the libraries in another order", "-O3 -flto=thin", "one.o x87.o two.o libz.a", "what the build asks for"
         },
         Plant{"an object less in the link", "-O3 -flto=thin", "one.o two.o libz.a", "x87.o"},
       }) {
    SCOPED_TRACE(what);
    for (const auto* const question : {&kControl, &kCode}) {
      const auto verdict = CompareSides(Program(), Program(words, linked), *question);
      EXPECT_FALSE(verdict.refusals.empty());
      EXPECT_TRUE(Said(verdict).contains(std::format("REFUSED {}", named))) << Said(verdict);
    }
  }
  auto assembler = Program();
  assembler.commands.commands[4].source =
    "<checkout>/src/X87Math64.asm"; // sorted: checked.stamp, game, one.o, two.o, x87.o
  EXPECT_FALSE(CompareSides(Program(), assembler, kCode).refusals.empty()) << "the assembler file of 2026-12-26";

  // The configure writes the objects of an archive into a file. One state has a source more, and its object stands
  // there.
  const auto listed = [](const std::string_view objects, const bool more) {
    auto side = Program();
    side.commands.lists.push_back({"-DOBJECTS=<build>/list.txt" + std::string(Holds) + std::string(objects) + "}"});
    side.answers.emplace_back();
    side.commands.commands[1].list = std::uint32_t(side.commands.lists.size() - 1);
    if (more) {
      side.commands.commands.insert(
        side.commands.commands.begin() + 2, {"new.o", "<checkout>/src/new.cpp", side.commands.commands[2].list}
      );
    }
    return side;
  };
  const Question oneMore{Mode::Code, {"<checkout>/src/new.cpp"}, {}, {"<checkout>/src/new.cpp"}};
  const auto more = CompareSides(
    listed("<build>/one.o <build>/two.o", false), listed("<build>/one.o <build>/./new.o <build>/two.o", true), oneMore
  );
  EXPECT_TRUE(more.refusals.empty()) << Said(more);
  for (const auto* const objects :
       {"<build>/two.o <build>/new.o <build>/one.o",
        "<build>/one.o <build>/new.o",
        "<build>/one.o <build>/new.o <build>/two.o /x.o"}) {
    EXPECT_FALSE(
      CompareSides(listed("<build>/one.o <build>/two.o", false), listed(objects, true), oneMore).refusals.empty()
    ) << objects;
  }
}

TEST(
  BenchmarkRules,
  AnOptionIsTheWholeDifferenceAndTakesHold
)
{
  const auto both = [](const std::string_view words, const Question& question) {
    return CompareSides(Program("-O3"), Program(words), question);
  };
  EXPECT_TRUE(both("-O2", kOption).refusals.empty()) << Said(both("-O2", kOption));
  EXPECT_FALSE(both("-O2 -fwrapv", kOption).refusals.empty()) << "another option beside it";
  EXPECT_FALSE(both("-O3", kOption).refusals.empty()) << "it never comes";
  EXPECT_FALSE(both("-O3 -Qdropped", {Mode::Options, {}, {{"dropped", {}, {"-Qdropped"}}}}).refusals.empty())
    << "the driver drops it";
  EXPECT_FALSE(both("-O2", {Mode::Options, {}, {{"two words", {"-O3"}, {"-O2", "-fwrapv"}}}}).refusals.empty())
    << "half of a row";
  EXPECT_TRUE(both("", {Mode::Options, {}, {{"optimize", {"-O3"}, {}}}}).refusals.empty()) << "a row left out";
  const Question split{Mode::Options, {}, {{"cold-code-split", {}, {"-mllvm", "-split"}}}};
  const auto handing = [&](const std::string_view words) {
    return CompareSides(Program("-O3 -mllvm -names -g"), Program(words), split);
  };
  EXPECT_TRUE(handing("-mllvm -split -O3 -mllvm -names -g").refusals.empty())
    << "a second -mllvm before the first one: " << Said(handing("-mllvm -split -O3 -mllvm -names -g"));
  EXPECT_FALSE(handing("-mllvm -split -mllvm -names -O3 -g").refusals.empty()) << "and what was there in another order";
  EXPECT_FALSE(CompareSides(Program("-O3 -mllvm -a -b"), Program("-O3 -a -mllvm -b"), kControl).refusals.empty())
    << "the same words, and another one is handed on";
  const Question oneMore{Mode::Options, {}, {{"optimize", {"-O3"}, {"-O3", "-fno-vectorize"}}}};
  EXPECT_TRUE(both("-O3 -fno-vectorize", oneMore).refusals.empty()) << "a row keeps a word and gets another";
  EXPECT_FALSE(both("-fno-vectorize", oneMore).refusals.empty()) << "the word that it keeps has gone";
  const Question profile{Mode::Options, {}, {{"profile", {"-use=<build>/a.profdata"}, {}}}};
  auto profiled = Program("-use=<build>/a.profdata");
  for (auto& list : profiled.commands.lists) {
    std::ranges::replace(
      list, std::string("-use=<build>/a.profdata"), std::string("-use=<build>/a.profdata holds {9 bytes}")
    );
  }
  const auto withProfile = CompareSides(profiled, Program(""), profile);
  EXPECT_TRUE(withProfile.refusals.empty())
    << "the row names the file, and the command has its text too: " << Said(withProfile);
  const Question set{Mode::Options, {}, {{"optimize", {"-O3"}, {"-O2"}}, {"wrap", {}, {"-fwrapv"}}}};
  EXPECT_TRUE(both("-O2 -fwrapv", set).refusals.empty()) << Said(both("-O2 -fwrapv", set));
  EXPECT_FALSE(both("-O2", set).refusals.empty()) << "one of two rows never comes";
  EXPECT_FALSE(CompareSides(Program("-O3"), Program("-O3"), kOption).refusals.empty());
}

TEST(
  BenchmarkRules,
  WhatOnlyRunsBesideTheProgramIsToldAndStopsNothing
)
{
  auto other = Program();
  other.commands.lists.push_back({"/cmake", "-DNUMBER=2"});
  other.answers.emplace_back();
  other.commands.commands[0].list = std::uint32_t(other.commands.lists.size() - 1);
  const auto verdict = CompareSides(Program(), other, kControl);
  EXPECT_TRUE(verdict.refusals.empty()) << Said(verdict);
  EXPECT_TRUE(Said(verdict).contains("beside -DNUMBER=2")) << Said(verdict);
  other.commands.commands[0].beside = false;
  EXPECT_FALSE(CompareSides(Program(), other, kControl).refusals.empty()) << "a file of the program";
}

TEST(
  BenchmarkRules,
  WhatNinjaSaysIsWholeOrNothing
)
{
  const SideFolders folders{"/c/build", "/c"};
  const auto one = Told("one.o", "/c/src/one.cpp", "/llvm/clang++ -I/c/build/made -I/c/src -c /c/src/one.cpp -o one.o");
  const auto read = ReadProgramCommands("[" + one + "]", folders, false);
  ASSERT_TRUE(read) << read.error();
  EXPECT_EQ(
    read->lists[0],
    (std::vector<std::string>{
      "/llvm/clang++", "-I<build>/made", "-I<checkout>/src", "-c", "<source>", "-o", "<output>"
    })
  );
  std::string words =
    "-ffile-prefix-map=../../tmp/checkout-one/= ../../tmp/checkout-one-more ../../tmp/checkout-one/x.h";
  Shorten(words, {"/c/build/one", "/c/tmp/checkout-one"}, false);
  EXPECT_EQ(words, "-ffile-prefix-map=<checkout>/= ../../tmp/checkout-one-more <checkout>/x.h")
    << "a side names its checkout from its build folder too";
  words = "../../x.h";
  Shorten(words, {"/c/build/one", "/c"}, false);
  EXPECT_EQ(words, "../../x.h");
  const auto link =
    ReadProgramCommands("[" + Told("game", "one.o", "/llvm/clang++ one.o two.o -o game") + "]", folders, false);
  ASSERT_TRUE(link);
  EXPECT_EQ(link->lists[0], (std::vector<std::string>{"/llvm/clang++", "one.o", "two.o", "-o", "<output>"}))
    << "the first object is one like the others";
  EXPECT_TRUE(link->commands[0].source.empty());
  // CMake wraps a link of Windows in its shell, and the quotes at both ends hold all of it together.
  const auto wrapped = ReadProgramCommands(
    "[" +
      Told(
        "game.exe",
        "one.obj",
        R"(C:\Windows\system32\cmd.exe /C "cd . && C:\LLVM\bin\clang++.exe one.obj -o game.exe -L"D:\a b" && cd .")"
      ) +
      "]",
    folders,
    true
  );
  ASSERT_TRUE(wrapped);
  EXPECT_EQ(
    wrapped->lists[0],
    (std::vector<std::string>{
      "cd", ".", "&&", "C:/LLVM/bin/clang++.exe", "one.obj", "-o", "<output>", "-LD:/a b", "&&", "cd", "."
    })
  );
  EXPECT_FALSE(ReadProgramCommands("", folders, false));
  EXPECT_FALSE(ReadProgramCommands("[]", folders, false));
  EXPECT_FALSE(ReadProgramCommands("[" + one, folders, false)) << "cut off behind a command";
  EXPECT_FALSE(ReadProgramCommands("[" + one.substr(0, one.size() / 2), folders, false)) << "cut off within one";
  EXPECT_FALSE(ReadProgramCommands("[" + one + "," + one + "]", folders, false)) << "one file made twice";
  EXPECT_FALSE(ReadProgramCommands(R"([{ "command": "x", "file": "a", "output": "b" }])", folders, false))
    << "no folder";
  EXPECT_FALSE(ReadProgramCommands(R"([{ "speed": "x" }])", folders, false)) << "a word that nobody knows";
  EXPECT_EQ(
    SplitCommand(R"(a "b c" 'd "e"' f\ g -DX=\"y\" "")", false),
    (std::vector<std::string>{"a", "b c", "d \"e\"", "f g", "-DX=\"y\"", ""})
  );
  EXPECT_EQ(
    SplitCommand(R"("C:\Program Files\x.exe" D:\a\b.cpp -DX=\"y\")", true),
    (std::vector<std::string>{R"(C:\Program Files\x.exe)", R"(D:\a\b.cpp)", "-DX=\"y\""})
  );
  auto commands = *read;
  EXPECT_NE(MarkWhatRunsBeside(commands, "digraph ninja {\n}\n", "game", folders, false), "")
    << "a graph without the program";
}

/**
 * The folders are real ones of this repository, so nothing is written: tools/plan and tools/setup have a file of the
 * same name.
 */
TEST(
  BenchmarkRules,
  EachFileThatABuildReadIsComparedByItsBytes
)
{
  const std::string root = rules::kSource.generic_string();
  const SideFolders plan{"/b", root + "/tools/plan"};
  const SideFolders setup{"/b", root + "/tools/setup"};
  constexpr auto never = std::numeric_limits<std::int64_t>::max(); // the build began later than every change
  const auto side = [&](const SideFolders& folders, const std::string& deps, const std::int64_t begun = never) {
    const auto commands = ReadProgramCommands(
      "[" + Told("one.o", root + "/README.md", "/llvm/clang++ -c " + root + "/README.md -o one.o") + "]", folders, false
    );
    EXPECT_TRUE(commands);
    const auto read = LookAtFilesRead(
      {commands.value(), std::vector<std::vector<std::string>>(commands.value().lists.size())},
      deps,
      folders,
      begun,
      false
    );
    return read ? ReadFilesReadRecord(WriteFilesReadRecord(*read)) : read; // as it goes from one step to the next
  };
  const auto deps = [&](const SideFolders& folders, const std::string& more, const std::string_view state = "VALID") {
    return std::format(
      "one.o: #deps {}, deps mtime 1 ({})\n    {}/LICENSE\n{}\n",
      more.empty() ? 1 : 2,
      state,
      root,
      more.empty() ? "" : "    " + folders.checkout + "/" + more + "\n"
    );
  };
  const auto judge =
    [&](const SideFolders& other, const std::string& left, const std::string& right, const Question& question) {
    SheetVerdict verdict;
    const auto one = side(plan, deps(plan, left));
    const auto two = side(other, deps(other, right));
    EXPECT_TRUE(one && two);
    if (one && two) {
      CompareFilesRead(*one, *two, plan, other, question, verdict);
    }
    return verdict;
  };
  const std::string file = "CMakeLists.txt";
  EXPECT_TRUE(judge(plan, file, file, kControl).refusals.empty()) << Said(judge(plan, file, file, kControl));
  EXPECT_FALSE(judge(setup, file, file, kControl).refusals.empty())
    << "the same name with other bytes, as when it is exchanged between the builds";
  EXPECT_FALSE(judge(setup, file, file, kCode).refusals.empty()) << "a file that the question does not name";
  EXPECT_TRUE(judge(setup, file, file, {Mode::Code, {"<checkout>/" + file}, {}}).refusals.empty());
  EXPECT_FALSE(judge(plan, file, "", kControl).refusals.empty()) << "one side alone reads it";
  EXPECT_FALSE(judge(plan, "gone.h", "gone.h", kControl).refusals.empty()) << "a file that is not there";
  EXPECT_FALSE(judge(plan, file, file, {Mode::Code, {"<checkout>/" + file}, {}}).refusals.empty())
    << "the change does not reach the program";
  auto withMade = side(plan, deps(plan, file));
  const auto without = side(plan, deps(plan, file));
  ASSERT_TRUE(withMade && without);
  withMade->uses.emplace_back("one.o", "made.h");
  SheetVerdict made;
  CompareFilesRead(*withMade, *without, plan, plan, kControl, made);
  EXPECT_EQ(made.readByOneAlone, "BASELINE|READS|one.o|made.h\n")
    << "both sides have the command, one reads the header";
  SheetVerdict clean;
  EXPECT_EQ(JudgeSheetAdmission(clean, Mode::Code, ""), SheetAdmission::Admitted) << "nothing is built yet";
  EXPECT_EQ(JudgeSheetAdmission(clean, Mode::Control, "game"), SheetAdmission::Admitted);
  EXPECT_EQ(JudgeSheetAdmission(clean, Mode::Code, "game"), SheetAdmission::IdenticalProducts)
    << "a comment alone was changed";
  clean.differences.push_back({Difference::Kind::Result, true, "game", 1, "game", true});
  EXPECT_EQ(JudgeSheetAdmission(clean, Mode::Code, "game"), SheetAdmission::Admitted);
  // A file that one state alone has, by what git says of it.
  const Question both{
    Mode::Code, {"<checkout>/Setup.h", "<checkout>/Main.cpp"}, {}, {"<checkout>/Setup.h"}, {"<checkout>/Main.cpp"}
  };
  const auto said = Said(judge(setup, "Main.cpp", "Setup.h", both));
  EXPECT_TRUE(said.contains("asked new: <checkout>/Setup.h") && said.contains("asked gone: <checkout>/Main.cpp"))
    << said;
  EXPECT_TRUE(Said(judge(setup, "", "Setup.h", kCode)).contains("REFUSED new: <checkout>/Setup.h"))
    << Said(judge(setup, "", "Setup.h", kCode));
  EXPECT_FALSE(side(plan, "")) << "an object that was not built";
  auto cutDeps = deps(plan, file);
  cutDeps.resize(cutDeps.find("    " + plan.checkout));
  EXPECT_FALSE(side(plan, cutDeps)) << "the dependency count proves that another row is missing";
  EXPECT_FALSE(side(plan, deps(plan, file, "STALE"))) << "an answer of an older build";
  EXPECT_FALSE(side(plan, deps(plan, file), 0)) << "a file that was changed while the side was built";
  EXPECT_FALSE(ReadFilesReadRecord("END\t1\t0\n")) << "the former text format is not a verified record";
  FilesRead bar;
  bar.files.push_back(FilesRead::File{"/profiles/late|large.profdata"});
  bar.uses.emplace_back("a|b.o", "c|d.h");
  const auto record = WriteFilesReadRecord(bar);
  EXPECT_FALSE(ReadFilesReadRecord(std::string_view(record).substr(0, record.size() - 1))) << "cut off";
  const auto again = ReadFilesReadRecord(record);
  ASSERT_TRUE(again) << again.error();
  EXPECT_EQ(again->files.at(0).path, "/profiles/late|large.profdata");
  EXPECT_EQ(again->uses, bar.uses);

  // A library is named without its folder: `-l:libz.a` is looked for in each folder that the linker is given. A file
  // that came out of the build and that Ninja does not know, as the debug information behind `--pdb=`, is a result.
  const auto link = [&](const std::string& build, const std::int64_t begun) {
    const SideFolders folders{build, "/c"};
    const auto commands = ReadProgramCommands(
      "[" + Told("game", "one.o", "/llvm/clang++ one.o -o game --pdb=CMakeLists.txt") + "]", folders, false
    );
    EXPECT_TRUE(commands);
    return LookAtFilesRead(
      {commands.value(), {{"-L/nowhere", "-L" + root, "-l:README.md"}}}, "", folders, begun, false
    );
  };
  // The linker's own list: what no word names is an input too, and what a command makes is none.
  auto linkAndObject = ReadProgramCommands(
    "[" + Told("game", "one.o", "/llvm/clang++ one.o -o game") + "," +
      Told("one.o", root + "/README.md", "clang++ -c") + "," + Told("stamp", "step-before-it", "tool") + "]",
    {"/b", "/c"},
    false
  );
  ASSERT_TRUE(linkAndObject);
  linkAndObject->program = "game";
  const auto told = LookAtFilesRead(
    {*linkAndObject, std::vector<std::vector<std::string>>(linkAndObject->lists.size())},
    std::format(
      "game: #deps 2, deps mtime 1 (VALID)\n    one.o\n    {0}/LICENSE\n\none.o: #deps 1, deps mtime 1 (VALID)\n    "
      "{0}/README.md\n",
      root
    ),
    {"/b", "/c"},
    never,
    false
  );
  ASSERT_TRUE(told) << told.error();
  EXPECT_TRUE(told->linkerTold && told->commands[0].output == "game" && told->commands[0].files.size() == 1);
  EXPECT_EQ(told->files[told->commands[0].files[0]].path, root + "/LICENSE");
  EXPECT_TRUE(told->commands[2].files.empty())
    << "a step with no input has the name of one before it, and that is no file";
  EXPECT_EQ(told->uses, (std::vector<std::pair<std::string, std::string>>{{"game", "one.o"}}))
    << "what another command makes is an edge between results";
  const auto linked = link("/b", never);
  ASSERT_TRUE(linked) << linked.error();
  EXPECT_TRUE(std::ranges::contains(linked->files, root + "/README.md", &FilesRead::File::path));
  EXPECT_FALSE(link(root + "/tools/plan", 0)) << "a library that is younger than the build";
  const auto alone = LookAtFilesRead(
    {*ReadProgramCommands(
       "[" + Told("game", "one.o", "/llvm/clang++ one.o -o game --pdb=CMakeLists.txt") + "]",
       {root + "/tools/plan", "/c"},
       false
     ),
     {{}}},
    "",
    {root + "/tools/plan", "/c"},
    0,
    false
  );
  ASSERT_TRUE(alone) << alone.error();
  EXPECT_EQ(alone->others, (std::vector<std::pair<std::string, std::string>>{{"game", file}}));
}

/**
 * A new file of the game is a command of its own, and its object stands in the link: both are the question's, nothing
 * else is.
 */
TEST(
  BenchmarkRules,
  ANewFileOfTheGameIsNamed
)
{
  auto with = Program("-O3 -flto=thin", "one.o two.o x87.o libz.a new.o");
  with.commands.commands.insert(
    with.commands.commands.begin() + 2, {"new.o", "<checkout>/src/new.cpp", with.commands.commands[3].list, false}
  );
  const Question question{Mode::Code, {"<checkout>/src/new.cpp"}, {}};
  const auto verdict = CompareSides(Program(), with, question);
  EXPECT_TRUE(verdict.refusals.empty()) << Said(verdict);
  EXPECT_TRUE(Said(verdict).contains("asked <checkout>/src/new.cpp new.o")) << Said(verdict);
  EXPECT_FALSE(CompareSides(Program(), with, kCode).refusals.empty()) << "a file that the states do not differ in";
}

TEST(
  BenchmarkRules,
  WhatCameOutOfBothBuildsStandsSideBySide
)
{
  const auto windows = ReadBuiltProgram(
    "a.exe:\tfile format coff-x86-64\n\nSections:\nIdx Name Size VMA Type\n  0 .text 00000100 0000000140001000 TEXT\r\n"
    "  1 .data 00000010 0000000140002000 DATA\r\n",
    "    DLL Name: ucrtbase.dll\r\n    DLL Name: KERNEL32.dll\r\n",
    1000
  );
  const auto linux = ReadBuiltProgram(
    "  0 .text 00000200 0000000000001000 TEXT\n  1 .data 00000010 0000000000002000 DATA\n",
    "  NEEDED               KERNEL32.dll\n",
    1100
  );
  EXPECT_EQ(windows.sections.at(".text"), 256U);
  const auto apple = ReadBuiltProgram(
    "  3 __const 00000100 0000000100001000 DATA\n  7 __const 00000020 0000000100009000 DATA\n", "", 1000
  );
  EXPECT_TRUE(apple.sections.at("__const") == 256U && apple.sections.at("__const (2)") == 32U)
    << "bytes that went from one to the other are seen";
  EXPECT_EQ(windows.libraries, (std::vector<std::string>{"KERNEL32.dll", "ucrtbase.dll"}));
  EXPECT_EQ(
    ReadBuiltProgram("", "\t/usr/lib/libc++.1.dylib (compatibility version 1.0.0, current version 2.0.0)\n", 1)
      .libraries,
    std::vector<std::string>{"/usr/lib/libc++.1.dylib"}
  );
  const auto text = CompareBuiltPrograms(windows, linux);
  EXPECT_TRUE(text.contains("+10.00 %") && text.contains("+100.00 %") && text.contains("1 more sections")) << text;
  EXPECT_TRUE(text.contains("the baseline alone asks the system for ucrtbase.dll")) << text;
  EXPECT_TRUE(windows.outside == 728U && linux.outside == 572U && text.contains("outside of sections")) << text;
  EXPECT_EQ(
    ReadBuiltProgram(" 1 __text 100 0 TEXT\n 2 __bss 900 0 BSS\n 3 __thread_bss 900 0 DATA\n", "", 1000).outside, 744U
  ) << "zeros take no room in the file";
  EXPECT_TRUE(ReadBuiltProgram(" 2 .bss 900 0 BSS\n", "", 1000).sections.contains(".bss, not in the file"));
}

/**
 * The results close the sheet: what nobody thought of shows itself in the bytes. The files are those of two folders of
 * this repository, so nothing is written: CMakeLists.txt differs between them, and README.md, two folders up, is one
 * file for both.
 */
TEST(
  BenchmarkRules,
  AResultThatNothingExplainsStops
)
{
  const std::string root = rules::kSource.generic_string();
  const SideFolders plan{"/b", "/c", root + "/tools/plan"};
  const SideFolders setup{"/b", "/c", root + "/tools/setup"};
  const auto judge =
    [&](const std::string& object, const std::string& program, const std::vector<std::string>& unlike) {
    ProgramCommands commands;
    commands.lists = {{"clang++", "<source>", "<output>"}, {"clang++", object, "<output>"}};
    commands.commands = {{object, "one.cpp", 0, false}, {program, "", 1, false}};
    std::ranges::sort(commands.commands, {}, &ProgramCommands::Command::output);
    commands.program = program;
    SheetVerdict verdict;
    verdict.unlike.insert(unlike.begin(), unlike.end());
    CompareResults(commands, commands, plan, setup, verdict);
    return verdict;
  };
  const std::string equal = "../../README.md";
  const std::string differs = "CMakeLists.txt";
  const std::string alsoEqual = "../../LICENSE";
  EXPECT_TRUE(judge(equal, alsoEqual, {}).refusals.empty()) << "equal results";
  EXPECT_FALSE(judge(equal, differs, {}).refusals.empty())
    << "a program that differs, made of equal objects by equal commands";
  EXPECT_TRUE(judge(equal, differs, {differs}).refusals.empty()) << "its command differs, and that is judged there";
  EXPECT_TRUE(Said(judge(equal, differs, {differs})).contains("asked " + differs))
    << "and each result that differs is named";
  EXPECT_FALSE(judge(equal, differs, {equal}).refusals.empty()) << "a difference that left no trace explains nothing";
  // A precompiled header that differs each time, in an object with a difference of its own and in a second one without.
  const auto header = [&](const std::vector<std::string>& objects) {
    ProgramCommands commands;
    commands.lists = {{"clang++", "<source>", "<output>"}, {"clang++", "-include-pch", differs, "<output>"}};
    commands.commands = {{differs, "all.h", 0, false}};
    for (const auto& object : objects) {
      commands.commands.push_back({object, "one.cpp", 1, false});
    }
    std::ranges::sort(commands.commands, {}, &ProgramCommands::Command::output);
    SheetVerdict verdict;
    verdict.unlike.insert(objects[0]);
    CompareResults(commands, commands, plan, setup, verdict);
    return verdict;
  };
  const std::string changedObject = "./" + differs; // other names of the file that differs
  const std::string plainObject = ".//" + differs;
  EXPECT_TRUE(header({changedObject, equal}).refusals.empty())
    << "the second one is the witness: " << Said(header({changedObject, equal}));
  EXPECT_FALSE(header({changedObject, equal, plainObject}).refusals.empty()) << "a third one has it from the header";
  EXPECT_FALSE(header({changedObject}).refusals.empty()) << "nobody can tell";
  const auto harmless = judge(differs, equal, {});
  EXPECT_TRUE(harmless.refusals.empty()) << "an object that differs and changes nothing";
  EXPECT_TRUE(Said(harmless).contains("changes nothing that is made of it")) << "but it is told: " << Said(harmless);
}

/**
 * The functions of two finished programs. An address moves with what lies before a function, so numbers are told apart
 * from code.
 */
TEST(
  BenchmarkRules,
  EachFunctionThatDiffersIsNamed
)
{
  const auto read = [](const std::string_view text) {
    MachineCode code;
    for (std::size_t at = 0; at < text.size(); at += 7) { // a pipe ends its parts anywhere
      code.Read(text.substr(at, 7));
    }
    EXPECT_TRUE(code.End());
    return code;
  };
  const auto baseline = read(
    "a.out:\tfile format elf\n\n<same>:\n  add x0, x1, #0x4\n  ret\n\n<moved>:\n  bl 0x1000 <same>\n  ret\n\n"
    "<changed>:\n  add x0, x1, x2\n  ret\n\n<gone>:\n  ret\n\n<twice>:\n  ret\n\n<twice>:\n  nop\n  ret\n"
  );
  const auto candidate = read(
    "a.out:\tfile format elf\n\n<same>:\n  add x0, x1, #0x4\n  ret\n\n<moved>:\n  bl 0x2000 <same>\n  ret\n\n"
    "<changed>:\n  mul x0, x1, x2\n  ret\n\n<fresh>:\n  nop\n  ret\n\n<twice>:\n  nop\n  ret\n\n<twice>:\n  ret\n"
  );
  std::string all;
  const auto text = MachineCode::Compare(baseline, candidate, 1, all);
  EXPECT_TRUE(text.contains(
    "4 with the same instructions, 1 of them with other numbers (constants or addresses); 1 with others, 1 new, 1 gone"
  )) << text;
  EXPECT_TRUE(all.contains("new          0       2 instructions  fresh")) << all;
  EXPECT_TRUE(all.contains("gone         1       0 instructions  gone")) << all;
  EXPECT_TRUE(all.contains("other        2       2 instructions  changed")) << all;
  EXPECT_TRUE(all.contains("numbers      2       2 instructions  moved")) << all;
  EXPECT_FALSE(all.contains("same") || all.contains("twice")) << all;
  EXPECT_FALSE(text.contains("instructions  gone")) << "one line is asked for, the rest stands in the file";
  EXPECT_TRUE(MachineCode::Compare(baseline, read(""), 1, all).contains("not known"));
}

TEST(
  BenchmarkRules,
  WindowsReleaseMapNamesEachCodeSymbol
)
{
  for (const auto& sample : WindowsMaps) {
    SCOPED_TRACE(sample.sections);
    const auto program = ReadBuiltProgram(sample.sections, "", 0);
    ASSERT_EQ(program.executableSections.size(), 1U);
    const auto read = [&](const std::string_view instructions) {
      std::istringstream map{std::string(sample.map)};
      MachineCode code;
      const auto named = code.UseWindowsLinkMap(map, program.executableSections);
      EXPECT_TRUE(named) << (named ? "" : named.error());
      for (std::size_t at = 0; at < instructions.size(); at += 7) {
        code.Read(instructions.substr(at, 7));
      }
      const auto ended = code.End();
      EXPECT_TRUE(ended) << (ended ? "" : ended.error());
      return code;
    };
    std::string changed(sample.instructions);
    changed.replace(changed.find("addl"), 4, "xorl");
    changed.replace(changed.rfind("int3"), 4, "nop");
    std::string all;
    const auto text = MachineCode::Compare(read(sample.instructions), read(changed), 40, all);
    EXPECT_TRUE(text.contains(
      "2 with the same instructions, 0 of them with other numbers (constants or addresses); 1 with others, 0 new, 0 "
      "gone"
    )) << text;
    EXPECT_EQ(all, std::format("  {}\n", sample.difference));
  }
}

TEST(
  BenchmarkRules,
  WindowsReleaseMapMustDescribeTheDisassembledProgram
)
{
  const auto& sample = WindowsMaps[0];
  const auto program = ReadBuiltProgram(sample.sections, "", 0);
  MachineCode code;
  std::istringstream missing;
  const auto absent = code.UseWindowsLinkMap(missing, program.executableSections);
  ASSERT_FALSE(absent);
  EXPECT_TRUE(absent.error().contains("LLD COFF link map header")) << absent.error();

  auto malformed = std::string(sample.map);
  malformed.replace(malformed.find("00001b50"), 8, "00001bx0");
  std::istringstream unknownRow{malformed};
  const auto invalid = code.UseWindowsLinkMap(unknownRow, program.executableSections);
  ASSERT_FALSE(invalid);
  EXPECT_EQ(invalid.error(), "unrecognized LLD COFF link map row at line 6");

  auto stale = program.executableSections;
  ++stale[0].size;
  std::istringstream wrongSection{std::string(sample.map)};
  const auto mismatched = code.UseWindowsLinkMap(wrongSection, stale);
  ASSERT_FALSE(mismatched);
  EXPECT_EQ(mismatched.error(), "LLD COFF link map disagrees with executable section .text");

  auto boundary = std::string(sample.map);
  boundary.insert(boundary.find("00004000"), "00001b59 00000000     0                 contribution_end\n");
  std::istringstream withBoundary{boundary};
  MachineCode boundaryCode;
  const auto boundaryResult = boundaryCode.UseWindowsLinkMap(withBoundary, program.executableSections);
  ASSERT_TRUE(boundaryResult) << (boundaryResult ? "" : boundaryResult.error());
  boundaryCode.Read(sample.instructions);
  EXPECT_TRUE(boundaryCode.End());

  std::istringstream map{std::string(sample.map)};
  ASSERT_TRUE(code.UseWindowsLinkMap(map, program.executableSections));
  code.Read(Without(std::string(sample.instructions), "140001b50:     \tmovl\t%ecx, %eax\n"));
  const auto missingInstruction = code.End();
  ASSERT_FALSE(missingInstruction);
  EXPECT_EQ(
    missingInstruction.error(), "no matching instruction address for LLD COFF symbol private_calculation at 0x140001b50"
  );
}

TEST(
  BenchmarkRules,
  ElfAndMachOUseDisassemblyLabels
)
{
  MachineCode elf, macho;
  elf.Read(
    "pair.exe:\tfile format elf64-x86-64\n"
    "Disassembly of section .text:\n"
    "<main>:\n"
    "               \tmovl\t0x209a(%rip), %edi      # 0x33d0 <operand>\n"
    "               \tjmp\t0x1340 <private_calculation>\n"
    "               \tnopl\t(%rax,%rax)\n"
    "<private_calculation>:\n"
    "               \tmovl\t%edi, %eax\n"
    "               \taddl\t0x2088(%rip), %eax      # 0x33d0 <operand>\n"
    "               \tretq\n"
  );
  macho.Read(
    "pair.exe:\tfile format mach-o arm64\n"
    "Disassembly of section __TEXT,__text:\n"
    "<_main>:\n"
    "               \tadrp\tx8, 0x100004000 <_operand>\n"
    "               \tldr\tw0, [x8]\n"
    "               \tb\t0x1000003cc <_private_calculation>\n"
    "<_private_calculation>:\n"
    "               \tadrp\tx8, 0x100004000 <_operand>\n"
    "               \tldr\tw8, [x8]\n"
    "               \tadd\tw0, w8, w0\n"
    "               \tret\n"
  );
  ASSERT_TRUE(elf.End());
  ASSERT_TRUE(macho.End());
  std::string all;
  const auto text = MachineCode::Compare(elf, macho, 40, all);
  EXPECT_TRUE(text.contains("0 with others, 2 new, 2 gone")) << text;
  EXPECT_TRUE(all.contains("new          0       3 instructions  _main\n")) << all;
  EXPECT_TRUE(all.contains("new          0       4 instructions  _private_calculation\n")) << all;
  EXPECT_TRUE(all.contains("gone         3       0 instructions  main\n")) << all;
  EXPECT_TRUE(all.contains("gone         3       0 instructions  private_calculation\n")) << all;
}

/**
 * Each way in which a word names a file, whatever its kind.
 */
TEST(
  BenchmarkRules,
  EveryPathInAWordIsFound
)
{
  for (const std::string word :
       {"/x/a.profdata",
        "-fprofile-use=/x/a.profdata",
        "-Wl,-T,/x/a.profdata",
        "-T/x/a.profdata",
        "-Wl,-map,/x/a.profdata,-y",
        "-DLIST=/y;/x/a.profdata",
        "@list.rsp holds {/y /x/a.profdata}"}) {
    bool found = false;
    for (std::size_t from = 0; from < word.size();) { // as ReadFilesRead does it
      const auto end = std::min(word.find(' ', from), word.size());
      ForEachPathIn(std::string_view(word).substr(from, end - from), [&](const std::string_view path) {
        found = found || path == "/x/a.profdata";
      });
      from = end + 1;
    }
    EXPECT_TRUE(found) << word;
  }
  bool drive = false;
  ForEachPathIn("/FoC:/x/a.obj", [&](const std::string_view path) {
    drive = drive || path == "C:/x/a.obj";
  });
  EXPECT_TRUE(drive);
}

/**
 * A link makes more than the program, and Ninja names only the first file in the command.
 */
TEST(
  BenchmarkRules,
  EveryOutputHasTheStepThatMakesIt
)
{
  ProgramCommands commands;
  commands.lists = {{"lld-link"}};
  commands.commands = {
    {"game.exe", "", 0, false},
    {"one.obj", "", 0, false},
    {"stamp", "", 0, true},
    {"tool", "", 0, true},
    {"wait", "", 0, true}
  };
  commands.commands[2].madeOf = {"tool"};
  std::istringstream ninja(
    "build one.obj: CXX_COMPILER__game C$:/src/one.cpp\nbuild game.exe | game.pdb: CXX_LINKER__game one.obj\n"
    "build stamp made/a$ b.h | ${cmake_ninja_workdir}stamp ${cmake_ninja_workdir}made/a$ b.h: CUSTOM_COMMAND || wait\n"
    "build other.exe | other.pdb: CXX_LINKER__other\n  DEP = x\n"
  );
  NoteEveryOutput(commands, ninja, {"/b", "/c"}, false);
  EXPECT_EQ(commands.commands[0].others, std::vector<std::string>{"game.pdb"});
  EXPECT_TRUE(commands.commands[1].others.empty());
  EXPECT_EQ(commands.commands[2].others, std::vector<std::string>{"made/a b.h"});
  const std::vector<std::pair<std::string, std::string>> uses{{"one.obj", "made/a b.h"}};
  NoteWhatWasRead(commands, uses);
  EXPECT_EQ(commands.commands[1].madeOf, std::vector<std::string>{"made/a b.h"});
  EXPECT_FALSE(commands.commands[2].beside || commands.commands[3].beside)
    << "the step that makes a header that was read, and its tool";
  EXPECT_TRUE(commands.commands[4].beside) << "one that only has to run before";

  for (const std::string word : {"/a/$Projects/x", "/a/it's/`x`", "/a/with space/\\x"}) {
    const auto split = SplitCommand(AsShellWord(word, false), false);
    EXPECT_EQ(split, std::vector<std::string>{word}) << "a folder that sh would read as more than its name";
    EXPECT_TRUE(AsShellWord(word, false).starts_with('\''));
  }
  std::vector<std::string> started{"/tmp/llvm/ld.lld", "-o", "game", "/tmp/one-3f2a.o"};
  NameFilesOfAMoment(started);
  EXPECT_EQ(started[0], "/tmp/llvm/ld.lld")
    << "a tool in the folder for files of a moment is another tool than one elsewhere";
  EXPECT_EQ(started[3], "<a file of its own for a moment>");

  // What a command makes is no list that the configure wrote, however its path is spelled.
  const std::string root = rules::kSource.generic_string();
  ProgramCommands written;
  written.lists = {{"-DMADE=<build>/./LICENSE", "-DLIST=<build>/CONTRIBUTING.md", "-Wl,-Map=<build>/README.md"}};
  written.commands = {{"LICENSE", "", 0, false}};
  written.commands[0].others = {"README.md"};
  PutWhatTheConfigureWrote(written, {root, "/c"}, false);
  EXPECT_EQ(written.lists[0][0], "-DMADE=<build>/./LICENSE");
  EXPECT_TRUE(written.lists[0][1].contains(Holds));
  EXPECT_EQ(written.lists[0][2], "-Wl,-Map=<build>/README.md") << "the map that a link writes beside the program";
}
