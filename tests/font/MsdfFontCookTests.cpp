// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the MSDF font cook (issue #306).
//
//   scfa_msdf_cook_tests [font file] [--dump <folder>]
//
// Without a font file it uses system Arial on Windows and macOS. --dump writes each atlas's RGBA bytes and a glyph
// list, for looking at the result outside the engine.

#include <algorithm>
#include <array>
#include <gtest/gtest.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <limits>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "moho/render/font/InterfaceLineBox.h"
#include "moho/render/font/MsdfFontCook.h"
#include "platform/PlatformDefines.h"

namespace
{
  std::vector<char> ReadFile(
    const std::string& path
  )
  {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  }

  const moho::SMsdfGlyph* FindGlyph(
    const moho::SMsdfFontAtlas& atlas,
    const std::uint32_t codepoint
  )
  {
    const auto it = std::lower_bound(
      atlas.mGlyphs.begin(), atlas.mGlyphs.end(), codepoint, [](const moho::SMsdfGlyph& glyph, const std::uint32_t c) {
      return glyph.mCodepoint < c;
    }
    );
    return it != atlas.mGlyphs.end() && it->mCodepoint == codepoint ? &*it : nullptr;
  }

  struct GlyphCoverage
  {
    int mFirstRow;
    std::vector<float> mPeaks;
    double mSum = 0.0;
  };

  GlyphCoverage RasterizeGlyph(
    const moho::SMsdfFontAtlas& atlas,
    const moho::SMsdfGlyph& glyph,
    const float em,
    const moho::SMsdfGlyphRows& rows,
    const float penX,
    const float baseline
  )
  {
    const auto firstPixel = [](const float edge) {
      return static_cast<int>(std::ceil(edge - 0.5f));
    };
    const int left = firstPixel(penX + glyph.mPlaneLeft * em);
    const int right = firstPixel(penX + glyph.mPlaneRight * em);
    const int top = firstPixel(baseline - rows.mEdges[0].mHeight);
    const int bottom = firstPixel(baseline - rows.mEdges[rows.mCount - 1].mHeight);
    const float range = atlas.mDistanceRange * em / atlas.mEmPixels;
    const auto texel = [&](const int x, const int y, const std::size_t channel) {
      const auto column = static_cast<std::size_t>(std::clamp(x, 0, atlas.mWidth - 1));
      const auto row = static_cast<std::size_t>(std::clamp(y, 0, atlas.mHeight - 1));
      return static_cast<float>(atlas.mPixels[(row * static_cast<std::size_t>(atlas.mWidth) + column) * 4u + channel]);
    };

    GlyphCoverage coverage{top, std::vector<float>(static_cast<std::size_t>(bottom - top))};
    for (std::size_t band = 1; band < rows.mCount; ++band) {
      const auto& upper = rows.mEdges[band - 1];
      const auto& lower = rows.mEdges[band];
      const float bandTop = baseline - upper.mHeight;
      const float bandBottom = baseline - lower.mHeight;
      for (int y = firstPixel(bandTop); y < firstPixel(bandBottom); ++y) {
        const float t = (static_cast<float>(y) + 0.5f - bandTop) / (bandBottom - bandTop);
        const float v = std::lerp(upper.mAtlasY, lower.mAtlasY, t) - 0.5f;
        const int iy = static_cast<int>(std::floor(v));
        for (int x = left; x < right; ++x) {
          const float u =
            glyph.mAtlasLeft - 0.5f + ((static_cast<float>(x) + 0.5f - penX) / em - glyph.mPlaneLeft) * atlas.mEmPixels;
          const int ix = static_cast<int>(std::floor(u));
          float rgb[3];
          for (std::size_t c = 0; c < 3u; ++c) {
            const float upperSample = std::lerp(texel(ix, iy, c), texel(ix + 1, iy, c), u - static_cast<float>(ix));
            const float lowerSample =
              std::lerp(texel(ix, iy + 1, c), texel(ix + 1, iy + 1, c), u - static_cast<float>(ix));
            rgb[c] = std::lerp(upperSample, lowerSample, v - static_cast<float>(iy));
          }
          const float median = std::max(std::min(rgb[0], rgb[1]), std::min(std::max(rgb[0], rgb[1]), rgb[2]));
          const float alpha = std::clamp(range * (median / 255.0f - 0.5f) + 0.5f, 0.0f, 1.0f);
          // The peak measures the apex of an o, where even a strong row naturally has few covered pixels.
          auto& peak = coverage.mPeaks[static_cast<std::size_t>(y - top)];
          peak = std::max(peak, alpha);
          coverage.mSum += alpha;
        }
      }
    }
    return coverage;
  }

