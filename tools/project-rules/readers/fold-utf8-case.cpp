// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// Case-folds UTF-8 text with the same Unicode tables as the Markdown reader.
// https://github.com/Draiget/scfa-re/blob/master/docs/development/build/CHECKS.md#specific-names
#include "fold-utf8-case.h"

#include <cmark-gfm.h>
#include <utf8.h>

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace architecture_check
{
  std::string FoldUtf8Case(
    std::string_view text
  )
  {
    if (std::ranges::all_of(text, [](unsigned char byte) {
      return byte < 128;
    })) {
      std::string folded(text);
      for (char& letter : folded) {
        if (letter >= 'A' && letter <= 'Z') {
          letter = static_cast<char>(letter - 'A' + 'a');
        }
      }
      return folded;
    }
    if (text.size() > static_cast<std::size_t>(std::numeric_limits<bufsize_t>::max())) {
      throw std::length_error("text is too long to fold its case");
    }
    struct FoldBuffer
    {
      cmark_strbuf text = CMARK_BUF_INIT(cmark_get_default_mem_allocator());

      ~FoldBuffer()
      {
        cmark_strbuf_free(&text);
      }
    } folded;
    cmark_utf8proc_case_fold(
      &folded.text, reinterpret_cast<const uint8_t*>(text.data()), static_cast<bufsize_t>(text.size())
    );
    return {reinterpret_cast<const char*>(folded.text.ptr), static_cast<std::size_t>(folded.text.size)};
  }
} // namespace architecture_check
