// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A list of commands that can be read in two ways is no answer about a build, and what a command holds comes back as it
// was.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#ninjas-list-of-commands
#include "architecture-guard/adapters/simulation-includes/configured-commands/read-ninja-compile-commands.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

namespace
{
  using namespace scfa::simulation_includes;

  /** A row with <file> in place of the text of its file. The case that fails is then wrong in this one place alone. */
  std::string RowWithFile(
    const std::string& file
  )
  {
    return R"({"directory":"/b","command":"cc -c f","file":)" + file + R"(,"output":"o"})";
  }

  std::string ListWithFile(
    const std::string& file
  )
  {
    return "[" + RowWithFile(file) + "]";
  }

  bool IsTaken(
    const std::string& text
  )
  {
    try {
      const NinjaCompileCommands commands("answer", text);
    } catch (const std::runtime_error&) {
      return false;
    }
    return true;
  }

  std::string FileOf(
    const std::string& text
  )
  {
    const NinjaCompileCommands commands("answer", text);
    return commands.Rows().size() == 1 ? std::string(commands.Rows()[0].file) : "not one row";
  }
} // namespace

TEST(
  ReadNinjaCompileCommands,
  KeepsPathsQuotesAndTheOrderOfTheRows
)
{
  const std::string text = R"([
  {
    "directory": "C:\\build",
    "command": "\"C:\\Program Files\\LLVM\\clang.exe\" -DNAME=\"A B\"\t-c a.cpp",
    "file": "\u0439\uD83D\uDE80.cpp",
    "output": "a.obj"
  },
  {"output":"b.obj","file":"b.cpp","directory":"","command":"cl"}
])";
  const NinjaCompileCommands commands("answer", text);
  ASSERT_EQ(commands.Rows().size(), 2U);
  const auto& first = commands.Rows()[0];
  EXPECT_EQ(first.directory, R"(C:\build)");
  EXPECT_EQ(first.command, "\"C:\\Program Files\\LLVM\\clang.exe\" -DNAME=\"A B\"\t-c a.cpp");
  EXPECT_EQ(first.file, "\xD0\xB9\xF0\x9F\x9A\x80.cpp");
  EXPECT_EQ(first.output, "a.obj");
  const auto& second = commands.Rows()[1];
  EXPECT_EQ(second.directory, "");
  EXPECT_EQ(second.command, "cl");
  EXPECT_EQ(second.file, "b.cpp");
  EXPECT_EQ(second.output, "b.obj");
  EXPECT_TRUE(IsTaken("[]\n"));
}

TEST(
  ReadNinjaCompileCommands,
  RefusesTextThatIsNoListOrGoesOnBehindIt
)
{
  const auto row = RowWithFile(R"("f")");
  ASSERT_TRUE(IsTaken("[" + row + "]"));
  for (const auto& text : std::vector<std::string>{
         std::string(),
         std::string("["),
         std::string("{}"),
         std::string("false true"),
         row,
         "[" + row,
         "[" + row + ",]",
         "[" + row + " " + row + "]",
         row + "," + row,
         "[" + row + "][" + row + "]",
         "[" + row + "] true",
         "[" + row + "],\"rows\":null",
         "[" + row + "] # a comment",
         "# a comment\n[" + row + "]",
         "[" + row + "]" + std::string(1, '\0'),
         "[" + row + std::string(1, '\0') + "]",
         "[" + row + ",null]",
         R"([["/b","cc -c f","f","o"]])",
         std::string(1'000'000, '['), // reading ends long before the stack does
       }) {
    EXPECT_FALSE(IsTaken(text)) << text.substr(0, 200);
  }
}

TEST(
  ReadNinjaCompileCommands,
  RefusesARowThatHasNotExactlyItsFourTexts
)
{
  for (const std::string file : {
         R"("f",)",
         R"("f":"g")",
         R"("f","g")",
         R"("f","a","b")",
         R"("f" "g")",
         "f",
         "null",
         "True",
         "true",
         "01",
         "1.",
         "1e+",
         "+9",
         "1x",
         "1",
         R"(["f"])",
         R"({"file":"f"})",
         R"("f",file:"f")",
         R"("f","file":"f")",
         R"("f","\u0066ile":"g")",
         R"("f","file":null)",
         R"(null,"file":"f")",
         R"("f","q":1,"w":2,"e":3,"r":4,"t":5,"y":6,"u":7,"i":8,"file":"g")",
         R"("f","arguments":["cc","-c","f"])",
       }) {
    EXPECT_FALSE(IsTaken(ListWithFile(file))) << file;
  }
  EXPECT_FALSE(IsTaken(R"([{"directory" "/b","command":"cc -c f","file":"f","output":"o"}])"));
  EXPECT_FALSE(IsTaken(R"([{"directory":"/b","command":"cc -c f","file":"f"}])"));
  EXPECT_FALSE(IsTaken(R"([{"directory":"/b","command":"cc -c f","File":"f","output":"o"}])"));
}

TEST(
  ReadNinjaCompileCommands,
  RefusesATextThatNoPathOrCommandCanBe
)
{
  for (const std::string file : {
         R"("\uD800")",
         R"("\uD800\u1234")",
         R"("\uDFFF")",
         R"("\u~987")",
         R"("\uABC")",
         R"("\q")",
         "\"needle\nline\"",
         "\"\xC0\xAF\"",
         "\"\xED\xA0\x80\"",
         "\"\xF4\x90\x80\x80\"",
         "\"\xF0\x80\"",
         R"("a\u0000b")",
       }) {
    EXPECT_FALSE(IsTaken(ListWithFile(file))) << file;
  }
  for (const std::string name : {"directory", "command", "output"}) {
    auto text = ListWithFile(R"("f")");
    text.insert(text.find("\"" + name + "\":\"") + name.size() + 4, R"(\u0000)");
    EXPECT_FALSE(IsTaken(text)) << text;
  }
}

// Ninja writes none of these. The parser reads each of them in one way only, so that no wrong path can come of it.
TEST(
  ReadNinjaCompileCommands,
  TakesWhatHasOneMeaningThoughItIsNoJson
)
{
  EXPECT_EQ(FileOf(ListWithFile("'f'")), "f");
  EXPECT_EQ(FileOf(ListWithFile(R"("\x41")")), "A");
  EXPECT_EQ(FileOf(ListWithFile("/* a comment */ \"f\" // another one\n")), "f");
  EXPECT_EQ(FileOf("\xEF\xBB\xBF" + ListWithFile(R"("f")")), "f");
  EXPECT_EQ(FileOf(R"([{"directory":"/b","command":"cc -c f","file\u0000x":"f","output":"o"}])"), "f");
}
