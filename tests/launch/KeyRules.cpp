// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1187
//
// Whatever the engine itself puts on a key works on a small keyboard, too: the commands of the map editor and the keys
// that our Lua adds to a game. FAF's key maps have a test of their own, tests/lua/LuaSmallKeyboardTests.cpp.
// https://github.com/Draiget/scfa-re/blob/master/docs/playing/KEYBOARD.md
#include "Rules.h"

#include <algorithm>
#include <map>
#include <set>

using namespace rules;

namespace
{
  constexpr const char* kEditor = "src/editor/EdApp.cpp";
  constexpr const char* kPage = "docs/playing/KEYBOARD.md";
  constexpr const char* kKeymap = "src/editor/ui/EdKeymap.cpp";
  constexpr const char* kFaf = "tests/lua/faf-keymap/";

  std::string_view TakeModifier(std::string_view& chord)
  {
    const auto end = chord.find_first_of("+-");
    const auto modifier = chord.substr(0, end);
    if (end == std::string_view::npos || (modifier != "Ctrl" && modifier != "Shift" && modifier != "Alt")) {
      return {};
    }
    chord.remove_prefix(end + 1);
    return modifier;
  }

  /**
   * Whether a keyboard of 60 % has the last key of `chord` ("Ctrl+Shift+S", "Ctrl-T").
   */
  bool IsPresent(
    const std::string& chord
  )
  {
    std::string_view key = chord;
    while (!TakeModifier(key).empty()) {}
    constexpr std::string_view punctuation = "-=[]\\;',./";
    constexpr std::string_view named[]{
      "Backspace", "Tab", "Enter", "Space", "Esc", "Escape", "Minus", "Equals", "LeftBracket",
      "RightBracket", "Backslash", "Semicolon", "Quote", "Comma", "Period", "Slash"
    };
    return (key.size() == 1 && ((key[0] >= 'A' && key[0] <= 'Z') || AsciiDigit(key[0]) ||
                                punctuation.contains(key[0]))) ||
      std::ranges::contains(named, key);
  }

  /**
   * `chord` with its modifiers in one order and joined by one sign: "Shift-Ctrl-A" and "Ctrl+Shift+A" are the same.
   */
  std::string Canonical(
    const std::string& chord
  )
  {
    std::string_view key = chord;
    std::set<std::string_view> with;
    for (auto modifier = TakeModifier(key); !modifier.empty(); modifier = TakeModifier(key)) {
      with.insert(modifier);
    }
    std::string text;
    for (const auto name : with) {
      text.append(name).push_back('+');
    }
    return text.append(key);
  }

  std::vector<std::string> Chords(
    const std::string& keys
  )
  {
    std::vector<std::string> chords;
    for (std::size_t begin = 0; begin < keys.size();) {
      const std::size_t end = std::min(keys.find(", ", begin), keys.size());
      chords.push_back(keys.substr(begin, end - begin));
      begin = end + 2;
    }
    return chords;
  }

  struct EditorKey
  {
    std::string name;
    std::string keys;
    int line;
  };

  std::vector<EditorKey> EditorKeys(const std::string& text)
  {
    const CppFile cpp = ReadCpp(kEditor, text, CppDetail::Tokens);
    const auto& tokens = cpp.tokens;
    std::vector<EditorKey> keys;
    for (std::size_t at = 0; at + 8 < tokens.size(); ++at) {
      if (tokens[at].text != "add" || tokens[at + 1].text != "(") {
        continue;
      }
      const auto literal = [&](std::size_t offset) {
        const auto token = tokens[at + offset].text;
        return token.size() >= 2 && token.front() == '"' && token.back() == '"';
      };
      if (!literal(2) || !literal(4) || !literal(6) || !literal(8) ||
          tokens[at + 3].text != "," || tokens[at + 5].text != "," || tokens[at + 7].text != ",") {
        continue;
      }
      const auto strip = [](const std::string_view quoted) {
        return std::string(quoted.substr(1, quoted.size() - 2));
      };
      keys.push_back({strip(tokens[at + 2].text), strip(tokens[at + 8].text), tokens[at].line});
    }
    return keys;
  }

  bool IsLuaString(std::string_view token)
  {
    return token.size() >= 2 && (token.front() == '\'' || token.front() == '"') && token.back() == token.front();
  }

