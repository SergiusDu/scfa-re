// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Refuses the forms that ask for memory with `nothrow` and a bare `std::bad_alloc` throw.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#checks
#include "nothrow-new-check.h"

namespace scfa::gates::nothrow_new
{
  namespace
  {
    // The word at the start of <text> after its spaces, and <text> past it; "" when there is none.
    std::string_view NextWord(std::string_view& text)
    {
      text = source::LeftTrimmed(text);
      const std::string_view word = source::TakeIdentifier(text);
      if (!word.empty()) {
        text.remove_prefix(word.size());
      }
      return word;
    }

    // Moves <text> past its first word, or past one character when it starts with no word.
    void PastWordOrChar(std::string_view& text)
    {
      std::string_view rest = text;
      if (NextWord(rest).empty()) {
        if (!text.empty()) {
          text.remove_prefix(1);
        }
      } else {
        text = rest;
      }
    }

    // Whether <code> throws `bad_alloc` bare, or makes an exception pointer of one that it names later on the line.
    bool ThrowsBadAlloc(const std::string_view code)
    {
      std::string_view rest = code;
      while (!rest.empty()) {
        std::string_view after = rest;
        const std::string_view word = NextWord(after);
        if (word == "make_exception_ptr") {
          std::string_view later = after;
          while (!later.empty()) {
            std::string_view past = later;
            const std::string_view later_word = NextWord(past);
            if (later_word == "bad_alloc") {
              return true;
            }
            if (later_word.empty()) {
              later = past;
              if (!later.empty()) {
                later.remove_prefix(1);
              }
            } else {
              later = past;
            }
          }
          return false;
        }
        if (word != "throw" || after.empty() || (after.front() != ' ' && after.front() != '\t')) {
          PastWordOrChar(rest);
          continue;
        }
        std::string_view cursor = source::LeftTrimmed(after);
        if (cursor.starts_with("::")) {
          cursor = source::LeftTrimmed(cursor.substr(2));
        }
        std::string_view past_std = cursor;
        if (NextWord(past_std) == "std") {
          past_std = source::LeftTrimmed(past_std);
          if (!past_std.starts_with("::")) {
            rest = after;
            continue;
          }
          cursor = source::LeftTrimmed(past_std.substr(2));
        }
        if (NextWord(cursor) == "bad_alloc") {
          return true;
        }
        rest = after;
      }
      return false;
    }

    // Whether <code> names `nothrow` or `nothrow_t` as a word of its own.
    bool NamesNothrow(const std::string_view code)
    {
      std::string_view rest = code;
      while (!rest.empty()) {
        std::string_view after = rest;
        const std::string_view word = NextWord(after);
        if (word == "nothrow" || word == "nothrow_t") {
          return true;
        }
        if (word.empty()) {
          rest = after;
          if (!rest.empty()) {
            rest.remove_prefix(1);
          }
        } else {
          rest = after;
        }
      }
      return false;
    }

    std::optional<std::string> Refuses(
      std::string_view line
    )
    {
      const std::string_view code = line.substr(0, line.find("//"));
      if (code.contains("bad_alloc") && ThrowsBadAlloc(code)) {
        return "refuses memory past the rule of src/scfa/core/memory/MemoryRefusal.h, so a handler can go on without "
               "it; write scfa::MemoryRefused::Throw(bytes)";
      }
      if (!code.contains("nothrow") || !NamesNothrow(code)) { // is_nothrow_... is one word
        return std::nullopt;
      }
      return "takes a null pointer for memory that the system refused; write plain new, NewObjectRef "
             "(src/scfa/core/reflection/NewObjectRef.h) or AskForRefusable (src/scfa/core/memory/MemoryRefusal.h)";
    }
  } // namespace

  const source::LineRule& Rule()
  {
    static const source::LineRule rule{
      .folders = {"src"},
      .covers =
        [](std::string_view path) {
      return path.starts_with("src/") && path != "src/scfa/core/utils/Global.cpp" &&
        source::EndsWithOneOf(path, {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl"});
    },
      .refuses = Refuses,
      .planted = "auto* const loader = new (std::nothrow) Loader();",
    };
    return rule;
  }
} // namespace scfa::gates::nothrow_new
