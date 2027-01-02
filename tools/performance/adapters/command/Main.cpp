// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "adapters/file/Recording.h"
#include "adapters/file/TypedFileRead.h"
#include "core/JsonFields.h"
#include "core/Selection.h"
#include "platform/OpenFile.h"
#include "platform/PlatformDefines.h"
#include "platform/Process.h"
#include "update/Utf8Path.h"

#if SCFA_PLATFORM_WINDOWS
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
  using scfa::performance::Selection;

  constexpr auto kUsage =
    "usage: scfa_performance_recording <recording-file> [options]\n"
    "  --session ID                      Match one game session\n"
    "  --replay-segment ID               Match one replay segment\n"
    "  --from-tick TICK --to-tick TICK   Select an inclusive tick range\n"
    "  --from-sequence ID --to-sequence ID\n"
    "                                    Select an inclusive sequence range\n"
    "  --menu                            Match samples with no game tick\n"
    "  --input-id ID                     Match an event in window or frame traces\n"
    "  --limit COUNT                     Emit up to COUNT samples (20 with filters, 0 with --peaks or no filters)\n"
    "  --frame-stages                    Recompute latency to the first queued frame\n"
    "  --peaks COUNT                     Report up to COUNT highs or lows per metric (1-10)\n"
    "  --camera-bin MAP_UNITS            Group sampled GPU work by camera distance\n";

  template <class Value>
  struct Option
  {
    std::string_view name;
    std::optional<Value> Selection::* member;
  };

  constexpr std::array kPositiveOptions = {
    Option<std::uint64_t>{"--session", &Selection::session},
    Option<std::uint64_t>{"--replay-segment", &Selection::segment},
    Option<std::uint64_t>{"--from-sequence", &Selection::fromSequence},
    Option<std::uint64_t>{"--to-sequence", &Selection::toSequence},
    Option<std::uint64_t>{"--input-id", &Selection::inputId}
  };
  constexpr std::array kTickOptions = {
    Option<std::int64_t>{"--from-tick", &Selection::fromTick},
    Option<std::int64_t>{"--to-tick", &Selection::toTick}
  };

  template <class Integer>
  Integer Parse(
    std::string_view value,
    const std::string_view name,
    const Integer minimum
  )
  {
    if (value.starts_with('+')) {
      value.remove_prefix(1);
      if (value.empty() || value[0] < '0' || value[0] > '9') {
        throw std::invalid_argument(std::string(name) + " needs an integer");
      }
    }
    auto parsed = scfa::performance::ParseInteger<Integer>(value);
    if (!parsed || *parsed < minimum) {
      throw std::invalid_argument(std::string(name) + " has an invalid integer value");
    }
    return *parsed;
  }

  struct Arguments
  {
    Selection selection;
    std::string path;
    bool help = false;
  };

  [[nodiscard]] Arguments ReadArguments(
    const std::vector<std::string>& words
  )
  {
    Arguments args;
    bool options = true;
    bool filtered = false;
    bool peaksSeen = false;
    bool cameraBinSeen = false;
    std::optional<std::uint64_t> limit;
    for (std::size_t i = 0; i < words.size(); ++i) {
      const std::string_view word = words[i];
      if (options && word == "--") {
        options = false;
        continue;
      }
      if (!options || !word.starts_with('-')) {
        if (!args.path.empty() || word.empty()) {
          throw std::invalid_argument("expected one recording path");
        }
        args.path = word;
        continue;
      }
      if (word == "--help" || word == "-h") {
        args.help = true;
        return args;
      }
      if (word == "--menu" || word == "--frame-stages") {
        args.selection.menu |= word == "--menu";
        args.selection.frameStages |= word == "--frame-stages";
        filtered |= args.selection.menu;
        continue;
      }
      const auto separator = word.find('=');
      const auto name = word.substr(0, separator);
      const auto takeValue = [&]() -> std::string_view {
        if (separator != std::string_view::npos) {
          return word.substr(separator + 1);
        }
        if (++i < words.size()) {
          return words[i];
        }
        throw std::invalid_argument(std::string(name) + " needs a value");
      };
      const auto requireUnseen = [&](const bool seen) {
        if (seen) {
          throw std::invalid_argument(std::string(name) + " may be given only once");
        }
      };

      const auto positive = std::ranges::find(kPositiveOptions, name, &Option<std::uint64_t>::name);
      const auto tick = std::ranges::find(kTickOptions, name, &Option<std::int64_t>::name);
      if (positive != kPositiveOptions.end()) {
        const auto value = takeValue();
        requireUnseen((args.selection.*(positive->member)).has_value());
        args.selection.*(positive->member) = Parse<std::uint64_t>(value, name, 1);
        filtered = true;
      } else if (tick != kTickOptions.end()) {
        const auto value = takeValue();
        requireUnseen((args.selection.*(tick->member)).has_value());
        args.selection.*(tick->member) = Parse<std::int64_t>(value, name, INT64_MIN);
        filtered = true;
      } else if (name == "--limit") {
        const auto value = takeValue();
        requireUnseen(limit.has_value());
        limit = Parse<std::uint64_t>(value, name, 0);
      } else if (name == "--peaks") {
        const auto value = takeValue();
        requireUnseen(peaksSeen);
        peaksSeen = true;
        args.selection.peakCount = Parse<std::uint64_t>(value, name, 1);
        if (args.selection.peakCount > scfa::performance::kMaxPeaksPerMetric) {
          throw std::invalid_argument("--peaks count must be between 1 and 10");
        }
      } else if (name == "--camera-bin") {
        const auto value = takeValue();
        requireUnseen(cameraBinSeen);
        cameraBinSeen = true;
        args.selection.cameraBinUnits = Parse<std::uint64_t>(value, name, 1);
      } else {
        throw std::invalid_argument("unknown option " + std::string(name));
      }
    }
    if (args.selection.cameraBinUnits != 0 && args.selection.peakCount == 0) {
      args.selection.peakCount = 3;
    }
    const auto& selected = args.selection;
    if (args.path.empty()) {
      throw std::invalid_argument("missing recording path");
    }
    if (selected.fromTick && selected.toTick && *selected.fromTick > *selected.toTick) {
      throw std::invalid_argument("start tick must be at or before the end");
    }
    if (selected.fromSequence && selected.toSequence && *selected.fromSequence > *selected.toSequence) {
      throw std::invalid_argument("start sequence must be at or before the end");
    }
    if (selected.menu && (selected.fromTick || selected.toTick)) {
      throw std::invalid_argument("--menu cannot be combined with a game tick range");
    }
    args.selection.limit = limit.value_or(filtered && args.selection.peakCount == 0 ? 20 : 0);
    return args;
  }
} // namespace

