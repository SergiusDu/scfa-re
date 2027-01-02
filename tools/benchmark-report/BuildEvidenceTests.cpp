// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "BuildEvidence.h"
#include "BuildWorkspace.h"
#include "ClangSettingMeanings.h"
#include "ConfiguredActionWords.h"
#include "DeclaredKinds.h"
#include "DriverAnswers.h"
#include "FilesRead.h"
#include "LinkReadInputs.h"
#include "PairedRatio.h"
#include "ResultFile.h"

#include <algorithm>
#include <csignal>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <print>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

#if defined(_WIN32)
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <winioctl.h>
#endif

namespace
{
  using namespace benchmark_report;

  void Require(
    bool passes,
    const char* message
  )
  {
    if (!passes) {
      throw std::runtime_error(message);
    }
  }

  void Refused(
    const auto& action,
    const char* message
  )
  {
    try {
      action();
    } catch (const std::runtime_error&) {
      return;
    }
    throw std::runtime_error(message);
  }

  void WindowsBuildFolderSpelling()
  {
    const SideFolders folders{R"(C:\game\source\build)", R"(C:\game\source)", R"(C:\game\saved)"};
    std::string line =
      R"(c:\GAME\saved\a.obj C:/game/source/build/b.obj C:\GAME\source\file.cpp C:\game\sources\other.cpp)";
    Shorten(line, folders, true);
    Require(
      line == "<build>/a.obj <build>/b.obj <checkout>/file.cpp C:/game/sources/other.cpp",
      "Windows build folders were not shortened consistently"
    );
    constexpr std::string_view wrapped = R"("D:\Windows\System32\CMD.EXE" /C "cd /D D:\build && tool.EXE")" "\r";
    Require(NinjaShellCommand(wrapped, true) == R"(cd /D D:\build && tool.EXE)",
            "the Windows Ninja wrapper depended on the spelling of cmd.exe");
    const std::vector<std::string> bare{"ctest", "--start-instrumentation", "build"};
    const std::vector<std::string> executed{"exec", "ctest", "--start-instrumentation", "build"};
    const std::vector<std::string> tests{"ctest", "--output-on-failure", "build"};
    for (const bool windows : {true, false}) {
      Require(NinjaInstrumentationStart(bare, windows).empty() == !windows &&
                NinjaInstrumentationStart(executed, windows).empty() == windows,
              "CMake's record of a build was not told by the words of its system");
      Require(NinjaInstrumentationStart(tests, windows).empty(), "a run of the tests passed for CMake's record of a build");
    }
  }

  void WindowsBuildEnvironment()
  {
    if (!BuildEnvironmentValue("SCFA_BENCHMARK_TEST_WINDOWS_ENVIRONMENT")) {
      return;
    }
    BuildStudyPaths paths;
    paths.active = "fixture";
    for (const bool preparation : {true, false}) {
      const auto environment = BuildEnvironment(paths, false, preparation, true);
      for (const auto* expected : {"ProgramFiles=fixture-programs", "ProgramFiles(x86)=fixture-programs-x86",
                                   "ProgramW6432=fixture-programs-x64", "ProgramData=fixture-program-data",
                                   "PROCESSOR_ARCHITECTURE=fixture-processor"}) {
        Require(std::ranges::find(environment, expected) != environment.end(),
                "the Windows build lost a Visual Studio discovery variable");
      }
      const auto proxy = std::ranges::find(environment, "http_proxy=http://127.0.0.1:9");
      Require((proxy != environment.end()) == !preparation, "Windows build set the wrong proxy for this phase");
      Require(std::ranges::find(environment, "HTTP_PROXY=http://127.0.0.1:9") == environment.end(),
              "the Windows environment contains two spellings of the same proxy variable");
    }
  }

  void ReadOnlyBuildSnapshot(
    const std::filesystem::path& scratch
  )
  {
    namespace fs = std::filesystem;
    const auto root = scratch / "read-only-build-snapshot";
    auto nested = root;
    for (const auto letter : {'a', 'b', 'c', 'd'}) {
      nested /= std::string(70, letter);
    }
    fs::create_directories(nested);
    const auto object = nested / "object";
    std::ofstream(object) << "fixture\n";
    fs::permissions(object, fs::perms::owner_read, fs::perm_options::replace);
    Require(fs::is_regular_file(object), "the benchmark could not create an object under a long path");
    RemoveBuildSnapshot(root);
    Require(!fs::exists(root), "benchmark snapshot removal left a read-only object");
    RemoveBuildSnapshot(root);
  }

  void OpenBuildSnapshotFile(
    const std::filesystem::path& scratch
  )
  {
    namespace fs = std::filesystem;
    const auto root = scratch / "open-build-snapshot";
    fs::create_directory(root);
    const auto file = root / "object";
    std::ofstream(file) << "fixture\n";
    std::error_code error;
#if defined(_WIN32)
    const auto open = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    Require(open != INVALID_HANDLE_VALUE, "the benchmark could not open its locked-file fixture");
    RemoveBuildSnapshot(root, error);
    CloseHandle(open);
    Require(error && fs::exists(file), "benchmark snapshot removal did not surface the Windows sharing refusal");
#else
    std::ifstream open(file);
    Require(open.is_open(), "the benchmark could not open its deletion fixture");
    RemoveBuildSnapshot(root, error);
    Require(!error && !fs::exists(file), "benchmark snapshot removal failed on an open POSIX file");
#endif
    RemoveBuildSnapshot(root);
  }