  // The tokens needed to read literals from Lua key maps. Comments and long strings are single lexical units.
  std::vector<Name> LuaKeyTokens(std::string_view text)
  {
    std::vector<Name> tokens;
    int line = 1;
    const auto longTextEnd = [&](const std::size_t start) -> std::size_t {
      if (start == text.size() || text[start] != '[') {
        return start;
      }
      const auto rest = text.substr(start + 1);
      const auto open = rest.find_first_not_of('=');
      if (open == std::string_view::npos || rest[open] != '[') {
        return start;
      }
      const std::string close = "]" + std::string(open, '=') + "]";
      const auto end = rest.find(close, open + 1);
      return end == std::string_view::npos ? text.size() : start + 1 + end + close.size();
    };
    for (std::size_t at = 0; at < text.size();) {
      const auto begin = at;
      const auto rest = text.substr(at);
      const char first = text[at++];
      bool keep = !std::string_view(" \t\r\n\v\f").contains(first);
      if (rest.starts_with("--")) {
        at = longTextEnd(begin + 2);
        if (at == begin + 2) {
          at = std::min(text.find('\n', at), text.size());
        }
        keep = false;
      } else if (first == '\'' || first == '"') {
        while (at < text.size() && text[at] != first && text[at] != '\n') {
          at += text[at] == '\\' && at + 1 < text.size() ? 2 : 1;
        }
        if (at < text.size() && text[at] == first) {
          ++at;
        }
      } else if (first == '[') {
        at = std::max(at, longTextEnd(begin));
      } else if (IdentifierPart(first)) {
        while (at < text.size() && IdentifierPart(text[at])) {
          ++at;
        }
      }
      const auto spelling = text.substr(begin, at - begin);
      if (keep) {
        tokens.push_back({spelling, line});
      }
      line += static_cast<int>(std::ranges::count(spelling, '\n'));
    }
    return tokens;
  }

  std::string Literal(std::string_view token)
  {
    return std::string(token.substr(1, token.size() - 2));
  }

  std::vector<std::pair<int, std::string>> EngineKeys(const std::string& text)
  {
    if (!text.contains("IN_AddKeyMapTable")) {
      return {};
    }
    const auto tokens = LuaKeyTokens(text);
    std::map<std::string, std::string> values;
    for (std::size_t at = 0; at + 2 < tokens.size(); ++at) {
      if (tokens[at + 1].text == "=" && IsLuaString(tokens[at + 2].text)) {
        std::string name(tokens[at].text);
        for (std::size_t first = at; first >= 2 && tokens[first - 1].text == "."; first -= 2) {
          name = std::string(tokens[first - 2].text) + "." + name;
        }
        values.emplace(std::move(name), Literal(tokens[at + 2].text));
      }
    }
    std::vector<std::pair<int, std::string>> keys;
    for (std::size_t at = 0; at + 2 < tokens.size(); ++at) {
      if (tokens[at].text != "IN_AddKeyMapTable" || tokens[at + 1].text != "(" || tokens[at + 2].text != "{") {
        continue;
      }
      int depth = 1;
      for (std::size_t next = at + 3; next < tokens.size() && depth != 0; ++next) {
        const auto token = tokens[next].text;
        if (depth == 1 && token == "[" && next + 1 < tokens.size()) {
          const auto line = tokens[next].line;
          std::string name;
          for (++next; next < tokens.size() && tokens[next].text != "]"; ++next) {
            name.append(tokens[next].text);
          }
          const auto found = values.find(name);
          keys.emplace_back(
            line, IsLuaString(name) ? Literal(name) :
              found == values.end() ? "no text `" + name + " = '...'`" : found->second
          );
        } else {
          depth += (token == "{") - (token == "}");
        }
      }
    }
    return keys;
  }

