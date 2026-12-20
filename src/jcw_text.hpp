// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#ifndef JCW_TEXT_HPP
#define JCW_TEXT_HPP

#include <stddef.h>
#ifdef JCW_CHECK_TEXT
#include <stdio.h>
#include <stdlib.h>
#endif

namespace jcw {
struct Glyph {
  unsigned code;
  int n, w, h, x, y, adv, start;
};

// Sorted, immutable 4-bit coverage maps. Extras are visible only to the German
// renderer, so missing glyphs in the original art cannot change its layout.
struct Atlas {
  const Glyph *rows;
  size_t count;
  const unsigned char *coverage;

  const Glyph *find(unsigned code, int size) const {
    size_t lo = 0, hi = count;
    while (lo < hi) {
      size_t mid = lo + (hi - lo) / 2;
      const Glyph &g = rows[mid];
      if (g.n < size || (g.n == size && g.code < code)) lo = mid + 1;
      else if (g.n == size && g.code == code) return &g;
      else hi = mid;
    }
    return 0;
  }
};

struct Text {
  const bool german;
  const Atlas &base, &extra;
  Text(bool de, const Atlas &original, const Atlas &supplement)
    : german(de), base(original), extra(supplement) {}

  const char *tr(const char *original, const char *de) const {
    return german ? de : original;
  }

  static unsigned decode(const char *&p) {
    unsigned c = (unsigned char)*p++;
    if (c < 128) return c;
    int n = c >= 240 ? 3 : c >= 224 ? 2 : 1;
    c &= (1 << (6 - n)) - 1;
    while (n-- && (*p & 0xc0) == 0x80) c = (c << 6) | ((unsigned char)*p++ & 63);
    return c;
  }

  // Localize only decimal points. Never change LC_NUMERIC in the HMI process.
  unsigned next(const char *&s) const {
    unsigned c = decode(s);
    return german && c == '.' && *s >= '0' && *s <= '9' ? ',' : c;
  }

  const Glyph *glyph(const char *&s, int n, const unsigned char **data = 0) const {
    unsigned code = next(s);
    const Atlas *atlas = &base;
    const Glyph *g = base.find(code, n);
    if (!g && german) {
      atlas = &extra;
      g = extra.find(code, n);
    }
#ifdef JCW_CHECK_TEXT
    if (german && (!g || (code >= 0x3400 && code <= 0x9fff))) {
      fprintf(stderr, "DE: missing or untranslated U+%04X at %d px\n", code, n);
      abort();
    }
#endif
    if (data) *data = atlas->coverage;
    return g;
  }

  static int mask(const unsigned char *data, const Glyph &g, int x, int y) {
    int i = g.w * y + x, a = data[g.start + i / 2];
    return ((i & 1) ? a & 15 : a >> 4) * 17;
  }
};
} // namespace jcw
#endif
