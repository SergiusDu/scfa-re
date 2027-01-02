// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "FilesRead.h"
#include "ToolTextLine.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <unordered_map>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif

namespace benchmark_report
{

  namespace
  {

    /// When this very entry of a folder was changed last, a link itself and not what it leads to. 0 when there is none.
    std::int64_t EntryChangedAt(
      const std::filesystem::path& entry
    )
    {
#if defined(_WIN32)
      const HANDLE handle = CreateFileW(
        entry.c_str(),
        FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr
      );
      FILE_BASIC_INFO info{};
      const bool told =
        handle != INVALID_HANDLE_VALUE && GetFileInformationByHandleEx(handle, FileBasicInfo, &info, sizeof(info)) != 0;
      if (handle != INVALID_HANDLE_VALUE) {
        CloseHandle(handle);
      }
      return told ? info.ChangeTime.QuadPart : 0;
#else
      struct stat info{};
      if (lstat(entry.c_str(), &info) != 0) {
        return 0;
      }
#if defined(__APPLE__)
      const auto& time = info.st_ctimespec;
#else
      const auto& time = info.st_ctim;
#endif
      return std::int64_t(time.tv_sec) * 1'000'000'000 + time.tv_nsec;
#endif
    }

  } // namespace

  std::int64_t ChangedAt(
    const std::filesystem::path& file
  )
  {
    std::error_code error;
    std::int64_t latest = 0;
    auto rest = std::filesystem::absolute(file, error);
#if defined(_WIN32)
    rest = rest.lexically_normal(); // Windows takes a `..` of a given path out of its text, the others leave the folder
                                    // that is reached
#endif
    for (std::uint32_t links = 0; links < 40; ++links) { // as many as a system follows
      std::filesystem::path place = rest.root_path();
      bool followed = false;
      const auto names = rest.relative_path();
      for (auto name = names.begin(); name != names.end() && !followed; ++name) {
        if (*name == "..") {
          place = place.parent_path(); // no part of `place` is a link
          continue;
        } else if (*name == "." || name->empty()) {
          continue;
        }
        place /= *name;
        const auto target = std::filesystem::read_symlink(place, error);
        if (error) {
          continue; // no link
        }
        latest = std::max(latest, EntryChangedAt(place));
        auto next = target.is_absolute() ? target : place.parent_path() / target;
        for (auto behind = std::next(name); behind != names.end(); ++behind) {
          next /= *behind;
        }
        rest = std::move(next);
        followed = true;
      }
      if (!followed) {
        const auto own = EntryChangedAt(place);
        return own == 0 ? 0 : std::max(latest, own);
      }
    }
    return 0;
  }

  std::filesystem::path WholePath(
    const std::string& path,
    const SideFolders& folders
  )
  {
    for (const auto& [mark, folder] :
         {std::pair<std::string_view, const std::string&>{"<build>", folders.WhereItWasBuilt()},
          {"<checkout>", folders.checkout}}) {
      if (path.starts_with(mark)) {
        return folder + path.substr(mark.size());
      }
    }
    const std::filesystem::path own(path);
    return own.is_absolute() ? own : std::filesystem::path(folders.WhereItWasBuilt()) / own;
  }

  Bytes CompareBytes(
    const std::string& path,
    const SideFolders& ofBaseline,
    const SideFolders& ofCandidate
  )
  {
    const auto left = WholePath(path, ofBaseline);
    const auto right = WholePath(path, ofCandidate);
    std::error_code error;
    const auto read = [&](const std::filesystem::path& file) -> std::optional<std::string> {
      std::ifstream stream(file, std::ios::binary);
      if (!std::filesystem::is_regular_file(file, error) || !stream) {
        return std::nullopt;
      }
      std::string text(std::filesystem::file_size(file, error), '\0');
      stream.read(text.data(), std::streamsize(text.size()));
      return stream ? std::optional(std::move(text)) : std::nullopt;
    };
    const auto one = read(left);
    const auto other = read(right);
    if (!one || !other) {
      return one ? Bytes::Gone : other ? Bytes::Fresh : Bytes::NotThere;
    }
    return *one == *other ? Bytes::Equal : Bytes::Differ;
  }

  namespace
  {