  /** The median of the three distance channels, in 0..255: above 127 is inside the glyph. */
  int MedianAt(
    const moho::SMsdfFontAtlas& atlas,
    const float x,
    const float y
  )
  {
    const auto column = static_cast<std::size_t>(x);
    const auto row = static_cast<std::size_t>(y);
    const std::uint8_t* const texel =
      atlas.mPixels.data() + (row * static_cast<std::size_t>(atlas.mWidth) + column) * 4u;
    const int r = texel[0];
    const int g = texel[1];
    const int b = texel[2];
    return (std::max)((std::min)(r, g), (std::min)((std::max)(r, g), b));
  }

  void CheckGlyphShapes(
    const moho::SMsdfFontAtlas& atlas
  )
  {
    const moho::SMsdfGlyph* const letterI = FindGlyph(atlas, 'I');
    EXPECT_TRUE(letterI != nullptr) << "the atlas has I";
    if (letterI != nullptr) {
      // The middle of an I is ink; the corners of its box are past the outline.
      const float middleX = 0.5f * (letterI->mAtlasLeft + letterI->mAtlasRight);
      const float middleY = 0.5f * (letterI->mAtlasTop + letterI->mAtlasBottom);
      EXPECT_TRUE(MedianAt(atlas, middleX, middleY) > 127) << "the middle of I is inside";
      EXPECT_TRUE(MedianAt(atlas, letterI->mAtlasLeft, letterI->mAtlasTop) < 127)
        << "the top-left of I's box is outside";
      EXPECT_TRUE(MedianAt(atlas, letterI->mAtlasRight, letterI->mAtlasBottom) < 127)
        << "the bottom-right of I's box is outside";
    }
    const moho::SMsdfGlyph* const space = FindGlyph(atlas, ' ');
    EXPECT_TRUE(space != nullptr && space->mAdvance > 0.0f && space->mAtlasRight == 0.0f)
      << "a space advances and has no box";
    const moho::SMsdfGlyph* const letterO = FindGlyph(atlas, 'O');
    EXPECT_TRUE(letterO != nullptr) << "the atlas has O";
    if (letterO != nullptr) {
      // The hole of an O is outside, so the winding is right.
      const float middleX = 0.5f * (letterO->mAtlasLeft + letterO->mAtlasRight);
      const float middleY = 0.5f * (letterO->mAtlasTop + letterO->mAtlasBottom);
      EXPECT_TRUE(MedianAt(atlas, middleX, middleY) < 127) << "the hole of O is outside";
    }
    // A blend of two boxes' texels can have a median near the outline, so empty texels keep them apart.
    for (const moho::SMsdfGlyph& glyph : atlas.mGlyphs) {
      if (glyph.mAtlasRight <= glyph.mAtlasLeft) {
        continue;
      }
      const int left = static_cast<int>(glyph.mAtlasLeft);
      const int top = static_cast<int>(glyph.mAtlasTop);
      const int bottom = static_cast<int>(glyph.mAtlasBottom);
      for (int row = top; left > 0 && row <= bottom; ++row) {
        const std::uint8_t* const texel = atlas.mPixels.data() +
          (static_cast<std::size_t>(row) * static_cast<std::size_t>(atlas.mWidth) +
           static_cast<std::size_t>(left - 1)) *
            4u;
        EXPECT_TRUE(texel[0] == 0u && texel[1] == 0u && texel[2] == 0u) << "the texels left of a box are empty";
      }
    }
    for (const moho::SMsdfGlyph& glyph : atlas.mGlyphs) {
      EXPECT_TRUE(
        glyph.mAtlasLeft >= 0.0f && glyph.mAtlasRight <= static_cast<float>(atlas.mWidth) && glyph.mAtlasTop >= 0.0f &&
        glyph.mAtlasBottom <= static_cast<float>(atlas.mHeight)
      ) << "every glyph is inside the atlas";
    }
  }