  Breaches KeysThatASmallKeyboardLacks(
    const Texts& texts
  )
  {
    Breaches breaches;
    const auto missing =
      [&](const std::string& file, const int line, const std::string& name, const std::string& keys) {
      breaches.push_back(
        {file,
         line,
         name + " has its default key only where a small keyboard has none: " + keys,
         "a laptop or a small keyboard has no function row, arrows, Home block or number pad, so nobody there can use "
         "it",
         "Add a second key that every keyboard has; docs/rules/every-default-key-is-on-a-small-keyboard.md"}
      );
    };
    for (const auto& [file, text] : texts) {
      if (file != kEditor) {
        for (const auto& [line, key] : EngineKeys(text)) {
          if (!IsPresent(key)) {
            missing(file, line, "a key of the engine's own", key);
          }
        }
        continue;
      }
      std::map<std::string, std::string> taken;
      for (const auto& [name, keys, line] : EditorKeys(text)) {
        const std::vector<std::string> chords = Chords(keys);
        if (!chords.empty() && std::ranges::none_of(chords, IsPresent)) {
          missing(file, line, name, keys);
        }
        for (const std::string& chord : chords) {
          const auto [other, isNew] = taken.emplace(Canonical(chord), name);
          // Q and E turn what is held, or else the view.
          if (!isNew && !(name.starts_with("view.turn") && other->second.starts_with("object.turn"))) {
            breaches.push_back(
              {file,
               line,
               name + " and " + other->second + " share the default key " + chord,
               "only the first of them runs",
               "Choose a free key for one of them"}
            );
          }
        }
      }
    }
    return breaches;
  }

  /**
   * The page's table of the editor and the editor's commands name the same keys, in both directions.
   */
  Breaches KeysThatThePageHasOtherwise(
    const Texts& texts
  )
  {
    using Pair = std::pair<std::string, std::string>; // the key that a small keyboard lacks, and the one that it has
    std::map<Pair, std::string> code;
    for (const auto& entry : EditorKeys(texts.at(kEditor))) {
      const std::vector<std::string> chords = Chords(entry.keys);
      const auto here = std::ranges::find_if(chords, IsPresent);
      for (const std::string& chord : chords) {
        if (here != chords.end() && !IsPresent(chord)) {
          code.emplace(Pair{chord, *here}, entry.name);
        }
      }
    }

    std::map<Pair, int> page;
    bool inEditor = false;
    for (const auto& [line, written] : Lines(texts.at(kPage))) {
      if (written.starts_with("## ")) {
        inEditor = written == "## The editor";
      }
      if (!inEditor || !written.starts_with("| ") || !written.ends_with(" |")) {
        continue;
      }
      const std::size_t first = written.find('|', 1);
      const std::size_t second = written.find('|', first + 1);
      if (first == std::string::npos || second == std::string::npos ||
          written.find('|', second + 1) != written.size() - 1) {
        continue;
      }
      const auto keys = [&](std::size_t start, std::size_t end) {
        std::string plain = written.substr(start + 1, end - start - 1);
        std::erase(plain, '`');
        const auto left = plain.find_first_not_of(' ');
        return left == std::string::npos ? std::vector<std::string>{} :
          Chords(plain.substr(left, plain.find_last_not_of(' ') - left + 1));
      };
      const auto one = keys(first, second);
      const auto two = keys(second, written.size() - 1);
      for (std::size_t i = 0; i < std::min(one.size(), two.size()); ++i) {
        if (one[i] != "First key") {
          page.emplace(Pair{one[i], two[i]}, line);
        }
      }
    }

    Breaches breaches;
    const auto say = [&](const int line, const std::string& what) {
      breaches.push_back(
        {kPage,
         line,
         what,
         "players look their keys up on this page",
         "Change the page and src/editor/EdApp.cpp together "
         "(docs/rules/every-default-key-is-on-a-small-keyboard.md)"}
      );
    };
    for (const auto& [keys, name] : code) {
      if (!page.contains(keys)) {
        say(1, "the page does not say that " + name + " is on " + keys.first + " and " + keys.second);
      }
    }
    for (const auto& [keys, line] : page) {
      if (!code.contains(keys)) {
        say(line, "no command of the editor is on " + keys.first + " and " + keys.second);
      }
    }
    return breaches;
  }