    /// Calls `each` with every file that a linker can mean by the names in `words`: `-lz`, `-l:libz.a`, `z.lib`. `each`
    /// says whether it is there, and the first folder that has one ends the search for that name, as it does for a
    /// linker.
    void ForEachLibrary(
      const std::vector<std::string>& words,
      const std::function<bool(std::string_view)>& each
    )
    {
      const auto behind = [](std::string_view word, const std::string_view option) -> std::string_view {
        if (!word.starts_with(option)) {
          return {};
        }
        word.remove_prefix(option.size());
        return word.substr(std::min(word.find_first_not_of(' '), word.size()));
      };
      std::vector<std::string> folders, ofSystem; // a linker looks there last
      for (const auto& word : words) {
        for (const std::string_view option : {"-L", "-libpath:", "/libpath:", "-LIBPATH:", "/LIBPATH:"}) {
          if (const auto folder = behind(word, option); !folder.empty()) {
            folders.emplace_back(folder);
          }
        }
        if (const auto root = behind(word, "-syslibroot"); !root.empty()) {
          ofSystem.push_back(std::string(root) + "/usr/lib");
        }
      }
      folders.insert(folders.end(), ofSystem.begin(), ofSystem.end());
      for (const auto& word : words) {
        const auto name = behind(word, "-l");
        std::vector<std::string> files;
        if (name.starts_with(':')) {
          files.emplace_back(name.substr(1));
        } else if (!name.empty()) {
          for (const auto& [front, end] :
               {std::pair{"lib", ".tbd"}, // in the order in which a linker takes them from one folder
                {"lib", ".dylib"},
                {"lib", ".so"},
                {"lib", ".a"},
                {"lib", ".dll.a"},
                {"", ".lib"}}) {
            files.push_back(front + std::string(name) + end);
          }
        } else if (word.ends_with(".lib") && !word.contains('/')) {
          files.push_back(word);
        }
        bool found = false;
        for (auto folder = folders.begin(); folder != folders.end() && !found; ++folder) {
          found = std::ranges::any_of(files, [&](const std::string& file) {
            return each(*folder + "/" + file);
          });
        }
      }
    }

  } // namespace

  std::string OutputName(
    std::string_view path
  )
  {
    if (path.starts_with("<build>/")) {
      path.remove_prefix(std::string_view("<build>/").size());
    }
    return path.contains("./") ? std::filesystem::path(path).lexically_normal().generic_string() : std::string(path);
  }

  void ForEachPathIn(
    std::string_view word,
    const std::function<void(std::string_view)>& each
  )
  {
    if (word.ends_with('}')) { // the last one of a text that stands behind the name of its file
      ForEachPathIn(word.substr(0, word.size() - 1), each);
    }
    if (!word.starts_with('-')) {
      each(word);
    } else if (const auto at = word.find_first_of("</"); at != std::string_view::npos) { // `-T<build>/x.ld`, `-I/x`
      each(word.substr(at));
    }
    if (const auto at = word.find(":/"); at != std::string_view::npos && at >= 2) { // `/FoC:/x.obj`, `-TC:/x.ld`
      each(word.substr(at - 1));
    }
    constexpr std::string_view Ends = "=,:;";
    for (std::size_t at = word.find_first_of(Ends); at != std::string_view::npos;
         at = word.find_first_of(Ends, at + 1)) {
      const auto rest = word.substr(at + 1);
      each(rest);
      if (const auto end = rest.find_first_of(",;"); end != std::string_view::npos) {
        each(rest.substr(0, end));
      }
    }
  }

  static void AddBuildDigestBytes(
    FilesRead::File& digest,
    std::string_view bytes
  )
  {
    for (const char byte : bytes) {
      const auto letter = static_cast<unsigned char>(byte);
      digest.first = (digest.first ^ letter) * 0x100000001b3;
      digest.second = (std::rotl(digest.second, 5) + letter) * 0x9e3779b97f4a7c15;
    }
    digest.size += bytes.size();
  }

  FilesRead::File DigestBuildValue(
    const std::string_view value
  )
  {
    FilesRead::File digest;
    AddBuildDigestBytes(digest, value);
    return digest;
  }

  FilesRead::File DigestBuildInput(
    const std::filesystem::path& path
  )
  {
    FilesRead::File file;
    std::ifstream stream(path, std::ios::binary);
    file.there = bool(stream);
    std::array<char, 1 << 16> part;
    while (stream) {
      stream.read(part.data(), std::streamsize(part.size()));
      AddBuildDigestBytes(file, std::string_view(part.data(), std::size_t(stream.gcount())));
    }
    file.there = file.there && stream.eof() && !stream.bad();
    return file;
  }

