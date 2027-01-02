// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "SheetComparison.h"

#include "FilesRead.h"

#include <algorithm>
#include <format>
#include <iterator>
#include <ranges>
#include <tuple>

namespace benchmark_report
{
  namespace
  {

    using Words = std::vector<std::string>;

    /// What two lists differ in: the words of one side alone, with repeats, and whether the others stand in another
    /// order.
    struct ListDifference
    {
      Words baseline, candidate;
      bool order = false;

      [[nodiscard]] bool None() const
      {
        return baseline.empty() && candidate.empty() && !order;
      }
    };

    /// The words of a command, `-mllvm` and `-Xclang` as one with the word that they hand on: a second one of them is
    /// no other place of the first.
    Words WithOperands(
      const Words& all
    )
    {
      Words units;
      for (std::size_t at = 0; at < all.size(); ++at) {
        const bool hands = (all[at] == "-mllvm" || all[at] == "-Xclang") && at + 1 < all.size();
        units.push_back(hands ? all[at] + '\n' + all[at + 1] : all[at]);
        at += hands;
      }
      return units;
    }

    ListDifference CompareLists(
      const Words& baseline,
      const Words& candidate
    )
    {
      ListDifference difference;
      if (baseline == candidate) {
        return difference;
      }
      const auto ofOneAlone = [](Words all, Words other) {
        Words alone;
        std::ranges::sort(all);
        std::ranges::sort(other);
        std::ranges::set_difference(all, other, std::back_inserter(alone));
        return alone;
      };
      difference.baseline = ofOneAlone(baseline, candidate);
      difference.candidate = ofOneAlone(candidate, baseline);
      const auto common = [](const Words& all, Words alone) {
        Words rest;
        for (const auto& word : all) {
          if (const auto found = std::ranges::find(alone, word); found != alone.end()) {
            alone.erase(found);
          } else {
            rest.push_back(word);
          }
        }
        return rest;
      };
      const Words left = WithOperands(baseline);
      const Words right = WithOperands(candidate);
      const Words leftAlone = ofOneAlone(left, right);
      const Words rightAlone = ofOneAlone(right, left);
      // A word that both sides have, and one of them hands on: it is in no list of words, and is another command.
      const auto handedOnByOne = [](const Words& units, const Words& words) {
        return std::ranges::any_of(units, [&](const std::string& unit) {
          return !std::ranges::contains(words, unit.substr(unit.find('\n') + 1));
        });
      };
      difference.order = common(left, leftAlone) != common(right, rightAlone) ||
        handedOnByOne(leftAlone, difference.baseline) || handedOnByOne(rightAlone, difference.candidate);
      return difference;
    }

    /// The differences of one pair of lists. Some thousand commands have some hundred pairs, so each pair is judged
    /// once.
    struct PairJudged
    {
      std::vector<Difference> differences; ///< `commands` and `example` are filled in for each command
    };

  } // namespace