  /**
   * What runs over a play (RunsOverGame) takes no chord that the game has: FAF's key maps, and Enter for the chat.
   */
  Breaches EditorKeysThatTheGameHas(
    const Texts& texts
  )
  {
    std::set<std::string> game;
    for (const auto& [file, text] : texts) {
      if (file.starts_with(kFaf) && file.ends_with("KeyMap.lua")) {
        const auto tokens = LuaKeyTokens(text);
        for (std::size_t at = 0; at + 4 < tokens.size(); ++at) {
          if (tokens[at].text == "[" && IsLuaString(tokens[at + 1].text) && tokens[at + 2].text == "]" &&
              tokens[at + 3].text == "=" && IsLuaString(tokens[at + 4].text)) {
            game.insert(Canonical(Literal(tokens[at + 1].text)));
          }
        }
      }
    }
    Breaches breaches;
    const auto say = [&](const int line, const std::string& what, const std::string& cure) {
      breaches.push_back({kEditor, line, what, "while a play has the keyboard, the game would lose that key", cure});
    };
    const auto cpp = ReadCpp(kKeymap, texts.at(kKeymap), CppDetail::Tokens);
    const auto& tokens = cpp.tokens;
    std::set<std::string_view> over;
    for (std::size_t at = 0; at + 2 < tokens.size(); ++at) {
      if (tokens[at].text != "bool" || tokens[at + 1].text != "RunsOverGame" || tokens[at + 2].text != "(") {
        continue;
      }
      while (at < tokens.size() && tokens[at].text != "{" && tokens[at].text != ";") {
        ++at;
      }
      if (at == tokens.size() || tokens[at].text != "{") {
        continue;
      }
      int depth = 0;
      for (; at < tokens.size(); ++at) {
        const auto token = tokens[at].text;
        depth += (token == "{") - (token == "}");
        if (depth == 0) {
          break;
        }
        if (at + 3 < tokens.size() && token == "commandId" && tokens[at + 1].text == "=" &&
            tokens[at + 2].text == "=" && tokens[at + 3].text.starts_with('"') &&
            tokens[at + 3].text.ends_with('"')) {
          const auto quoted = tokens[at + 3].text;
          over.insert(quoted.substr(1, quoted.size() - 2));
        }
      }
    }
    int count = 0;
    for (const auto& [name, keys, line] : EditorKeys(texts.at(kEditor))) {
      if (!over.contains(name)) {
        continue;
      }
      ++count;
      for (const std::string& chord : Chords(keys)) {
        const bool functionKey = chord.size() > 1 && chord.front() == 'F' &&
          std::ranges::all_of(std::string_view(chord).substr(1), AsciiDigit);
        if (!functionKey && (game.contains(Canonical(chord)) || chord.ends_with("Enter"))) {
          say(line, name + " takes " + chord + " from the game", "Choose a free one");
        }
      }
    }
    if (count == 0 || game.empty()) {
      say(1, "no command that runs over a play is found, or no key of the game", "Correct the rule");
    }
    return breaches;
  }

  const Texts& Sources()
  {
    static const Texts texts = [] {
      Texts all;
      const auto any = [](const std::string&) { return true; };
      const auto lua = [](const std::string& file) { return file.ends_with(".lua"); };
      ReadWhere(all, kEditor, any);
      ReadWhere(all, kPage, any);
      ReadWhere(all, kKeymap, any);
      ReadWhere(all, "tests/lua/faf-keymap", lua);
      ReadWhere(all, "data/scfa", lua);
      return all;
    }();
    return texts;
  }

  TEST(
    KeyRules,
    EveryDefaultKeyIsOnASmallKeyboard
  )
  {
    const Breaches breaches = KeysThatASmallKeyboardLacks(Sources());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    KeyRules,
    EveryDefaultKeyIsOnASmallKeyboard_FindsEachMistake
  )
  {
    const std::string lua = "data/scfa/modules/lua/ui/game/replay_timeline.lua";
    const std::string lacks = "only where a small keyboard has none";
    // The rule sees the commands at all: the editor has dozens of them.
    const std::string& editor = Sources().at(kEditor);
    EXPECT_TRUE(editor.contains("\"F5, Alt+Shift+G\""));
    for (const auto& [right, wrong] : std::map<std::string, std::string>{
           {"\"F5, Alt+Shift+G\"", "\"F5\""},
           {"\"Delete, Ctrl+Backspace\"", "\"Delete, Insert\""},
           {"\"Home, Shift+F\"", "\"Home, NumPlus\""}
         }) {
      std::string text = editor;
      const std::size_t at = text.find(right);
      ASSERT_NE(at, std::string::npos) << right;
      text.replace(at, right.size(), wrong);
      ExpectFound(KeysThatASmallKeyboardLacks, {{kEditor, text}}, kEditor, lacks);
    }
    ExpectFound(
      KeysThatASmallKeyboardLacks,
      {{kEditor, R"(add("a", "A", "X", "Ctrl+Shift+Q", f); add("b", "B", "X", "Shift+Ctrl+Q", f);)"}},
      kEditor,
      "share the default key"
    );
    std::string bar = Sources().at(lua);
    const std::string key = "K.ToggleKey = 'Ctrl-T'";
    ASSERT_NE(bar.find(key), std::string::npos);
    bar.replace(bar.find(key), key.size(), "K.ToggleKey = 'Ctrl-F2'");
    ExpectFound(KeysThatASmallKeyboardLacks, {{lua, bar}}, lua, lacks);
    ExpectFound(KeysThatASmallKeyboardLacks, {{lua, "IN_AddKeyMapTable({['NumStar'] = {}})"}}, lua, lacks);
    ExpectFound(KeysThatASmallKeyboardLacks, {{lua, "IN_AddKeyMapTable({[NewKey] = {}})"}}, lua, lacks);
    ExpectFound(KeysThatASmallKeyboardLacks, {{lua, "IN_AddKeyMapTable({['A'] = {}, ['F2'] = {}})"}}, lua, lacks);
    ExpectFound(
      KeysThatASmallKeyboardLacks, {{kEditor, R"(add /* default */ ("a", "A", "X", "F2", f);)"}}, kEditor, lacks
    );
  }

