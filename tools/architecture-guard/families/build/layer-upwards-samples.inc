// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// The proved boundaries of the architecture checker.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
static constexpr std::array breaches{
  PlantedBreach<LayerSample>{
    {module, "include(../launch/planted.inc)", "cmake/launch/planted.inc"},
    {module, 1, "base takes launch"}
  },
  PlantedBreach<LayerSample>{
    {"cmake/launch/planted.cmake",
     "include(../base/planted.inc)",
     "cmake/base/planted.inc",
     "include(../launch/planted.cmake)"},
    {"cmake/base/planted.inc", 1, "base takes launch"}
  },
  PlantedBreach<LayerSample>{
    {module, "set(CMAKE_PROJECT_Example_INCLUDE_BEFORE ../launch/planted.cmake)", "cmake/launch/planted.cmake"},
    {module, 1, "base takes launch"}
  },
  PlantedBreach<LayerSample>{
    {module, "set(CMAKE_USER_MAKE_RULES_OVERRIDE_CXX ../launch/planted.cmake)", "cmake/launch/planted.cmake"},
    {module, 1, "base takes launch"}
  },
  PlantedBreach<LayerSample>{
    {"CMakePresets.json",
     R"({"configurePresets":[{"toolchainFile":"${sourceDir}/cmake/launch/planted.cmake"}]})",
     "cmake/launch/planted.cmake"},
    {"CMakePresets.json", 1, "lies outside cmake/base/toolchains/"}
  },
  PlantedBreach<LayerSample>{
    {"CMakePresets.json", R"({"include":["more.json"]})", "more.json"},
    {"CMakePresets.json", 1, "it loads more.json with no layer"}
  },
  PlantedBreach<LayerSample>{
    {core,
     "namespace architecture_check { struct HigherType; }",
     facts,
     "namespace architecture_check { struct HigherType {}; }"},
    {core, 1, "core takes facts"}
  },
  PlantedBreach<LayerSample>{
    {core,
     "void probe(architecture_check::HigherType*);",
     facts,
     "namespace architecture_check { struct HigherType {}; }"},
    {core, 1, "core takes facts"}
  },
  PlantedBreach<LayerSample>{
    {module, "\ninclude(\"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../launch/steps.cmake\")", "cmake/launch/steps.cmake"},
    {module, 2, "of a layer above its own (base takes launch)"}
  },
  PlantedBreach<LayerSample>{
    {module,
     "scfa_run(WHY \"runs it\" COMMAND x -P \"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../../cmake/launch/scfa.cmake\")",
     "cmake/launch/scfa.cmake"},
    {module, 1, "of a layer above its own (base takes launch)"}
  },
  PlantedBreach<LayerSample>{
    {module, "add_subdirectory(\"${PROJECT_SOURCE_DIR}/tests/launch\")", "tests/launch/CMakeLists.txt"},
    {module, 1, "of a layer above its own (base takes launch)"}
  },
  PlantedBreach<LayerSample>{
    {shell, "#!/bin/sh\ncmake -P cmake/launch/scfa.cmake", "cmake/launch/scfa.cmake"},
    {shell, 2, "of a layer above its own (base takes launch)"}
  },
  PlantedBreach<LayerSample>{
    {core, "#include \"../readers/planted.h\"", reader},
    {core, 1, "of a layer above its own (core takes readers)"}
  },
  PlantedBreach<LayerSample>{
    {core, "#include <tools/architecture-guard/adapters/planted.h>", adapter},
    {core, 1, "of a layer above its own (core takes adapters)"}
  },
  PlantedBreach<LayerSample>{
    {core, "#include \"../cli/./planted.h\"", cli},
    {core, 1, "of a layer above its own (core takes cli)"}
  },
  PlantedBreach<LayerSample>{
    {core, "#inc\\\nlude \"../readers/planted.h\"", reader},
    {core, 2, "of a layer above its own (core takes readers)"}
  },
  PlantedBreach<LayerSample>{
    {core, "#define HEADER \"../readers/planted.h\"\n#include HEADER", reader},
    {core, 2, "no text shows which file its include names"}
  },
  PlantedBreach<LayerSample>{
    {core, "#include \"src/moho/planted.h\"", "src/moho/planted.h"},
    {core, 1, "of a layer above its own (core takes outside the checker)"}
  },
  PlantedBreach<LayerSample>{
    {facts, "#include \"../readers/planted.h\"", reader},
    {facts, 1, "of a layer above its own (facts takes readers)"}
  },
  PlantedBreach<LayerSample>{
    {reader, "#include \"../families/build/planted.h\"", policy},
    {reader, 1, "of a layer above its own (readers takes policies)"}
  },
  PlantedBreach<LayerSample>{
    {policy, "#include \"../../readers/planted.h\"", reader},
    {policy, 1, "of a layer above its own (policies takes readers)"}
  },
  PlantedBreach<LayerSample>{
    {adapter, "#include \"../cli/planted.h\"", cli},
    {adapter, 1, "of a layer above its own (adapters takes cli)"}
  },
  PlantedBreach<LayerSample>{
    {cli, "#include \"../families/build/planted.h\"", policy},
    {cli, 1, "of a layer above its own (cli takes policies)"}
  },
  PlantedBreach<LayerSample>{{core, "#include <filesystem>", {}}, {core, 1, "unavailable header filesystem"}},
  PlantedBreach<LayerSample>{{core, "#include <fstream>", {}}, {core, 1, "unavailable header fstream"}},
  PlantedBreach<LayerSample>{{policy, "int Probe() { return std::system(0); }", {}}, {policy, 1, "uses system"}},
  PlantedBreach<LayerSample>{{policy, "auto Probe() { return getenv(0); }", {}}, {policy, 1, "uses getenv"}},
  PlantedBreach<LayerSample>{{policy, "#include <rapidyaml.hpp>", {}}, {policy, 1, "unavailable header rapidyaml"}},
  PlantedBreach<LayerSample>{{policy, "#include <cmark-gfm.h>", {}}, {policy, 1, "unavailable header cmark-gfm"}},
  PlantedBreach<LayerSample>{{core, "#include \"moho/a.h\"", "src/moho/a.h"}, {core, 1, "outside the checker"}},
  PlantedBreach<LayerSample>{{core, "#include \"scfa/a.h\"", "src/scfa/a.h"}, {core, 1, "outside the checker"}},
  PlantedBreach<LayerSample>{
    {core, "#include \"second.h\"", "tools/architecture-guard/core/second.h", "#include \"planted.h\""},
    {"tools/architecture-guard/core/second.h", 1, "include cycle"}
  },
  PlantedBreach<LayerSample>{
    {policy, "extern \"C\" int open(const char*, int, ...);\nint use() { return open(0, 0); }", {}},
    {policy, 1, "declares external linkage"}
  },
  PlantedBreach<LayerSample>{
    {policy, "extern \"C\" { int capability(int); }", {}},
    {policy, 1, "declares external linkage"}
  },
  PlantedBreach<LayerSample>{
    {policy, "namespace { int plantedCount; }\nint use() { return ++plantedCount; }", {}},
    {policy, 1, "mutable namespace state"}
  },
  PlantedBreach<LayerSample>{
    {policy, "namespace example { inline constinit int tally = 1; }", {}},
    {policy, 1, "mutable namespace state"}
  },
  PlantedBreach<LayerSample>{
    {policy, "const int* movablePointer = nullptr;", {}},
    {policy, 1, "mutable namespace state"}
  },
  PlantedBreach<LayerSample>{{policy, "thread_local int callCount;", {}}, {policy, 1, "mutable static state"}},
  PlantedBreach<LayerSample>{{policy, "static int state = 0;", {}}, {policy, 1, "mutable static state"}},
  PlantedBreach<LayerSample>{
    {"tools/architecture-guard/planted.h", "", {}},
    {"tools/architecture-guard/planted.h", 1, "it lies in no architecture layer"}
  },
};

static constexpr std::array clean{
  LayerSample{"cmake/launch/planted.cmake", "include(\"../base/more.cmake\")", "cmake/base/more.cmake"},
  LayerSample{core, "// #include \"../readers/planted.h\"", reader},
  LayerSample{policy, "namespace { const int capacity = 1; constexpr int size = 2; }", {}},
  LayerSample{policy, "const int* const fixed = nullptr; int Read(int);", {}},
  LayerSample{policy, "int Read() { int local = 0; return ++local; }", {}},
  LayerSample{reader, "#include \"../facts/planted.h\"", facts},
  LayerSample{adapter, "#include \"../families/build/planted.h\"", policy},
  LayerSample{cli, "#include \"../adapters/planted.h\"", adapter},
};