  void CheckCache(
    const moho::SMsdfFontAtlas& atlas
  )
  {
    const std::vector<std::uint8_t> saved = moho::MSDF_SaveAtlas(atlas);
    EXPECT_FALSE(saved.empty()) << "an atlas saves";

    moho::SMsdfFontAtlas loaded;
    EXPECT_TRUE(moho::MSDF_LoadAtlas(saved.data(), saved.size(), loaded)) << "a saved atlas loads";
    EXPECT_EQ(loaded.mPixels, atlas.mPixels) << "pixels survive the cache";
    EXPECT_EQ(loaded.mGlyphs.size(), atlas.mGlyphs.size()) << "glyphs survive the cache";
    EXPECT_EQ(loaded.mMissing, atlas.mMissing) << "the missing count survives the cache";

    moho::SMsdfFontAtlas refused;
    EXPECT_FALSE(moho::MSDF_LoadAtlas(nullptr, 0u, refused)) << "nothing is refused";
    EXPECT_FALSE(moho::MSDF_LoadAtlas(saved.data(), saved.size() / 2u, refused)) << "a cut-short file is refused";
    std::vector<std::uint8_t> damaged = saved;
    damaged[0] ^= 0xFFu;
    EXPECT_FALSE(moho::MSDF_LoadAtlas(damaged.data(), damaged.size(), refused)) << "a wrong magic is refused";
    damaged = saved;
    damaged[damaged.size() / 2u] ^= 0xFFu;
    damaged[damaged.size() / 2u + 1u] ^= 0xFFu;
    EXPECT_TRUE(
      !moho::MSDF_LoadAtlas(damaged.data(), damaged.size(), refused) || refused.mPixels.size() == atlas.mPixels.size()
    ) << "damaged data is refused, or at least stays in bounds";
    std::println("cache: {} bytes packed from {}", saved.size(), atlas.mPixels.size());
  }

  void CheckBadFiles(
    const std::vector<char>& font
  )
  {
    moho::SMsdfCookOptions options;
    options.mCodepoints = moho::MSDF_DefaultCodepoints();
    moho::SMsdfFontAtlas atlas;

    const char notAFont[] = "MZ this is a program, not a font";
    EXPECT_FALSE(moho::MSDF_CookFont(notAFont, sizeof(notAFont), options, atlas))
      << "a file that isn't a font is refused";
    EXPECT_TRUE(moho::MSDF_ReadFontNames(notAFont, sizeof(notAFont)).empty())
      << "a file that isn't a font has no names";
    EXPECT_FALSE(moho::MSDF_CookFont(nullptr, 0u, options, atlas)) << "no bytes are refused";

    // Cut short at several points: refused or cooked, but never a crash.
    for (const std::size_t divisor : {2u, 3u, 7u, 50u, 1000u}) {
      (void)moho::MSDF_CookFont(font.data(), font.size() / divisor, options, atlas);
    }
    std::println("cut-short files: no crash");

    moho::SMsdfCookOptions small = options;
    small.mMaxAtlasHeight = 256;
    EXPECT_FALSE(moho::MSDF_CookFont(font.data(), font.size(), small, atlas)) << "glyphs that don't fit are refused";
  }

