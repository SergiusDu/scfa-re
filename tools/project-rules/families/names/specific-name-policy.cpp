// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Compares case-folded names and reports the places that make them ambiguous.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#include "specific-name-policy.h"

#include "../../facts/names-before-a-move.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    std::string_view Parent(
      std::string_view place
    )
    {
      return place.substr(0, place.rfind('/') == place.npos ? 0 : place.rfind('/'));
    }

    // A workflow and the check recipe that a run of it starts are found by one name on purpose: the pair is one thing.
    bool IsWorkflowCheckPair(
      const std::vector<const NamedThing*>& things
    )
    {
      if (things.size() != 2) {
        return false;
      }
      bool workflow = false;
      bool checks = false;
      std::size_t places = 0;
      for (const auto* thing : things) {
        for (const auto place : thing->places) {
          ++places;
          if (place.starts_with(".github/workflows/") && place.ends_with(".yml")) {
            workflow = true;
          } else if (place.starts_with("cmake/launch/checks/") && place.ends_with(".cmake")) {
            checks = true;
          } else {
            return false;
          }
        }
      }
      return places == 2 && workflow && checks;
    }
  } // namespace

  void DuplicateNames::Judge(
    const Facts& facts,
    Faults& faults
  )
  {
    using Group = std::vector<const NamedThing*>;
    std::map<std::pair<std::string_view, std::string_view>, Group> groups;
    for (const auto& thing : facts.things) {
      if (thing.kind != "folder") {
        groups[{thing.kind, thing.folded}].push_back(&thing);
      }
    }
    for (const auto& [name, things] : groups) {
      if (things.size() < 2 || IsWorkflowCheckPair(things)) {
        continue;
      }
      std::string places;
      for (const auto* thing : things) {
        for (const auto place : thing->places) {
          places.append(places.empty() ? "" : ", ").append(place);
        }
      }
      for (std::size_t first = 0; first < things.size(); ++first) {
        for (std::size_t second = first + 1; second < things.size(); ++second) {
          faults.push_back(
            {std::string(id),
             std::string(things[first]->places.front()),
             1,
             PathInKey(things[second]->subject),
             "the " + std::string(name.first) + " name `" + std::string(name.second) + "` is shared by " + places,
             "Give each thing a name that identifies it on its own",
             std::string(things[first]->subject)}
          );
        }
      }
    }
  }

  void NeighbourNamePrefixes::Judge(
    const Facts& facts,
    Faults& faults
  )
  {
    using Neighbours = std::multimap<std::string_view, const NamedThing*>;
    std::map<std::pair<std::string_view, std::string_view>, Neighbours> folders;
    for (const auto& thing : facts.things) {
      if (thing.kind != "folder") {
        folders[{thing.kind, Parent(thing.places.front())}].emplace(thing.folded, &thing);
      }
    }
    for (const auto& [folder, neighbours] : folders) {
      for (const auto& [name, shorter] : neighbours) {
        for (auto next = neighbours.upper_bound(name); next != neighbours.end() && next->first.starts_with(name);
             ++next) {
          const auto* longer = next->second;
          faults.push_back(
            {std::string(id),
             std::string(shorter->places.front()),
             1,
             PathInKey(longer->subject),
             "`" + std::string(shorter->name) + "` is only the beginning of `" + std::string(longer->name) + "` in " +
               std::string(longer->places.front()),
             "Give both neighbours a word that distinguishes their duties",
             std::string(shorter->subject)}
          );
        }
      }
    }
  }

  void EmptyNames::Judge(
    const Facts& facts,
    Faults& faults
  )
  {
    for (const auto& thing : facts.things) {
      if (facts.emptyWords.contains(thing.folded)) {
        faults.push_back(
          {std::string(id),
           std::string(thing.places.front()),
           1,
           "whole-name",
           "the " + std::string(thing.kind) + " name `" + std::string(thing.name) + "` is an empty word",
           "Name the duty of the thing"}
        );
      }
    }
  }
} // namespace architecture_check
