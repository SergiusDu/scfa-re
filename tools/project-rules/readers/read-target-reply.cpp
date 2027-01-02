// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// Resolves target IDs within each configuration and generated source dependencies.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/README.md#layers
#include "read-target-reply.h"

#include "yaml-tree.h"

#include <stdexcept>

namespace architecture_check
{
  namespace
  {
    using yaml::Node;

    Node Field(
      Node node,
      ryml::csubstr key,
      bool required = true
    )
    {
      if (node.readable() && node.is_map()) {
        const auto found = node.find_child(key);
        if (found.readable() || !required) {
          return found;
        }
      }
      throw std::runtime_error("expected a codemodel object with " + std::string(yaml::View(key)));
    }

    std::string_view String(
      Node node
    )
    {
      if (!node.has_val() || !node.is_val_quoted()) {
        throw std::runtime_error("expected a string in the codemodel");
      }
      return yaml::View(node.val());
    }

    void Each(
      Node array,
      const auto& visit
    )
    {
      if (array.readable()) {
        if (!array.is_seq()) {
          throw std::runtime_error("expected an array in the codemodel");
        }
        for (const auto item : array.children()) {
          visit(item);
        }
      }
    }

    void ReadConfiguration(
      Node configuration,
      const auto& load,
      const auto& producer,
      TargetReply& facts
    )
    {
      std::map<std::string_view, std::string_view> names;
      std::vector<std::pair<std::string_view, std::string_view>> owned;
      for (const auto kind : {ryml::csubstr("targets"), ryml::csubstr("abstractTargets")}) {
        Each(Field(configuration, kind, false), [&](Node target) {
          const auto name = String(Field(target, "name"));
          const auto id = String(Field(target, "id"));
          if (!names.emplace(id, name).second) {
            throw std::runtime_error("duplicate target ID in the codemodel: " + std::string(id));
          }
          if (facts.layers.contains(name)) {
            owned.emplace_back(name, String(Field(target, "jsonFile")));
          }
        });
      }
      for (const auto& [from, file] : owned) {
        const yaml::Document target(file, load(file), yaml::Syntax::Json, false);
        if (String(Field(target.Root(), "name")) != from) {
          throw std::runtime_error("the codemodel target name does not match " + std::string(file));
        }
        for (const ryml::csubstr kind :
             {ryml::csubstr("linkLibraries"),
              ryml::csubstr("interfaceLinkLibraries"),
              ryml::csubstr("compileDependencies"),
              ryml::csubstr("interfaceCompileDependencies"),
              ryml::csubstr("orderDependencies"),
              ryml::csubstr("objectDependencies")}) {
          Each(Field(target.Root(), kind, false), [&](Node item) {
            if (const auto id = Field(item, "id", false); id.readable()) {
              if (const auto to = names.find(String(id)); to != names.end()) {
                facts.edges.emplace(from, to->second);
              }
            }
          });
        }
        Each(Field(target.Root(), "interfaceSources", false), [&](Node item) {
          if (const auto to = producer(String(Field(item, "path"))); !to.empty()) {
            facts.edges.emplace(from, to);
          }
        });
      }
    }
  } // namespace

  TargetReply ReadTargetReply(
    std::string_view indexName,
    TargetLayers layers,
    const std::function<std::string(std::string_view)>& load,
    const std::function<std::string_view(std::string_view, std::string_view)>& producer
  )
  {
    try {
      const yaml::Document index(indexName, load(indexName), yaml::Syntax::Json, false);
      const auto reply = Field(Field(index.Root(), "reply"), "codemodel-v2");
      const auto modelName = String(Field(reply, "jsonFile"));
      const yaml::Document model(modelName, load(modelName), yaml::Syntax::Json, false);
      const auto source = String(Field(Field(model.Root(), "paths"), "source"));
      const auto configurations = Field(model.Root(), "configurations");
      if (!configurations.is_seq() || configurations.num_children() == 0) {
        throw std::runtime_error("expected at least one configuration in the codemodel");
      }
      TargetReply facts{std::move(layers), {}};
      Each(configurations, [&](Node configuration) {
        ReadConfiguration(configuration, load, [&](auto path) {
          return producer(source, path);
        }, facts);
      });
      return facts;
    } catch (const yaml::Error& error) {
      throw std::runtime_error("invalid File API JSON at line " + std::to_string(error.line) + ": " + error.text);
    }
  }
} // namespace architecture_check
