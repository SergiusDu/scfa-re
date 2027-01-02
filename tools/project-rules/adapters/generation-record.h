// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Binary fields of the cached facts and verdict.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#how-a-check-reads
#pragma once

#include "generation-format.h"
#include <tuple>
#include <type_traits>

namespace architecture_check
{
  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowCondition>
  {
    auto& [words, expression] = value;
    return std::tie(words, expression);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowExpressionUse>
  {
    auto& [field, line, whole, expression] = value;
    return std::tie(field, line, whole, expression);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, ForkGuide>
  {
    auto& [line, rows] = value;
    return std::tie(line, rows);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowScalar>
  {
    auto& [text, line, sourceLine, quote] = value;
    return std::tie(text, line, sourceLine, quote);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowList>
  {
    auto& [contents, line] = value;
    return std::tie(contents, line);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowMap>
  {
    auto& [contents, line] = value;
    return std::tie(contents, line);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowTrigger>
  {
    auto& [event, paths, pathsIgnore, defaults, settings, workflows] = value;
    return std::tie(event, paths, pathsIgnore, defaults, settings, workflows);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowComment>
  {
    auto& [text, line, standalone] = value;
    return std::tie(text, line, standalone);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowPermissions>
  {
    auto& [line, all, scopes] = value;
    return std::tie(line, all, scopes);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowRunner>
  {
    auto& [line, group, labels] = value;
    return std::tie(line, group, labels);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowContainer>
  {
    auto& [line, image, credentials, env, ports, volumes, options] = value;
    return std::tie(line, image, credentials, env, ports, volumes, options);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowRun>
  {
    auto& [script, commands, invocation, subshells, comments] = value;
    return std::tie(script, commands, invocation, subshells, comments);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowStep>
  {
    auto& [line, name, condition, uses, inputs, env, run, shell, workingDirectory, continueOnError] = value;
    return std::tie(line, name, condition, uses, inputs, env, run, shell, workingDirectory, continueOnError);
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowJob>
  {
    auto& [id, cacheMode, needs, condition, permissions, runner, container, uses, steps, env, matrix, includes, services, environment, continueOnError, shell, expressions] =
      value;
    return std::tie(
      id,
      cacheMode,
      needs,
      condition,
      permissions,
      runner,
      container,
      uses,
      steps,
      env,
      matrix,
      includes,
      services,
      environment,
      continueOnError,
      shell,
      expressions
    );
  }

  auto WorkflowFields(
    auto& value
  )
    requires std::same_as<std::remove_cvref_t<decltype(value)>, WorkflowFile>
  {
    auto& [path, kind, name, cacheMode, permissions, triggers, jobs, steps, env, comments, defaults, image, shell, expressions] =
      value;
    return std::tie(
      path,
      kind,
      name,
      cacheMode,
      permissions,
      triggers,
      jobs,
      steps,
      env,
      comments,
      defaults,
      image,
      shell,
      expressions
    );
  }

  template <class IO, class T>
  void Record(
    IO& io,
    T& value
  )
  {
    using Value = std::remove_cv_t<T>;
    if constexpr (std::same_as<Value, bool>) {
      io.Flag(value);
    } else if constexpr (std::is_integral_v<Value> || std::is_enum_v<Value>) {
      io.Number(value);
    } else if constexpr (std::same_as<Value, Word>) {
      io(value.text);
      io.Size(value.begin);
      io.Size(value.end);
      io(value.quoted);
    } else if constexpr (std::same_as<Value, Command>) {
      io(value.file);
      io(value.name);
      io(value.function);
      io(value.line);
      io.Size(value.begin);
      io.Size(value.end);
      io(value.words);
      io(value.expanded);
    } else if constexpr (std::same_as<Value, Fault>) {
      io(value.rule);
      io(value.file);
      io(value.line);
      io(value.key);
      io(value.found);
      io(value.next);
      io(value.subject);
      io(value.operand);
    } else if constexpr (std::same_as<Value, SavedSource>) {
      io(value.state);
      io(value.content);
      io(value.text);
      io(value.commands);
      io(value.cpp);
      io(value.workflow);
      io(value.workflowFault);
      io(value.workflowScript);
      io(value.forkGuide);
      io(value.cacheLineEndings);
      io(value.markdown);
      io(value.documentGuard);
      io(value.findings);
    } else if constexpr (std::same_as<Value, SavedSourceUses>) {
      io(value.state);
      io(value.uses.capitals.headers);
      io(value.uses.capitals.rows);
      io(value.uses.modules.words);
      io(value.uses.modules.rows);
    } else if constexpr (std::same_as<Value, GameModuleUse>) {
      io(value.begin);
      io(value.size);
      io(value.line);
      io(value.kind);
    } else if constexpr (std::same_as<Value, CapitalInclude>) {
      io(value.begin);
      io(value.size);
      io(value.line);
      io(value.quoted);
    } else if constexpr (std::same_as<Value, MarkdownFile>) {
      io(value.path);
      io.Size(value.bytes);
      io(value.introductoryQuote);
      io(value.headings);
      io(value.links);
      io(value.code);
      io(value.tables);
      io(value.prose);
      io(value.unlinked);
      io(value.html);
    } else if constexpr (std::same_as<Value, MarkdownText>) {
      io(value.line);
      io(value.column);
      io(value.text);
    } else if constexpr (std::same_as<Value, MarkdownHeading>) {
      io(value.line);
      io(value.level);
      io(value.text);
      io(value.anchor);
    } else if constexpr (std::same_as<Value, MarkdownLink>) {
      io(value.line);
      io(value.text);
      io(value.target);
      io(value.image);
      io(value.codeLabel);
    } else if constexpr (std::same_as<Value, MarkdownCode>) {
      io(value.line);
      io(value.text);
      io(value.language);
      io(value.block);
    } else if constexpr (std::same_as<Value, MarkdownTable>) {
      io(value.line);
      io(value.rows);
    } else if constexpr (std::same_as<Value, GuardSource>) {
      io(value.path);
      io(value.tests);
      io(value.rulePaths);
    } else if constexpr (std::same_as<Value, GuardTest>) {
      io(value.name);
      io(value.line);
      io(value.expectsClean);
      io(value.plantsBreach);
    } else if constexpr (std::same_as<Value, SourceToken>) {
      io.Size(value.begin);
      io.Size(value.size);
      io(value.line);
      io(value.flag);
    } else if constexpr (std::same_as<Value, PassInput>) {
      io(value.name);
      io(value.kind);
      io(value.state);
    } else if constexpr (std::same_as<Value, SavedPass>) {
      io(value.programState);
      io(value.day);
      io(value.inventory);
      io(value.verdict);
      io(value.owners);
      io(value.page);
      io(value.status);
      io(value.payloadSize);
      io(value.inputs);
    } else if constexpr (std::same_as<Value, WorkflowExpression>) {
      if constexpr (IO::reading) {
        io.EnterExpression();
      }
      io(value.kind);
      io(value.text);
      io(value.of);
      if constexpr (IO::reading) {
        io.LeaveExpression();
      }
    } else if constexpr (requires { WorkflowFields(value); }) {
      std::apply([&](auto&... field) {
        (io(field), ...);
      }, WorkflowFields(value));
    } else if constexpr (std::same_as<Value, WorkflowKind> || std::same_as<Value, ExpressionKind>) {
      std::uint8_t kind = static_cast<std::uint8_t>(value);
      io(kind);
      if constexpr (IO::reading) {
        constexpr auto last = std::same_as<Value, WorkflowKind> ? static_cast<std::uint8_t>(WorkflowKind::Action)
                                                                : static_cast<std::uint8_t>(ExpressionKind::Order);
        if (kind > last) {
          io.Invalid();
        }
        value = static_cast<Value>(kind);
      }
    } else if constexpr (requires { typename Value::mapped_type; }) {
      auto size = value.size();
      io.Size(size);
      if constexpr (IO::reading) {
        if (size > io.Remaining()) {
          io.Invalid();
        }
        for (std::size_t at = 0; at < size; ++at) {
          std::string key;
          io(key);
          const auto [entry, inserted] = value.try_emplace(std::move(key));
          if (!inserted) {
            io.Invalid();
          }
          io(entry->second);
        }
      } else {
        for (const auto& [key, field] : value) {
          io(key);
          io(field);
        }
      }
    } else if constexpr (requires { value.has_value(); }) {
      bool present = value.has_value();
      io.Flag(present);
      if constexpr (IO::reading) {
        if (present) {
          value.emplace();
        }
      }
      if (present) {
        io(*value);
      }
    } else if constexpr (requires { std::tuple_size<Value>::value; }) {
      for (auto& item : value) {
        io(item);
      }
    } else {
      auto size = value.size();
      io.Size(size);
      if constexpr (IO::reading) {
        if (size > io.Remaining()) {
          io.Invalid();
        }
        value.resize(size);
      }
      for (auto& item : value) {
        io(item);
      }
    }
  }

} // namespace architecture_check