  std::expected<std::vector<NinjaDependencyRecord>, std::string> ReadNinjaDependencies(
    const std::string_view deps
  )
  {
    std::vector<NinjaDependencyRecord> records;
    bool open = false;
    std::size_t remaining = 0;
    constexpr std::string_view depsCount = ": #deps ";
    constexpr std::string_view depsTime = ", deps mtime ";
    for (std::size_t from = 0; from < deps.size();) {
      const auto end = deps.find('\n', from);
      if (end == deps.npos) {
        return std::unexpected(
          "Ninja's dependency output ends inside a line" +
          (open ? std::format(" for {}", records.back().output) : std::string{})
        );
      }
      auto line = deps.substr(from, end - from);
      from = end + 1;
      if (line.ends_with('\r')) {
        line.remove_suffix(1);
      }
      if (line.starts_with("    ")) {
        if (remaining == 0 || line.size() == 4) {
          return std::unexpected("Ninja's dependency output has an unexpected input path");
        }
        --remaining;
        records.back().inputs.push_back(line.substr(4));
      } else if (remaining != 0) {
        return std::unexpected(std::format("Ninja's dependency list is incomplete for {}", records.back().output));
      } else if (const auto at = line.rfind(depsCount); at != line.npos) {
        const auto countAt = at + depsCount.size();
        const auto countEnd = line.find(depsTime, countAt);
        const bool valid = line.ends_with(" (VALID)");
        if (at == 0 || countEnd == line.npos || (!valid && !line.ends_with(" (STALE)"))) {
          return std::unexpected("Ninja's dependency output has an unknown command header");
        }
        const auto count = std::from_chars(line.data() + countAt, line.data() + countEnd, remaining);
        if (count.ec != std::errc{} || count.ptr != line.data() + countEnd) {
          return std::unexpected("Ninja's dependency output has an invalid input count");
        }
        records.push_back({line.substr(0, at), {}, valid});
        open = true;
      } else if (line.empty()) {
        open = false;
      } else {
        return std::unexpected("Ninja's dependency output has an unknown row");
      }
    }
    if (remaining != 0) {
      return std::unexpected(std::format("Ninja's dependency list is incomplete for {}", records.back().output));
    }
    return records;
  }