  void Dump(
    const moho::SMsdfFontAtlas& atlas,
    const std::string& folder
  )
  {
    std::ofstream pixels(folder + "/atlas.rgba", std::ios::binary);
    pixels.write(
      reinterpret_cast<const char*>(atlas.mPixels.data()), static_cast<std::streamsize>(atlas.mPixels.size())
    );
    std::ofstream list(folder + "/atlas.txt");
    list << atlas.mWidth << ' ' << atlas.mHeight << ' ' << atlas.mEmPixels << ' ' << atlas.mDistanceRange << '\n';
    for (const moho::SMsdfGlyph& g : atlas.mGlyphs) {
      list << g.mCodepoint << ' ' << g.mAdvance << ' ' << g.mPlaneLeft << ' ' << g.mPlaneBottom << ' ' << g.mPlaneRight
           << ' ' << g.mPlaneTop << ' ' << g.mAtlasLeft << ' ' << g.mAtlasBottom << ' ' << g.mAtlasRight << ' '
           << g.mAtlasTop << '\n';
    }
  }
} // namespace

#if SCFA_PLATFORM_MACOS // macOS keeps its fonts in /System/Library/Fonts
static std::string gFontPath = "/System/Library/Fonts/Supplemental/Arial.ttf";
#else
static std::string gFontPath = "C:/Windows/Fonts/arial.ttf";
#endif
static std::string gDumpFolder;

TEST(
  MsdfFontCook,
  HeightMap
)
{
  const moho::SMsdfHeightMetrics metrics{0.5185546875f, 0.7158203125f, 0.01171875f, 0.0126953125f};
  const float roundX = metrics.mXHeight + metrics.mXOvershoot;
  const float lowCap = metrics.mCapHeight - metrics.mCapOvershoot;
  const float roundCap = metrics.mCapHeight + metrics.mCapOvershoot;
  constexpr float inset = 1.0f / 16.0f;
  for (int size = 7; size <= 41; ++size) {
    SCOPED_TRACE(size);
    const float em = static_cast<float>(size);
    const moho::MsdfHeightMap map(metrics, size);
    EXPECT_FLOAT_EQ(map.Height(0.0f), 0.0f);
    EXPECT_FLOAT_EQ(map.Height(-0.25f), -0.25f * em);
    EXPECT_NEAR(map.Height(1.25f) - map.Height(roundCap), (1.25f - roundCap) * em, 0.0001f);

    if (size < 8 || size > 40) {
      EXPECT_FLOAT_EQ(map.Height(roundX), roundX * em);
      EXPECT_FLOAT_EQ(map.Height(roundCap), roundCap * em);
      continue;
    }
    float previous = map.Height(-0.125f);
    for (int i = -127; i <= 1024; ++i) {
      const float height = map.Height(static_cast<float>(i) / 1024.0f);
      EXPECT_GT(height, previous);
      previous = height;
    }

    const float xRow = std::round(map.Height(roundX));
    const float capRow = std::round(map.Height(roundCap));
    EXPECT_FLOAT_EQ(map.Height(roundX), xRow - inset);
    EXPECT_FLOAT_EQ(map.Height(roundCap), capRow - inset);
    EXPECT_GE(map.Height(metrics.mXHeight), xRow - 0.5f);
    EXPECT_GT(map.Height(metrics.mCapHeight), capRow - 0.5f);
    EXPECT_NEAR(map.Height(metrics.mXHeight / 2.0f), map.Height(metrics.mXHeight) / 2.0f, 0.0001f);
    EXPECT_NEAR(map.Height((roundX + lowCap) / 2.0f), (map.Height(roundX) + map.Height(lowCap)) / 2.0f, 0.0001f);

    const float xSpan = metrics.mXHeight * em;
    const float middleSpan = (lowCap - roundX) * em;
    const auto excess = [&](const float rx, const float rc) {
      const float flat = rx - inset - std::min(metrics.mXOvershoot * em, 0.375f);
      const float middle = rc - rx - std::min(2.0f * metrics.mCapOvershoot * em, 0.125f);
      return std::max({0.0f, std::fabs(flat / xSpan - 1.0f) - 0.10f, std::fabs(middle / middleSpan - 1.0f) - 0.10f});
    };
    for (const float rx : {std::floor(roundX * em), std::ceil(roundX * em)}) {
      for (const float rc : {std::floor(roundCap * em), std::ceil(roundCap * em)}) {
        if (rc > rx) {
          EXPECT_LE(excess(xRow, capRow), excess(rx, rc) + 0.00001f);
        }
      }
    }
  }

  const auto expectIdentity = [](const moho::SMsdfHeightMetrics& damaged) {
    const moho::MsdfHeightMap map(damaged, 12);
    EXPECT_FLOAT_EQ(map.Height(0.5f), 6.0f);
    EXPECT_FLOAT_EQ(map.Height(0.75f), 9.0f);
    EXPECT_FLOAT_EQ(map.Height(-0.25f), -3.0f);
  };
  for (const float number :
       {std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::max(),
        -1.0f}) {
    expectIdentity({number, metrics.mCapHeight, 0.0f, 0.0f});
    expectIdentity({metrics.mXHeight, number, 0.0f, 0.0f});
    expectIdentity({metrics.mXHeight, metrics.mCapHeight, number, 0.0f});
    expectIdentity({metrics.mXHeight, metrics.mCapHeight, 0.0f, number});
  }
  expectIdentity({0.0f, metrics.mCapHeight, 0.0f, 0.0f});
  expectIdentity({metrics.mXHeight, 0.0f, 0.0f, 0.0f});
  expectIdentity({0.75f, 0.5f, 0.0f, 0.0f});
}

