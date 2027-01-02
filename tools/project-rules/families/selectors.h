// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Path selectors shared by the readers and the rule page.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#rule-coverage
#pragma once

#include "workflows/places.h"
#include "build/build-input.h"
#include "../facts/markdown-document.h"
#include "../facts/workflow-document.h"
#include "../facts/kept-in-github-cache.h"
#include "../facts/workflow-starts.h"

namespace architecture_check
{
  std::string DescribeInput(std::string_view domain);
}

namespace architecture_check::selection
{
  enum class Match
  {
    Folder,
    Direct,
    Ending,
    Name,
    Exact,
    NamePrefix
  };

  struct Term
  {
    Match match;
    std::string_view value;
    std::string_view role{};

    constexpr bool operator()(
      std::string_view path
    ) const
    {
      const auto name = path.substr(path.rfind('/') + 1);
      switch (match) {
      case Match::Folder:
        return path.starts_with(value);
      case Match::Direct:
        return path.starts_with(value) && !path.substr(value.size()).contains('/');
      case Match::Ending:
        return path.ends_with(value);
      case Match::Name:
        return name == value;
      case Match::Exact:
        return path == value;
      case Match::NamePrefix:
        return name.starts_with(value);
      }
      return false;
    }

    std::string Describe() const
    {
      if (!role.empty()) {
        return std::string(role);
      }
      switch (match) {
      case Match::Folder:
        return std::string(value) + "**";
      case Match::Direct:
        return std::string(value) + "*";
      case Match::Ending:
        return "*" + std::string(value);
      case Match::Name:
        return "**/" + std::string(value);
      case Match::Exact:
        return std::string(value);
      case Match::NamePrefix:
        return "**/" + std::string(value) + "*";
      }
      return {};
    }
  };

  template <class Left, class Right, char Operator>
  struct Pair
  {
    Left left;
    Right right;

    constexpr bool operator()(
      std::string_view path
    ) const
    {
      if constexpr (Operator == '+') {
        return left(path) || right(path);
      } else if constexpr (Operator == '&') {
        return left(path) && right(path);
      } else {
        return left(path) && !right(path);
      }
    }

    std::string Describe() const
    {
      return "(" + left.Describe() + " " + Operator + " " + right.Describe() + ")";
    }
  };

  template <class L, class R>
  constexpr auto operator+(
    L l,
    R r
  )
  {
    return Pair<L, R, '+'>{l, r};
  }
  template <class L, class R>
  constexpr auto operator&(
    L l,
    R r
  )
  {
    return Pair<L, R, '&'>{l, r};
  }
  template <class L, class R>
  constexpr auto operator-(
    L l,
    R r
  )
  {
    return Pair<L, R, '-'>{l, r};
  }

  constexpr Term Folder(
    std::string_view value
  )
  {
    return {Match::Folder, value};
  }
  constexpr Term Ending(
    std::string_view value
  )
  {
    return {Match::Ending, value};
  }
  constexpr Term Exact(
    std::string_view value,
    std::string_view role
  )
  {
    return {Match::Exact, value, role};
  }

  inline constexpr auto cmake = Ending(".cmake") + Ending("CMakeLists.txt");
  inline constexpr auto shell = Ending(".sh");
  inline constexpr auto presets = Exact(kPresets, "root preset manifest");
  inline constexpr auto launchers =
    Exact("scfa", "Unix launcher") + Exact("scfa.cmd", "Windows launcher") + Exact("build.ps1", "PowerShell launcher");
  inline constexpr auto build = (Folder("cmake/") + Folder(kArchitecture) + cmake + presets + launchers +
                                 Folder("launch/") + Folder(".github/workflows/") + Folder(".github/actions/") +
                                 Term{Match::Name, "Dockerfile"} + Term{Match::NamePrefix, "Dockerfile."}) -
    Folder("dependencies/");
  inline constexpr auto head =
    cmake + ((Folder("cmake/") + Folder(kArchitecture)) & (Ending(".cpp") + Ending(".h") + shell));
  inline constexpr auto cpp = Ending(".cpp") + Ending(".h");
  inline constexpr auto extraCpp = Ending(".cc") + Ending(".cxx") + Ending(".hpp") + Ending(".hh") + Ending(".hxx") +
    Ending(".inl") + Ending(".inc") + Ending(".ipp") + Ending(".tpp");
  inline constexpr auto checks = (Folder(kArchitecture) & (cpp + extraCpp)) +
    ((Folder("cmake/") + Folder("tests/launch/") + Folder("tests/plan/") + Folder("tools/plan/")) & cpp);
  /** Each source of ours that a C++ preprocessor reads. */
  inline constexpr auto includingSources =
    (cpp + extraCpp + Ending(".c") + Ending(".m") + Ending(".mm") + Ending(".rc")) -
    (Folder("data/") + Folder("dependencies/"));
  inline constexpr auto workflow = Term{Match::Direct, ".github/workflows/"} & (Ending(".yaml") + Ending(".yml"));
  inline constexpr auto action = Term{Match::Name, "action.yaml", "GitHub action manifest (YAML)"} +
    Term{Match::Name, "action.yml", "GitHub action manifest (YML)"};
  inline constexpr auto workflows = workflow + action;
  inline constexpr auto stores = Exact(kCacheStores, "cache stores table");
  inline constexpr auto attributes = Exact(kCacheAttributes, "Git attributes for cache paths");
  inline constexpr auto workflowScripts =
    (Ending(".cmake") + shell + Ending(".ps1")) - (Folder("data/") + Folder("dependencies/"));
  inline constexpr auto workflowEntries = workflowScripts + Folder("launch/");
  inline constexpr auto workflowTree =
    workflows + stores + attributes + workflowEntries + Exact(kForkGuide, "contributing guide");
  inline constexpr auto commands = build & (cmake + shell);
  template <class Facts>
  struct FileInput;

  template <>
  struct FileInput<BuildFileFacts>
  {
    static constexpr auto paths = build;
  };

  template <>
  struct FileInput<CppFile>
  {
    static constexpr auto paths = checks;
  };

  template <>
  struct FileInput<WorkflowFile>
  {
    static constexpr auto documents = workflow;
    static constexpr auto actions = action;
    static constexpr auto paths = documents + actions;
  };

  template <>
  struct FileInput<MarkdownFile>
  {
    static constexpr auto paths = Ending(".md");
  };

  template <>
  struct FileInput<GuideFile>
  {
    static constexpr auto paths = (Folder("docs/") & FileInput<MarkdownFile>::paths) +
      Exact("README.md", "project readme") + Exact("CONTRIBUTING.md", "contributing guide");
  };

  inline constexpr auto buildText = (FileInput<BuildFileFacts>::paths & (head + shell + presets)) +
    FileInput<CppFile>::paths + Exact(kCodeOwners, "GitHub ownership manifest") + workflowTree;
  inline constexpr auto documentGuards = commands + ((Folder("tests/launch/") + Folder(kArchitecture)) & cpp) +
    (Folder(".github/scripts/") & (Ending(".js") + Ending(".py"))) + (Folder("tools/docs/") & Ending(".py")) +
    FileInput<WorkflowFile>::paths;
  inline constexpr auto text = buildText + FileInput<MarkdownFile>::paths + documentGuards;
} // namespace architecture_check::selection
