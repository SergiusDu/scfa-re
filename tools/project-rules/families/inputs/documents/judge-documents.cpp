// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Builds the typed document input view for a checkout or a planted sample.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#include "../registry.h"
#include "judge-documents.h"

#include "../../selectors.h"
#include "../../documents/document-policy.h"
#include "read-document-guards.h"
#include "../../../readers/read-markdown.h"

namespace architecture_check
{
  namespace
  {
    struct Documents
    {
      std::vector<MarkdownFile> files;
      std::vector<GuardSource> guards;
      std::vector<std::string> presets;

      explicit Documents(
        const Texts& texts,
        const DocumentReaders& readers
      )
      {
        for (const auto& [name, text] : texts) {
          if (selection::FileInput<MarkdownFile>::paths(name)) {
            files.push_back(readers.markdown ? readers.markdown(name, text) : ReadMarkdown(name, text));
          } else if (selection::documentGuards(name)) {
            guards.push_back(readers.guard ? readers.guard(name, text) : ReadDocumentGuard(name, text));
          }
          if (name == "CMakePresets.json") { // a guard may name it too
            presets = ReadPresetNames(text);
          }
        }
      }
    };
  } // namespace

  void JudgeDocuments(
    const BuildInput& input,
    const std::function<void(const GuideFile&, Faults&)>& judgeFile,
    Faults& faults,
    const DocumentReaders& readers
  )
  {
    const Documents documents(input.texts, readers);
    const DocumentTree tree{documents.files, input.names, input.commands, documents.guards, documents.presets};
    for (const auto& file : documents.files) {
      if (selection::FileInput<GuideFile>::paths(file.path)) {
        judgeFile(GuideFile{file}, faults);
      }
    }
    DocumentRules::JudgeTrees([&](std::type_identity<DocumentTree>) -> const auto& {
      return tree;
    }, faults);
  }

  std::vector<SampleResult> CheckDocumentSamples()
  {
    return DocumentRules::CheckSamples([](const DocumentSample& sample, const auto& judge) {
      Tree tree;
      const auto add = [&](const DocumentSource& source) {
        tree.names.emplace(source.path);
        tree.texts.emplace(source.path, source.text);
      };
      add(sample.main);
      for (const auto& other : sample.others) {
        add(other);
      }
      const Documents documents(tree.texts, {});
      const BuildInput input(tree);
      if constexpr (std::invocable<decltype(judge), GuideFile>) {
        for (const auto& file : documents.files) {
          judge(GuideFile{file});
        }
      } else {
        judge(DocumentTree{documents.files, tree.names, input.commands, documents.guards, documents.presets});
      }
    });
  }

  RuleFamily RegisterDocuments()
  {
    return {DocumentRules::ids, CheckDocumentSamples, [](RulePage& page, const Texts&) {
      Describe<DocumentRules>(page);
    }};
  }
} // namespace architecture_check