TEST(
  MsdfFontCook,
  GlyphBands
)
{
  const moho::SMsdfHeightMetrics metrics{0.5f, 0.75f, 0.015625f, 0.015625f};
  const moho::MsdfHeightMap map(metrics, 23);
  moho::SMsdfGlyph glyph;
  glyph.mPlaneTop = 1.0f;
  glyph.mPlaneBottom = -0.25f;
  glyph.mAtlasTop = 2.5f;
  glyph.mAtlasBottom = 82.5f;
  glyph.mHeightBands = 0x50u;

  const auto rows = map.GlyphRows(glyph);
  constexpr std::array sources{1.0f, 0.765625f, 0.734375f, 0.515625f, 0.5f, 0.0f, -0.25f};
  ASSERT_EQ(rows.mCount, sources.size());
  for (std::size_t i = 0; i < rows.mCount; ++i) {
    const auto& edge = rows.mEdges[i];
    EXPECT_FLOAT_EQ(edge.mHeight, map.Height(sources[i]));
    EXPECT_FLOAT_EQ(edge.mAtlasY, 2.5f + (1.0f - sources[i]) * 64.0f);
    for (const float scale : {0.75f, 1.0f, 1.3f}) {
      EXPECT_NEAR(edge.ScreenY(8.3125f, scale) - edge.ScreenY(8.0f, scale), 0.3125f, 0.00001f);
      EXPECT_NEAR(8.0f - edge.ScreenY(8.0f, scale), scale * (8.0f - edge.ScreenY(8.0f, 1.0f)), 0.00001f);
    }
  }

  // The plane overlaps anchors in its padding. Its ink occupies only the band above the baseline.
  glyph.mHeightBands = 0x11u;
  EXPECT_EQ(map.GlyphRows(glyph).mCount, 2u);
  glyph.mHeightBands = 0x50u;

  // At this size the face's original contours already land exactly on the fitted coordinates.
  const moho::MsdfHeightMap identity({0.23828125f, 0.4921875f, 0.0078125f, 0.00390625f}, 16);
  EXPECT_EQ(identity.GlyphRows(glyph).mCount, 2u);

  const moho::MsdfHeightMap noOvershoot({0.5f, 0.75f, 0.0f, 0.0f}, 23);
  const auto collapsed = noOvershoot.GlyphRows(glyph);
  ASSERT_GT(collapsed.mCount, 2u);
  for (std::size_t i = 1; i < collapsed.mCount; ++i) {
    EXPECT_GT(collapsed.mEdges[i - 1].mHeight, collapsed.mEdges[i].mHeight);
    EXPECT_LT(collapsed.mEdges[i - 1].mAtlasY, collapsed.mEdges[i].mAtlasY);
  }
}

