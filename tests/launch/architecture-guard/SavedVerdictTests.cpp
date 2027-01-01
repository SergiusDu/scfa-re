// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition: https://github.com/Draiget/scfa-re/issues/1076
//
// A rule finds its own planted fault, and a run without a change gives the old failure again and judges nothing.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/proof/architecture-rule-verification.md#where-each-part-is-proven
#include "architecture-guard/application/ports.h"
#include "architecture-guard/core/rule.h"

#include <gtest/gtest.h>

#include <array>
#include <utility>
#include <vector>

namespace
{
  namespace check = architecture_check;

  struct EffectFacts
  {
    using Scope = check::FileScope;
    bool waitsForGpu;
  };

  struct WaitInCapture
  {
    using Facts = EffectFacts;
    static constexpr auto id = "wait-in-capture-of-a-test";
    static constexpr std::array breaches{
      check::PlantedBreach{Facts{true}, check::ExpectedFault{"capture.cpp", 19, "GPU wait"}}
    };
    static constexpr std::array clean{Facts{false}};

    static void Judge(
      const Facts& facts,
      check::Faults& faults
    )
    {
      if (facts.waitsForGpu) {
        faults.push_back({id, "capture.cpp", 19, "wait", "GPU wait in event capture", "Move it to rendering"});
      }
    }
  };
} // namespace

TEST(
  ArchitectureGuard,
  FindsThePlantedFaultAndPassesTheCleanSample
)
{
  using Rule = check::FileRule<WaitInCapture>;
  std::vector<check::SampleResult> samples;
  Rule::CheckSamples([](const EffectFacts& facts, check::SampleResult& sample) {
    Rule::Judge(facts, sample.found);
    ++sample.evaluations;
  }, samples);
  ASSERT_EQ(samples.size(), 2U);
  EXPECT_TRUE(check::SamplePassed(samples[0]));
  EXPECT_TRUE(check::SamplePassed(samples[1]));
}

TEST(
  ArchitectureGuard,
  GivesTheOldFailureAgainWithoutJudging
)
{
  unsigned reads = 0;
  unsigned evaluations = 0;
  bool published = false;
  check::PassReport saved;
  const check::CheckRun run{
    .pageOnly = false,
    .snapshot =
      {.read =
         [&] {
    ++reads;
    return check::Tree{};
  }},
    .store = {
      .recall = [&]() -> const check::PassReport* {
    return published ? &saved : nullptr;
  },
      .loadFacts = [] {},
      .publish =
        [&](const check::Tree&, check::PassReport pass) {
    saved = std::move(pass);
    published = true;
  }
    },
    .report = {
      .verdict =
        [](const check::PassReport& pass) {
    return pass.status;
  },
      .page =
        [](const check::Tree&) {
    return 0;
  }
    },
    .evaluate = [&](const check::Tree&) {
    ++evaluations;
    return check::PassReport{.verdict = WaitInCapture::id, .owners = {}, .page = {}, .status = 1};
  }
  };
  EXPECT_EQ(check::Run(run), 1);
  EXPECT_EQ(check::Run(run), 1);
  EXPECT_EQ(reads, 1U);
  EXPECT_EQ(evaluations, 1U);
}
