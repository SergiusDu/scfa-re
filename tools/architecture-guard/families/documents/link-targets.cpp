// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Follows each link of a page to its file and heading, and leaves the sites of others alone.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#document-rules
#include "link-targets.h"

#include <algorithm>

namespace architecture_check
{
  namespace
  {
    constexpr std::string_view repository = "https://github.com/Draiget/scfa-re/";

    /** Whether the address names its own place, `https:`, `mailto:` or `//`, and so a site of somebody else. */
    bool LeadsAway(
      std::string_view target
    )
    {
      const auto colon = target.find(':');
      return target.starts_with("//") || (colon != target.npos && colon < target.find_first_of("/?#"));
    }

    bool HasAnchor(
      const MarkdownFile& file,
      std::string_view anchor
    )
    {
      if (std::ranges::contains(file.headings, anchor, &MarkdownHeading::anchor)) {
        return true;
      }
      return std::ranges::any_of(file.html, [&](const auto& html) {
        return html.text.contains("id=\"" + std::string(anchor) + '"') ||
          html.text.contains("name=\"" + std::string(anchor) + '"');
      });
    }

    /** Calls <each> with every address that the HTML of a page gives behind `src=` or `href=`. */
    template <typename Each>
    void VisitHtmlTargets(
      std::string_view html,
      const Each& each
    )
    {
      for (const std::string_view name : {" src=\"", " href=\""}) {
        for (auto at = html.find(name); at != html.npos; at = html.find(name, at)) {
          at += name.size();
          const auto end = html.find('"', at);
          if (end == html.npos) {
            break;
          }
          each(static_cast<int>(std::ranges::count(html.substr(0, at), '\n')), html.substr(at, end - at));
          at = end;
        }
      }
    }
  } // namespace

  void DocumentLinkTarget::Judge(
    const Facts& tree,
    Faults& faults
  )
  {
    for (const auto& page : tree.files) {
      const auto say = [&](int line, std::string found, std::string next) {
        faults.push_back(
          {std::string(id),
           page.path,
           line,
           "link",
           std::move(found),
           std::move(next) + ". See docs/rules/every-script-passes-its-linter.md"}
        );
      };
      const auto follow = [&](int line, const std::string_view target) {
        std::string_view from = page.path;
        std::string_view to = target;
        for (const std::string_view kind : {"blob/master/", "tree/master/"}) {
          if (to.starts_with(repository) && to.substr(repository.size()).starts_with(kind)) {
            to.remove_prefix(repository.size() + kind.size());
            from = kContributingDoc; // a file of the root: the address counts from there
          }
        }
        if (LeadsAway(to)) {
          return; // a site that is down must not stop a change
        }
        const auto mark = to.find('#');
        auto file = DocumentLinkPath(from, to.substr(0, std::min(to.find('?'), mark)));
        if (file.ends_with('/')) {
          file.pop_back();
        }
        if (!file.empty() && file != "." && !DocumentPathExists(tree, file)) {
          say(line, "a link to nothing: " + std::string(target), "Link what took its place");
          return;
        }
        const auto other = std::ranges::find(tree.files, file, &MarkdownFile::path);
        if (mark != to.npos && other != tree.files.end() && !HasAnchor(*other, to.substr(mark + 1))) {
          say(
            line,
            "a link to a heading that is not there: " + std::string(target),
            "Link the heading that took its place"
          );
        }
      };
      for (const auto& link : page.links) {
        follow(link.line, link.target);
      }
      for (const auto& html : page.html) {
        VisitHtmlTargets(html.text, [&](int below, std::string_view target) {
          follow(html.line + below, target);
        });
      }
    }
  }
} // namespace architecture_check