TEST(
  MsdfFontCook,
  UpperEdgeCoverage
)
{
  const std::vector<char> font = ReadFile(gFontPath);
  if (font.empty()) {
    GTEST_SKIP() << "can't read " << gFontPath;
  }

  constexpr std::u32string_view xLetters = U"xzvoe";
  constexpr std::u32string_view capLetters = U"HETOSbdhik0123456789";
  auto options = moho::MSDF_MakeCookOptions(1);
  options.mCodepoints.assign(xLetters.begin(), xLetters.end());
  options.mCodepoints.insert(options.mCodepoints.end(), capLetters.begin(), capLetters.end());
  options.mCodepoints.insert(options.mCodepoints.end(), {U'É', U'j'});
  moho::SMsdfFontAtlas fresh;
  const auto cooked = moho::MSDF_CookFont(font.data(), font.size(), options, fresh);
  ASSERT_TRUE(cooked) << cooked.error();
  const auto saved = moho::MSDF_SaveAtlas(fresh);
  moho::SMsdfFontAtlas atlas;
  ASSERT_TRUE(moho::MSDF_LoadAtlas(saved.data(), saved.size(), atlas));
  const auto& metrics = atlas.mHeightMetrics;
  EXPECT_EQ(metrics.mXHeight, fresh.mHeightMetrics.mXHeight);
  EXPECT_EQ(metrics.mCapHeight, fresh.mHeightMetrics.mCapHeight);
  EXPECT_EQ(metrics.mXOvershoot, fresh.mHeightMetrics.mXOvershoot);
  EXPECT_EQ(metrics.mCapOvershoot, fresh.mHeightMetrics.mCapOvershoot);
  ASSERT_GT(metrics.mXHeight, 0.0f);
  ASSERT_GT(metrics.mCapHeight, metrics.mXHeight);

  const auto* const e = FindGlyph(atlas, U'E');
  const auto* const acute = FindGlyph(atlas, U'É');
  const auto* const d = FindGlyph(atlas, U'd');
  const auto* const j = FindGlyph(atlas, U'j');
  ASSERT_NE(e, nullptr);
  ASSERT_NE(acute, nullptr);
  ASSERT_NE(d, nullptr);
  ASSERT_NE(j, nullptr);

  const auto heightInQuad = [](const moho::SMsdfGlyph& glyph, const moho::SMsdfGlyphRows& rows, const float emHeight) {
    const float t = (glyph.mPlaneTop - emHeight) / (glyph.mPlaneTop - glyph.mPlaneBottom);
    const float v = std::lerp(glyph.mAtlasTop, glyph.mAtlasBottom, t);
    for (std::size_t i = 1; i < rows.mCount; ++i) {
      const auto& a = rows.mEdges[i - 1];
      const auto& b = rows.mEdges[i];
      if (v <= b.mAtlasY) {
        return std::lerp(a.mHeight, b.mHeight, (v - a.mAtlasY) / (b.mAtlasY - a.mAtlasY));
      }
    }
    return rows.mEdges[rows.mCount - 1].mHeight;
  };

  for (int size = 8; size <= 40; ++size) {
    SCOPED_TRACE(size);
    const float em = static_cast<float>(size);
    const moho::MsdfHeightMap map(metrics, size);
    EXPECT_NEAR(
      heightInQuad(*e, map.GlyphRows(*e), metrics.mCapHeight),
      heightInQuad(*acute, map.GlyphRows(*acute), metrics.mCapHeight),
      0.0001f
    );
    EXPECT_NEAR(heightInQuad(*d, map.GlyphRows(*d), metrics.mXHeight), map.Height(metrics.mXHeight), 0.0001f);

    for (const auto letters : {xLetters, capLetters}) {
      const float roundTop =
        letters == xLetters ? metrics.mXHeight + metrics.mXOvershoot : metrics.mCapHeight + metrics.mCapOvershoot;
      const int expected = static_cast<int>(std::floor(-map.Height(roundTop)));
      for (const char32_t codepoint : letters) {
        SCOPED_TRACE(static_cast<char>(codepoint));
        const auto* const glyph = FindGlyph(atlas, codepoint);
        ASSERT_NE(glyph, nullptr);
        const auto rows = map.GlyphRows(*glyph);
        for (int phase = 0; phase < 16; ++phase) {
          SCOPED_TRACE(phase);
          const auto coverage = RasterizeGlyph(atlas, *glyph, em, rows, static_cast<float>(phase) / 16.0f, 0.0f);
          const auto first = std::ranges::find_if(coverage.mPeaks, [](const float peak) {
            return peak > 1.0f / 32.0f;
          });
          ASSERT_GE(coverage.mPeaks.end() - first, 2);
          EXPECT_EQ(coverage.mFirstRow + (first - coverage.mPeaks.begin()), expected);
          EXPECT_GE(*first, 0.5f * first[1]);
        }
      }
    }

    const auto split = map.GlyphRows(*j);
    ASSERT_GT(split.mCount, 2u);
    const auto unsplit = moho::MsdfHeightMap({}, size).GlyphRows(*j);
    auto identity = split;
    // Recover the source breakpoints from the map heights. UVs come from the emitted bands.
    identity.mEdges[0].mHeight = unsplit.mEdges[0].mHeight;
    identity.mEdges[identity.mCount - 1].mHeight = unsplit.mEdges[1].mHeight;
    for (std::size_t i = 1; i + 1 < identity.mCount; ++i) {
      const auto anchors = {
        0.0f,
        metrics.mXHeight,
        metrics.mXHeight + metrics.mXOvershoot,
        metrics.mCapHeight - metrics.mCapOvershoot,
        metrics.mCapHeight + metrics.mCapOvershoot
      };
      const auto source = std::ranges::find_if(anchors, [&](const float anchor) {
        return map.Height(anchor) == split.mEdges[i].mHeight;
      });
      ASSERT_NE(source, anchors.end());
      identity.mEdges[i].mHeight = *source * em;
    }
    for (const float baseline : {0.0f, 0.5f, 0.75f}) {
      const auto single = RasterizeGlyph(atlas, *j, em, unsplit, 0.375f, baseline);
      const auto pieces = RasterizeGlyph(atlas, *j, em, identity, 0.375f, baseline);
      EXPECT_GT(single.mSum, 0.0);
      EXPECT_NEAR(pieces.mSum, single.mSum, 0.0005);
      ASSERT_EQ(pieces.mPeaks.size(), single.mPeaks.size());
      for (std::size_t row = 0; row < single.mPeaks.size(); ++row) {
        EXPECT_NEAR(pieces.mPeaks[row], single.mPeaks[row], 0.0001f);
      }
    }
  }

  options.mCodepoints = {U'd'};
  moho::SMsdfFontAtlas subset;
  const auto subsetCooked = moho::MSDF_CookFont(font.data(), font.size(), options, subset);
  ASSERT_TRUE(subsetCooked) << subsetCooked.error();
  ASSERT_EQ(subset.mGlyphs.size(), 1u);
  EXPECT_EQ(subset.mGlyphs.front().mHeightBands, d->mHeightBands);
  EXPECT_EQ(subset.mHeightMetrics.mXHeight, metrics.mXHeight);
  EXPECT_EQ(subset.mHeightMetrics.mCapHeight, metrics.mCapHeight);
  EXPECT_EQ(subset.mHeightMetrics.mXOvershoot, metrics.mXOvershoot);
  EXPECT_EQ(subset.mHeightMetrics.mCapOvershoot, metrics.mCapOvershoot);

  fresh.mGlyphs.front().mHeightBands = 0xffu;
  const auto damaged = moho::MSDF_SaveAtlas(fresh);
  moho::SMsdfFontAtlas refused;
  EXPECT_FALSE(moho::MSDF_LoadAtlas(damaged.data(), damaged.size(), refused));
}