  void NinjaPlanLineEndings(
    const std::filesystem::path& scratch
  )
  {
    const auto binary = scratch / "ninja-plan-line-endings";
    std::filesystem::create_directory(binary);
    const auto folder = binary.generic_string();
    const auto compdb = std::format(
      R"([{{"directory": "{}", "command": "cc -c a.c", "file": "a.c", "output": "a.o"}}])", folder
    );
    for (const auto* const end : {"\n", "\r\n"}) {
      std::ofstream(binary / "build.ninja", std::ios::binary)
        << "build start_instrument: START_INSTRUMENT CMakeFiles/instrument" << end << "build a.o: C_COMPILER" << end;
      const auto plan = ReadNinjaProductPlan(compdb, {}, {}, {folder, folder}, false, true);
      Require(plan && plan->startsInstrumentation, "the line ends of build.ninja hid CMake's record of a build");
      Require(plan->commands.size() == 1 && plan->commands.front().ninjaRule == "C_COMPILER",
              "the rule of a build step kept a line end of build.ninja");
    }
    constexpr std::string_view compdbStep =
      R"([{"directory": "D:/game/build", "command": "cc -c a.c", "file": "a.c", "output": "a.o"}])";
    for (const auto* const step : {"CMakeFiles/instrument", "CMakeFiles\\instrument"}) {
      std::ofstream(binary / "build.ninja", std::ios::binary) << "build start_instrument: START_INSTRUMENT " << step << "\n";
      const SideFolders folders{"D:/game/build", "D:/game", folder};
      const auto onWindows = ReadNinjaProductPlan(compdbStep, {}, {}, folders, true, true);
      Require(onWindows && onWindows->startsInstrumentation, "a GNU or a Microsoft plan for Windows hid CMake's record");
      const auto elsewhere = ReadNinjaProductPlan(compdbStep, {}, {}, folders, false, true);
      Require(elsewhere && elsewhere->startsInstrumentation == !std::string_view(step).contains('\\'),
              "a backslash passed for a slash outside Windows");
    }
    {
      // A file that the configure wrote is told by what differs in it, on one line also when Windows ended its lines.
      std::ofstream(binary / "globs.cmake", std::ios::binary) << "# rule at CMakeLists.txt:163\r\nset(FILES a.lua)\r\n";
      ProgramCommands plan;
      plan.commands.push_back({.output = "globs.stamp", .source = ""});
      plan.lists.push_back({"cmake", "-P", "<build>/globs.cmake"});
      PutWhatTheConfigureWrote(plan, {binary.string(), "<checkout>"}, true);
      const auto& written = plan.lists.front().back();
      Require(written == "<build>/globs.cmake holds {# rule at CMakeLists.txt:163 set(FILES a.lua) }",
              "a written file did not stand on one line");
      const std::string other = "<build>/globs.cmake holds {# rule at CMakeLists.txt:164 set(FILES a.lua) }";
      Require(
        WrittenFileAgainst(written, other) ==
          "<build>/globs.cmake holds, unlike the other side's: CMakeLists.txt:163",
        "a written file was not told by its difference alone"
      );
      Require(WrittenFileAgainst(written, written).contains("the same words"), "an equal text was told as a difference");
    }
    {
      // What CMake does behind a link for Windows: a second shell, or a script with the digest of its text behind it.
      constexpr std::string_view links = R"([
        {"directory": "D:/game/build", "file": "a.obj", "output": "src/one.exe", "command":
          "C:\\Windows\\system32\\cmd.exe /C \"cd . && C:\\bin\\link.exe a.obj && cmd.exe /C \"cd /D D:\\game && cmake.exe -DEXE=src/one.exe -P gate.cmake\"\""},
        {"directory": "D:/game/build", "file": "b.obj", "output": "two.exe", "command":
          "C:\\Windows\\system32\\cmd.exe /C \"cd . && C:\\bin\\link.exe b.obj && cmd.exe /C post-build.bat 0123456789abcdef\""}])";
      const SideFolders folders{"D:/game/build", "D:/game", binary.string()};
      auto plan = ReadProgramCommands(links, folders, true);
      Require(plan.has_value() && plan->commands.size() == 2, "two links for Windows were not read");
      const auto& nested = plan->lists.at(plan->commands[0].list);
      Require(std::ranges::contains(nested, "-DEXE=<output>") && std::ranges::contains(nested, "cmake.exe") &&
                std::ranges::count(nested, "&&") == 3,
              "the words of a second shell stood as one");
      const auto& scripted = plan->lists.at(plan->commands[1].list);
      Require(scripted.back() == "0123456789abcdef", "the digest of a script was not read");
      std::filesystem::remove(binary / "post-build.bat");
      auto without = *plan;
      PutWhatTheConfigureWrote(without, folders, true);
      Require(without.lists.at(without.commands[1].list).back() == "0123456789abcdef",
              "the digest of a script went without its text");
      std::ofstream(binary / "post-build.bat", std::ios::binary) << "@echo off\r\ncmake -P gate.cmake\r\n";
      PutWhatTheConfigureWrote(*plan, folders, true);
      Require(scripted.back() == "<build>/post-build.bat holds {@echo off cmake -P gate.cmake }",
              "a script of CMake was not compared by its text");
    }
    {
      std::vector<std::string> started{"clang", "C:/Users/me/AppData/Local/Temp/a-12.s", "/home/me/Temp/a.s"};
      NameFilesOfAMoment(started);
      Require(started[1] == "<a file of its own for a moment>" && started[2] == "/home/me/Temp/a.s",
              "a driver's file in the folder for a moment kept its chance name, or another file lost its own");
    }
    // A plan for Windows, read on every host: backslashes, and a build folder whose drive has a colon.
    std::ofstream(binary / "build.ninja", std::ios::binary)
      << "build start_instrument: START_INSTRUMENT CMakeFiles\\instrument\r\n"
      << "build a.o | ${cmake_ninja_workdir}a.o: C_COMPILER\r\n"
      << "build made.h other.h | ${cmake_ninja_workdir}made.h ${cmake_ninja_workdir}other.h: CUSTOM_COMMAND\r\n"
      << "  COMMAND = C:\\Windows\\system32\\cmd.exe /C \"cd /D D:\\game\\build && tool.exe made.h\"\r\n";
    const auto compdbWindows =
      R"([{"directory": "D:/game/build", "command": "cc -c a.c", "file": "a.c", "output": "a.o"}])";
    const auto plan = ReadNinjaProductPlan(compdbWindows, {}, {}, {"D:/game/build", "D:/game", folder}, true, true);
    Require(plan && plan->startsInstrumentation, "the backslash of Windows hid CMake's record of a build");
    std::set<std::string> outputs;
    for (const auto& command : plan->commands) {
      Require(outputs.insert(command.output).second, "an output of a plan for Windows has two makers");
      for (const auto& other : command.others) {
        Require(outputs.insert(other).second, "an output of a plan for Windows has two makers");
      }
    }
    Require(outputs == std::set<std::string>{"a.o", "made.h", "other.h"},
            "the colon of a Windows drive ended the name of an output");
    RemoveBuildSnapshot(binary);
  }

  void ConfigureCacheLineEndings(
    const std::filesystem::path& scratch
  )
  {
    const auto binary = scratch / "configure-cache-line-endings";
    std::filesystem::create_directory(binary);
    std::ofstream(binary / "CMakeCache.txt", std::ios::binary) << "# comment\r\n\r\nCMAKE_LINKER:FILEPATH=D:/Tools/link.EXE\r\n";
    const auto cache = ReadConfigureCache(binary);
    RemoveBuildSnapshot(binary);
    Require(cache == "CMAKE_LINKER:FILEPATH=D:/Tools/link.EXE\n", "the configure cache retained a CRLF delimiter");
  }

  void NinjaCommandDocumentClosure()
  {
    constexpr std::string_view row =
      R"({"directory":"/build","command":"clang++ -DINDEX=] a.cpp","file":"a.cpp","output":"a.o"})";
    const std::string complete = "[" + std::string(row) + "]";
    Require(ReadProgramCommands(complete, {}, false).has_value(), "a complete Ninja command document was refused");
    Require(
      !ReadProgramCommands(std::string_view(complete).substr(0, complete.size() - 1), {}, false),
      "a bracket inside a Ninja command counted as the end of its document"
    );
    std::string repeated = complete;
    repeated.insert(repeated.size() - 2, R"(,"file":"different.cpp")");
    Require(!ReadProgramCommands(repeated, {}, false), "a repeated Ninja command field was accepted");
    Require(!ReadProgramCommands(complete + "[]", {}, false), "a second Ninja command document was accepted");
  }

  void ConfigureOutsideProductBytes(
    const std::filesystem::path& scratch
  )
  {
    BuildStudyPaths paths;
    paths.active = scratch / "configure-closure";
    paths.binary = paths.active / "product";
    std::filesystem::create_directories(paths.binary);
    const auto input = paths.active / "generated-header";
    std::ofstream(input) << "before";
    const auto modified = std::filesystem::last_write_time(input);
    const auto previous = ConfigureFilesOutsideProduct(paths);
    std::ofstream(paths.binary / "object") << "product output";
    Require(ConfigureFilesOutsideProduct(paths) == previous, "normal product output changed the exterior inventory");
    std::ofstream(input) << "after!";
    std::filesystem::last_write_time(input, modified);
    const auto current = ConfigureFilesOutsideProduct(paths);
    std::filesystem::remove_all(paths.active);
    Require(current != previous, "configure rewrote equal-size bytes outside the product with its timestamp preserved");
  }

  void TruncatedMinGWTrace(
    const std::filesystem::path& scratch
  )
  {
    const auto output = scratch / "trace-test.exe";
    auto report = output;
    report += ".scfa-mingw-inputs";
    std::ofstream(report, std::ios::binary) << "lld-link -lldmingw sample\nld.lld: Reading object.obj\n";
    bool refused = false;
    try {
      (void)ReadLinkInputList(output, scratch, {});
    } catch (const std::runtime_error&) {
      refused = true;
    }
    std::filesystem::remove(report);
    Require(refused, "a MinGW read listing cut at a complete line was accepted without a terminal record");
    constexpr std::string_view finished = "lld-link -lldmingw sample\nld.lld: Reading library.a\n"
                                          "ld.lld: Reading library.a(object.obj)\n";
    std::ofstream(report, std::ios::binary) << finished;
    const auto outputName = output.generic_string();
    const auto reportName = report.generic_string();
    const auto byteCount = std::to_string(finished.size());
    const std::array<std::string_view, 4> arguments{outputName, reportName, "mingw", byteCount};
    Require(SealNativeLinkInputs(arguments) == 0, "a complete native linker listing could not be sealed");
    const auto inputs = ReadLinkInputList(output, scratch, {});
    Require(
      inputs.size() == 2 && inputs[0].member.empty() && inputs[1].file == inputs[0].file &&
        inputs[1].member == "object.obj",
      "the native linker record lost its ordered archive member"
    );
    auto sealed = output;
    sealed += ".scfa-link-inputs.fb";
    const auto bytes = ReadBuildLog(sealed);
    std::filesystem::remove(report);
    std::filesystem::remove(sealed);
    Require(
      !ReadNativeLinkReceipt(std::string_view(bytes).substr(0, bytes.size() - 1), output),
      "a cut native linker record was accepted"
    );
    Require(
      !ReadNativeLinkReceipt(bytes, scratch / "other.exe"), "native link evidence was accepted for another output"
    );
  }

  /** The object that LLD joins from the resources is no file, and every other name without a file is still refused. */
  void JoinedResourcesInMinGWTrace(
    const std::filesystem::path& scratch
  )
  {
    const auto output = scratch / "resource-trace-test.exe";
    auto report = output;
    report += ".scfa-mingw-inputs";
    auto sealed = output;
    sealed += ".scfa-link-inputs.fb";
    const std::string joined = "ld.lld.exe: Reading internal .obj file created from .res files\n";
    const auto seal = [&](const std::string& reads) {
      const auto text = "lld-link -lldmingw first.obj icon.res\nld.lld.exe: Reading first.obj\n" + reads;
      std::ofstream(report, std::ios::binary) << text;
      const auto outputName = output.generic_string();
      const auto reportName = report.generic_string();
      const auto byteCount = std::to_string(text.size());
      const std::array<std::string_view, 4> arguments{outputName, reportName, "mingw", byteCount};
      return SealNativeLinkInputs(arguments);
    };
    Require(seal(joined) == 0, "the resources that the MinGW linker joined were refused");
    auto inputs = ReadLinkInputList(output, scratch, {});
    Require(
      inputs.size() == 1 && inputs.front().file == "first.obj", "an object that is no file stands among the files read"
    );
    Require(seal(joined + joined) != 0, "two joined resource objects of one program were accepted");
    Require(
      seal("ld.lld.exe: Reading internal .obj file\n") == 0, "an unknown name was refused before it was looked for"
    );
    inputs = ReadLinkInputList(output, scratch, {});
    Require(inputs.size() == 2, "an unknown input of the linker vanished from the files read");
    std::filesystem::remove(report);
    std::filesystem::remove(sealed);
  }

  void RequireObservedCommandIdentity(
    bool repeated
  )
  {
    BuildPlan plan;
    plan.commands.commands = {{"program", {}, 0}};
    plan.products = {"program"};
    IndexBuildPlan(plan);
    BuildObservation observed;
    observed.steps = {{"program", {}, 0, 1, 0, 9}};
    if (repeated) {
      plan.commandHashes.emplace("program", 9);
      observed.steps.push_back(observed.steps.front());
    }
    Refused(
      [&] {
      ValidateBuildObservation(BuildCase::Uncached, plan, {}, true, observed);
    },
      repeated ? "a repeated observation of one Ninja output was accepted"
               : "a Ninja output without expected command identity was accepted"
    );
  }

  void DeclaredKindFaults()
  {
    using enum BuildDifferenceKind;
    using enum BuildDifferenceEvidence;
    const auto judge = [](const auto& words, const auto& differences) {
      return JudgeBuildDifferences(ParseBuildDifferenceQuestion(words), differences, true);
    };
    const std::array<std::string_view, 2> toolchain{"--differs", "toolchain"};
    const std::array<std::string_view, 3> both{"--differs", "compiler", "linker"};
    const std::array<std::string_view, 2> compiler{"--differs", "compiler"};
    const std::array<std::string_view, 2> scoped{"--differs", "dependencies:ffmpeg"};
    const std::array<std::string_view, 1> control{"--same"};
    const std::array one{BuildInputDifference{"compiler binary", {{Compiler, {}}}, Observed}};
    const std::array linked{BuildInputDifference{"resource tool", {{Sdk, {}}, {BuildTools, {}}}, Observed}};
    const std::array pin{BuildInputDifference{"compiler pin", {{Compiler, {}}}, DeclaredInput}};
    const std::array unknown{BuildInputDifference{"unclassified input", {}, Observed}};
    const std::array unread{BuildInputDifference{"unread guide", {}, LeftOut}};
    const std::array dependency{BuildInputDifference{"FFmpeg config.h", {{Dependencies, "ffmpeg"}}, Observed}};
    const std::array wrongLibrary{BuildInputDifference{"SDL3 config.h", {{Dependencies, "SDL3"}}, Observed}};
    const std::array hiddenSetting{BuildInputDifference{"FFmpeg optimization", {{Settings, "optimize"}}, Observed}};
    const std::array pendingGroup{BuildInputDifference{"machine evidence", {{Toolchain, {}}}, PendingRead}};
    Require(judge(toolchain, one).attribution == "compiler alone", "a toolchain group needs only one changed member");
    Require(judge(compiler, one).attribution == "compiler alone", "a sole compiler difference lost its attribution");
    Require(
      judge(both, one).refusals == std::vector<std::string>{"linker has no difference"},
      "independently declared kinds need separate evidence"
    );
    Require(
      judge(toolchain, linked).attribution == "Both builds as a whole", "a multi-label change named a sole cause"
    );
    Require(!judge(toolchain, unknown).refusals.empty(), "an unclassified input was admitted");
    Require(!judge(toolchain, pin).refusals.empty(), "a pin declaration counted as an observed difference");
    Require(judge(control, unread).attribution == "Control", "a proven unread file blocked the control");
    Require(judge(scoped, dependency).attribution == "dependencies alone", "the named dependency was refused");
    Require(!judge(scoped, wrongLibrary).refusals.empty(), "a dependency escaped its declared scope");
    Require(!judge(toolchain, hiddenSetting).refusals.empty(), "toolchain absorbed an optimization change");
    const auto provisional = JudgeBuildDifferences(ParseBuildDifferenceQuestion(toolchain), pendingGroup, false);
    Require(provisional.refusals.empty() && provisional.pending.size() == 1 && provisional.pending[0].kind == Toolchain,
      "a pending group was reported as an absent difference");
    Require(!judge(toolchain, pendingGroup).refusals.empty(), "a completed phase accepted a pending group");
    const std::array<std::string_view, 2> option{"--option", "optimize=-O3"};
    Require(judge(option, hiddenSetting).attribution == "settings alone", "the named setting row did not match");
  }

  void MissingBuildMachineReceipt(
    const std::filesystem::path& scratch
  )
  {
    BuildStudyResult receipt;
    receipt.form = "dev";
    receipt.question = "fixture";
    receipt.experiment = "fixture-experiment";
    receipt.expectedPairs = 2;
    receipt.expectedMachines = 3;
    receipt.revisions = {"baseline", "candidate"};
    receipt.plans = {"baseline plan", "candidate plan"};
    for (auto& report : receipt.cases) {
      report.fault = "case-specific fault";
    }
    auto& configured = receipt.cases[static_cast<unsigned>(BuildCase::Configure)];
    configured.fault.clear();
    for (const bool candidateFirst : {false, true}) {
      auto& pair = configured.pairs.emplace_back();
      pair.candidateFirst = candidateFirst;
      pair.sides[0].emplace_back().usage.elapsed = 100;
      pair.sides[1].emplace_back().usage.elapsed = 200;
    }
    const auto root = scratch / "fixture-missing-build-machine";
    const std::array paths{root / "one" / BuildStudyReceiptName, root / "two" / BuildStudyReceiptName};
    BuildStudySchedule schedule;
    schedule.observationsPerSide = 1;
    receipt.finished = true;
    for (const auto& condition : BuildCaseConditions) {
      schedule.cases.push_back({condition.kind, {0, 1}});
      receipt.completedCases.push_back(condition.kind);
    }
    for (std::size_t slot = 0; slot < paths.size(); ++slot) {
      receipt.machine = std::to_string(slot + 1);
      std::filesystem::create_directories(paths[slot].parent_path());
      WriteBuildStudySchedule(paths[slot].parent_path() / BuildStudyScheduleName, receipt, schedule);
      WriteBuildStudyResult(paths[slot], receipt);
    }
    const int result = ReportBuildStudies(paths);
    std::filesystem::remove_all(root);
    Require(result != 0, "two complete machine receipts decided a three-machine question");
  }

  void MachineReadFaults(
    const std::filesystem::path& scratch
  )
  {
    using enum BuildDifferenceKind;
    using enum BuildReadSource;
    const auto entry = [](std::string path, std::string_view bytes, BuildDifferenceKind kind, BuildReadSource source) {
      auto digest = DigestBuildValue(bytes);
      digest.path = std::move(path);
      return BuildReadEntry{std::move(digest), kind, {}, static_cast<std::uint8_t>(source)};
    };
    const std::uint8_t fileSources = static_cast<std::uint8_t>(Configure) | static_cast<std::uint8_t>(Compile) |
      static_cast<std::uint8_t>(Link) | static_cast<std::uint8_t>(Program);
    BuildReadEvidence baseline{
      {
        entry("CMakeLists.txt", "baseline layout", BuildFiles, Configure),
        entry("shared.h", "0", Sources, Compile),
        entry("folder-a/library.lib", "library", Dependencies, Link),
        entry("compiler.exe", "program", Compiler, Program),
      },
      0,
      0,
      fileSources
    };
    AppendBuildEnvironmentReads(baseline, std::array{std::string("SAME=1")});
    SortBuildReadEntries(baseline);
    auto candidate = baseline;
    const auto change = [&](std::string_view name, const BuildReadEntry& replacement) {
      const auto row = std::ranges::find_if(candidate.entries, [&](const auto& read) {
        return read.digest.path == name;
      });
      Require(row != candidate.entries.end(), "machine input fixture is missing a row");
      *row = replacement;
    };
    change("CMakeLists.txt", entry("CMakeLists.txt", "candidate layout", BuildFiles, Configure));
    SortBuildReadEntries(candidate);
    const auto control = candidate;
    const std::array<std::string_view, 2> words{"--differs", "build-files"};
    const auto declared = ParseBuildDifferenceQuestion(words);
    const auto judge = [&] {
      SortBuildReadEntries(candidate);
      return JudgeBuildDifferences(declared, CompareBuildReads(baseline, candidate), true);
    };
    const auto namesFault = [](const BuildDifferenceJudgment& judgment, std::string_view name) {
      return std::ranges::any_of(judgment.refusals, [&](const auto& fault) {
        return fault.contains(name);
      });
    };
    Require(judge().refusals.empty(), "machine read control refused the single declared difference");
    candidate.entries.push_back(entry("one-side.h", "0", Sources, Compile));
    Require(namesFault(judge(), "one-side.h"), "a one-side header escaped the machine judge");
    candidate = control;
    change("shared.h", entry("shared.h", "1", Sources, Compile));
    Require(namesFault(judge(), "shared.h"), "a header byte change escaped the machine judge");
    candidate = control;
    change("folder-a/library.lib", entry("folder-b/library.lib", "library", Dependencies, Link));
    Require(namesFault(judge(), "folder-b/library.lib"), "a library from a different folder escaped the machine judge");
    candidate = control;
    AppendBuildEnvironmentReads(candidate, std::array{std::string("PLANTED_VARIABLE=1")});
    Require(namesFault(judge(), "PLANTED_VARIABLE"), "a one-side variable escaped the machine judge");
    candidate = baseline;
    Require(namesFault(judge(), "build-files has no difference"), "an unused declaration escaped the machine judge");
    auto leftReads = baseline;
    const auto header = std::ranges::find_if(leftReads.entries, [](const auto& row) {
      return row.digest.path == "shared.h";
    });
    Require(header != leftReads.entries.end(), "the action membership fixture needs its shared header");
    const auto index = static_cast<std::size_t>(header - leftReads.entries.begin());
    leftReads.actions = {{"a.o", {index}}, {"b.o", {}}};
    auto rightReads = control;
    rightReads.actions = {{"a.o", {}}, {"b.o", {index}}};
    const auto moved = JudgeBuildDifferences(declared, CompareBuildReads(leftReads, rightReads), true);
    Require(
      namesFault(moved, "a.o reads shared.h") && namesFault(moved, "b.o reads shared.h"),
      "moving a header between actions preserved the global list and escaped the machine judge"
    );

    BuildStudyResult receipt;
    receipt.experiment = "fixture machine admission";
    receipt.machine = "one";
    receipt.form = "dev";
    receipt.revisions = {"baseline", "candidate"};
    const auto record = scratch / "bound-machine-read-fixture.fb";
    const auto differences = CompareBuildReads(baseline, control);
    WriteBuildMachineReadReceipt(record, receipt, baseline, control, baseline, control, declared, differences);
    const auto bytes = ReadBuildLog(record);
    std::filesystem::remove(record);
    Require(ReadBuildMachineAdmission(bytes, receipt).has_value(), "complete bound machine evidence was refused");
    receipt.revisions[1] = "different candidate";
    Require(!ReadBuildMachineAdmission(bytes, receipt), "a machine record was borrowed from another build");
    const auto shortList = ReadNinjaDependencies("object.o: #deps 2, deps mtime 8 (VALID)\n    shared.h\n");
    Require(!shortList && shortList.error().contains("object.o"), "a truncated dependency list lost the object name");

    const auto program = scratch / "sealed-build-program";
    {
      std::ofstream bytes(program, std::ios::binary);
      bytes << "program";
    }
    auto seal = DigestBuildInput(program);
    seal.path = program.generic_string();
    const BuildReadEvidence executable{{{std::move(seal), Compiler, {}, static_cast<std::uint8_t>(Program)}}};
    VerifyBuildProgramDigests(executable, {scratch.string(), scratch.string()});
    {
      std::ofstream bytes(program, std::ios::binary | std::ios::trunc);
      bytes << "replace";
    }
    bool named = false;
    try {
      VerifyBuildProgramDigests(executable, {scratch.string(), scratch.string()});
    } catch (const std::runtime_error& error) {
      named = std::string_view(error.what()).contains("sealed-build-program");
    }
    std::filesystem::remove(program);
    Require(named, "a replaced program escaped the seal or was refused without its name");
  }

  void ConfiguredCommandWordFaults()
  {
    constexpr auto compilerRule = "CXX_COMPILER_fixture";
    const std::vector<std::string> baseline{"/baseline/bin/clang++", "-c", "<source>", "-o", "<output>"};
    auto candidate = baseline;
    candidate.front() = "/candidate/bin/clang++";
    const std::array<std::string_view, 2> tools{"--differs", "toolchain"};
    const std::array<std::string_view, 3> settings{"--differs", "toolchain", "settings"};
    const auto toolchain = ParseBuildDifferenceQuestion(tools);
    const auto both = ParseBuildDifferenceQuestion(settings);
    const auto equalWords = CompareConfiguredActionWords("fixture.o", compilerRule, baseline, candidate);
    Require(JudgeBuildDifferences(toolchain, equalWords, true).refusals.empty(), "equal flags refused a compiler change");

    struct Plant
    {
      std::string_view rule;
      std::string_view flag;
      std::string_view operand;
    };
    for (const auto& [rule, flag, operand] : std::array{
           Plant{compilerRule, "-funroll-loops", ""},
           Plant{compilerRule, "-DPLANTED=1", ""},
           Plant{compilerRule, "-mllvm", "-inline-threshold=123"},
           Plant{compilerRule, "-fstack-protector-strong", ""},
           Plant{"CXX_EXECUTABLE_LINKER_fixture", "-Wl,--no-undefined", ""},
           Plant{"ASM_COMPILER_fixture", "-Wa,--fatal-warnings", ""},
           Plant{"RC_COMPILER_fixture", "/DPLANTED_RESOURCE=1", ""},
         }) {
      auto planted = baseline;
      planted.emplace_back(flag);
      if (!operand.empty()) {
        planted.emplace_back(operand);
      }
      auto differences = CompareConfiguredActionWords("fixture", rule, baseline, planted);
      differences.insert(differences.end(), equalWords.begin(), equalWords.end());
      const auto refused = JudgeBuildDifferences(toolchain, differences, true);
      Require(refused.refusals.size() == 1 && refused.refusals.front().contains(flag), "a named flag escaped refusal");
      const auto namedSettings = JudgeBuildDifferences(both, differences, true);
      Require(
        namedSettings.refusals.empty() == (flag != "-mllvm"),
        "an unclassified inner LLVM operation or a declared setting was judged incorrectly"
      );
    }
    {
      using enum BuildDifferenceKind;
      using Words = std::vector<std::string>;
      constexpr std::string_view linkRule = "CXX_EXECUTABLE_LINKER_fixture", resourceRule = "RC_COMPILER_fixture";
      const auto only = [&](const std::string_view rule, const Words& program, const Words& more,
                            const BuildArgumentOrigin origin = BuildArgumentOrigin::Recipe) {
        auto longer = program;
        longer.insert(longer.end(), more.begin(), more.end());
        const auto found = CompareConfiguredActionWords("fixture", rule, program, longer, origin);
        Require(found.size() == 1, "words that belong together were judged as several");
        return found.front().labels;
      };
      const auto is = [](const std::vector<BuildDifferenceLabel>& labels, const BuildDifferenceKind kind) {
        return labels.size() == 1 && labels.front().kind == kind && labels.front().scope.empty();
      };
      const Words microsoft{"C:/llvm/bin/clang-cl.exe"}, gnu{"/llvm/bin/clang++"}, link{"C:/llvm/bin/lld-link.exe"};
      Require(is(only(compilerRule, microsoft, {"/vctoolsdir", "C:/VC/Tools/14.52"}), Sdk) &&
                is(only(compilerRule, microsoft, {"/winsdkversion", "10.0.1.0"}), Sdk) &&
                is(only(linkRule, link, {"/winsdkdir:C:/Kits/10"}), Sdk) &&
                is(only(linkRule, link, {"kernel32.lib"}), Sdk) &&
                is(only(linkRule, link, {"C:/Kits/10/Lib/um/x64/dxguid.lib"}), Sdk) &&
                is(only(compilerRule, gnu, {"-target", "x86_64-w64-windows-gnu"}), Sdk),
              "a word of the Windows SDK was not known");
      Require(is(only(linkRule, link, {"C:/Kits/10/Lib/ucrt/x64/libucrt.lib"}), CRuntime) &&
                is(only(linkRule, gnu, {"crt2.o"}, BuildArgumentOrigin::Driver), CRuntime) &&
                is(only(compilerRule, gnu, {"-stdlib++-isystem", "/cxx/v1"}), CxxLibrary),
              "a file of the C runtime or the folder of the C++ library was not known");
      Require(is(only(linkRule, link, {"d3dx9.lib"}), Dependencies) &&
                is(only(linkRule, link, {"cmake/deps/zlib/scfa_zlib.lib"}), BuildFiles) &&
                is(only(linkRule, link, {"vs_link_exe"}), BuildFiles),
              "a library or a step of the build itself was not known");
      Require(is(only(compilerRule, microsoft, {"/FIplatform/PlatformDefines.h"}), Settings) &&
                is(only(compilerRule, microsoft, {"/Yu<build>/src/cmake_pch.hxx"}), Settings) &&
                is(only(compilerRule, gnu, {"-include", "platform/PlatformDefines.h"}), Settings) &&
                is(only(compilerRule, microsoft, {"-mllvm", "-x86-asm-syntax=intel"}, BuildArgumentOrigin::Driver),
                   Settings),
              "an option whose value is a path was not known");
      Require(is(only(compilerRule, microsoft, {"C:/llvm/bin/clang.exe"}, BuildArgumentOrigin::Driver), Compiler) &&
                is(only(linkRule, gnu, {"/llvm/bin/ld.lld"}, BuildArgumentOrigin::Driver), Linker) &&
                is(only(linkRule, link, {"Build config: +assertions"}, BuildArgumentOrigin::Driver), Compiler),
              "a program that the driver starts was not known");
      const Words resource{"cmake", "-E", "cmake_llvm_rc", "<source>", "<output>.pp", "C:/one/clang-cl.exe", "-E", "--",
                           "<source>", "++", "C:/one/llvm-rc.exe", "/fo", "<output>"};
      auto other = resource;
      other[5] = "C:/two/clang-cl.exe";
      other[10] = "C:/two/llvm-rc.exe";
      const auto programs = CompareConfiguredActionWords("fixture", resourceRule, resource, other);
      Require(programs.size() == 4 && std::ranges::count_if(programs, [&](const auto& one) {
        return is(one.labels, Compiler) && one.subject.contains("clang-cl");
      }) == 2 && std::ranges::count_if(programs, [&](const auto& one) {
        return is(one.labels, Sdk) && one.subject.contains("llvm-rc");
      }) == 2, "the two programs of a resource were not told apart");
      Require(is(only(resourceRule, {"windres"}, {"-O", "coff"}), Settings), "windres lost the value of its option");
      // Beside each known word stands one that nobody has judged: it gets no kind, and the comparison stops.
      Require(only(linkRule, link, {"strange.lib"}).empty() && only(linkRule, link, {"C:/else/where.lib"}).empty() &&
                only(compilerRule, gnu, {"/Food/kernel32"}).empty() &&
                only(compilerRule, gnu, {"/FIplatform/PlatformDefines.h"}).empty() &&
                only(compilerRule, microsoft, {"C:/llvm/bin/clang.exe"}).empty() &&
                only(compilerRule, microsoft, {"-mllvm", "-x86-asm-syntax=intel"}).empty() &&
                only(compilerRule, microsoft, {"C:/bin/clang-format.exe"}, BuildArgumentOrigin::Driver).empty(),
              "a word that nobody has judged got a kind");
      Require(is(LoneCompileKind("<checkout>/src/moho/New.cpp", false), Sources) &&
                is(LoneCompileKind("<checkout>/src/scfa/Known.cpp", true), BuildFiles) &&
                is(LoneCompileKind("<checkout>/cmake/engine/gates/Gates.cpp", false), BuildFiles) &&
                is(LoneCompileKind("<build>/src/cmake_pch.cxx", false), BuildFiles) &&
                is(LoneCompileKind("D:/x/scfa-cache/built/source-ffmpeg-9/a.c", false), Dependencies) &&
                LoneCompileKind("D:/x/a.c", false).empty(),
              "a compile that one side alone has was not judged by its place");
    }
    auto unknown = baseline;
    unknown.emplace_back("opaque-input");
    const auto unexplained = CompareConfiguredActionWords("fixture", compilerRule, baseline, unknown);
    Require(unexplained.size() == 1 && unexplained.front().labels.empty(), "opaque input acquired an invented meaning");
    auto forwarded = baseline;
    forwarded.insert(forwarded.end(), {"-mllvm", "-inline-threshold=123"});
    auto singleWord = baseline;
    singleWord.emplace_back("-mllvm -inline-threshold=123");
    Require(
      !CompareConfiguredActionWords("fixture", compilerRule, forwarded, singleWord).empty(),
      "an operand and a quoted word were treated as the same argument sequence"
    );
  }

  void DriverMeaningFixture(
    const std::string& clang,
    const std::string& work
  )
  {
    const auto query = [&](std::vector<std::string> words) {
      words.insert(words.begin(), clang);
      ProgramCommands plan;
      plan.commands.push_back({.output = "sample.o", .source = "sample.cpp"});
      plan.lists.push_back(std::move(words));
#if defined(_WIN32)
      constexpr bool windows = true;
#else
      constexpr bool windows = false;
#endif
      auto answers = AskTheDrivers(plan, {work, work}, work, windows);
      if (!answers) {
        throw std::runtime_error(answers.error());
      }
      return std::move(answers->front());
    };
    const auto select = [](const auto& words, const auto& prefixes) {
      std::vector<std::string> selected;
      for (const auto& word : words) {
        if (std::ranges::any_of(prefixes, [&](const auto prefix) {
          return word.starts_with(prefix);
        })) {
          selected.push_back(word);
        }
      }
      Require(!selected.empty(), "no setting words were read from the real Clang driver");
      return selected;
    };
    const auto normal = query(
      {"--target=x86_64-w64-windows-gnu",
       "-march=x86-64-v2",
       "-O3",
       "-ffp-contract=off",
       "-flto=thin",
       "-fstack-protector-strong",
       "-DNDEBUG",
       "-ffunction-sections",
       "-fdata-sections",
       "-gline-tables-only",
       "-c"}
    );
    const auto equivalent = query(
      {"--driver-mode=cl",
       "/clang:--target=x86_64-pc-windows-msvc",
       "/clang:-march=x86-64-v2",
       "/clang:-O3",
       "/clang:-ffp-contract=off",
       "/c"}
    );
    {
      // By its name alone the driver is in Microsoft's style before it reads its words from a file.
      namespace fs = std::filesystem;
      const auto style = fs::path(work) / ("clang-cl" + fs::path(clang).extension().string());
      std::error_code failed;
      fs::remove(style, failed);
      fs::create_symlink(fs::absolute(clang), style, failed);
      if (failed) {
        fs::copy_file(clang, style); // Windows gives a link to few
      }
      ProgramCommands plan;
      plan.commands.push_back({.output = "sample.o", .source = "sample.cpp"});
      plan.lists.push_back({style.string(), "--target=x86_64-pc-windows-msvc", "/vctoolsdir", "C:/Program Files/VC", "/c"});
      // CMake's step for a resource: clang writes its text, and what stands behind ++ is the resource compiler's.
      plan.commands.push_back({.output = "sample.res", .source = "sample.rc", .list = 1});
      plan.lists.push_back({"cmake", "-E", "cmake_llvm_rc", "<source>", "<output>.pp", style.string(), "/DKEPT", "-E",
                            "--", "<source>", "++", "C:/llvm-rc.exe", "/DLOST", "/fo", "<output>", "<output>.pp"});
      plan.commands.push_back({.output = "sample.S.obj", .source = "sample.S", .list = 2});
      plan.lists.push_back({style.string(), "--target=x86_64-pc-windows-msvc", "/Fo<output>", "-c", "--", "<source>"});
#if !defined(_WIN32)
      { // The drivers end their lines on Windows with a carriage return: here a program that does the same.
        const auto speaks = fs::path(work) / "windows" / "clang";
        fs::create_directories(speaks.parent_path());
        std::ofstream(speaks, std::ios::binary)
          << "#!/bin/sh\nprintf 'clang version 1\\r\\n (in-process)\\r\\n \"/bin/clang\" \"-cc1\" \"-O2\"\\r\\n'\n";
        fs::permissions(speaks, fs::perms::owner_all);
        ProgramCommands one;
        one.commands.push_back({.output = "sample.o", .source = "sample.cpp"});
        one.lists.push_back({speaks.string(), "-c"});
        const auto said = AskTheDrivers(one, {work, work}, work, false);
        fs::remove_all(speaks.parent_path());
        Require(said && said->front() == std::vector<std::string>{"clang version 1", "(in-process)", "/bin/clang", "-cc1", "-O2"},
                "a carriage return stood in the answer of a driver");
      }
#endif
      const auto answers = AskTheDrivers(plan, {work, work}, work, BuildCommandsUseWindowsSyntax());
      fs::remove(style, failed);
      if (!answers) {
        throw std::runtime_error("clang-cl was asked with other words than CMake hands to it: " + answers.error());
      }
      Require(std::ranges::contains((*answers)[1], "-D KEPT") && !std::ranges::contains((*answers)[1], "-D LOST"),
              "a resource's text was asked for with the words of the resource compiler");
      Require(std::ranges::contains(answers->back(), "-o <a file of its own for a moment>"),
              "clang-cl's text of an assembler file stood under the name of our empty source");
    }
    const auto changed =
      query({"--target=x86_64-w64-windows-gnu", "-march=x86-64-v3", "-O2", "-ffp-contract=fast", "-g", "-c"});
    constexpr std::array equivalentWords{"-target-cpu ", "-target-feature ", "-O", "-ffp-contract="};
    const auto baseline = select(normal, equivalentWords);
    Require(
      CompareClangSettingMeanings("FFmpeg compile", baseline, select(equivalent, equivalentWords)).empty(),
      "equivalent clang++ and clang-cl settings were refused"
    );
    constexpr std::array changedWords{
      "-target-cpu ",
      "-target-feature ",
      "-O",
      "-ffp-contract=",
      "-flto=",
      "-stack-protector ",
      "-D NDEBUG",
      "-ffunction-sections",
      "-fdata-sections",
      "-debug-info-kind="
    };
    const auto differences =
      CompareClangSettingMeanings("FFmpeg compile", select(normal, changedWords), select(changed, changedWords));
    for (const auto row :
         {"optimize",
          "processor",
          "no-contraction",
          "thinlto",
          "stack-protector",
          "no-assert",
          "function-sections",
          "data-sections",
          "names-for-a-debugger"}) {
      Require(
        std::ranges::any_of(
          differences,
          [&](const auto& difference) {
        return difference.labels.size() == 1 && difference.labels.front().scope == row;
      }
        ),
        "a changed effective setting was lost"
      );
    }
    auto unknown = baseline;
    unknown.emplace_back("-unclassified-driver-word");
    const auto unexplained = CompareClangSettingMeanings("FFmpeg compile", baseline, unknown);
    Require(unexplained.size() == 1 && unexplained.front().labels.empty(), "an unknown driver word was classified");
  }

  void ReadFilesHaveTheirKind()
  {
    using enum BuildDifferenceKind;
    struct Read
    {
      std::string_view path;
      BuildDifferenceKind kind;
      std::string_view scope;
    };
    // Representative Windows cache paths with fixture versions.
    constexpr std::string_view cache = "D:/a/scfa-re/tmp/benchmark/build-1/study/active/scfa-cache/built/";
    constexpr std::array reads{
      Read{"source-ffmpeg-1.2.3-1a4d394ae63d190a/ffmpeg/libavcodec/ac3_parser.c", Dependencies, "ffmpeg"},
      Read{"source-two-words-94899e0-1a4d394ae63d190a/a.h", Dependencies, "two-words"},
      Read{"dxc-1a4d394ae63d190a/lib/dxcompiler.lib", Dependencies, "dxc"},
      Read{"cxx-library-1.2.3-x86-64-v3-1a4d394ae63d190a/include/c++/v1/vector", CxxLibrary, ""},
      Read{"tool-llvm-1.2.3-2fffcc81b36bf996/clang+llvm-1.2.3-x86_64-pc-windows-msvc/lib/clang/1/include/stddef.h", Compiler, ""},
      Read{"tool-mingw-w64-19700101-1a4d394ae63d190a/generic-w64-mingw32/include/windows.h", CRuntime, ""}
    };
    for (const auto& read : reads) {
      const auto label = FileReadKind(std::string(cache).append(read.path), BuildReadSource::Compile);
      Require(label.kind == read.kind && label.scope == read.scope, std::string(read.path).c_str());
    }
    Require(
      FileReadKind("C:/Program Files (x86)/Windows Kits/10/Include/10.0/um/windows.h", BuildReadSource::Compile).kind == Sdk &&
        FileReadKind("C:/Program Files/Microsoft Visual Studio/18/Enterprise/VC/Tools/MSVC/14/include/vector", BuildReadSource::Compile)
            .kind == CxxLibrary,
      "Microsoft's headers got another kind"
    );
    // Microsoft's linker tells small letters for a file whose name on the disk has large ones.
    constexpr auto onDisk = "C:/Program Files/Microsoft Visual Studio/18/Enterprise/VC/Tools/MSVC/14/lib/x64/libcmt.amd64.pdb";
    constexpr auto told = "c:/program files/microsoft visual studio/18/enterprise/vc/tools/msvc/14/lib/x64/libcmt.amd64.pdb";
    Require(NameOfReadFile(told, onDisk, true) == onDisk, "one file has two names on Windows");
    Require(NameOfReadFile(told, onDisk, false) == told, "letter case was changed on a system where it counts");
    Require(NameOfReadFile("D:/link/a.lib", "D:/there/a.lib", true) == "D:/link/a.lib", "a link lost its own name");
    Require(
      FileReadKind(NameOfReadFile(told, onDisk, true), BuildReadSource::Link).kind == CxxLibrary,
      "a library of Microsoft's compiler got another kind"
    );
    Refused([&] {
      (void)FileReadKind(std::string(cache).append("invented-1/a.h"), BuildReadSource::Compile);
    }, "a folder that nobody knows got a kind");
  }

  void EvidenceFaults()
  {
    // Vary the log format independently of the action row.
    constexpr std::string_view log =
      "# ninja log v7\n9\t110\t1798386615113027839\tCMakeFiles/example.cpp.o\t2013f7cb64a075d5\n";
    const auto steps = ReadNinjaAppend({}, log, false);
    Require(steps.size() == 1 && steps.front().end - steps.front().start == 101, "Ninja row was not read");
    Require(ReadNinjaAppend(log, log, false).empty(), "an existing Ninja row was counted again");
    Require(ReadNinjaAppend({}, "# ninja log v7\n0\t1\t2\tsrc\\a.obj\t3\n", true).front().output == "src/a.obj" &&
              ReadNinjaAppend({}, "# ninja log v7\n0\t1\t2\tsrc\\a.obj\t3\n", false).front().output == "src\\a.obj",
            "a file of a Windows log was not named as the plan names it");
    const auto unknown = std::string(log).replace(12, 1, "9");
    Refused([&] {
      (void)ReadNinjaAppend({}, unknown, false);
    }, "unknown Ninja log version counted");
    Refused([&] {
      (void)ReadNinjaAppend(log, unknown, false);
    }, "a rewritten Ninja log counted");
    constexpr std::string_view stats =
      "direct_cache_hit\t0\npreprocessed_cache_hit\t0\ncache_miss\t0\nfiles_in_cache\t0\n";
    (void)ReadCacheSnapshot(stats);
    Refused([&] {
      (void)ReadCacheSnapshot(std::string(stats) + "future_counter\t0\n");
    }, "unknown ccache counter counted");
    Refused([&] {
      (void)ReadCacheMissFiles({}, "# source.C\nfuture_counter\n", {});
    }, "unknown ccache log row counted");

    BuildPlan plan;
    plan.commands.commands = {{"example.cpp.o", "<checkout>/example.cpp", 0}, {"product", {}, 0}};
    plan.commands.commands[1].madeOf = {"example.cpp.o"};
    plan.commands.commands[0].ninjaRule = "CXX_COMPILER__fixture";
    auto assembler = plan.commands.commands[0];
    assembler.source = "<checkout>/example.S";
    assembler.ninjaRule = "ASM_COMPILER__fixture";
    Require(IsNinjaCompile(assembler), "Ninja assembler rule was not counted as a compile");
    plan.products = {"product"};
    plan.commandHashes = {{"example.cpp.o", 0}, {"product", 0}};
    plan.headerUsers["<checkout>/example.h"] = {"example.cpp.o"};
    IndexBuildPlan(plan);
    BuildObservation bookkeeping;
    bookkeeping.steps = {{"start_instrument", {}, 0, 2, 0, 11}};
    Refused([&] {
      ValidateBuildObservation(BuildCase::Unchanged, plan, {}, false, bookkeeping);
    }, "an unplanned instrumentation edge was accepted");
    auto instrumented = plan;
    instrumented.commands.startsInstrumentation = true;
    instrumented.commandHashes["start_instrument"] = 11;
    ValidateBuildObservation(BuildCase::Unchanged, instrumented, {}, false, bookkeeping);
    Require(bookkeeping.steps[0].kind == "instrumentation", "instrumentation was counted as product work");
    {
      // Ninja looks at its plan, reads it again and builds: CMake's own steps stand in its log once for each phase.
      auto globbed = instrumented;
      globbed.dependencyIndex.reset();
      globbed.commands.lists.push_back({"cmake", "-P", "VerifyGlobs.cmake"});
      ProgramCommands::Command globs{.output = "CMakeFiles/cmake.verify_globs", .source = ""};
      globs.list = static_cast<std::uint32_t>(globbed.commands.lists.size() - 1);
      globbed.commands.commands.insert(globbed.commands.commands.begin(), std::move(globs));
      globbed.binaryPrefix = "/build/";
      globbed.commandHashes["/build/CMakeFiles/cmake.verify_globs"] = 13;
      IndexBuildPlan(globbed);
      BuildObservation twice;
      twice.steps = {{"start_instrument", {}, 0, 2, 0, 11}, {"/build/CMakeFiles/cmake.verify_globs", {}, 0, 5, 0, 13},
                     {"start_instrument", {}, 9, 11, 0, 11}, {"/build/CMakeFiles/cmake.verify_globs", {}, 9, 15, 0, 13}};
      ValidateBuildObservation(BuildCase::Unchanged, globbed, {}, false, twice);
      Require(twice.longest == 11, "the two looks at the globs were not both counted");
      Require(twice.steps[1].kind == "glob check" && twice.steps[2].kind == "instrumentation",
              "a step of CMake's own was counted as product work");
      twice.steps[3].commandHash = 14;
      Refused([&] {
        ValidateBuildObservation(BuildCase::Unchanged, globbed, {}, false, twice);
      }, "another command under the name of a step of CMake was accepted");
      ReadFilesHaveTheirKind();
      Require(!CacheNamesProgram("CMAKE_RANLIB", ":"), "CMake's sign for no ranlib was taken for a program");
      Require(CacheNamesProgram("CMAKE_RANLIB", "C:/llvm/bin/llvm-ranlib.exe"), "a real ranlib was left out");
      Require(CacheNamesProgram("CMAKE_AR", ":"), "a missing archiver was passed by");
      Require(CacheNamesProgram("CMAKE_RC_COMPILER", "rc"), "the resource compiler was left out");
      Require(!CacheNamesProgram("CMAKE_STRIP", "CMAKE_STRIP-NOTFOUND"), "a program that is not there was asked for");
      Require(!CacheNamesProgram("CMAKE_BUILD_TYPE", "Release"), "a word was taken for a program");
      const std::vector<BuildStep> phases{{"start_instrument", {}, 0, 2, 0, 11}, {"CMakeFiles/cmake.verify_globs", {}, 0, 5, 0, 13},
                                          {"start_instrument", {}, 9, 11, 0, 11}, {"CMakeFiles/cmake.verify_globs", {}, 9, 15, 0, 13}};
      BuildPlan prepared;
      prepared.commands.startsInstrumentation = true;
      KeepPreparedCommandHashes(prepared, phases);
      Require(prepared.commandHashes.size() == 2, "the first build lost a command of CMake's own");
      const auto refusesPreparation = [](std::vector<BuildStep> steps, const bool instrumentation, const char* message) {
        BuildPlan fresh;
        fresh.commands.startsInstrumentation = instrumentation;
        Refused([&] {
          KeepPreparedCommandHashes(fresh, steps);
        }, message);
      };
      refusesPreparation({{"a.o", {}, 0, 1, 0, 5}, {"a.o", {}, 2, 3, 0, 5}}, true, "a file made twice was accepted");
      refusesPreparation({{"start_instrument", {}, 0, 1, 0, 5}, {"start_instrument", {}, 2, 3, 0, 6}}, true,
                         "two commands under one name were accepted");
      refusesPreparation(phases, false, "CMake's record was accepted in a plan that has none");
      BuildObservation repeated;
      repeated.steps = {{"product", {}, 0, 2, 0, 0}, {"product", {}, 3, 5, 0, 0}};
      Refused([&] {
        ValidateBuildObservation(BuildCase::Link, globbed, {}, false, repeated);
      }, "a product that was made twice was accepted");
    }
    bookkeeping.steps[0].commandHash = 12;
    Refused([&] {
      ValidateBuildObservation(BuildCase::Unchanged, instrumented, {}, false, bookkeeping);
    }, "a changed instrumentation command hash was accepted");
    Require(
      plan.dependencyIndex->outputIndex.size() == 2 && plan.dependencyIndex->dependencyOrder.size() == 2,
      "plan index lost a step"
    );
    auto uncached = plan;
    uncached.commands.commands[0].list = 1;
    IndexBuildPlan(uncached, &plan);
    Require(uncached.dependencyIndex == plan.dependencyIndex, "the same dependency graph was indexed twice");
    uncached.commands.commands[1].madeOf.clear();
    IndexBuildPlan(uncached, &plan);
    Require(uncached.dependencyIndex != plan.dependencyIndex, "a changed edge reused an older dependency index");
    Refused([&] {
      BuildObservation missing;
      ValidateBuildObservation(BuildCase::Source, plan, "<checkout>/example.cpp", false, missing);
    }, "changed source with no compile counted");
    Refused([&] {
      BuildObservation missing;
      ValidateBuildObservation(BuildCase::Header, plan, "<checkout>/example.h", false, missing);
    }, "changed header with no compile counted");
    BuildObservation found;
    found.steps = {{"example.cpp.o", {}, 0, 10}, {"product", {}, 10, 15}};
    found.cache.miss = 1;
    auto valid = found;
    ValidateBuildObservation(BuildCase::Empty, plan, {}, true, valid);
    Require(valid.longest == 15 && valid.longestChain.size() == 2, "dependency chain omitted a step");
    auto withItsOwnStep = plan;
    withItsOwnStep.commands.commands.push_back({"build.ninja", {}, 0});
    IndexBuildPlan(withItsOwnStep);
    auto planRests = found;
    ValidateBuildObservation(BuildCase::Empty, withItsOwnStep, {}, true, planRests);
    Refused([&] {
      auto planMadeAnew = found;
      planMadeAnew.steps.push_back({"build.ninja", {}, 0, 5});
      ValidateBuildObservation(BuildCase::Empty, withItsOwnStep, {}, true, planMadeAnew);
    }, "a plan that was made anew inside a measured build counted");
    Refused([&] {
      auto stepLeftOut = withItsOwnStep;
      stepLeftOut.commands.commands.push_back({"another.stamp", {}, 0});
      IndexBuildPlan(stepLeftOut);
      auto measured = found;
      ValidateBuildObservation(BuildCase::Empty, stepLeftOut, {}, true, measured);
    }, "a planned step that never ran counted");
    Refused([&] {
      auto changed = plan;
      changed.commandHashes["example.cpp.o"] = 123;
      auto measured = found;
      ValidateBuildObservation(BuildCase::Empty, changed, {}, true, measured);
    }, "a Ninja step with a changed command hash counted");
    Refused([&] {
      auto wrongSource = found;
      wrongSource.cache = {1, 0, 0};
      const std::array<std::string, 1> unrelated{"<checkout>/other.cpp"};
      ValidateBuildObservation(BuildCase::Full, plan, {}, false, wrongSource, unrelated);
    }, "a cache hit for an unrelated source counted");
    Refused([&] {
      auto unexpected = found;
      ValidateBuildObservation(BuildCase::Unchanged, plan, {}, false, unexpected);
    }, "always-dirty compile counted as nothing changed");
    Refused([&] {
      auto unlinked = found;
      unlinked.steps.pop_back();
      ValidateBuildObservation(BuildCase::Source, plan, "<checkout>/example.cpp", false, unlinked);
    }, "changed source counted without relinking its product");
    Refused([&] {
      auto unlinked = found;
      unlinked.steps.pop_back();
      ValidateBuildObservation(BuildCase::Header, plan, "<checkout>/example.h", false, unlinked);
    }, "changed header counted without relinking its product");
    Refused([&] {
      auto cached = found;
      ValidateBuildObservation(BuildCase::Uncached, plan, {}, false, cached);
    }, "a cache miss counted in a build with cache disabled");
    Refused([&] {
      ValidateBuildObservation(BuildCase::Empty, plan, {}, false, found);
    }, "filled empty cache counted");
    found.cache = {1, 0, 0};
    Refused([&] {
      ValidateBuildObservation(BuildCase::Empty, plan, {}, true, found);
    }, "cache hit in the empty case counted");
    found.cache = {0, 1, 0};
    Refused([&] {
      ValidateBuildObservation(BuildCase::Full, plan, {}, false, found);
    }, "a full-cache miss counted");
    Refused([&] {
      ValidateBuildObservation(BuildCase::Link, plan, {}, false, found);
    }, "a compile in the link case counted");
    Refused([&] {
      ValidateBuildObservation(BuildCase::Unchanged, plan, {}, false, found);
    }, "a dirty no-change case counted");
    Require(
      HasBuildSnapshotSpace(44, 11, 4) && !HasBuildSnapshotSpace(43, 11, 4) &&
        !HasBuildSnapshotSpace(100, std::numeric_limits<std::uintmax_t>::max(), 4),
      "disk space guard did not reserve the retained snapshots and the active tree"
    );
  }

  void MeasurementReceiptAdmission()
  {
    const std::string receipt =
      "QUESTION|control\nWORK|library\nBUILD|baseline|commit|same\nBUILD|baseline|program|same\n"
      "BUILD|baseline|sheet|sheet\nBUILD|candidate|commit|same\nBUILD|candidate|program|same\n"
      "BUILD|candidate|sheet|sheet\nMACHINE|fixture|stand-in\nMEASURED-ON|fixture-1\n"
      "PAIR|fixture|baseline|1|1\nPAIR|fixture|candidate|1|1\nEND|2\n";
    const auto complete = ReadResultFile(receipt);
    Require(complete.complete && complete.fault.empty(), "a complete measurement receipt was refused");
    const auto beforeEnd = ReadResultFile(std::string_view(receipt).substr(0, receipt.find("END|")));
    Require(
      !beforeEnd.complete && !beforeEnd.fault.empty() && beforeEnd.parts.empty(), "a receipt ended mid-run was admitted"
    );
    auto wrongSheet = receipt;
    wrongSheet.replace(wrongSheet.find("|sheet\nMACHINE"), 7, "|wrong\n");
    const auto exchanged = ReadResultFile(wrongSheet);
    Require(
      exchanged.complete && !exchanged.fault.empty() && exchanged.parts.empty(),
      "a completed receipt from two sheets was admitted"
    );
  }

  void BuildReadRecordAdmission()
  {
    FilesRead reads;
    reads.begun = 17;
    reads.linkerTold = true;
    reads.files = {{"input.h", 4, 1, 2, true}, {"missing.h", 0, 0, 0, false}};
    reads.commands = {{"unit.o", {0, 1}}};
    reads.uses = {{"program", "unit.o"}};
    const auto bytes = WriteFilesReadRecord(reads);
    const auto admitted = ReadFilesReadRecord(bytes);
    Require(admitted && admitted->files.size() == 2 && admitted->files[0].SameBytes(reads.files[0]) &&
      admitted->files[0].there && !admitted->files[1].there && admitted->commands[0].files == reads.commands[0].files &&
      admitted->uses == reads.uses && admitted->linkerTold && admitted->begun == reads.begun,
      "the verified build read record lost an input, digest, edge or phase field");
    for (std::size_t prefix = 0; prefix < bytes.size(); ++prefix) {
      Require(!ReadFilesReadRecord(std::string_view(bytes).substr(0, prefix)), "a cut build read record passed");
    }
    Require(!ReadFilesReadRecord(bytes + bytes), "more than one final build read record passed");
    reads.commands[0].files = {0, 2};
    Require(!ReadFilesReadRecord(WriteFilesReadRecord(reads)), "a command that names a missing file index passed");
  }

  void PlantSparseBuildInput(const std::filesystem::path& plant)
  {
    const auto free = std::filesystem::space(plant.parent_path()).available;
    Require(free < std::numeric_limits<std::uintmax_t>::max(), "the sparse disk plant is too large");
#if defined(_WIN32)
    const auto file = CreateFileW(plant.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    Require(file != INVALID_HANDLE_VALUE, "could not create the Windows sparse disk plant");
    DWORD returned = 0;
    const auto sparse = DeviceIoControl(file, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &returned, nullptr);
    const auto closed = CloseHandle(file);
    Require(sparse && closed, "refusing to extend a Windows disk plant without sparse storage");
#else
    std::ofstream file(plant, std::ios::binary);
    file.close();
    Require(static_cast<bool>(file), "could not create the sparse disk plant");
#endif
    std::filesystem::resize_file(plant, free + 1);
  }

  int BuildProcessFixtureChild(
    const int count,
    char** const words
  )
  {
    if (count == 3 && std::string_view(words[2]) == "terminated") {
      std::raise(SIGTERM);
      return 0;
    }
    const auto marker = BuildEnvironmentValue("SCFA_BUILD_PROCESS_FIXTURE");
    return count == 5 && std::string_view(words[2]).empty() && std::string_view(words[3]) == "two words\\\"&%" &&
        std::filesystem::equivalent(std::filesystem::current_path(), words[4]) && marker == "explicit environment"
      ? 0
      : 29;
  }

  void BuildProcessFixture(
    const std::filesystem::path& executable,
    const std::filesystem::path& scratch
  )
  {
    BuildStudyPaths paths;
    paths.active = scratch;
    auto environment = BuildEnvironment(paths, true);
    environment.emplace_back("SCFA_BUILD_PROCESS_FIXTURE=explicit environment");
    const auto run = [&](const std::vector<std::string>& command) {
      return RunBuildCommand(scratch, scratch / "child.log", command, environment, BuildCommandAccounting::None);
    };
    const auto control = run({executable.string(), "adapter-fixture-child", "", "two words\\\"&%", scratch.string()});
    Require(
      control.status == 0 && control.usage.elapsed == 0, "the adapter changed the child inputs or recorded a time"
    );
    const auto terminated = run({executable.string(), "adapter-fixture-child", "terminated"});
    Require(terminated.status != 0 && terminated.usage.elapsed == 0, "the adapter admitted a terminated child");
  }

  void ReceiptFaults(
    const std::filesystem::path& path
  )
  {
    BuildStudyResult receipt;
    receipt.form = "dev";
    receipt.machine = "1";
    receipt.question = "fixture";
    receipt.experiment = "fixture-experiment";
    receipt.expectedPairs = 2;
    receipt.expectedMachines = 2;
    receipt.revisions = {"baseline", "candidate"};
    receipt.plans = {"baseline plan", "candidate plan"};
    for (auto& report : receipt.cases) {
      report.fault = "case-specific fault";
    }
    auto& valid = receipt.cases[0];
    valid.fault.clear();
    for (const bool candidateFirst : {false, true}) {
      auto& pair = valid.pairs.emplace_back();
      pair.candidateFirst = candidateFirst;
      pair.sides[0].emplace_back().usage.elapsed = 100;
      pair.sides[1].emplace_back().usage.elapsed = 500000;
    }
    auto& failed = receipt.cases[1].pairs.emplace_back();
    failed.sides[0].emplace_back().usage.elapsed = 200;
    failed.fault = "candidate failed";
    WriteBuildStudyResult(path, receipt);
    std::ifstream stream(path, std::ios::binary);
    BuildStudyResult roundTrip;
    Require(
      ReadBuildStudyResult(stream, roundTrip), "an independent case failure or large ratio invalidated the receipt"
    );
    stream.close(); // Windows puts no new file in the place of an open one
    Require(roundTrip.cases[1].pairs[0].sides[0][0].usage.elapsed == 200, "a refused raw observation was discarded");
    Require(roundTrip.cases[0].pairs[0].sides[1][0].usage.elapsed == 500000, "large ratio observations were discarded");
    const std::array two{std::log(5000.0), std::log(5000.0)};
    Require(
      JudgePart(two, static_cast<unsigned>(BuildCaseNames.size())).verdict == Verdict::Slower,
      "large ratios cannot reach the fixed-family judge"
    );
    Require(
      JudgePart(std::span(two).first(1), static_cast<unsigned>(BuildCaseNames.size())).verdict == Verdict::NotDecided,
      "one surviving machine decided a case"
    );
    auto& uncached = receipt.cases[static_cast<unsigned>(BuildCase::Uncached)];
    uncached = valid;
    WriteBuildStudyResult(path, receipt);
    std::ifstream noSteps(path, std::ios::binary);
    Require(!ReadBuildStudyResult(noSteps, roundTrip), "a successful full build without steps was admitted");
    noSteps.close();
    uncached.fault = "case-specific fault";
    uncached.pairs.clear();
    auto& full = receipt.cases[static_cast<unsigned>(BuildCase::Full)];
    full = valid;
    for (auto& pair : full.pairs) {
      for (auto& side : pair.sides) {
        side.front().steps = {{"fixture.o", "compile", 0, 1}, {"fixture", "link", 1, 2}};
      }
    }
    WriteBuildStudyResult(path, receipt);
    std::ifstream noCache(path, std::ios::binary);
    Require(!ReadBuildStudyResult(noCache, roundTrip), "a successful full-cache build without counters was admitted");
    noCache.close();
    std::filesystem::remove(path);
  }

  void FixtureReceipt(
    const char* file,
    std::string_view fixture
  )
  {
    std::ifstream stream(file, std::ios::binary);
    BuildStudyResult receipt;
    Require(ReadBuildStudyResult(stream, receipt), "the fixture did not produce a complete receipt");
    if (fixture == "defaults" || fixture == "clone-local") {
      const auto second = fixture == "defaults" ? BuildCase::Source : BuildCase::Configure;
      const auto expected =
        fixture == "defaults" ? std::vector{BuildCase::Uncached, second} : std::vector{second, BuildCase::Uncached};
      Require(receipt.completedCases == expected, "the benchmark ran a case not selected by the question");
      for (const auto kind : expected) {
        Require(receipt.cases[static_cast<std::size_t>(kind)].fault.empty(), "a selected case failed");
      }
      return;
    }
    if (fixture.starts_with("package-")) {
      Require(receipt.packageBuild && receipt.expectedPairs == 1, "the package did not request one build pair");
      for (std::size_t index = 0; index < receipt.cases.size(); ++index) {
        const auto& report = receipt.cases[index];
        if (index != static_cast<unsigned>(BuildCase::Uncached)) {
          Require(report.pairs.empty(), "a package ran a build-subject-only case");
          continue;
        }
        if (fixture == "package-same") {
          Require(
            report.pairs.size() == 1 && report.fault.empty() && !report.pairs.front().sides[0].empty() &&
              !report.pairs.front().sides[1].empty(),
            "the same-package control did not build both sides"
          );
        } else if (fixture == "package-rebuild-fails") {
          Require(
            report.fault.contains("exited") && report.pairs.empty(),
            "a worker with a failed rebuild started a measured pair"
          );
        } else {
          Require(
            report.fault.contains("package rebuild refused before measuring") && report.pairs.empty() &&
              report.fault.contains("executable") && report.fault.contains("main.cpp.o"),
            "the rebuild did not report every differing artifact before measurement"
          );
        }
      }
      return;
    }
    for (std::size_t index = 0; index < receipt.cases.size(); ++index) {
      const auto& report = receipt.cases[index];
      if (
        (fixture == "configure-outside" && BuildCaseConditions[index].configure) ||
        (fixture == "reconfigure-cache" && index == static_cast<unsigned>(BuildCase::Reconfigure))
      ) {
        Require(
          report.pairs.size() == 2 &&
            report.fault.contains(
              fixture == "configure-outside" ? "outside its product folder" : "expected CMake cache variables"
            ),
          "configure admitted an altered state"
        );
        continue;
      }
      if (fixture == "header-fanout" && index == static_cast<unsigned>(BuildCase::Header)) {
        for (const auto& pair : report.pairs) {
          Require(
            std::ranges::count(pair.sides[0].front().steps, "compile", &BuildStep::kind) == 2,
            "the header case picked a header read by only one compile"
          );
        }
      }
      if (
        (fixture == "without-cache" || fixture == "without-baseline-cache") &&
        (BuildCaseNames[index] == "all, empty cache" || BuildCaseNames[index] == "all, full cache")
      ) {
        Require(
          report.fault ==
            (fixture == "without-cache" ? "candidate has no compile cache" : "baseline has no compile cache"),
          "a missing cache did not name the case and the side"
        );
        continue;
      }
      if (index == static_cast<unsigned>(BuildCase::Configure)) {
        const auto countFaults = std::ranges::count_if(report.pairs, [](const BuildPair& pair) {
          return !pair.fault.empty();
        });
        if (fixture == "retry-success") {
          Require(
            report.fault.empty() && report.pairs.size() == 3 && countFaults == 1,
            "one mismatched plan did not get exactly one successful retry"
          );
          continue;
        }
        if (fixture == "retry-fails") {
          Require(
            report.fault.contains("expected Ninja product plan") && report.pairs.size() == 2 && countFaults == 2,
            "two mismatched plans did not stop that case"
          );
          continue;
        }
        if (fixture == "command-exit") {
          Require(
            report.fault.contains("exited") && report.pairs.size() == 1 && countFaults == 1,
            "a failed command was retried"
          );
          continue;
        }
      }
      if (!report.fault.empty()) {
        throw std::runtime_error(std::string(BuildCaseNames[index]) + ": " + report.fault);
      }
      Require(report.pairs.size() == 2, "a fixture case did not count both orders");
      const std::size_t observationsPerSide = fixture == "repeats" ? 2 : 1;
      for (const auto& pair : report.pairs) {
        Require(
          pair.sides[0].size() == observationsPerSide && pair.sides[1].size() == observationsPerSide,
          "a side added or dropped observations after the pair was planned"
        );
      }
    }
    const auto& clean = receipt.cases[static_cast<unsigned>(BuildCase::Uncached)];
    for (const auto& pair : clean.pairs) {
      const auto compiled = [](const BuildObservation& observation) {
        return std::ranges::count(observation.steps, std::string_view("compile"), &BuildStep::kind);
      };
      Require(
        compiled(pair.sides[0][0]) == (fixture == "header-fanout" ? 2 : 1),
        "baseline did not compile the planted source"
      );
      Require(
        compiled(pair.sides[1][0]) == (fixture == "extra-source" || fixture == "header-fanout" ? 2 : 1),
        "candidate compile delta was lost"
      );
    }
    if (fixture == "instrumented") {
      const auto& full = receipt.cases[static_cast<unsigned>(BuildCase::Full)].pairs.front().sides[0].front();
      const auto& header = receipt.cases[static_cast<unsigned>(BuildCase::Header)].pairs.front().sides[0].front();
      const auto compile = std::ranges::find(full.steps, "compile", &BuildStep::kind);
      const auto rebuilt = std::ranges::find(header.steps, "compile", &BuildStep::kind);
      Require(
        full.cache.hit == 1 && compile != full.steps.end() && rebuilt != header.steps.end() &&
          compile->commandHash != 0 && compile->commandHash == rebuilt->commandHash &&
          std::ranges::count(header.steps, "link", &BuildStep::kind) == 1,
        "instrumentation changed compile evidence, cache attribution, or the header relink"
      );
    }
  }

  void WriteBuildSummaryFixture(
    const std::filesystem::path& path,
    std::string_view fixture,
    std::string_view machine
  )
  {
    BuildStudyResult receipt;
    const bool control = fixture == "control";
    receipt.form = control ? "dev" : "release";
    receipt.question = "same against same";
    receipt.experiment = control ? "control" : "fixture-package";
    receipt.machine = machine;
    receipt.machineDescription = "fixture";
    receipt.expectedPairs = control ? 2 : 1;
    receipt.expectedMachines = control ? 2 : 12;
    receipt.packageBuild = !control;
    receipt.control = control;
    receipt.revisions = {"same", "same"};
    receipt.plans = {"fixture", "fixture"};
    for (auto& report : receipt.cases) {
      report.fault = control ? "case not reached" : "shared planted refusal";
    }
    if (control) {
      auto& configured = receipt.cases[static_cast<unsigned>(BuildCase::Configure)];
      configured.fault.clear();
      for (const bool candidateFirst : {false, true}) {
        auto& pair = configured.pairs.emplace_back();
        pair.candidateFirst = candidateFirst;
        pair.sides[0].emplace_back().usage.elapsed = 100;
        pair.sides[1].emplace_back().usage.elapsed = 150;
      }
    }
    std::filesystem::create_directories(path.parent_path());
    BuildStudySchedule schedule;
    schedule.observationsPerSide = 1;
    receipt.finished = true;
    if (control) {
      for (const auto& condition : BuildCaseConditions) {
        schedule.cases.push_back({condition.kind, {0, 1}});
        receipt.completedCases.push_back(condition.kind);
      }
    } else {
      schedule.cases.push_back({BuildCase::Uncached, {0}});
      receipt.completedCases.push_back(BuildCase::Uncached);
    }
    WriteBuildStudySchedule(path.parent_path() / BuildStudyScheduleName, receipt, schedule);
    WriteBuildStudyResult(path, receipt);
  }
} // namespace

