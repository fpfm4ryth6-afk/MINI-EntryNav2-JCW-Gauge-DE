// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Check native 1280x480 RGBA output, including cache transitions and animations.
// Zig -O2 defines NDEBUG by default. These standalone tests must always check their assertions.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "jcw_draw.hpp"
#include "jcw_text.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

namespace {
const int bytes = 1280 * 480 * 4;
unsigned char a[bytes], b[bytes], c[bytes];

bool sameRegion(int x, int y, int w, int h) {
    for (int j = y; j < y + h; ++j) {
        int off = 4 * (1280 * j + x);
        if (memcmp(a + off, b + off, w * 4)) return false;
    }
    return true;
}

void set(jcw::View &v, int i, double value) {
    v.ok[i] = true;
    v.v[i] = value;
}

void checkPages() {
    const int ids[] = {0, 2, 3, 4}, aliases[] = {10, 15, 16, 17};
    for (int theme = 0; theme < jcw::kThemeCount; ++theme) {
        for (int k = 0; k < 4; ++k) {
            jcw::View v = {};
            jcw::drawTheme(theme, ids[k], v, a);
            jcw::drawTheme(theme, aliases[k], v, b);
            assert(!memcmp(a, b, bytes) && a[3] == 0);
            v.german = true;
            jcw::drawTheme(theme, aliases[k], v, b);
            assert(memcmp(a, b, bytes));
            if (!theme) {
                // Check a static, translated label even when all live values are missing.
                int y = k == 0 ? 190 : 180;
                assert(!sameRegion(0, y, 250, 32) || (k == 2 && !sameRegion(430, 105, 230, 32)));
            }
            jcw::releaseCache();
            jcw::drawTheme(theme, ids[k], v, c);
            assert(!memcmp(b, c, bytes)); // Warm and cold German backgrounds agree.
            v.german = false;
            jcw::drawTheme(theme, aliases[k], v, c);
            assert(!memcmp(a, c, bytes));
        }
    }
}

void checkRing(bool german) {
    jcw::View v = {};
    v.german = german;
    jcw::draw(0, v, a);
    set(v, 0, 0);
    jcw::draw(0, v, b);
    assert(!sameRegion(948, 219, 66, 42)); // 0 and a missing value are distinct.
    assert(sameRegion(1007, 236, 40, 8));
    set(v, 0, 130);
    jcw::draw(0, v, b);
    assert(!sameRegion(1007, 236, 40, 8)); // Coolant band active.
    jcw::draw(2, v, a);
    set(v, 20, 44);
    jcw::draw(2, v, b);
    assert(!sameRegion(96, 235, 24, 10));
    v.historyOk[0] = v.historyOk[29] = true;
    v.history[0] = 0;
    v.history[29] = 20;
    jcw::draw(2, v, a);
    assert(!sameRegion(468, 369, 3, 1) && sameRegion(468, 338, 3, 31));
    assert(sameRegion(473, 338, 3, 32) && !sameRegion(613, 339, 3, 31));

    // After 100 km/h a completed time must stay visible while the quarter mile runs.
    set(v, 36, 2);
    set(v, 30, 6.4);
    jcw::draw(3, v, a);
    set(v, 36, 3);
    jcw::draw(3, v, b);
    assert(!memcmp(a, b, bytes));

    // Fade at the actual center (542,240). A language change must not erase the trail.
    jcw::releaseCache();
    set(v, 8, 0); set(v, 9, 0); set(v, 37, 3);
    jcw::draw(0, v, a);
    set(v, 8, .6); set(v, 37, 3.1);
    jcw::draw(0, v, a);
    v.german = !german;
    jcw::draw(0, v, b);
    assert(sameRegion(535, 233, 14, 14));
    set(v, 37, 5);
    jcw::draw(0, v, b);
    assert(!sameRegion(535, 233, 14, 14));
    set(v, 37, 7.1);
    jcw::draw(0, v, a);
    assert(!sameRegion(535, 233, 14, 14));
    jcw::releaseCache();
    jcw::draw(0, v, b);
    assert(!memcmp(a, b, bytes));
}

void checkWarnings() {
    // At and just below the existing oil/coolant thresholds, only the text
    // should differ. Check the GT4 alarm strip, temperature LED and shift LEDs.
    for (int sensor = 0; sensor < 2; ++sensor) {
        const double threshold = sensor == 0 ? 112.0 : 120.0;
        for (int hot = 0; hot <= 1; ++hot) {
            jcw::View v = {};
            set(v, sensor, threshold - 1 + hot);
            set(v, 46, hot ? 6250 : 4000);
            jcw::drawTheme(jcw::kThemeM4Gt4, 10, v, a);
            v.german = true;
            jcw::drawTheme(jcw::kThemeM4Gt4, 10, v, b);
            assert(sameRegion(1194, 92, 24, 24) && sameRegion(300, 6, 680, 31));
            const unsigned char *color = b + (410 * 1280 + 122) * 4;
            bool red = color[0] == 0xff && color[1] == 0x28 && color[2] == 0x30;
            assert(red == bool(hot) && sameRegion(115, 409, 15, 20));
            if (hot) assert(!sameRegion(200, 413, 880, 38));
        }
    }
}

void checkDecimal() {
    const jcw::Atlas empty = {0, 0, 0};
    const jcw::Text de(true, empty, empty), original(false, empty, empty);
    const char *s = ".42";
    assert(de.next(s) == ',');
    s = ".42";
    assert(original.next(s) == '.');
    s = ".com";
    assert(de.next(s) == '.');
}
}

int main() {
    checkWarnings();
    checkDecimal();
    checkPages();
    checkRing(false);
    checkRing(true);
    jcw::releaseCache();
    puts("DE pixels OK: 16 round trips, GT4 warnings, static cache, readings, arcs, history, timer, 4 s G trail");
}
