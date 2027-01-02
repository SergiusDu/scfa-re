// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Compares the headers that sources include with the files of the repository and the rows of those outside of it.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#letters-of-an-include
#include "include-capitals-policy.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    std::string InSmallLetters(
      std::string_view text
    )
    {
      std::string result(text);
      for (char& letter : result) {
        if (letter >= 'A' && letter <= 'Z') {
          letter = static_cast<char>(letter - 'A' + 'a');
        }
      }
      return result;
    }

    std::string_view LastPart(
      std::string_view path
    )
    {
      return path.substr(path.rfind('/') + 1); // npos + 1 is the beginning
    }

    bool EndsWithPath(
      std::string_view path,
      std::string_view end
    )
    {
      return path.ends_with(end) && (path.size() == end.size() || path[path.size() - end.size() - 1] == '/');
    }

    struct NamedFile
    {
      std::string small; ///< the last part of its path in small letters
      std::string_view path;
    };

    /** The files named `header` but for the case of letters, whatever their folder. */
    auto FilesNamed(
      const std::vector<NamedFile>& files,
      std::string_view header
    )
    {
      return std::ranges::equal_range(files, InSmallLetters(LastPart(header)), {}, &NamedFile::small);
    }

    /** What is wrong with a quoted header that no row names; nothing when it is a file of ours. */
    std::string WrongWithQuoted(
      std::string_view header,
      const std::vector<NamedFile>& files
    )
    {
      while (header.starts_with("./") || header.starts_with("../")) {
        header.remove_prefix(header.find('/') + 1);
      }
      const auto small = InSmallLetters(header);
      std::string wrong = "which is no file of the repository";
      for (const auto& file : FilesNamed(files, header)) {
        if (EndsWithPath(file.path, header)) {
          return {};
        }
        if (EndsWithPath(InSmallLetters(file.path), small)) {
          wrong = "whose file has other letters: " + std::string(file.path);
        }
      }
      return wrong;
    }
  } // namespace

  void IncludeCapitals::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    std::vector<NamedFile> files;
    files.reserve(tree.names.size());
    for (const std::string& name : tree.names) {
      files.push_back({InSmallLetters(LastPart(name)), name});
      if (name.starts_with(kStandInHeaders) && InSmallLetters(name) != name) {
        faults.push_back(
          {std::string(id),
           name,
           1,
           name,
           "a stand-in for a header of Windows has a capital letter in its name",
           "Name it in small letters, as mingw-w64 names the header, and include it so"}
        );
      }
    }
    std::ranges::sort(files, {}, &NamedFile::small);

    const auto wrongRow = [&](const CapitalHeader& row, std::string found, std::string next) {
      faults.push_back({std::string(id), kCapitalHeaders, row.line, row.header, std::move(found), std::move(next)});
    };
    for (const auto& row : tree.outside) {
      if (row.header.empty() || !row.owner.contains(' ')) {
        wrongRow(
          row, "the row does not say who names " + row.header + " so", "Name the library or the file that makes it"
        );
      }
      if (std::ranges::any_of(FilesNamed(files, row.header), [](const NamedFile& file) {
        return file.path.starts_with(kStandInHeaders);
      })) {
        wrongRow(row, row.header + " is a header of Windows", "Delete the row and include the header in small letters");
      }
    }

    std::vector<bool> used(tree.outside.size());
    const auto hasRow = [&](std::string_view header) {
      for (std::size_t at = 0; at < tree.outside.size(); ++at) {
        const std::string_view row = tree.outside[at].header;
        if (row.ends_with('/') ? header.starts_with(row) : header == row) {
          used[at] = true;
          return true;
        }
      }
      return false;
    };
    std::map<std::string_view, std::string> quoted; // many sources include the same header: each is looked up once
    for (const auto& [file, includes] : tree.files) {
      for (const CapitalInclude& row : includes.rows) {
        const auto header = includes.HeaderOf(row);
        std::string found;
        if (row.quoted) {
          const auto [entry, added] = quoted.try_emplace(header);
          if (added && !hasRow(header)) {
            entry->second = WrongWithQuoted(header, files);
          }
          if (entry->second.empty()) {
            continue;
          }
          found = "it includes \"" + std::string(header) + "\", " + entry->second;
        } else {
          if (hasRow(header)) {
            continue;
          }
          found = "it includes <" + std::string(header) + ">, a header of the system, with a capital letter";
        }
        faults.push_back(
          {std::string(id),
           file,
           static_cast<int>(row.line),
           std::string(header),
           std::move(found),
           "Write a header of Windows as <" + InSmallLetters(LastPart(header)) +
             ">, and one of ours in quotes with the letters of its file. One that a library or the build names so gets "
             "its row in " +
             kCapitalHeaders}
        );
      }
    }
    for (std::size_t at = 0; at < used.size(); ++at) {
      if (!used[at]) {
        wrongRow(tree.outside[at], "no source includes " + tree.outside[at].header, "Delete the row");
      }
    }
  }
} // namespace architecture_check