  SheetVerdict CompareSides(
    const SheetSide& baseline,
    const SheetSide& candidate,
    const Question& question
  )
  {
    SheetVerdict verdict;
    // A word that a row has before and after is no part of the question: `-O3` of `-O3` against `-O3 -fno-vectorize`.
    auto askedRows = question.rows;
    for (auto& row : askedRows) {
      std::erase_if(row.was, [&](const std::string& word) {
        const auto same = std::ranges::find(row.is, word);
        const bool stays = same != row.is.end();
        if (stays) {
          row.is.erase(same);
        }
        return stays;
      });
    }
    std::map<std::tuple<Difference::Kind, bool, std::string, bool, bool>, Difference> all;
    const auto count = [&](Difference one, const std::string& command, const bool beside) {
      one.beside = beside && !one.askedFor;
      auto& place = all.try_emplace({one.kind, one.candidate, one.text, one.askedFor, one.beside}, one).first->second;
      if (place.commands++ == 0) {
        place.example = command;
      }
    };

    // A file that only one state has makes a command of its own, and its object stands in the words of an archive or of
    // the link.
    std::set<std::string> ownObjects;
    // The lists of sources are a part of the game: a change of them can take a file out that stays as it is.
    const bool listsChanged = std::ranges::any_of(question.sources, [](const std::string& file) {
      return file.ends_with("sources.cmake");
    });
    const auto alone = [&](const ProgramCommands::Command& command, const bool ofCandidate) {
      const bool asked = question.mode == Mode::Code &&
        (question.sources.contains(command.source) || (listsChanged && command.source.starts_with("<checkout>/src/")));
      if (asked) {
        ownObjects.insert(command.output);
      }
      count(
        {Difference::Kind::Command,
         ofCandidate,
         command.source.empty() ? command.output : command.source,
         0,
         {},
         asked},
        command.output,
        command.beside
      );
    };
    const auto& left = baseline.commands.commands;
    const auto& right = candidate.commands.commands;
    std::vector<std::pair<const ProgramCommands::Command*, const ProgramCommands::Command*>> both;
    for (std::size_t l = 0, r = 0; l < left.size() || r < right.size();) {
      if (r == right.size() || (l < left.size() && left[l].output < right[r].output)) {
        alone(left[l++], false);
      } else if (l == left.size() || right[r].output < left[l].output) {
        alone(right[r++], true);
      } else {
        both.emplace_back(&left[l++], &right[r++]);
      }
    }

    // The rows that a command's own words show as exchanged, whole: all that the row said is gone and all that it says
    // has come. Whether a row reached every command that it is for, the build itself judges:
    // cmake/options/check-settings.cmake. Two rows can have one word, so it cannot be seen here.
    const auto withoutText = [](const std::string& word) {
      return word.substr(0, word.find(Holds));
    }; // of a file that the configure wrote
    const auto exchanged = [&](const ListDifference& asked) {
      std::vector<const Row*> rows;
      for (const auto& row : askedRows) {
        const auto all = [&](const Words& words, const Words& in) {
          return std::ranges::all_of(words, [&](const std::string& word) {
            return std::ranges::contains(in, word, withoutText);
          });
        };
        if (all(row.was, asked.baseline) && all(row.is, asked.candidate)) {
          rows.push_back(&row);
        }
      }
      return rows;
    };
    const auto isOwnObject = [&](std::string word) {
      if (word.starts_with("<build>/")) {
        word.erase(0, std::string_view("<build>/").size());
      }
      return ownObjects.contains(word);
    };
    // A list that the configure has written for a step, the objects of an archive say, may differ in the files that
    // only one state has, and in nothing else.
    const auto withoutOwn = [&](std::string_view text) {
      std::string rest;
      text.remove_prefix(text.find(Holds) + Holds.size());
      text.remove_suffix(1); // the }
      for (const auto part : std::views::split(text, ' ')) {
        const std::string_view word(part.begin(), part.end());
        if (!isOwnObject(OutputName(word)) && !question.sources.contains(std::string(word))) {
          rest += std::string(word) + " ";
        }
      }
      return rest;
    };
    const auto isListWithOwn = [&](const std::string& word, const Words& ofOther) {
      return question.mode == Mode::Code && word.contains(Holds) &&
        std::ranges::any_of(ofOther, [&](const std::string& other) {
        return other.contains(Holds) && withoutText(other) == withoutText(word) &&
          withoutOwn(other) == withoutOwn(word);
      });
    };
    std::map<std::pair<std::uint32_t, std::uint32_t>, PairJudged> pairs;
    for (const auto& [l, r] : both) {
      const auto [place, fresh] = pairs.try_emplace({l->list, r->list});
      auto& judged = place->second;
      if (fresh) {
        const auto asked = CompareLists(baseline.commands.lists[l->list], candidate.commands.lists[r->list]);
        const auto got = CompareLists(baseline.answers[l->list], candidate.answers[r->list]);
        bool allAsked = !asked.None() && !asked.order;
        const auto rows = exchanged(asked);
        for (const bool ofCandidate : {false, true}) {
          for (const auto& word : ofCandidate ? asked.candidate : asked.baseline) {
            const bool list = isListWithOwn(word, ofCandidate ? asked.baseline : asked.candidate);
            if (list) { // its bytes are judged with it
              const std::string file = withoutText(word);
              verdict.lists.insert(OutputName(file.substr(file.find("<build>/"))));
            }
            const bool may = isOwnObject(word) || list || std::ranges::any_of(rows, [&](const Row* const row) {
              return std::ranges::contains(ofCandidate ? row->is : row->was, withoutText(word));
            });
            allAsked = allAsked && may;
            judged.differences.push_back({Difference::Kind::Word, ofCandidate, word, 0, {}, may});
          }
        }
        if (asked.order) {
          judged.differences.push_back({Difference::Kind::Order, false, "what the build asks for", 0, {}, false});
        }
        // What the compiler makes of it is the row's alone only where nothing but the row differs in the command.
        const bool ofRows = question.mode == Mode::Options && allAsked;
        for (const bool ofCandidate : {false, true}) {
          for (const auto& word : ofCandidate ? got.candidate : got.baseline) {
            judged.differences.push_back({Difference::Kind::Answer, ofCandidate, word, 0, {}, ofRows});
          }
        }
        if (got.order) {
          judged.differences.push_back({Difference::Kind::Order, false, "what compiler or linker get", 0, {}, ofRows});
        }
      }
      ++verdict.commands;
      if (judged.differences.empty() && l->source == r->source) {
        ++verdict.equal;
      } else {
        verdict.unlike.insert(l->output);
      }
      std::set<std::tuple<Difference::Kind, bool, std::string>>
        once; // a word that stands twice in one command counts one command
      for (const auto& one : judged.differences) {
        if (once.emplace(one.kind, one.candidate, one.text).second) {
          count(one, l->output, l->beside && r->beside);
        }
      }
      if (l->source != r->source) {
        count({Difference::Kind::Command, true, r->source, 0, {}, false}, l->output, l->beside && r->beside);
      }
      verdict.beside += l->beside && r->beside;
    }

    for (auto& [key, one] : all) {
      verdict.differences.push_back(std::move(one));
    }
    std::ranges::stable_sort(verdict.differences, [](const Difference& a, const Difference& b) {
      return std::tuple(a.askedFor || a.beside, a.beside, b.commands) <
        std::tuple(b.askedFor || b.beside, b.beside, a.commands);
    });
    const auto unasked = std::ranges::count_if(verdict.differences, [](const Difference& one) {
      return !one.askedFor && !one.beside;
    });
    if (unasked != 0) {
      verdict.refusals.push_back(
        std::format("{} difference{} that the question does not name", unasked, unasked == 1 ? "" : "s")
      );
    }
    if (question.mode == Mode::Options) {
      for (const auto& row : askedRows) {
        const auto seen = [&](const Words& words, const bool ofCandidate) {
          return std::ranges::all_of(words, [&](const std::string& word) {
            return std::ranges::any_of(verdict.differences, [&](const Difference& one) {
              return one.askedFor && one.kind == Difference::Kind::Word && one.candidate == ofCandidate &&
                withoutText(one.text) == word;
            });
          });
        };
        if (!seen(row.was, false) || !seen(row.is, true)) {
          verdict.refusals.push_back(
            std::format("the row {} was asked for, and no command shows it exchanged", row.name)
          );
        }
      }
      if (std::ranges::none_of(verdict.differences, [](const Difference& one) {
        return one.kind == Difference::Kind::Answer;
      })) {
        verdict.refusals.push_back("no compiler and no linker gets anything else: the option does not take hold");
      }
    } else if (question.mode == Mode::Code && question.sources.empty()) {
      verdict.refusals.push_back("no file of `src` differs between both states");
    }
    return verdict;
  }

  SheetAdmission JudgeSheetAdmission(
    const SheetVerdict& verdict,
    const Mode mode,
    const std::string& finished
  )
  {
    if (!verdict.refusals.empty()) {
      return SheetAdmission::Refused;
    }
    const bool differs = std::ranges::any_of(verdict.differences, [&](const Difference& one) {
      return one.kind == Difference::Kind::Result && one.text == finished;
    });
    return finished.empty() || differs || mode == Mode::Control ? SheetAdmission::Admitted
                                                                : SheetAdmission::IdenticalProducts;
  }

  std::string DescribeSheetAdmission(
    const SheetVerdict& verdict,
    const SheetAdmission admission
  )
  {
    if (admission == SheetAdmission::Admitted) {
      return "MAY START  every difference was asked for\n";
    }
    if (admission == SheetAdmission::IdenticalProducts) {
      return "NO START   both programs are the same byte by byte, so neither can be faster\n";
    }
    std::string stops;
    for (const auto& refusal : verdict.refusals) {
      stops += "STOP       " + refusal + "\n";
    }
    return stops;
  }

} // namespace benchmark_report