int main()
{
  try {
    const auto args = ReadArguments(platform::process::CurrentArgs());
    if (args.help) {
      std::cout << kUsage;
      return 0;
    }
    const auto recordingPath = moho::PathFromUtf8(args.path);
    // A recording may still be written while it is read; the shared opening denies
    // nobody else, on Windows as elsewhere.
    const std::shared_ptr<std::FILE> file(
      platform::OpenSharedFile(recordingPath, "rb"), scfa::performance::CloseTypedFile{}
    );
    if (!file) {
      throw std::runtime_error("cannot open " + args.path);
    }
#if SCFA_PLATFORM_WINDOWS
    if (_setmode(_fileno(stdout), _O_BINARY) == -1) {
      throw std::runtime_error("cannot set binary output for JSON Lines");
    }
#endif
    auto folder = recordingPath.parent_path();
    if (folder.empty()) {
      folder = std::filesystem::path(".");
    }
    scfa::performance::Inspect(file.get(), std::cout, args.selection, folder);
    std::cout.flush();
    if (!std::cout) {
      throw std::runtime_error("cannot write inspection output");
    }
  } catch (const std::invalid_argument& error) {
    std::cerr << kUsage << error.what() << '\n';
    return 2;
  } catch (const std::exception& error) {
    std::cerr << "Performance recording: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
