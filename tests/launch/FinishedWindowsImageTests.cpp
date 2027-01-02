// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// What cmake/programs/properties/check-windows-image.cmake refuses: a small program for Windows is linked right, and
// then once more for each property without that one. The pinned compiler and linker make them and llvm-readobj reads
// them, on every system, and nothing of them runs. They have no library of Windows, so no system layer is needed. About
// 60 programs, 4 MB with their PDBs and maps, in a folder that goes with the test.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#finished-program-properties

#include "Rules.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace
{
  /**
   * A part of an image's header that no option of the linker takes away.
   */
  enum class HeaderField : std::uint8_t
  {
    None,
    ExecutableFlag,
    BaseRelocations,
    UnwindDirectory,
    StackReserve,
    HeapReserve,
    CodeViewAge,
    CodeViewGuid,
  };

  /**
   * What the small program is linked from.
   */
  enum class Parts : std::uint8_t
  {
    Right,
    WithoutCanary,        ///< its own file was compiled without the option
    CanaryInLibraryAlone, ///< the same, and a function of the C++ library checks its stack
    CanaryThatNobodyUses, ///< without the option, and with the runtime's guard and handler all the same
    WithDebugData,
    WithoutResources,
    WithAnotherResource,
  };

  /**
   * Which map of the linker the check gets.
   */
  enum class Map : std::uint8_t
  {
    OfTheProgram,
    OfAnotherProgram,
    None,
  };

  struct Image
  {
    const char* name;
    const char* arch;    ///< "x64", "x86", or "" for both
    const char* refused; ///< a part of what the check says, "" when the program is right
    const char* options = "-Wl,--pdb= -Wl,--strip-all";
    const char* cut = ""; ///< the option that every program has and this one lacks
    Parts parts = Parts::Right;
    HeaderField without = HeaderField::None;
    Map map = Map::OfTheProgram;
    const char* released = "ON";
    const char* manifest = ""; ///< a file of the work folder in place of the project's manifest
    const char* checked = "";  ///< the processor that the check is told, "" for the right one
    const char* addressSpace = "full";
  };

  constexpr auto kDebug = "-Wl,--pdb=";
  constexpr auto kSymbols = "-Wl,--pdb= -Wl,--strip-debug";

  const std::vector<Image> kImages{
    {"right", "", ""},
    {.name = "right-with-names-elsewhere", .arch = "", .refused = "", .options = kDebug, .released = "OFF"},
    {.name = "no-executable", .arch = "", .refused = "executable image flag", .without = HeaderField::ExecutableFlag},
    {.name = "no-aslr",
     .arch = "",
     .refused = "ASLR flag",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--disable-dynamicbase"},
    {.name = "no-nx",
     .arch = "",
     .refused = "NX compatibility flag",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--disable-nxcompat"},
    {.name = "no-terminal-server",
     .arch = "",
     .refused = "Terminal Server awareness flag",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,/tsaware:no"},
    {.name = "no-relocations", .arch = "", .refused = "base relocations", .without = HeaderField::BaseRelocations},
    {.name = "no-unwind-directory",
     .arch = "x64",
     .refused = "x64 unwind directory",
     .without = HeaderField::UnwindDirectory},
    {.name = "no-stack-reserve", .arch = "", .refused = "stack reserve", .without = HeaderField::StackReserve},
    {.name = "no-heap-reserve", .arch = "", .refused = "heap reserve", .without = HeaderField::HeapReserve},
    {.name = "none-with-large-addresses",
     .arch = "x64",
     .refused = "large-address support must be clear",
     .addressSpace = "none"},
    {.name = "heap-with-high-entropy",
     .arch = "x64",
     .refused = "high-entropy ASLR flag must be clear",
     .addressSpace = "heap"},
    {.name = "heap-with-high-image-base",
     .arch = "x64",
     .refused = "low image base",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--disable-high-entropy-va",
     .addressSpace = "heap"},
    {.name = "heap-mode",
     .arch = "x64",
     .refused = "",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--disable-high-entropy-va -Wl,--image-base=0x10000000",
     .addressSpace = "heap"},
    {.name = "none-mode",
     .arch = "x64",
     .refused = "",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,/largeaddressaware:no -Wl,--disable-high-entropy-va",
     .cut = " -Wl,--large-address-aware",
     .addressSpace = "none"},
    {.name = "x64-taken-for-x86", .arch = "x64", .refused = "x86 machine type", .checked = "x86"},
    {.name = "x86-taken-for-x64", .arch = "x86", .refused = "x64 machine type", .checked = "x64"},
    {.name = "unknown-processor", .arch = "", .refused = "unknown Windows image architecture", .checked = "arm64"},
    {.name = "no-shadow-stack", .arch = "x64", .refused = "CET shadow-stack", .cut = " -Wl,/cetcompat"},
    {.name = "no-seh",
     .arch = "x86",
     .refused = "NO_SEH prevents",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--no-seh"},
    {.name = "no-large-addresses",
     .arch = "",
     .refused = "large-address support",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,/largeaddressaware:no",
     .cut = " -Wl,--large-address-aware"},
    {.name = "no-high-entropy",
     .arch = "x64",
     .refused = "high-entropy ASLR flag",
     .options = "-Wl,--pdb= -Wl,--strip-all -Wl,--disable-high-entropy-va"},
    {.name = "debug-data", .arch = "", .refused = "embedded DWARF", .options = kDebug, .parts = Parts::WithDebugData},
    {.name = "names", .arch = "", .refused = "a table of names", .options = kSymbols},
    {.name = "no-build-id", .arch = "", .refused = "CodeView PDB record", .options = "-Wl,--strip-all"},
    {.name = "no-pdb", .arch = "", .refused = "PDB file name", .options = "-Wl,--strip-all -Wl,--build-id"},
    {.name = "no-resources",
     .arch = "",
     .refused = "process manifest resource directory",
     .parts = Parts::WithoutResources},
    {.name = "no-manifest", .arch = "", .refused = "process manifest", .parts = Parts::WithAnotherResource},
    {.name = "shorter-manifest", .arch = "", .refused = "expected", .manifest = "shorter.manifest"},
    {.name = "changed-manifest", .arch = "", .refused = "process manifest differs", .manifest = "changed.manifest"},
    {.name = "manifest-of-an-administrator",
     .arch = "",
     .refused = "the manifest execution level changed",
     .manifest = "administrator.manifest"},
    {.name = "no-canary", .arch = "", .refused = "missing linked GNU stack protector", .parts = Parts::WithoutCanary},
    {.name = "no-canary-in-a-daily-build",
     .arch = "",
     .refused = "missing linked GNU stack protector",
     .options = kDebug,
     .parts = Parts::WithoutCanary,
     .released = "OFF"},
    {.name = "canary-in-the-library-alone",
     .arch = "",
     .refused = "only the C++ library has a GNU stack protector",
     .parts = Parts::CanaryInLibraryAlone},
    {.name = "canary-that-nobody-uses",
     .arch = "",
     .refused = "nothing refers to its GNU stack protector",
     .parts = Parts::CanaryThatNobodyUses},
    {.name = "map-of-another-program", .arch = "", .refused = "is of another image", .map = Map::OfAnotherProgram},
    {.name = "no-map", .arch = "", .refused = "the linker wrote no map", .map = Map::None},
  };

  /**
   * Start keeps an address, which has to be moved when the system loads the program elsewhere.
   */
  constexpr std::string_view kProgram = R"(
    extern "C" int InLibrary(int);
    static int OnStack(int n) {
      volatile char bytes[64];
      for (int i = 0; i < 64; ++i) bytes[i] = static_cast<char>(n + i);
      return bytes[n & 63];
    }
    extern "C" int Start();
    int (*volatile gStart)() = &Start;
    extern "C" int Start() { return OnStack(gStart != nullptr) + InLibrary(1); }
  )";
  constexpr std::string_view kLibrary = R"(
    extern "C" int InLibrary(int n) {
      volatile char bytes[64];
      for (int i = 0; i < 64; ++i) bytes[i] = static_cast<char>(n - i);
      return bytes[n & 63];
    }
  )";
  /**
   * What MinGW's runtime has. The linker takes it from an archive, as there, only when something asks for it.
   */
  constexpr std::string_view kRuntime = R"(
    extern "C" { void* __stack_chk_guard = &__stack_chk_guard; void __stack_chk_fail() { for (;;) __builtin_trap(); } }
  )";

  std::string Read(
    const std::filesystem::path& file
  )
  {
    std::ifstream stream(file, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(stream), {});
  }

  void Write(
    const std::filesystem::path& file,
    const std::string_view text
  )
  {
    std::ofstream stream(file, std::ios::binary);
    stream.write(text.data(), static_cast<std::streamsize>(text.size()));
  }

  std::string Quoted(
    const std::filesystem::path& file
  )
  {
    return "\"" + file.generic_string() + "\"";
  }

  /**
   * The small programs of one processor, in a folder of its own.
   */
  class SmallPrograms
  {
  public:
    explicit SmallPrograms(
      const std::string& processor
    )
      : arch(processor)
      , triple(processor == "x64" ? "x86_64-w64-windows-gnu" : "i686-w64-windows-gnu")
      , work(rules::WorkFolder("finished-windows-image-" + processor))
    {}

    /**
     * Makes what the programs share. Returns what a tool said when one failed.
     */
    std::string Prepare() const
    {
      std::filesystem::create_directories(work / "library/lib");
      Write(work / "program.cpp", kProgram);
      Write(work / "library.cpp", kLibrary);
      Write(work / "runtime.cpp", kRuntime);
      const std::string manifest = Read(rules::kSource / "src/moho/app/res/main.manifest");
      Write(work / "shorter.manifest", std::string_view(manifest).substr(0, manifest.size() - 1));
      std::string changed = manifest;
      changed.back() = changed.back() == ' ' ? '\n' : ' ';
      Write(work / "changed.manifest", changed);
      const std::size_t level = manifest.find("asInvoker");
      if (level == std::string::npos) {
        return "main.manifest names no level asInvoker\n";
      }
      Write(
        work / "administrator.manifest",
        manifest.substr(0, level) + "requireAdministrator" +
          manifest.substr(level + std::string_view("asInvoker").size())
      );
      Write(work / "another.rc", "1 RCDATA { 1 }\n");

      std::string said;
      const std::string bitcode = " -flto=thin";
      const std::string canary = " -fstack-protector";
      said += Compile("program.cpp", "canary.obj", bitcode + canary);
      said += Compile("program.cpp", "plain.obj", bitcode);
      said += Compile("program.cpp", "debug-data.obj", canary + " -g -gdwarf");
      said += Compile("library.cpp", "library-canary.obj", bitcode + canary);
      said += Compile("library.cpp", "library-plain.obj", bitcode);
      said += Compile("runtime.cpp", "runtime.obj", "");
      said += Archive("runtime.a", "runtime.obj");
      said += Archive("library/lib/libplain.a", "library-plain.obj");
      said += Archive("library/lib/libcanary.a", "library-canary.obj");
      const std::filesystem::path resource = rules::kSource / "src/moho/app/MohoManifest.rc";
      said += Run(
        "llvm-windres", "-O coff --target=" + triple + " " + Quoted(resource) + " " + Quoted(work / "manifest.res")
      );
      said += Run(
        "llvm-windres",
        "-O coff --target=" + triple + " " + Quoted(work / "another.rc") + " " + Quoted(work / "another.res")
      );
      return said + Link({"another-program", "", "", "", "", Parts::WithoutResources});
    }

    /**
     * Links `image`. Returns what a tool said when one failed.
     */
    std::string Link(
      const Image& image
    ) const
    {
      std::string options = " -Wl,/cetcompat -Wl,--large-address-aware";
      if (arch == "x86") {
        options = " -Wl,--large-address-aware";
      }
      const std::string_view cut = image.cut;
      if (!cut.empty()) {
        const std::size_t at = options.find(cut);
        if (at == std::string::npos) {
          return "no program has the option" + std::string(cut) + "\n";
        }
        options.erase(at, cut.size());
      }
      const std::string program = (work / image.name).generic_string();
      options += arch == "x64" ? " -Wl,--stack=4000000" : " -Wl,--stack=2000000";
      options += " -Wl,--heap=1048576";
      const std::string said = Run(
        "clang++",
        "--no-default-config --target=" + triple + " -fuse-ld=lld -nostdlib -Werror -Wl,--fatal-warnings -Wl,-e," +
          (arch == "x86" ? "_Start " : "Start ") + Objects(image.parts) + options + " " + image.options +
          " \"-Wl,-Map=" + program + ".map\" -o \"" + program + ".exe\""
      );
      return said.empty() ? TakeAway(program + ".exe", image.without) : said;
    }

    /**
     * Whether the project accepts the image and what its diagnostic says.
     */
    rules::ProgramResult Checked(
      const Image& image
    ) const
    {
      const std::string_view told = image.checked;
      const std::string_view manifest = image.manifest;
      const char* map = image.name;
      if (image.map == Map::OfAnotherProgram) {
        map = "another-program";
      } else if (image.map == Map::None) {
        map = "no-program";
      }
      const std::filesystem::path source =
        manifest.empty() ? rules::kSource / "src/moho/app/res/main.manifest" : work / manifest;
      return rules::CaptureProgram(
        rules::CmakeCommand(
          "\"-DIMAGE=" + (work / image.name).generic_string() + ".exe\" \"-DMAP=" + (work / map).generic_string() +
          ".map\" -DARCH=" + (told.empty() ? arch : std::string(told)) + " -DADDRESS_SPACE=" + image.addressSpace +
          (arch == "x64" ? " -DSTACK_RESERVE=4000000" : " -DSTACK_RESERVE=2000000") +
          " -DHEAP_RESERVE=1048576 -DRELEASED=" + image.released + " \"-DMANIFEST=" + source.generic_string() +
          "\" \"-DREADER=" + Tool("llvm-readobj") + "\" \"-DPDB_READER=" + Tool("llvm-pdbutil") +
          "\" \"-DLIBRARY=" + (work / "library").generic_string() + "\" -P " +
          Quoted(rules::kSource / "cmake/programs/properties/check-windows-image.cmake")
        ),
        false
      );
    }

  private:
    static std::string Tool(
      const std::string& name
    )
    {
      return scfa::tests::PathFromBuild("llvm-programs") + "/" + name + (SCFA_PLATFORM_WINDOWS ? ".exe" : "");
    }

    static std::string Run(
      const std::string& name,
      const std::string& arguments
    )
    {
      return rules::Output("\"" + Tool(name) + "\" " + arguments);
    }

    std::string Compile(
      const char* const source,
      const char* const object,
      const std::string& options
    ) const
    {
      return Run(
        "clang++",
        "--no-default-config --target=" + triple + " -std=c++23 -O2 -ffreestanding -fno-exceptions -Wno-main" +
          (arch == "x64" ? " -funwind-tables" : "") + options + " -c " + Quoted(work / source) + " -o " +
          Quoted(work / object)
      );
    }

    std::string Archive(
      const char* const archive,
      const char* const object
    ) const
    {
      return Run("llvm-ar", "rcs " + Quoted(work / archive) + " " + Quoted(work / object));
    }

    std::string Objects(
      const Parts parts
    ) const
    {
      const bool own =
        parts == Parts::WithoutCanary || parts == Parts::CanaryInLibraryAlone || parts == Parts::CanaryThatNobodyUses;
      std::vector<const char*> files{own ? "plain.obj" : "canary.obj"};
      if (parts == Parts::WithDebugData) {
        files.front() = "debug-data.obj";
      }
      if (parts != Parts::WithoutResources) {
        files.push_back(parts == Parts::WithAnotherResource ? "another.res" : "manifest.res");
      }
      files.push_back(parts == Parts::CanaryInLibraryAlone ? "library/lib/libcanary.a" : "library/lib/libplain.a");
      files.push_back(parts == Parts::CanaryThatNobodyUses ? "runtime.obj" : "runtime.a");
      std::string line;
      for (const char* const file : files) {
        line += Quoted(work / file) + " ";
      }
      return line;
    }

    /**
     * Changes the image itself. https://learn.microsoft.com/en-us/windows/win32/debug/pe-format
     */
    static std::string TakeAway(
      const std::filesystem::path& program,
      const HeaderField field
    )
    {
      if (field == HeaderField::None) {
        return {};
      }
      std::string bytes = Read(program);
      const auto at = [&](const std::size_t place, const std::size_t size) {
        std::size_t value = 0;
        for (std::size_t i = size; i-- > 0;) {
          value = value << 8U | static_cast<unsigned char>(bytes.at(place + i));
        }
        return value;
      };
      const std::size_t header = at(0x3C, 4);
      if (field == HeaderField::ExecutableFlag) {
        bytes.at(header + 22) = static_cast<char>(at(header + 22, 1) & ~std::size_t{2});
      } else if (field == HeaderField::CodeViewAge || field == HeaderField::CodeViewGuid) {
        const std::size_t record = bytes.find("RSDS");
        if (record == std::string::npos || bytes.find("RSDS", record + 4) != std::string::npos) {
          return "expected one CodeView record in the fixture\n";
        }
        bytes.at(record + (field == HeaderField::CodeViewAge ? 20 : 4)) ^= 1;
      } else {
        const std::size_t optional = header + 24;
        const bool pe32Plus = at(optional, 2) == 0x20B;
        const std::size_t directories = optional + (pe32Plus ? 112 : 96);
        std::size_t offset = directories + 5 * 8 + 4;
        if (field == HeaderField::UnwindDirectory) {
          offset = directories + 3 * 8 + 4;
        } else if (field == HeaderField::StackReserve) {
          offset = optional + 72;
        } else if (field == HeaderField::HeapReserve) {
          offset = optional + (pe32Plus ? 88 : 80);
        }
        for (std::size_t i = 0; i < 4; ++i) {
          bytes.at(offset + i) = 0;
        }
      }
      Write(program, bytes);
      return {};
    }

    std::string arch;
    std::string triple;
    std::filesystem::path work;
  };

  void EachPropertyIsMissed(
    const std::string& arch
  )
  {
    const SmallPrograms programs(arch);
    ASSERT_EQ(programs.Prepare(), "");
    for (const Image& image : kImages) {
      if (*image.arch != '\0' && arch != image.arch) {
        continue;
      }
      SCOPED_TRACE(arch + " " + image.name);
      const std::string linked = programs.Link(image);
      EXPECT_EQ(linked, "");
      const auto [started, exitCode, diagnostic] = programs.Checked(image);
      ASSERT_TRUE(started) << diagnostic;
      if (*image.refused == '\0') {
        EXPECT_EQ(exitCode, 0) << diagnostic;
        EXPECT_TRUE(diagnostic.contains("files whose functions check their stack: 1\n")) << diagnostic;
      } else {
        EXPECT_EQ(exitCode, 1) << diagnostic;
        EXPECT_TRUE(diagnostic.contains("option-effect: ") && diagnostic.contains(image.refused)) << diagnostic;
        EXPECT_FALSE(diagnostic.contains("files whose functions check their stack: ")) << diagnostic;
      }
    }
  }

  TEST(
    FinishedWindowsImage,
    EachPropertyOfA64BitProgramIsMissed
  )
  {
    EachPropertyIsMissed("x64");
  }

  TEST(
    FinishedWindowsImage,
    EachPropertyOfA32BitProgramIsMissed
  )
  {
    EachPropertyIsMissed("x86");
  }

  TEST(
    FinishedWindowsImage,
    PdbIdentityMustMatchTheImage
  )
  {
    for (const char* arch : {"x64", "x86"}) {
      SCOPED_TRACE(arch);
      const SmallPrograms programs(arch);
      ASSERT_EQ(programs.Prepare(), "");
      const Image matching{"pdb-identity-control", "", ""};
      const Image wrongAge{
        .name = "pdb-identity-wrong-age", .arch = "", .refused = "", .without = HeaderField::CodeViewAge
      };
      const Image wrongGuid{
        .name = "pdb-identity-wrong-guid", .arch = "", .refused = "", .without = HeaderField::CodeViewGuid
      };
      ASSERT_EQ(programs.Link(matching), "");
      const auto accepted = programs.Checked(matching);
      EXPECT_EQ(accepted.exitCode, 0) << accepted.output;
      ASSERT_EQ(programs.Link(wrongAge), "");
      const auto refusedAge = programs.Checked(wrongAge);
      EXPECT_EQ(refusedAge.exitCode, 1) << refusedAge.output;
      EXPECT_TRUE(refusedAge.output.contains("PDB GUID or age differs")) << refusedAge.output;
      ASSERT_EQ(programs.Link(wrongGuid), "");
      const auto refusedGuid = programs.Checked(wrongGuid);
      EXPECT_EQ(refusedGuid.exitCode, 1) << refusedGuid.output;
      EXPECT_TRUE(refusedGuid.output.contains("PDB GUID or age differs")) << refusedGuid.output;
    }
  }
} // namespace