  TEST(
    KeyRules,
    TheEditorTakesNoKeyFromTheGame
  )
  {
    const Breaches breaches = EditorKeysThatTheGameHas(Sources());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    KeyRules,
    TheEditorTakesNoKeyFromTheGame_FindsEachMistake
  )
  {
    const auto finds =
      [](const char* const file, const std::string& right, const std::string& wrong, const char* what) {
      Texts texts = Sources();
      std::string& text = texts[file];
      const std::size_t at = text.find(right);
      ASSERT_NE(at, std::string::npos) << right;
      text.replace(at, right.size(), wrong);
      ExpectFound(EditorKeysThatTheGameHas, texts, kEditor, what);
    };
    finds(kEditor, "\"F5, Alt+Shift+G\"", "\"F5, Ctrl+Enter\"", "play.toggle takes Ctrl+Enter from the game");
    finds(kEditor, "\"F6, Alt+Shift+V\"", "\"F6, Alt+Shift+W\"", "play.editorview takes Alt+Shift+W from the game");
    finds(kKeymap, "bool RunsOverGame(", "bool RunsOver(", "no command that runs over a play is found");
    const auto spaced = Planted(Sources(), kKeymap, "commandId == \"play.toggle\"", "commandId  ==\n    \"play.toggle\"");
    ExpectFound(
      EditorKeysThatTheGameHas,
      Planted(spaced, kEditor, "\"F5, Alt+Shift+G\"", "\"F5, Ctrl+Enter\""),
      kEditor,
      "play.toggle takes Ctrl+Enter from the game"
    );
  }

  TEST(
    KeyRules,
    ThePageHasTheEditorsKeys
  )
  {
    const Breaches breaches = KeysThatThePageHasOtherwise(Sources());
    EXPECT_TRUE(breaches.empty()) << Tell(breaches);
  }

  TEST(
    KeyRules,
    ThePageHasTheEditorsKeys_FindsEachMistake
  )
  {
    const auto finds =
      [](const char* const file, const std::string& right, const std::string& wrong, const char* what) {
      Texts texts = Sources();
      std::string& text = texts[file];
      const std::size_t at = text.find(right);
      ASSERT_NE(at, std::string::npos) << right;
      text.replace(at, right.size(), wrong);
      ExpectFound(KeysThatThePageHasOtherwise, texts, kPage, what);
    };
    finds(kEditor, "\"F5, Alt+Shift+G\"", "\"F5, Ctrl+P\"", "does not say that play.toggle is on F5 and Ctrl+P");
    finds(kEditor, "\"F5, Alt+Shift+G\"", "\"Alt+Shift+G\"", "no command of the editor is on F5 and Alt+Shift+G");
    finds(kPage, "| F5 | Alt+Shift+G |", "| F5 | Ctrl+E |", "no command of the editor is on F5 and Ctrl+E");
    finds(kPage, "\n| Help | F1 | Shift+`/` |", "", "does not say that help.open is on F1 and Shift+/");
    finds(kPage, "\n## The editor\n", "\n## Something else\n", "does not say that");
  }
} // namespace