  std::expected<FilesRead, std::string> LookAtFilesRead(
    SheetSide side,
    const std::string_view deps,
    const SideFolders& folders,
    const std::int64_t begun,
    const bool windows
  )
  {
    FilesRead read;
    read.begun = begun;
    std::unordered_map<std::string, std::uint32_t> known;
    const auto number = [&](std::string path) {
      if (path.starts_with("../") || path.contains("/../")) {
        path = (std::filesystem::path(folders.build) / path).lexically_normal().generic_string();
      }
      Shorten(path, folders, windows);
      if (path.starts_with("<build>/")) {
        path.erase(0, std::string_view("<build>/").size());
      }
      const auto [place, fresh] = known.try_emplace(path, std::uint32_t(read.files.size()));
      if (fresh) {
        read.files.push_back({std::move(path)});
      }
      return place->second;
    };
    const auto dependencies = ReadNinjaDependencies(deps);
    if (!dependencies) {
      return std::unexpected(dependencies.error());
    }
    std::unordered_map<std::string, std::vector<std::uint32_t>> ofObject;
    for (const auto& row : *dependencies) {
      if (!row.valid) {
        continue;
      }
      std::string object(row.output);
      Shorten(object, folders, windows);
      const auto [inputs, inserted] = ofObject.try_emplace(OutputName(object));
      if (!inserted) {
        return std::unexpected("Ninja's dependency output repeats " + object);
      }
      inputs->second.reserve(row.inputs.size());
      for (const auto input : row.inputs) {
        inputs->second.push_back(number(std::string(input)));
      }
    }
    std::set<std::string_view> made;
    for (const auto& command : side.commands.commands) {
      made.insert(command.output);
      made.insert(command.others.begin(), command.others.end());
    }
    // What another command makes, as a header that no word names, is an edge between two results.
    for (const auto& command : side.commands.commands) {
      if (const auto told = ofObject.find(command.output); told != ofObject.end()) {
        for (const auto at : told->second) {
          if (
            const auto& path = read.files[at].path;
            made.contains(path) && path != command.output && !std::ranges::contains(command.others, path)
          ) {
            read.uses.emplace_back(command.output, path);
          }
        }
      }
    }
    NoteWhatWasRead(side.commands, read.uses);
    // The files that the words of a list name, asked of the disk once for each list. What a command of this sheet makes
    // is no input here: its result is compared itself. An object that no command makes was brought by somebody, and is
    // one.
    std::vector<std::vector<std::uint32_t>> named(side.commands.lists.size());
    const auto lookFor = [&](std::vector<std::uint32_t>& found, const std::string_view path) {
      const std::string text = OutputName(path);
      std::error_code error;
      const bool there = !text.empty() && text != "<source>" && text != "<output>" && !made.contains(text) &&
        std::filesystem::is_regular_file(WholePath(text, folders), error);
      if (there) {
        found.push_back(number(text));
      }
      return there;
    };
    for (std::size_t list = 0; list < named.size(); ++list) {
      const auto look = [&](const std::string_view path) {
        lookFor(named[list], path);
      };
      for (const auto* const words : {&side.commands.lists[list], &side.answers[list]}) {
        for (const auto& word : *words) {
          for (std::size_t from = 0; from < word.size();) { // an answer has an option and its value in one word
            const auto end = std::min(word.find(' ', from), word.size());
            ForEachPathIn(std::string_view(word).substr(from, end - from), look);
            from = end + 1;
          }
          ForEachPathIn(word, look); // and a path can have a blank
        }
      }
    }
    for (const auto& command : side.commands.commands) {
      if (command.beside) {
        continue;
      }
      const auto& words = side.commands.lists[command.list];
      FilesRead::Command one{command.output, {}};
      if (const auto found = ofObject.find(command.output); found != ofObject.end()) {
        one.files = found->second;
      } else if (std::ranges::contains(words, "-c") || std::ranges::contains(words, "/c")) {
        return std::unexpected(
          std::format("{} was not built, or its compiler does not say what it read", command.output)
        );
      } else { // a linker that does not tell: what it finds by the words
        ForEachLibrary(side.answers[command.list], [&](const std::string_view path) {
          return lookFor(one.files, path);
        });
      }
      one.files.insert(one.files.end(), named[command.list].begin(), named[command.list].end());
      // For a link it is the first object, and for a step with no input the name of one before it.
      lookFor(one.files, command.source);
      if (command.source.ends_with(".rc")) { // Windows: an icon or a manifest, which no compiler tells to Ninja
        const auto script = WholePath(command.source, folders);
        std::ifstream lines(script, std::ios::binary);
        for (std::string line; ReadToolTextLine(lines, line);) {
          const auto from = line.find('"');
          if (const auto to = line.find('"', from + 1); from != std::string::npos && to != std::string::npos) {
            lookFor(one.files, (script.parent_path() / line.substr(from + 1, to - from - 1)).generic_string());
          }
        }
      }
      std::ranges::sort(one.files);
      const auto twice = std::ranges::unique(one.files);
      one.files.erase(twice.begin(), twice.end());
      read.commands.push_back(std::move(one));
    }
    // A file of the build folder that is younger than the start of the build came out of it: debug information that
    // only a word of the link names, or the second file of a step. It is a result, and compared as one.
    std::vector<bool> isResult(read.files.size());
    for (std::uint32_t at = 0; at < read.files.size(); ++at) {
      auto& file = read.files[at];
      const auto place = WholePath(file.path, folders);
      const bool young = ChangedAt(place) > begun;
      const bool outside = file.path.starts_with("<checkout>/") || std::filesystem::path(file.path).is_absolute();
      if (young && outside) {
        return std::unexpected(std::format("{} was changed while this side was built", place.generic_string()));
      }
      isResult[at] = young;
      if (!young) {
        auto digest = DigestBuildInput(place);
        digest.path = std::move(file.path);
        file = std::move(digest);
      }
    }
    for (auto& command : read.commands) {
      for (const auto at : command.files) {
        if (isResult[at] && !made.contains(read.files[at].path)) { // one that a command makes is compared as its result
          read.others.emplace_back(command.output, read.files[at].path);
        }
      }
      if (command.output == side.commands.program) {
        const auto told = ofObject.find(command.output);
        read.linkerTold = told != ofObject.end() && std::ranges::any_of(told->second, [&](const std::uint32_t at) {
          return !isResult[at] && !made.contains(read.files[at].path);
        });
      }
      std::erase_if(command.files, [&](const std::uint32_t at) {
        return isResult[at] || made.contains(read.files[at].path);
      });
    }
    return read;
  }