int main(
  int count,
  char** words
)
{
  try {
    if (count == 3 && std::string_view(words[1]) == "truncated-mingw-trace") {
      TruncatedMinGWTrace(words[2]);
      return 0;
    }
    if (count == 5 && std::string_view(words[1]) == "write-build-summary-fixture") {
      WriteBuildSummaryFixture(words[2], words[3], words[4]);
      return 0;
    }
    if (count == 2 && std::string_view(words[1]) == "windows-folder-spelling") {
      WindowsBuildFolderSpelling();
      return 0;
    }
    if (count == 2 && std::string_view(words[1]) == "ninja-command-document") {
      NinjaCommandDocumentClosure();
      return 0;
    }
    if (count == 3 && std::string_view(words[1]) == "missing-machine-receipt") {
      MissingBuildMachineReceipt(words[2]);
      return 0;
    }
    if (count == 3 && std::string_view(words[1]) == "configure-closure") {
      ConfigureOutsideProductBytes(words[2]);
      return 0;
    }
    if (count == 2 && std::string_view(words[1]) == "missing-command-identity") {
      RequireObservedCommandIdentity(false);
      return 0;
    }
    if (count == 2 && std::string_view(words[1]) == "repeated-command-observation") {
      RequireObservedCommandIdentity(true);
      return 0;
    }
    if (count > 1 && std::string_view(words[1]) == "adapter-fixture-child") {
      return BuildProcessFixtureChild(count, words);
    }
    if (count == 3 && std::string_view(words[1]) == "process-adapter") {
      BuildProcessFixture(std::filesystem::absolute(words[0]), std::filesystem::absolute(words[2]));
      std::println("Build process arguments, directory, environment and termination verified");
      return 0;
    }
    if (count == 4 && std::string_view(words[1]) == "driver-meanings") {
      DriverMeaningFixture(words[2], std::filesystem::absolute(words[3]).string());
      std::println("Clang driver setting meanings verified");
      return 0;
    }
    if (count == 3 && std::string_view(words[1]) == "dyndep-plan") {
      const auto work = std::filesystem::path(words[2]);
      auto plan = ReadNinjaProductPlan(
        ReadBuildLog(work / "commands.json"),
        ReadBuildLog(work / "graph.dot"),
        "fixture",
        {work.string(), work.string()},
        false,
        true
      );
      Require(plan.has_value(), "the dyndep plan could not be read");
      const auto object = std::ranges::find(plan->commands, "object.o", &ProgramCommands::Command::output);
      Require(
        object != plan->commands.end() && IsNinjaCompile(*object) &&
          std::ranges::contains(object->madeOf, "generated.h") &&
          std::ranges::contains(plan->lists[object->list], "-MF"),
        "the compile lost its dyndep edge or the depfile argument in the response file"
      );
      BuildPlan indexed;
      indexed.commands = std::move(*plan);
      IndexBuildPlan(indexed);
      Require(indexed.dependencyIndex->outputIndex.contains("generated.extra"), "the secondary output alias was lost");
      indexed.commands.commands.push_back({"generated.extra", {}, 0});
      Refused([&] {
        IndexBuildPlan(indexed);
      }, "two Ninja actions claimed the same output");
      return 0;
    }
    if (count == 8 && std::string_view(words[1]) == "read-configured-plan") {
      BuildStudyPaths paths;
      paths.cmake = words[2];
      paths.recipe = words[3];
      paths.root = words[4];
      paths.active = paths.root;
      paths.source = words[5];
      paths.binary = words[6];
      paths.jobs = "2";
      BuildPlan recipe;
      recipe.targets = {words[7]};
      const auto plan = ReadPlan(paths, recipe);
      std::println(
        "Read {} planned steps for {}. Instrumentation {}. Cache {}.",
        plan.commands.commands.size(),
        plan.products.front(),
        plan.commands.startsInstrumentation,
        plan.cache
      );
      return 0;
    }
    if (count >= 3 && std::string_view(words[1]) == "repeat-build-study") {
      return RunBuildStudy(std::vector<std::string_view>(words + 2, words + count), 2);
    }
    if (count == 3 && std::string_view(words[1]) == "machine-read-control") {
      const std::filesystem::path study(words[2]);
      const auto receipt = ReadBuildLog(study / "machine-inputs.fb");
      Require(VerifyBuildMachineReadReceipt(receipt), "the fixture has no complete machine read receipt");
      Require(
        !VerifyBuildMachineReadReceipt(std::string_view(receipt).substr(0, receipt.size() - 1)),
        "a truncated machine receipt was verified"
      );
      std::ifstream input(study / BuildStudyReceiptName, std::ios::binary);
      BuildStudyResult result;
      Require(ReadBuildStudyResult(input, result), "the fixture has no complete build result");
      Require(
        std::ranges::any_of(
          result.cases,
          [](const auto& buildCase) {
        return std::ranges::any_of(buildCase.pairs, [](const auto& pair) {
          return !pair.sides[0].empty() && !pair.sides[1].empty() && pair.fault.empty();
        });
      }
        ),
        "the admitted fixture did not reach an observation on each side"
      );
      std::println("Machine input receipt and fixture start verified");
      return 0;
    }
    if (count == 7 && std::string_view(words[1]) == "count-built-ninja-inputs") {
      const SideFolders folders{words[2], words[3]};
      const auto plan = ReadNinjaProductPlan(ReadBuildLog(words[4]), ReadBuildLog(words[5]), "", folders, false, true);
      Require(plan.has_value(), "the real Ninja product plan could not be read");
      const auto dependencyOutput = ReadBuildLog(words[6]);
      const auto dependencies = ReadNinjaDependencies(dependencyOutput);
      Require(dependencies.has_value(), "the real Ninja dependency list could not be read");
      std::unordered_map<std::string_view, const NinjaDependencyRecord*> objects;
      for (const auto& record : *dependencies) {
        if (record.valid) {
          objects.try_emplace(record.output, &record);
        }
      }
      std::unordered_set<std::filesystem::path> files;
      std::size_t planned = 0, built = 0, missing = 0;
      std::uint64_t bytes = 0;
      for (const auto& command : plan->commands) {
        if (!IsNinjaCompile(command)) {
          continue;
        }
        ++planned;
        const auto report = objects.find(command.output);
        if (report == objects.end()) {
          continue;
        }
        ++built;
        const auto countInput = [&](const std::string& input) {
          std::error_code error;
          const auto path = std::filesystem::canonical(WholePath(input, folders), error);
          if (error || !files.insert(path).second) {
            missing += bool(error);
            return;
          }
          const auto digest = DigestBuildInput(path);
          Require(digest.there, "a built Ninja input failed to digest");
          bytes += digest.size;
        };
        countInput(command.source);
        for (const auto input : report->second->inputs) {
          countInput(std::string(input));
        }
      }
      std::println(
        "Ninja compile inputs: {} planned objects, {} valid dependency records, {} files, {} bytes, {} missing "
        "references",
        planned,
        built,
        files.size(),
        bytes,
        missing
      );
      return 0;
    }
    if (count == 3 && std::string_view(words[1]) == "sparse-disk-plant") {
      PlantSparseBuildInput(words[2]);
      return 0;
    }
    if (count == 3) {
      FixtureReceipt(words[1], words[2]);
      std::println("Build benchmark receipt verified ({})", words[2]);
    } else if (count == 1 || count == 2) {
      WindowsBuildFolderSpelling();
      WindowsBuildEnvironment();
      NinjaCommandDocumentClosure();
      RequireObservedCommandIdentity(false);
      RequireObservedCommandIdentity(true);
      EvidenceFaults();
      DeclaredKindFaults();
      ConfiguredCommandWordFaults();
      MeasurementReceiptAdmission();
      BuildReadRecordAdmission();
      const auto scratch = BuildEnvironmentValue("SCFA_BENCHMARK_TEST_SCRATCH");
      const auto scratchPath = scratch ? std::filesystem::path(*scratch) : std::filesystem::temp_directory_path();
      ReadOnlyBuildSnapshot(scratchPath);
      OpenBuildSnapshotFile(scratchPath);
      ConfigureCacheLineEndings(scratchPath);
      NinjaPlanLineEndings(scratchPath);
      MissingBuildMachineReceipt(scratchPath);
      ConfigureOutsideProductBytes(scratchPath);
      TruncatedMinGWTrace(scratchPath);
      JoinedResourcesInMinGWTrace(scratchPath);
      MachineReadFaults(scratchPath);
      ReceiptFaults(
        count == 2 ? std::filesystem::path(words[1]) : scratchPath / "scfa-build-evidence-test.receipt"
      );
      std::println("Build evidence and receipt faults verified");
    } else {
      return 2;
    }
    return 0;
  } catch (const std::exception& error) {
    std::println(stderr, "{}", error.what());
    return 1;
  }
}