TEST(
  Existing_MsdfFontCook,
  CookAndValidate
)
{
  const std::vector<char> font = ReadFile(gFontPath);
  if (font.empty()) {
    GTEST_SKIP() << "can't read " << gFontPath;
  }

  for (const std::string& name : moho::MSDF_ReadFontNames(font.data(), font.size())) {
    std::println("name: {}", name);
  }

  moho::SMsdfCookOptions options;
  options.mCodepoints = moho::MSDF_DefaultCodepoints();

  moho::SMsdfFontAtlas oneThread;
  auto start = std::chrono::steady_clock::now();
  auto cooked = moho::MSDF_CookFont(font.data(), font.size(), options, oneThread);
  EXPECT_TRUE(cooked) << cooked.error().c_str();
  const auto oneMs =
    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

  options.mThreads = 4;
  moho::SMsdfFontAtlas fourThreads;
  start = std::chrono::steady_clock::now();
  cooked = moho::MSDF_CookFont(font.data(), font.size(), options, fourThreads);
  EXPECT_TRUE(cooked) << cooked.error().c_str();
  const auto fourMs =
    std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

  std::println(
    "{}: {} glyphs, {} missing, atlas {}x{}, {} ms on 1 thread, {} ms on 4",
    gFontPath,
    oneThread.mGlyphs.size(),
    oneThread.mMissing,
    oneThread.mWidth,
    oneThread.mHeight,
    static_cast<long long>(oneMs),
    static_cast<long long>(fourMs)
  );

  EXPECT_EQ(oneThread.mPixels, fourThreads.mPixels) << "the thread count doesn't change the pixels";
  CheckGlyphShapes(oneThread);
  CheckCache(oneThread);
  CheckBadFiles(font);
  if (!gDumpFolder.empty()) {
    Dump(oneThread, gDumpFolder);
  }
}

