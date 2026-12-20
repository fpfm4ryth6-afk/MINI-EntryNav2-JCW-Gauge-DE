// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Render synthetic data with the production rasterizer. No HMI or car required.
// Zig -O2 defines NDEBUG by default. These standalone tests must always check their assertions.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "jcw_draw.hpp"
#include "jcw_png.hpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
unsigned char rgba[jcw::row * jcw::height], png[jcw::maxPng];
const int states[] = {10, 15, 16, 17};
const char *themes[] = {"jcw", "gt4", "f1", "wrc"};
const char *pages[] = {"sport", "fahrt", "zeiten", "fahrzeug"};

jcw::View sample(int scenario) {
    jcw::View v = {};
    if (scenario == 1) return v;
    const double values[] = {
        93, 104, 76, 0, 7, 1, 268, 142, 0.32, 0.41, 0.75, 0.54, 0.63, 0.58,
        102, 110, 97, 0.68, 308, 167, 28.5, 358, 7.9, 3.42, 8.6, 0.8, 43.3,
        54, 83, 4.2, 6.48, 6.32, 3.14, 4.06, 35.8, 14.67, 3, 10, 36, 16.5,
        21.5, 6, 82, 2, 8.3, 48.1, 5060, 6280
    };
    assert(sizeof(values) == sizeof(v.v));
    memcpy(v.v, values, sizeof(values));
    for (int i = 0; i < 48; ++i) v.ok[i] = true;
    v.ok[25] = v.ok[29] = false;
    for (int i = 0; i < 30; ++i) {
        v.historyOk[i] = i != 11;
        v.history[i] = 3 + (i*7 + i*i/3) % 13;
    }
    if (scenario == 2) { // Idle, low fuel and battery, centered steering, engine starting.
        v.ok[24] = false; v.ok[25] = true;
        v.v[2] = v.v[5] = v.v[28] = v.v[38] = v.v[46] = 0;
        v.v[4] = v.v[36] = v.v[43] = 1;
        v.v[20] = 4; v.v[42] = 30;
    } else if (scenario == 3) { // Active run, downshift, right turn, high oil temperature.
        v.ok[29] = true; v.v[36] = 2;
        v.v[1] = 124; v.v[3] = 0.7; v.v[5] = 2; v.v[38] = -43; v.v[43] = 0;
    } else if (scenario == 4) { // Hot coolant, braking, high RPM and high G.
        v.v[0] = 115; v.v[2] = 98; v.v[3] = 0.8; v.v[5] = 0;
        v.v[9] = -0.8; v.v[39] = -12.5; v.v[46] = 6500;
    } else if (scenario == 5) { // Downshift with unobscured GT4 status strip.
        v.v[5] = 2; v.v[4] = 2; v.v[38] = -1; v.v[43] = 9;
    }
    return v;
}

void preview(const char *dir, int t, int p) {
    // Opaque dark backing only for documentation. The plugin emits transparent RGBA.
    for (unsigned i = 0; i < sizeof(rgba); i += 4) {
        unsigned a = rgba[i+3];
        for (unsigned j = 0; j < 3; ++j)
            rgba[i+j] = (rgba[i+j] * a + (9 + j*2) * (255-a) + 127) / 255;
        rgba[i+3] = 255;
    }
    unsigned n = jcw::encode(rgba, png);
    assert(n > 57);
    char path[1024];
    int len = snprintf(path, sizeof(path), "%s/%s-%s.png", dir, themes[t], pages[p]);
    assert(len > 0 && len < (int)sizeof(path));
    FILE *f = fopen(path, "wb");
    if (!f) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    size_t written = fwrite(png, 1, n, f);
    int status = fclose(f);
    if (written != n || status != 0) {
        fprintf(stderr, "Failed to write PNG: %s\n", path);
        exit(EXIT_FAILURE);
    }
}
}

int main(int argc, char **argv) {
    unsigned largest = 0;
    for (int t = 0; t < jcw::kThemeCount; ++t) {
        for (int p = 0; p < 4; ++p) {
            for (int scenario = 0; scenario < 6; ++scenario) {
                jcw::View v = sample(scenario);
#ifndef JCW_COMPARE
                v.german = true;
#endif
                jcw::releaseCache();
                jcw::drawTheme(t, states[p], v, rgba);
#ifdef JCW_COMPARE
                if (fwrite(rgba, 1, sizeof(rgba), stdout) != sizeof(rgba)) return 1;
#else
                unsigned n = jcw::encode(rgba, png);
                assert(n > 1000 && n < 1024*1024);
                if (n > largest) largest = n;
                if (argc > 1 && scenario == 0) preview(argv[1], t, p);
#endif
            }
        }
    }
    jcw::releaseCache();
#ifndef JCW_COMPARE
    printf("DE: 4 themes x 4 pages x 6 fixtures OK (largest native PNG %u bytes)\n", largest);
#endif
}