  void CompareFilesRead(
    const FilesRead& baseline,
    const FilesRead& candidate,
    const SideFolders& ofBaseline,
    const SideFolders& ofCandidate,
    const Question& question,
    SheetVerdict& verdict
  )
  {
    // Both sides number their files apart; from here on one number stands for one path.
    std::unordered_map<std::string_view, std::uint32_t> known;
    std::vector<std::array<const FilesRead::File*, 2>>
      looks; // of the baseline and of the candidate; none when that side does not read it
    const auto join = [&](const FilesRead& side, const std::size_t which) {
      std::vector<std::uint32_t> numbers;
      numbers.reserve(side.files.size());
      for (const auto& file : side.files) {
        const auto [place, fresh] = known.try_emplace(file.path, std::uint32_t(looks.size()));
        if (fresh) {
          looks.push_back({});
        }
        looks[place->second][which] = &file;
        numbers.push_back(place->second);
      }
      return numbers;
    };
    const auto left = join(baseline, 0);
    const auto right = join(candidate, 1);

    struct File
    {
      std::uint32_t both = 0, ofBaseline = 0, ofCandidate = 0; ///< commands that read it, on both sides or on one alone
      const std::string* example = nullptr;
      std::array<const std::string*, 2> alone{}; ///< the first command that reads it on the side of the baseline alone,
                                                 ///< and on that of the candidate
      bool differs = false;
    };
    std::vector<File> files(looks.size());
    const auto name = [](const FilesRead::Command& command) {
      return std::string_view(command.output);
    };
    const auto alone =
      [&](const FilesRead::Command& command, const std::vector<std::uint32_t>& numbers, const bool isCandidate) {
      for (const auto file : command.files) {
        auto& one = files[numbers[file]];
        verdict.readByOneAlone += std::format(
          "{}|READS|{}|{}\n",
          isCandidate ? "CANDIDATE" : "BASELINE",
          command.output,
          (isCandidate ? candidate : baseline).files[file].path
        );
        // That this command is there on one side alone is told already. News is only a file that the other side never
        // reads.
        ++(
          looks[numbers[file]][isCandidate ? 0 : 1] != nullptr ? one.both
            : isCandidate                                      ? one.ofCandidate
                                                               : one.ofBaseline
        );
        one.example = one.example == nullptr ? &command.output : one.example;
        if (looks[numbers[file]][isCandidate ? 0 : 1] == nullptr && one.alone[isCandidate] == nullptr) {
          one.alone[isCandidate] = &command.output;
        }
      }
    };
    // What another command makes, and only one side's command reads: that command may be there on both sides.
    std::array ofSides{baseline.uses, candidate.uses};
    for (auto& uses : ofSides) {
      std::ranges::sort(uses);
      uses.erase(std::ranges::unique(uses).begin(), uses.end());
    }
    for (const bool isCandidate : {false, true}) {
      std::vector<std::pair<std::string, std::string>> alone;
      std::ranges::set_difference(ofSides[isCandidate], ofSides[!isCandidate], std::back_inserter(alone));
      for (const auto& [output, made] : alone) {
        verdict.readByOneAlone += std::format("{}|READS|{}|{}\n", isCandidate ? "CANDIDATE" : "BASELINE", output, made);
      }
    }
    for (std::size_t l = 0, r = 0; l < baseline.commands.size() || r < candidate.commands.size();) {
      if (
        r == candidate.commands.size() ||
        (l < baseline.commands.size() && name(baseline.commands[l]) < name(candidate.commands[r]))
      ) {
        alone(baseline.commands[l++], left, false);
      } else if (l == baseline.commands.size() || name(candidate.commands[r]) < name(baseline.commands[l])) {
        alone(candidate.commands[r++], right, true);
      } else {
        std::vector<std::uint32_t> one, other, common;
        for (const auto file : baseline.commands[l].files) {
          one.push_back(left[file]);
        }
        for (const auto file : candidate.commands[r].files) {
          other.push_back(right[file]);
        }
        std::ranges::sort(one);
        std::ranges::sort(other);
        const auto note =
          [&](
            const std::vector<std::uint32_t>& all, const std::vector<std::uint32_t>& without, const bool isCandidate
          ) {
          for (const auto file : all) {
            auto& place = files[file];
            if (std::ranges::binary_search(without, file)) {
              place.both += isCandidate;
            } else {
              ++(isCandidate ? place.ofCandidate : place.ofBaseline);
              if (place.alone[isCandidate] == nullptr) {
                place.alone[isCandidate] = &baseline.commands[l].output;
              }
            }
            place.example = place.example == nullptr ? &baseline.commands[l].output : place.example;
          }
        };
        note(one, other, false);
        note(other, one, true);
        ++l;
        ++r;
      }
    }

    std::uint32_t refused = 0;
    bool seen = false;
    // Another file of `src` can bring in others with it, or need them no more, and so can an option. Such a one is
    // told, and counts as the question's when its bytes are the same for both sides: what brought it in is compared
    // itself.
    const auto add = [&](
                       const Difference::Kind kind,
                       const bool isCandidate,
                       const std::string& text,
                       const std::uint32_t commands,
                       const std::string* example,
                       const bool asked
                     ) {
      verdict.differences.push_back({kind, isCandidate, text, commands, example == nullptr ? "" : *example, asked});
      refused += !asked;
      seen = seen || asked;
    };
    for (std::size_t at = 0; at < files.size(); ++at) {
      const auto& file = files[at];
      const auto* const one = looks[at][0];
      const auto* const other = looks[at][1];
      const auto& path = (one != nullptr ? one : other)->path;
      if (file.both + file.ofBaseline + file.ofCandidate == 0) {
        continue;
      }
      const bool named =
        (question.mode == Mode::Code && question.sources.contains(path)) || verdict.lists.contains(path);
      ++verdict.files.read;
      const auto bytes = [&] {
        const auto compare = [](const FilesRead::File& left, const FilesRead::File& right) {
          return !left.there && !right.there ? Bytes::NotThere
            : !right.there                   ? Bytes::Gone
            : !left.there                    ? Bytes::Fresh
            : left.SameBytes(right)          ? Bytes::Equal
                                             : Bytes::Differ;
        };
        if (one != nullptr && other != nullptr) {
          return compare(*one, *other);
        } else if (question.sources.contains(path)) { // one side alone reads it, and git has said what became of it
          return question.fresh.contains(path) ? Bytes::Fresh
            : question.gone.contains(path)     ? Bytes::Gone
                                               : Bytes::Differ;
        }
        // Outside of both folders there is one file for both sides. Did it come after the first side had begun, that
        // one had another or none, and it cannot be asked any more.
        if (std::filesystem::path(path).is_absolute() && ChangedAt(path) > std::min(baseline.begun, candidate.begun)) {
          return Bytes::Differ;
        }
        return one != nullptr ? compare(*one, DigestBuildInput(WholePath(path, ofCandidate)))
                              : compare(DigestBuildInput(WholePath(path, ofBaseline)), *other);
      }();
      if (bytes == Bytes::Equal) {
        ++verdict.files.equal;
        for (const bool isCandidate : {false, true}) {
          if (const auto commands = isCandidate ? file.ofCandidate : file.ofBaseline; commands != 0) {
            add(
              Difference::Kind::Reads,
              isCandidate,
              path,
              commands,
              file.alone[isCandidate],
              question.mode != Mode::Control
            );
          }
        }
      } else {
        files[at].differs = true;
        const auto commands = file.both + file.ofBaseline + file.ofCandidate;
        switch (bytes) {
        case Bytes::Gone:
          ++verdict.files.gone;
          break;
        case Bytes::Fresh:
          ++verdict.files.fresh;
          break;
        default:
          ++verdict.files.changed;
        }
        const std::string_view state = bytes == Bytes::Gone ? "gone: "
          : bytes == Bytes::Fresh                           ? "new: "
          : bytes == Bytes::Differ                          ? "changed: "
                                                            : "on neither side: ";
        add(
          Difference::Kind::File,
          bytes != Bytes::Gone,
          std::string(state) + path,
          commands,
          file.example,
          named && bytes != Bytes::NotThere
        );
      }
    }
    for (const auto& [side, numbers] : {std::pair{&baseline, &left}, std::pair{&candidate, &right}}) {
      for (const auto& command : side->commands) {
        if (std::ranges::any_of(command.files, [&](const std::uint32_t file) {
          return files[(*numbers)[file]].differs;
        })) {
          verdict.unlike.insert(command.output);
        }
      }
    }
    if (refused != 0) {
      verdict.refusals.push_back(
        std::format(
          "{} file{} that the program was made of differ{} and the question does not name {}",
          refused,
          refused == 1 ? "" : "s",
          refused == 1 ? "s" : "",
          refused == 1 ? "it" : "them"
        )
      );
    }
    if (question.mode == Mode::Code && !seen) {
      verdict.refusals.push_back("no changed file of `src` was read for this program: both sides are the same game");
    }
  }

} // namespace benchmark_report