// The interface's faces take Arial's box at their size, their capitals on Arial's rows (Exo 2: capitals 690 of
// 1000 units; Arial's box as the system gives it at 10, 12 and 18 pixels, capitals 1467 of 2048).
TEST(
  InterfaceLineBox,
  CapitalsLandOnArialsRows
)
{
  const struct
  {
    float em;
    moho::SLineBox arial;
  } sizes[] = {{10.0f, {10.0f, 3.0f}}, {12.0f, {12.0f, 3.0f}}, {18.0f, {17.0f, 4.0f}}};
  for (const auto& size : sizes) {
    const float arialCap = size.em * 1467.0f / 2048.0f;
    const float exoCap = size.em * 0.69f;
    const moho::SLineBox box = moho::InterfaceLineBox(size.arial, arialCap, exoCap);
    EXPECT_EQ(box.mDescent, size.arial.mDescent) << size.em;
    // the capitals' top is where Arial's is, to the nearest pixel
    EXPECT_LE(std::fabs((box.mAscent - exoCap) - (size.arial.mAscent - arialCap)), 0.5f) << size.em;
  }
  // a face with Arial's capitals takes Arial's box as it is; taller capitals sit lower in it by the difference
  EXPECT_EQ(moho::InterfaceLineBox({17.0f, 4.0f}, 12.9f, 12.9f).mAscent, 17.0f);
  EXPECT_EQ(moho::InterfaceLineBox({17.0f, 4.0f}, 12.9f, 14.9f).mAscent, 19.0f);
}

int main(
  int argc,
  char** argv
)
{
  ::testing::InitGoogleTest(&argc, argv);
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--dump") == 0 && i + 1 < argc) {
      gDumpFolder = argv[++i];
    } else {
      gFontPath = argv[i];
    }
  }
  return RUN_ALL_TESTS();
}
