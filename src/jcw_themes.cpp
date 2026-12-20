// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Production motorsport themes for MINI F56 JCW EntryNav2 (1280x480 RGBA8888, C++98, zero external libs):
//   Theme 1: BMW M4 GT4 (Bosch DDU — 4+4 vertical LED stacks, 14 top shift LEDs, 0px dark-slate cells, red alarm banner)
//   Theme 2: F1 PCU-8D  (McLaren Applied — 15 5-5-5 shift LEDs, 3+3 wing LEDs, 1px white shared grid, edge pedal pillars)
//   Theme 3: WRC Rally1 (STAGE MODE — 12 chunky shift blocks, 3px unbroken white grid, 184px green->red flip gear)
// All motorsport layouts strictly stay within MINI F56 verified safe viewport x=46..1234, y=4..476.
// Battery slot v[42] carries real EntryNav2 CDS sensors.battery SOC (0..100%).
#include "jcw_draw.hpp"
#include "jcw_text.hpp"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace jcw {
namespace {
typedef unsigned char Byte;
typedef unsigned Color;

const int W = 1280, H = 480;

double lo(double a, double b) { return a < b ? a : b; }
double hi(double a, double b) { return a > b ? a : b; }
double sat(double x) { return hi(0.0, lo(1.0, x)); }
bool valid(const View &v, int i) { return v.ok[i] && v.v[i] > -1e12 && v.v[i] < 1e12; }

Color mix(Color a, Color b, double f) {
  unsigned out = 0; f = sat(f);
  for (int n = 0; n <= 16; n += 8) {
    int x = (a >> n) & 255, y = (b >> n) & 255;
    out |= unsigned(x + (y - x) * f + 0.5) << n;
  }
  return out;
}

#include "../res/jcw-native/race_atlas.inc"
#include "../res/jcw-native/race_atlas_de.inc"
const Atlas original = { raceGlyphs, sizeof raceGlyphs / sizeof *raceGlyphs, raceCov };
const Atlas supplement = { deGlyphs, sizeof deGlyphs / sizeof *deGlyphs, deCoverage };

struct Canvas : Text {
  Byte *rgb;
  Canvas(Byte *buf, bool de) : Text(de, original, supplement), rgb(buf) {}

  void pix(int x, int y, Color c, int a) {
    if (a <= 0 || x < 0 || x >= W || y < 0 || y >= H) return;
    if (a > 255) a = 255;
    Byte *p = rgb + 4 * (y * W + x);
    if (a >= 255 || p[3] == 0) {
      p[0] = (Byte)((c >> 16) & 255); p[1] = (Byte)((c >> 8) & 255); p[2] = (Byte)(c & 255); p[3] = (Byte)a;
      return;
    }
    int sa = a, da = p[3], inv = 255 - sa, outA = sa + (da * inv + 127) / 255;
    if (outA <= 0) return;
    for (int j = 0; j < 3; ++j) {
      int sc = (c >> (16 - 8 * j)) & 255;
      p[j] = (Byte)((sc * sa * 255 + p[j] * da * inv) / (outA * 255));
    }
    p[3] = (Byte)outA;
  }

  void fillRect(int x0, int y0, int w, int h, Color c, int a = 255) {
    int x1 = x0 + w, y1 = y0 + h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W) x1 = W;
    if (y1 > H) y1 = H;
    for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) pix(x, y, c, a);
  }

  void rectOutline(int x, int y, int w, int h, Color c, int t = 1) {
    fillRect(x, y, w, t, c); fillRect(x, y + h - t, w, t, c);
    fillRect(x, y, t, h, c); fillRect(x + w - t, y, t, h, c);
  }

  void dot(double cx, double cy, double r, Color c, int a = 255) {
    for (int y = (int)hi(0, floor(cy - r - 1)); y <= (int)lo(H - 1, ceil(cy + r + 1)); ++y)
      for (int x = (int)hi(0, floor(cx - r - 1)); x <= (int)lo(W - 1, ceil(cx + r + 1)); ++x) {
        double dx = x + 0.5 - cx, dy = y + 0.5 - cy;
        double cov = sat(r + 0.5 - sqrt(dx * dx + dy * dy));
        if (cov > 0.0) pix(x, y, c, (int)(a * cov));
      }
  }

  void ledRound(double cx, double cy, double r, Color col, bool lit) {
    dot(cx, cy, r + 2.4, 0x2c3440, 235);
    dot(cx, cy, r + 1.1, 0x05070a, 255);
    if (lit) {
      const double gR = r + 5.8;
      for (int y = (int)hi(0, floor(cy - gR)); y <= (int)lo(H - 1, ceil(cy + gR)); ++y)
        for (int x = (int)hi(0, floor(cx - gR)); x <= (int)lo(W - 1, ceil(cx + gR)); ++x) {
          double dx = x + 0.5 - cx, dy = y + 0.5 - cy, d = sqrt(dx * dx + dy * dy);
          if (d <= r || d > gR) continue;
          double t = sat(1.0 - (d - r) / 5.8);
          pix(x, y, col, (int)(110.0 * t * t));
        }
      dot(cx, cy, r, col, 255);
      dot(cx - r * 0.2, cy - r * 0.2, r * 0.4, mix(col, 0xffffff, 0.72), 235);
    } else {
      dot(cx, cy, r, 0x181d25, 255);
      dot(cx - r * 0.22, cy - r * 0.22, r * 0.3, 0x28303b, 140);
    }
  }

  void ringArc(double cx, double cy, double r, double a0Deg, double a1Deg, Color c, double thick, int alpha = 255) {
    const double rad = 3.141592653589793 / 180.0;
    double step = 0.45 / hi(1.0, r / 80.0);
    if (a1Deg < a0Deg) { double t = a0Deg; a0Deg = a1Deg; a1Deg = t; }
    for (double a = a0Deg; a <= a1Deg; a += step)
      dot(cx + r * cos(a * rad), cy + r * sin(a * rad), thick * 0.5, c, alpha);
  }

  void thickLine(double x0, double y0, double x1, double y1, Color c, double w, int a = 255) {
    double dx = x1 - x0, dy = y1 - y0, len = sqrt(dx * dx + dy * dy);
    int steps = (int)hi(1.0, ceil(len * 1.5));
    for (int i = 0; i <= steps; ++i) {
      double t = i / (double)steps;
      dot(x0 + dx * t, y0 + dy * t, w * 0.5, c, a);
    }
  }

  int measureText(const char *s, int n) {
    int len = 0;
    for (const char *p = s; *p;) {
      const Glyph *g = glyph(p, n);
      if (g) len += g->adv;
    }
    return len;
  }

  void text(double x, double y, const char *s, int n, Color c = 0xffffff, int align = 0) {
    int len = measureText(s, n);
    int pen = align == 0 ? -len / 2 : (align > 0 ? -len : 0);
    while (*s) {
      const Byte *data;
      const Glyph *g = glyph(s, n, &data);
      if (!g) continue;
      int left = pen + g->x, topG = g->y;
      pen += g->adv;
      for (int j = 0; j < g->h; ++j)
        for (int i = 0; i < g->w; ++i) {
          int m = mask(data, *g, i, j);
          if (m > 0) pix((int)(x + 0.5) + left + i, (int)(y + 0.5) + topG + j, c, m);
        }
    }
  }

  void dduCell(int x, int y, int w, int h, const char *title, const char *unit,
               Color bodyFill = 0x151920, Color headFill = 0x252c36, Color headTxt = 0xffffff) {
    fillRect(x, y, w, h, bodyFill, 255);
    fillRect(x, y, w, 24, headFill, 255);
    rectOutline(x, y, w, h, 0x2f3846, 1);
    if (title && *title) text(x + 8, y + 12, title, 13, headTxt, -1);
    if (unit && *unit)   text(x + w - 8, y + 12, unit, 15, headTxt == 0x000000 ? 0x000000 : 0xa5b1bf, 1);
  }
};

struct Num {
  char s[48];
  Num(const View &v, int i, int prec, const char *unit = "") {
    if (valid(v, i)) {
      double x = v.v[i];
      double eps = 0.5;
      for (int k = 0; k < prec; ++k) eps *= 0.1;
      if (x < 0.0 && -x < eps) x = 0.0;
      snprintf(s, sizeof s, "%.*f%s", prec, x, unit);
    } else strcpy(s, "—");
  }
};

int engineCode(const View &v) {
  return (valid(v, 43) && v.v[43] >= 0.0 && v.v[43] <= 20.0) ? (int)(v.v[43] + 0.5) : -1;
}
double clampedSteer(const View &v) {
  return valid(v, 38) ? hi(-9999.0, lo(9999.0, v.v[38])) : 0.0;
}

void fmtDuration(const View &v, char *out, size_t n) {
  if (!valid(v, 27) || !(v.v[27] >= 0.0 && v.v[27] < 1e8)) { snprintf(out, n, "—"); return; }
  int mins = (int)(v.v[27] + 0.5);
  snprintf(out, n, "%d:%02d", mins / 60, mins % 60);
}

void drawCredit(Canvas &p, int xRight, int yMid) {
  p.text(xRight, yMid, "Built By TAO · Github.com/cerary", 11, 0x525e6e, 1);
}

int screenToPage(int screen) {
  if (screen == 15 || screen == 2) return 1;
  if (screen == 16 || screen == 3) return 2;
  if (screen == 17 || screen == 4) return 3;
  return 0;
}

// =====================================================================================================================
// THEME 1: BMW M4 GT4 (Bosch DDU) — 0px dark-slate cells, 4+4 vertical LEDs, 14 top shift LEDs, bottom red alarm banner
// =====================================================================================================================
namespace gt4 {
const Color cellBg    = 0x151920;
const Color hdrBg     = 0x252c36;
const Color white     = 0xffffff;
const Color dimLabel  = 0xa5b1bf;
const Color mutedText = 0x778494;
const Color green     = 0x18e060;
const Color neonYel   = 0xffe01a;
const Color amber     = 0xffa818;
const Color brightRed = 0xff2830;
const Color blue      = 0x1c96ff;
const Color cyan      = 0x28d6ff;
const Color mBlue     = 0x0066b1;
const Color mNavy     = 0x1c2b70;
const Color mRed      = 0xe2231a;

void drawBezel(Canvas &p, const View &v, bool showShiftLeds, const char *pageTag) {
  const int X0 = 46, Y0 = 4, W_ALL = 1188, H_ALL = 472;
  p.fillRect(X0, Y0, W_ALL, H_ALL, 0x000000, 255);
  p.rectOutline(X0, Y0, W_ALL, H_ALL, 0x2a313b, 1);
  p.rectOutline(100, 38, 1080, 432, 0x242c36, 1);

  p.fillRect(102, 14, 14, 14, mBlue);
  p.fillRect(118, 14, 14, 14, mNavy);
  p.fillRect(134, 14, 14, 14, mRed);
  p.text(156, 21, "M4 GT4", 13, dimLabel, -1);
  if (pageTag && *pageTag) p.text(1176, 21, pageTag, 13, dimLabel, 1);

  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  double rpmFrac = sat(rpm / 7000.0);
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  bool shiftNow = (rpm >= 6200.0) || (hint == 1);

  if (showShiftLeds) {
    const int nTop = 14;
    for (int i = 0; i < nTop; ++i) {
      double lx = 250.0 + i * ((1030.0 - 250.0) / (nTop - 1));
      double thr = (4200.0 + (i / (double)(nTop - 1)) * 2250.0) / 7000.0;
      Color lc = i < 5 ? green : (i < 10 ? neonYel : brightRed);
      bool lit = shiftNow ? true : (rpmFrac >= thr);
      p.ledRound(lx, 21.0, 6.5, lc, lit);
    }
  }

  bool braking = valid(v, 3) && v.v[3] > 0.0;
  bool lowFuel = valid(v, 20) && v.v[20] < 8.0;
  bool hotEng  = (valid(v, 1) && v.v[1] >= 120.0) || (valid(v, 0) && v.v[0] >= 112.0);
  bool wotOn   = valid(v, 2) && v.v[2] >= 90.0;
  double gMag  = (valid(v, 8) && valid(v, 9)) ? sqrt(v.v[8] * v.v[8] + v.v[9] * v.v[9]) : 0.0;
  bool highG   = gMag >= 0.70;
  bool lowBatt = valid(v, 42) && v.v[42] < 40.0;
  bool engOff  = (engineCode(v) == 0);

  const int ys[4] = {104, 198, 292, 386};
  const char *lTags[4] = {p.tr("BRK", "BREMSE"), p.tr("FUEL", "TANK"), p.tr("SHFT", "GANG"), p.tr("ENG", "MOTOR")};
  bool lLit[4]  = {braking, lowFuel, (hint == 1 || hint == 2 || shiftNow), engOff};
  Color lCol[4] = {brightRed, amber, (hint == 2 ? blue : neonYel), amber};
  for (int i = 0; i < 4; ++i) {
    p.ledRound(74.0, ys[i], 8.2, lCol[i], lLit[i]);
    p.text(74.0, ys[i] + 22, lTags[i], 11, 0x8a96a4, 0);
  }
  const char *rTags[4] = {"TEMP", p.tr("WOT", "VOLLGAS"), p.tr("G-HI", "G MAX"), "BATT"};
  bool rLit[4]  = {hotEng, wotOn, highG, lowBatt};
  Color rCol[4] = {brightRed, green, amber, brightRed};
  for (int i = 0; i < 4; ++i) {
    p.ledRound(1206.0, ys[i], 8.2, rCol[i], rLit[i]);
    p.text(1206.0, ys[i] + 22, rTags[i], 11, 0x8a96a4, 0);
  }
}

void drawP0(Canvas &p, const View &v) {
  drawBezel(p, v, true, p.tr("RACE  P0", "SPORT  P0"));
  const int X = 106, Y = 44, Win = 1068, gap = 6;
  const int cw = 204, ch = 122, wMid = 228;
  const int xMid = X + 2 * cw + 2 * gap;
  const int xR1  = xMid + wMid + gap;
  const int xR2  = xR1 + cw + gap;

  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  int gear = valid(v, 4) && v.v[4] >= 1 && v.v[4] <= 12 ? (int)v.v[4] : 0;
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  const char *gNames[] = {"—", "N", "R", "P", "D", "1", "2", "3", "4", "5", "6", "7", "8"};
  bool shiftNow = (rpm >= 6200.0) || (hint == 1);
  bool braking  = valid(v, 3) && v.v[3] > 0.0;
  bool hotOil   = valid(v, 1) && v.v[1] >= 120.0;
  bool hotWater = valid(v, 0) && v.v[0] >= 112.0;

  // Left Row 1: OIL TEMP | COOLANT
  {
    bool hasOil = valid(v, 1);
    double oil = hasOil ? v.v[1] : 0;
    p.dduCell(X, Y, cw, ch, p.tr("OIL TEMP", "ÖLTEMPERATUR"), p.tr("机油 °C", "°C"),
              hotOil ? brightRed : cellBg, hotOil ? 0x991016 : hdrBg, white);
    p.text(X + cw / 2, Y + 72, Num(v, 1, 0).s, 66,
           hotOil ? 0x000000 : (!hasOil ? mutedText : (oil < 65 ? cyan : white)), 0);
  }
  {
    int x2 = X + cw + gap;
    bool hasCool = valid(v, 0);
    double cool = hasCool ? v.v[0] : 0;
    p.dduCell(x2, Y, cw, ch, p.tr("COOLANT", "KÜHLMITTEL"), p.tr("水温 °C", "°C"),
              hotWater ? brightRed : cellBg, hotWater ? 0x991016 : hdrBg, white);
    p.text(x2 + cw / 2, Y + 72, Num(v, 0, 0).s, 66,
           hotWater ? 0x000000 : (!hasCool ? mutedText : (cool < 65 ? cyan : white)), 0);
  }
  // Left Row 2: THROTTLE | BRAKE
  {
    int y2 = Y + ch + gap;
    double thr = valid(v, 2) ? v.v[2] : 0;
    p.dduCell(X, y2, cw, ch, p.tr("THROTTLE", "GASPEDAL"), p.tr("油门 %", "%"));
    p.text(X + cw / 2, y2 + 68, Num(v, 2, 0).s, 66, white, 0);
    p.fillRect(X + 8, y2 + ch - 12, cw - 16, 6, 0x0b0f14);
    int tw = (int)((cw - 16) * sat(thr / 100.0));
    if (tw > 0) p.fillRect(X + 8, y2 + ch - 12, tw, 6, green);
  }
  {
    int x2 = X + cw + gap, y2 = Y + ch + gap;
    double brk = valid(v, 3) ? v.v[3] : 0;
    p.dduCell(x2, y2, cw, ch, p.tr("BRAKE", "BREMSE"), p.tr("制动", ""),
              braking ? brightRed : cellBg, braking ? 0x991016 : hdrBg, white);
    p.text(x2 + cw / 2, y2 + 68, valid(v, 3) ? (braking ? p.tr("ON", "EIN") : p.tr("OFF", "AUS")) : "—", 44,
           braking ? 0x000000 : mutedText, 0);
    p.fillRect(x2 + 8, y2 + ch - 12, cw - 16, 6, braking ? 0x6b0b10 : 0x0b0f14);
    int bw = (int)((cw - 16) * sat(brk));
    if (bw > 0) p.fillRect(x2 + 8, y2 + ch - 12, bw, 6, braking ? white : brightRed);
  }
  // Center: GIANT GEAR
  {
    int hG = 2 * ch + gap;
    p.fillRect(xMid, Y, wMid, hG, 0x0c0f14);
    p.rectOutline(xMid, Y, wMid, hG, shiftNow ? neonYel : 0x455162, shiftNow ? 3 : 2);
    p.fillRect(xMid + 2, Y + 2, wMid - 4, 24, shiftNow ? neonYel : hdrBg);
    p.text(xMid + wMid / 2, Y + 14, shiftNow ? p.tr("SHIFT UP", "HOCHSCHALTEN") : (hint == 2 ? p.tr("DOWNSHIFT", "ZURÜCKSCHALTEN") : p.tr("GEAR", "GANG")),
           13, shiftNow ? 0x000000 : white, 0);
    if (gear >= 5) p.text(xMid + 22, Y + 54, "D", 24, dimLabel, 0);
    p.text(xMid + wMid / 2, Y + 136, gNames[gear], 152, shiftNow ? neonYel : (gear == 2 ? brightRed : white), 0);
  }
  // Right Row 1: TORQUE | POWER
  {
    p.dduCell(xR1, Y, cw, ch, p.tr("TORQUE", "DREHMOMENT"), p.tr("扭矩 Nm", "Nm"));
    p.text(xR1 + cw / 2, Y + 72, Num(v, 6, 0).s, 66, white, 0);
    p.dduCell(xR2, Y, cw, ch, p.tr("POWER", "LEISTUNG"), p.tr("功率 kW", "kW"));
    p.text(xR2 + cw / 2, Y + 72, Num(v, 7, 0).s, 66, white, 0);
  }
  // Right Row 2: G-FORCE | FUEL
  {
    int y2 = Y + ch + gap;
    bool liveG = valid(v, 8) && valid(v, 9);
    double gMag = liveG ? sqrt(v.v[8] * v.v[8] + v.v[9] * v.v[9]) : 0.0;
    double gMax = 0; bool hasMax = false;
    for (int k = 10; k <= 13; ++k) if (valid(v, k)) { hasMax = true; if (v.v[k] > gMax) gMax = v.v[k]; }
    char gb[24], mb[32];
    if (liveG) snprintf(gb, sizeof gb, "%.2f", gMag); else strcpy(gb, "—");
    if (hasMax) snprintf(mb, sizeof mb, "MAX %.2fg", gMax); else strcpy(mb, "MAX —");
    p.dduCell(xR1, y2, cw, ch, p.tr("G-FORCE", "G-KRAFT"), p.tr("加速度 g", "g"));
    p.text(xR1 + cw / 2, y2 + 64, gb, 52, gMag >= 0.7 ? amber : white, 0);
    p.text(xR1 + cw / 2, y2 + 104, mb, 15, amber, 0);

    bool lowF = valid(v, 20) && v.v[20] < 8.0;
    p.dduCell(xR2, y2, cw, ch, p.tr("FUEL", "TANK"), p.tr("余油 L", "L"),
              lowF ? amber : cellBg, lowF ? 0x996000 : hdrBg, lowF ? 0x000000 : white);
    p.text(xR2 + cw / 2, y2 + 72, Num(v, 20, 1).s, 66, lowF ? 0x000000 : white, 0);
  }
  // Row 4: SPEED | ENGINE RPM | BATTERY (%)
  const int yR4 = Y + 250 + gap, hR4 = 98;
  const int wSpd = 352, wRpm = 352, wBat = Win - wSpd - wRpm - 2 * gap;
  {
    p.dduCell(X, yR4, wSpd, hR4, p.tr("SPEED", "TEMPO"), p.tr("车速 km/h", "km/h"));
    p.text(X + wSpd / 2, yR4 + 58, Num(v, 28, 0).s, 66, white, 0);
  }
  {
    int xRpm = X + wSpd + gap;
    bool redRpm = rpm >= 6200.0;
    p.dduCell(xRpm, yR4, wRpm, hR4, p.tr("ENGINE RPM", "DREHZAHL"), p.tr("转速 rpm", "U/min"),
              redRpm ? brightRed : cellBg, redRpm ? 0x991016 : hdrBg, white);
    p.text(xRpm + wRpm / 2, yR4 + 58, Num(v, 46, 0).s, 66, redRpm ? 0x000000 : white, 0);
  }
  {
    int xBat = X + wSpd + wRpm + 2 * gap;
    bool lowB = valid(v, 42) && v.v[42] < 40.0;
    p.dduCell(xBat, yR4, wBat, hR4, p.tr("BATTERY", "BATTERIE"), p.tr("电瓶 %", "%"),
              lowB ? brightRed : cellBg, lowB ? 0x991016 : hdrBg, white);
    p.text(xBat + wBat / 2, yR4 + 58, Num(v, 42, 0).s, 66, lowB ? 0x000000 : white, 0);
  }
  // Row 5: Strictly aligned 3-column status OR full-width RED ALARM BANNER
  const int yR5 = yR4 + hR4 + gap, hR5 = (Y + 416) - yR5;
  if (hotOil || hotWater) {
    p.fillRect(X, yR5, Win, hR5, brightRed);
    p.rectOutline(X, yR5, Win, hR5, white, 2);
    char warn[112];
    if (hotOil)
      snprintf(warn, sizeof warn, p.tr("ALARM  //  HIGH OIL TEMP  %.0f°C  —  CHECK COOLING",
                                     "WARNUNG  //  ÖLTEMPERATUR ZU HOCH  %.0f °C  —  KÜHLUNG PRÜFEN"), v.v[1]);
    else
      snprintf(warn, sizeof warn, p.tr("ALARM  //  HIGH COOLANT TEMP  %.0f°C  —  CHECK COOLING",
                                     "WARNUNG  //  KÜHLMITTEL ZU HEISS  %.0f °C  —  KÜHLUNG PRÜFEN"), v.v[0]);
    p.text(X + Win / 2, yR5 + hR5 / 2, warn, 24, white, 0);
  } else {
    char stBuf[32];
    if (valid(v, 38)) {
      int deg = (int)(fabs(clampedSteer(v)) + 0.5);
      if (deg < 2) strcpy(stBuf, p.tr("STEER  0°", "LENKWINKEL  0°"));
      else snprintf(stBuf, sizeof stBuf, p.tr("STEER  %c%d°", "LENKWINKEL  %c%d°"), v.v[38] > 0 ? 'L' : 'R', deg);
    } else strcpy(stBuf, p.tr("STEER  —", "LENKWINKEL  —"));
    p.fillRect(X, yR5, wSpd, hR5, 0x162230);
    p.fillRect(X, yR5, 6, hR5, mBlue);
    p.rectOutline(X, yR5, wSpd, hR5, 0x2f3c4c, 1);
    p.text(X + wSpd / 2, yR5 + hR5 / 2, stBuf, 24, white, 0);

    int xB2 = X + wSpd + gap;
    p.fillRect(xB2, yR5, wRpm, hR5, cellBg);
    p.rectOutline(xB2, yR5, wRpm, hR5, 0x2f3846, 1);
    char gpk[224];
    snprintf(gpk, sizeof gpk, p.tr("PEAK  B%s  A%s  L%s  R%s", "MAX  B%s  A%s  L%s  R%s"),
             Num(v, 10, 2).s, Num(v, 12, 2).s, Num(v, 11, 2).s, Num(v, 13, 2).s);
    p.text(xB2 + wRpm / 2, yR5 + hR5 / 2, gpk, 18, dimLabel, 0);

    int xB3 = xB2 + wRpm + gap;
    bool alert3 = (hint == 1 || hint == 2);
    Color c3 = hint == 1 ? neonYel : (hint == 2 ? mBlue : 0x13261b);
    Color t3 = hint == 1 ? 0x000000 : white;
    const char *s3 = hint == 1 ? p.tr("SHIFT  ↑ UP", "↑ HOCHSCHALTEN") : (hint == 2 ? p.tr("SHIFT  ↓ DOWN", "↓ ZURÜCKSCHALTEN") : "SYSTEM  OK");
    p.fillRect(xB3, yR5, wBat, hR5, c3);
    if (!alert3) p.fillRect(xB3, yR5, 6, hR5, green);
    p.rectOutline(xB3, yR5, wBat, hR5, alert3 ? c3 : 0x2a4534, 1);
    p.text(xB3 + wBat / 2, yR5 + hR5 / 2, s3, 24, t3, 0);
  }
}

void drawP1(Canvas &p, const View &v) {
  drawBezel(p, v, false, p.tr("STINT  P1", "FAHRT  P1"));
  const int X = 106, Y = 44, Win = 1068, gap = 6;
  bool idleFuel = !valid(v, 24) && valid(v, 25);
  const int wL = 338, hCell = 100;
  bool lowF = valid(v, 20) && v.v[20] < 7.0;
  p.dduCell(X, Y, wL, hCell, p.tr("FUEL ONBOARD", "TANKINHALT"), p.tr("剩余油量 L", "L"),
            lowF ? brightRed : cellBg, lowF ? 0x991016 : hdrBg, white);
  p.text(X + wL / 2, Y + 64, Num(v, 20, 1).s, 66, lowF ? 0x000000 : white, 0);

  p.dduCell(X, Y + hCell + gap, wL, hCell, p.tr("EST RANGE", "REICHWEITE"), p.tr("预计续航 km", "km"));
  p.text(X + wL / 2, Y + hCell + gap + 64, Num(v, 21, 0).s, 66, white, 0);

  p.dduCell(X, Y + 2 * (hCell + gap), wL, hCell, p.tr("INSTANT RATE", "MOMENTANVERBRAUCH"), idleFuel ? p.tr("瞬时 L/h", "L/h") : p.tr("瞬时 L/100", "L/100 km"));
  p.text(X + wL / 2, Y + 2 * (hCell + gap) + 64, idleFuel ? Num(v, 25, 1).s : Num(v, 24, 1).s, 66, neonYel, 0);

  const int xG = X + wL + gap, wG = Win - wL - gap, hG = 3 * hCell + 2 * gap;
  p.dduCell(xG, Y, wG, hG, p.tr("5-MIN CONSUMPTION LOG", "VERBRAUCH DER LETZTEN 5 MINUTEN"), p.tr("近 5 分钟趋势 (L/100)", "L/100 km"));
  const int gx = xG + 46, gy = Y + 36, gw = wG - 64, gh = hG - 62;
  for (int k = 1; k <= 3; ++k) {
    int ly = gy + gh - (int)(gh * (k * 5.0 / 20.0));
    for (int xx = gx; xx < gx + gw; xx += 6) p.fillRect(xx, ly, 3, 1, 0x2c3440);
  }
  const int nB = 30; double bg = 4.0, bw = (gw - bg * (nB - 1)) / nB;
  for (int i = 0; i < nB; ++i) {
    int bx = (int)(gx + i * (bw + bg));
    if (!v.historyOk[i] || !(v.history[i] >= 0.0 && v.history[i] < 1e12)) { p.fillRect(bx, gy + gh - 3, (int)bw, 3, 0x242c36); continue; }
    double val = hi(0.0, lo(20.0, v.history[i]));
    int bh = (int)hi(4.0, (val / 20.0) * gh);
    Color c = val < 7.5 ? green : (val < 12.0 ? neonYel : brightRed);
    p.fillRect(bx, gy + gh - bh, (int)bw, bh, c);
  }
  if (valid(v, 22) && v.v[22] > 0) p.fillRect(gx, gy + gh - (int)(sat(v.v[22] / 20.0) * gh), gw, 2, amber);
  p.text(gx - 8, gy + 6, "20", 11, dimLabel, 1);
  p.text(gx - 8, gy + gh / 2, "10", 11, dimLabel, 1);
  p.text(gx - 8, gy + gh - 2, "0", 11, dimLabel, 1);
  p.text(gx, gy + gh + 13, p.tr("-5m", "-5 min"), 11, mutedText, -1);
  p.text(gx + gw, gy + gh + 13, p.tr("NOW", "JETZT"), 11, dimLabel, 1);

  const int yB = Y + hG + gap, hB = 96;
  const int bw4 = (Win - 3 * gap) / 4;
  char dur[24]; fmtDuration(v, dur, sizeof dur);
  p.dduCell(X, yB, bw4, hB, p.tr("TRIP DIST", "STRECKE"), p.tr("里程 km", "km"));
  p.text(X + bw4 / 2, yB + 60, Num(v, 26, 1).s, 52, white, 0);
  p.dduCell(X + bw4 + gap, yB, bw4, hB, p.tr("STINT TIME", "FAHRZEIT"), p.tr("时长 h:m", "h:min"));
  p.text(X + bw4 + gap + bw4 / 2, yB + 60, dur, 52, white, 0);
  p.dduCell(X + 2 * (bw4 + gap), yB, bw4, hB, p.tr("TRIP AVG", "Ø VERBRAUCH"), p.tr("均耗 L/100", "L/100 km"));
  p.text(X + 2 * (bw4 + gap) + bw4 / 2, yB + 60, Num(v, 22, 1).s, 52, amber, 0);
  int x4 = X + 3 * (bw4 + gap), w4 = Win - 3 * (bw4 + gap);
  p.dduCell(x4, yB, w4, hB, p.tr("FUEL USED", "VERBRAUCHT"), p.tr("已耗 L", "L"));
  p.text(x4 + w4 / 2, yB + 60, Num(v, 23, 2).s, 52, white, 0);
  drawCredit(p, 1172, 464);
}

void drawP2(Canvas &p, const View &v) {
  bool running = valid(v, 29);
  drawBezel(p, v, false, running ? p.tr("TIMING  RUN", "MESSUNG LÄUFT") : p.tr("PERF  P2", "ZEITEN  P2"));
  const int X = 106, Y = 44, H_IN = 412, gap = 6;
  const int wL = 470;
  p.dduCell(X, Y, wL, H_IN, running ? p.tr("0-100 RUNNING", "0–100 km/h · MESSUNG LÄUFT") : p.tr("0-100 km/h ACCEL", "BESCHLEUNIGUNG 0–100 km/h"), p.tr("原厂参考 6.1s", "Werksangabe 6,1 s"),
            cellBg, running ? green : hdrBg, running ? 0x000000 : white);
  char mainT[32];
  if (running) snprintf(mainT, sizeof mainT, "%.2fs", v.v[29]);
  else if (valid(v, 31)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[31]);
  else if (valid(v, 30)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[30]);
  else strcpy(mainT, "—");
  p.text(X + wL / 2, Y + 144, mainT, 104, running ? green : neonYel, 0);

  double spd = valid(v, 28) ? v.v[28] : 0;
  p.fillRect(X + 18, Y + 230, wL - 36, 26, 0x0b0f14);
  p.rectOutline(X + 18, Y + 230, wL - 36, 26, 0x3b4654, 1);
  int fw = (int)((wL - 40) * sat(spd / 100.0));
  if (fw > 0) p.fillRect(X + 20, Y + 232, fw, 22, running ? green : mBlue);
  char sbuf[56]; snprintf(sbuf, sizeof sbuf, "%s km/h", Num(v, 28, 0).s);
  p.text(X + wL / 2, Y + 243, sbuf, 18, white, 0);

  int subW = (wL - 36 - gap) / 2;
  p.dduCell(X + 18, Y + 282, subW, 114, p.tr("BEST", "BESTZEIT"), p.tr("最佳", "s"));
  p.text(X + 18 + subW / 2, Y + 348, Num(v, 31, 2, "s").s, 52, green, 0);
  p.dduCell(X + 18 + subW + gap, Y + 282, subW, 114, p.tr("LAST", "LETZTE ZEIT"), p.tr("上次", "s"));
  p.text(X + 18 + subW + gap + subW / 2, Y + 348, Num(v, 30, 2, "s").s, 52, white, 0);

  const int xR = X + wL + gap, wR = 1068 - wL - gap, rh = (H_IN - 3 * gap) / 4;
  struct Split { const char *en; const char *cn; int id; int prec; const char *u; Color accent; };
  Split sp[4] = {
    {"60–100 km/h", p.tr("中段加速", "Zwischensprint"),     32, 2, "s", cyan},
    {"80–120 km/h", p.tr("高速超车", "Überholbeschleunigung"),     33, 2, "s", green},
    {p.tr("100–0 BRAKE", "100–0 km/h"), p.tr("百公里制动", "Bremsweg"),   34, 1, "m", brightRed},
    {p.tr("1/4 MILE", "¼ MEILE"),    p.tr("四分之一英里", "Zeit aus dem Stand"), 35, 2, "s", amber},
  };
  for (int i = 0; i < 4; ++i) {
    int ry = Y + i * (rh + gap);
    p.fillRect(xR, ry, wR, rh, cellBg);
    p.fillRect(xR, ry, 8, rh, sp[i].accent);
    p.rectOutline(xR, ry, wR, rh, 0x2f3846, 1);
    p.text(xR + 22, ry + 34, sp[i].en, 24, white, -1);
    p.text(xR + 22, ry + 66, sp[i].cn, 15, dimLabel, -1);
    bool has = valid(v, sp[i].id);
    p.text(xR + wR - 18, ry + rh / 2 + 2, has ? Num(v, sp[i].id, sp[i].prec, sp[i].u).s : "—",
           66, has ? white : mutedText, 1);
  }
  drawCredit(p, 1172, 464);
}

void drawP3(Canvas &p, const View &v) {
  drawBezel(p, v, false, p.tr("SYSTEM  P3", "FAHRZEUG  P3"));
  const int X = 106, Y = 44, Win = 1068, H_IN = 412, gap = 6;
  const int wL = 336, wM = 368, wR = Win - wL - wM - 2 * gap;
  const int xM = X + wL + gap, xR = xM + wM + gap;

  p.dduCell(X, Y, wL, H_IN, p.tr("STEERING ANGLE", "LENKWINKEL"), p.tr("方向盘转角", "Grad"));
  double deg = clampedSteer(v);
  double cx = X + wL / 2.0, cy = Y + 178.0, r = 106.0;
  p.ringArc(cx, cy, r, 0, 359, 0x2e3744, 4.0, 235);
  p.fillRect((int)cx - 2, (int)(cy - r - 8), 4, 14, neonYel);
  if (valid(v, 38) && fabs(deg) >= 2.0) {
    double sw = lo(175.0, fabs(deg));
    p.ringArc(cx, cy, r, -90.0, deg > 0 ? -90.0 - sw : -90.0 + sw, blue, 6.5, 255);
  }
  const double rad = 3.141592653589793 / 180.0;
  double rot = -deg * rad, wr = r * 0.64;
  p.ringArc(cx, cy, wr, 0, 359, 0x7b8898, 7.0, 240);
  p.ringArc(cx, cy, wr, -90.0 - deg - 7.0, -90.0 - deg + 7.0, brightRed, 9.0, 255);
  double spk[3] = {170.0, 10.0, 90.0};
  for (int i = 0; i < 3; ++i) {
    double a = spk[i] * rad + rot;
    p.thickLine(cx + 18 * cos(a), cy + 18 * sin(a), cx + (wr - 4) * cos(a), cy + (wr - 4) * sin(a), 0x566270, 6.0);
  }
  p.dot(cx, cy, 19.0, 0x10141a);
  p.ringArc(cx, cy, 19.0, 0, 359, 0x5c6876, 1.5);
  double clampedDeg = hi(-175.0, lo(175.0, deg));
  double topA = (-90.0 - clampedDeg) * rad;
  p.dot(cx + r * cos(topA), cy + r * sin(topA), 6.0, brightRed);
  p.dot(cx + r * cos(topA), cy + r * sin(topA), 3.0, white);

  char stTxt[32];
  if (valid(v, 38)) {
    int d = (int)(fabs(deg) + 0.5);
    if (d < 2) strcpy(stTxt, p.tr("0° 回正", "0° MITTE"));
    else snprintf(stTxt, sizeof stTxt, "%s %d°", deg > 0 ? "L" : "R", d);
  } else strcpy(stTxt, "—");
  p.text(X + wL / 2, Y + 356, stTxt, 52, white, 0);

  const int ch = (H_IN - 3 * gap) / 4;
  p.dduCell(xM, Y, wM, ch, p.tr("AMBIENT TEMP", "AUSSENTEMPERATUR"), p.tr("车外温度 °C", "°C"));
  p.text(xM + wM - 16, Y + 60, Num(v, 39, 1, "°").s, 52, white, 1);

  p.dduCell(xM, Y + ch + gap, wM, ch, p.tr("CABIN TEMP", "INNENTEMPERATUR"), p.tr("车内温度 °C", "°C"));
  p.text(xM + wM - 16, Y + ch + gap + 60, Num(v, 40, 1, "°").s, 52, white, 1);

  p.dduCell(xM, Y + 2 * (ch + gap), wM, ch, p.tr("A/C EVAP", "VERDAMPFER"), p.tr("空调蒸发箱 °C", "°C"));
  p.text(xM + wM - 16, Y + 2 * (ch + gap) + 60, Num(v, 41, 1, "°").s, 52, cyan, 1);

  bool lowB = valid(v, 42) && v.v[42] < 40.0;
  p.dduCell(xM, Y + 3 * (ch + gap), wM, H_IN - 3 * (ch + gap), p.tr("12V BATTERY", "12-V-BATTERIE"), p.tr("电瓶电量 %", "%"),
            lowB ? brightRed : cellBg, lowB ? 0x991016 : hdrBg, white);
  p.text(xM + wM - 16, Y + 3 * (ch + gap) + 60, Num(v, 42, 0, "%").s, 52, lowB ? 0x000000 : green, 1);

  int eng = engineCode(v);
  bool engOn = (eng == 2);
  p.dduCell(xR, Y, wR, 146, p.tr("ENGINE STATE", "MOTORSTATUS"), p.tr("发动机状态", ""),
            engOn ? green : cellBg, engOn ? 0x0e8c3a : hdrBg, engOn ? 0x000000 : white);
  const char *engStr = eng == 2 ? p.tr("RUN  运行中", "LÄUFT") : (eng == 1 ? p.tr("START  启动", "STARTET") : (eng == 0 ? p.tr("OFF  已熄火", "AUS") : "—"));
  p.text(xR + wR / 2, Y + 88, engStr, 32, engOn ? 0x000000 : (eng < 0 ? mutedText : amber), 0);

  p.dduCell(xR, Y + 146 + gap, wR, 126, p.tr("BC AVG FUEL", "BC · Ø VERBRAUCH"), p.tr("长期均耗 L/100", "L/100 km"));
  p.text(xR + wR / 2, Y + 146 + gap + 76, Num(v, 44, 1).s, 66, amber, 0);

  int y3 = Y + 272 + 2 * gap;
  p.dduCell(xR, y3, wR, H_IN - (y3 - Y), p.tr("BC AVG SPEED", "BC · Ø TEMPO"), p.tr("长期均速 km/h", "km/h"));
  p.text(xR + wR / 2, y3 + 76, Num(v, 45, 1).s, 66, white, 0);
  drawCredit(p, 1172, 464);
}
} // namespace gt4

// =====================================================================================================================
// THEME 2: F1 PCU-8D (McLaren Applied) — 15 5-5-5 LEDs, 3+3 wing LEDs, 1px white shared grid, left/right pedal pillars
// =====================================================================================================================
namespace f1 {
const Color white     = 0xffffff;
const Color gridLine  = 0x768290;
const Color majorLine = 0xc8d2dc;
const Color labelCol  = 0x9aa6b4;
const Color mutedText = 0x6b7785;
const Color green     = 0x1ee860;
const Color neonYel   = 0xfff028;
const Color orange    = 0xff8018;
const Color red       = 0xff2228;
const Color cyan      = 0x20d8ff;
const Color blue      = 0x2a68ff;
const Color purple    = 0x7058ff;
const Color magenta   = 0xe848ff;

void drawShell(Canvas &p, const View &v, const char *pageRightTag) {
  const int X0 = 46, Y0 = 4, W_ALL = 1188, H_ALL = 472;
  p.fillRect(X0, Y0, W_ALL, H_ALL, 0x000000, 255);
  p.rectOutline(X0, Y0, W_ALL, H_ALL, 0x2a313b, 1);

  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  double rpmFrac = sat(rpm / 7000.0);
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  bool shiftNow = (rpm >= 6200.0) || (hint == 1);

  const int nLed = 15;
  for (int i = 0; i < nLed; ++i) {
    double lx = 250.0 + i * ((1030.0 - 250.0) / (nLed - 1));
    double thr = (4000.0 + (i / (double)(nLed - 1)) * 2450.0) / 7000.0;
    Color lc = i < 5 ? green : (i < 10 ? red : blue);
    bool lit = shiftNow ? true : (rpmFrac >= thr);
    p.ledRound(lx, 20.0, 6.2, lc, lit);
  }
  if (pageRightTag && *pageRightTag) p.text(1216, 20, pageRightTag, 13, labelCol, 1);
  p.text(64, 20, "PCU-8D", 11, mutedText, -1);

  bool braking = valid(v, 3) && v.v[3] > 0.0;
  bool lowFuel = valid(v, 20) && v.v[20] < 8.0;
  bool hotEng  = (valid(v, 1) && v.v[1] >= 120.0) || (valid(v, 0) && v.v[0] >= 112.0);
  bool wotOn   = valid(v, 2) && v.v[2] >= 90.0;
  bool lowBatt = valid(v, 42) && v.v[42] < 40.0;
  const int wy[3] = {66, 98, 130};
  bool wl[3] = {braking, lowFuel, (hint == 1 || shiftNow)};
  Color wlc[3] = {red, neonYel, neonYel};
  bool wr[3] = {hotEng, (!hotEng && wotOn), lowBatt};
  Color wrc[3] = {red, green, red};
  for (int i = 0; i < 3; ++i) {
    p.ledRound(64.0, wy[i], 5.2, wlc[i], wl[i]);
    p.ledRound(1216.0, wy[i], 5.2, wrc[i], wr[i]);
  }
}

void drawEdgePillars(Canvas &p, const View &v, int yTop, int h) {
  double thr = valid(v, 2) ? sat(v.v[2] / 100.0) : 0.0;
  double brk = valid(v, 3) ? sat(v.v[3]) : 0.0;
  const int xL = 82, xR = 1174, pw = 24;
  p.rectOutline(xL, yTop, pw, h, gridLine, 1);
  p.rectOutline(xR, yTop, pw, h, gridLine, 1);
  const int segs = 16, gap = 2;
  double sh = (h - 4 - gap * (segs - 1)) / (double)segs;
  for (int i = 0; i < segs; ++i) {
    int sy = (int)(yTop + h - 2 - (i + 1) * sh - i * gap);
    int ish = (int)hi(2.0, sh);
    bool litL = thr > 0.005 && (thr * segs > i + 0.15);
    bool litR = brk > 0.005 && (brk * segs > i + 0.15);
    p.fillRect(xL + 2, sy, pw - 4, ish, litL ? green : 0x101814);
    p.fillRect(xR + 2, sy, pw - 4, ish, litR ? red   : 0x1a1012);
  }
  p.text(xL + pw / 2, yTop + h + 11, p.tr("THR", "GAS"), 11, green, 0);
  p.text(xR + pw / 2, yTop + h + 11, p.tr("BRK", "BR."), 11, red, 0);
}

void drawP0(Canvas &p, const View &v) {
  drawShell(p, v, p.tr("RACE  P0", "SPORT  P0"));
  const int X = 112, Y = 40, Win = 1056, H_IN = 412;
  drawEdgePillars(p, v, Y, H_IN);

  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  int gear = valid(v, 4) && v.v[4] >= 1 && v.v[4] <= 12 ? (int)v.v[4] : 0;
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  const char *gNames[] = {"—", "N", "R", "P", "D", "1", "2", "3", "4", "5", "6", "7", "8"};
  bool shiftNow = (rpm >= 6200.0) || (hint == 1);
  bool braking  = valid(v, 3) && v.v[3] > 0.0;
  bool hotOil   = valid(v, 1) && v.v[1] >= 120.0;
  bool hotWater = valid(v, 0) && v.v[0] >= 112.0;

  p.rectOutline(X, Y, Win, H_IN, majorLine, 1);
  const int wL = 362, wM = 332, wR = 362;
  const int xM = X + wL, xR = xM + wM;
  p.fillRect(xM, Y, 1, H_IN, majorLine);
  p.fillRect(xR, Y, 1, H_IN, majorLine);

  {
    const int rh = 96;
    if (hotOil) p.fillRect(X + 1, Y + 1, wL - 1, rh - 1, red);
    p.text(X + 12, Y + 22, p.tr("TOIL", "MOTORÖL"), 15, hotOil ? 0x000000 : labelCol, -1);
    p.text(X + 12, Y + 48, p.tr("机油 °C", "°C"), 15, hotOil ? 0x000000 : mutedText, -1);
    bool hasOil = valid(v, 1);
    double oil = hasOil ? v.v[1] : 0;
    p.text(X + wL - 14, Y + 50, Num(v, 1, 0, "°").s, 66, hotOil ? 0x000000 : (!hasOil ? mutedText : (oil < 65 ? cyan : white)), 1);
    p.fillRect(X, Y + rh, wL, 1, gridLine);
  }
  {
    const int y2 = Y + 96, rh = 96;
    if (hotWater) p.fillRect(X + 1, y2 + 1, wL - 1, rh - 1, red);
    p.text(X + 12, y2 + 22, p.tr("TWATER", "KÜHLMITTEL"), 15, hotWater ? 0x000000 : labelCol, -1);
    p.text(X + 12, y2 + 48, p.tr("水温 °C", "°C"), 15, hotWater ? 0x000000 : mutedText, -1);
    bool hasCool = valid(v, 0);
    double cool = hasCool ? v.v[0] : 0;
    p.text(X + wL - 14, y2 + 50, Num(v, 0, 0, "°").s, 66, hotWater ? 0x000000 : (!hasCool ? mutedText : (cool < 65 ? cyan : white)), 1);
    p.fillRect(X, y2 + rh, wL, 1, gridLine);
  }
  {
    const int y3 = Y + 192, rh = 130;
    p.text(X + 12, y3 + 18, p.tr("G-FORCE", "G-KRAFT"), 13, labelCol, -1);
    const double rcx = X + 82.0, rcy = y3 + 74.0, rr = 46.0;
    for (int a = 0; a < 360; a += 6) {
      double ra = a * 0.0174532925;
      p.dot(rcx + rr * cos(ra), rcy + rr * sin(ra), 0.9, 0x586472, 220);
      if (a % 12 == 0) p.dot(rcx + rr * 0.5 * cos(ra), rcy + rr * 0.5 * sin(ra), 0.8, 0x3b4450, 200);
    }
    p.fillRect((int)(rcx - rr), (int)rcy, (int)(rr * 2), 1, 0x485260);
    p.fillRect((int)rcx, (int)(rcy - rr), 1, (int)(rr * 2), 0x485260);
    bool liveG = valid(v, 8) && valid(v, 9);
    double gx = liveG ? v.v[8] : 0, gyv = liveG ? v.v[9] : 0, gMag = sqrt(gx * gx + gyv * gyv);
    if (liveG) {
      double sc = rr / hi(1.5, gMag);
      double px = rcx - gx * sc, py = rcy + gyv * sc;
      p.dot(px, py, 8.0, red, gMag > 0.35 ? 140 : 45);
      p.dot(px, py, 4.5, white, 255);
    }
    char gBuf[24];
    if (liveG) snprintf(gBuf, sizeof gBuf, "%.2fg", gMag); else strcpy(gBuf, "—");
    p.text(X + wL - 20, y3 + 52, gBuf, 52, gMag >= 0.7 ? neonYel : green, 1);
    double gMax = 0; bool hasMax = false;
    for (int k = 10; k <= 13; ++k) if (valid(v, k)) { hasMax = true; if (v.v[k] > gMax) gMax = v.v[k]; }
    char gmBuf[32];
    if (hasMax) snprintf(gmBuf, sizeof gmBuf, "MAX %.2fg", gMax); else strcpy(gmBuf, "MAX —");
    p.text(X + wL - 20, y3 + 100, gmBuf, 18, orange, 1);
    p.fillRect(X, y3 + rh, wL, 1, gridLine);
  }
  {
    const int y4 = Y + 322, rh = H_IN - 322, hw = wL / 2;
    p.fillRect(X + hw, y4, 1, rh, gridLine);
    if (braking) {
      p.fillRect(X + 1, y4 + 1, hw - 1, rh - 2, red);
      p.text(X + 10, y4 + 16, p.tr("BRAKE", "BREMSE"), 13, 0x000000, -1);
      p.text(X + hw / 2, y4 + 54, p.tr("ON", "EIN"), 44, 0x000000, 0);
    } else {
      p.text(X + 10, y4 + 16, p.tr("BRAKE", "BREMSE"), 13, labelCol, -1);
      p.text(X + hw / 2, y4 + 54, valid(v, 3) ? p.tr("OFF", "AUS") : "—", 38, mutedText, 0);
    }
    p.text(X + hw + 10, y4 + 16, p.tr("STEER", "LENKWINKEL"), 13, labelCol, -1);
    char stBuf[24];
    if (valid(v, 38)) {
      int deg = (int)(fabs(clampedSteer(v)) + 0.5);
      if (deg < 2) strcpy(stBuf, "0°");
      else snprintf(stBuf, sizeof stBuf, "%c%d°", v.v[38] > 0 ? 'L' : 'R', deg);
    } else strcpy(stBuf, "—");
    p.text(X + hw + hw / 2, y4 + 54, stBuf, 38, cyan, 0);
  }

  // Center Tower
  {
    const int h1 = 78;
    bool redRpm = rpm >= 6200.0;
    if (redRpm) p.fillRect(xM + 1, Y + 1, wM - 1, h1 - 1, red);
    p.text(xM + 10, Y + 16, p.tr("RPM", "U/min"), 13, redRpm ? 0x000000 : labelCol, -1);
    p.text(xM + wM / 2, Y + 42, Num(v, 46, 0).s, 66, redRpm ? 0x000000 : orange, 0);
    p.fillRect(xM, Y + h1, wM, 1, majorLine);
  }
  {
    const int yG = Y + 78, hG = 200;
    if (gear >= 5) p.text(xM + 20, yG + 28, "D", 24, labelCol, -1);
    p.text(xM + wM / 2, yG + 104, gNames[gear], 152, shiftNow ? neonYel : (gear == 2 ? red : white), 0);
    p.fillRect(xM, yG + hG, wM, 1, majorLine);
  }
  {
    const int yB = Y + 278, hB = 44;
    Color bg = hint == 1 ? neonYel : (hint == 2 ? cyan : purple);
    Color fg = (hint == 1 || hint == 2) ? 0x000000 : white;
    const char *txt = hint == 1 ? p.tr("↑ SHIFT  升挡", "↑ HOCHSCHALTEN") : (hint == 2 ? p.tr("↓ DOWN  降挡", "↓ ZURÜCKSCHALTEN") : "SPORT  //  JCW");
    p.fillRect(xM + 1, yB + 1, wM - 1, hB - 1, bg);
    p.text(xM + wM / 2, yB + hB / 2, txt, 24, fg, 0);
    p.fillRect(xM, yB + hB, wM, 1, majorLine);
  }
  {
    const int yS = Y + 322, hS = H_IN - 322;
    p.text(xM + 10, yS + 16, p.tr("SPEED", "TEMPO"), 13, labelCol, -1);
    p.text(xM + wM - 10, yS + 16, "km/h", 13, mutedText, 1);
    p.text(xM + wM / 2, yS + hS / 2 + 8, Num(v, 28, 0).s, 66, white, 0);
  }

  // Right 6-row PCU-8D stack (real CDS: v[24]=instant L/100 or v[25]=idle L/h; v[22]=trip avg; v[42]=battery %)
  bool idleFuel = !valid(v, 24) && valid(v, 25);
  struct KVRow { const char *tag; const char *detail; const char *unit; char val[48]; Color vCol; };
  const char *per100 = p.tr("L/100", "L/100 km");
  KVRow rows[6] = {
    {p.tr("TRQ", "MOTOR"), p.tr("扭矩", "Drehmoment"), "Nm", "", neonYel},
    {p.tr("PWR", "MOTOR"), p.tr("功率", "Leistung"), "kW", "", white},
    {p.tr("FUEL", "TANK"), p.tr("余油", "Restinhalt"), "L", "", white},
    {p.tr("INST", "AKTUELL"), p.tr("瞬时", "Verbrauch"), idleFuel ? "L/h" : per100, "", orange},
    {p.tr("AVG", "Ø FAHRT"), p.tr("均耗", "Verbrauch"), per100, "", cyan},
    {"BATT", p.tr("电瓶", "Ladestand"), "%", "", (valid(v,42) && v.v[42] < 40.0) ? red : green}
  };
  snprintf(rows[0].val, sizeof rows[0].val, "%s", Num(v, 6, 0).s);
  snprintf(rows[1].val, sizeof rows[1].val, "%s", Num(v, 7, 0).s);
  snprintf(rows[2].val, sizeof rows[2].val, "%s", Num(v, 20, 1).s);
  snprintf(rows[3].val, sizeof rows[3].val, "%s", idleFuel ? Num(v, 25, 1).s : Num(v, 24, 1).s);
  snprintf(rows[4].val, sizeof rows[4].val, "%s", Num(v, 22, 1).s);
  snprintf(rows[5].val, sizeof rows[5].val, "%s", Num(v, 42, 0).s);

  for (int i = 0; i < 6; ++i) {
    int ry0 = Y + (i * H_IN) / 6;
    int ry1 = Y + ((i + 1) * H_IN) / 6;
    int rh = ry1 - ry0;
    if (i > 0) p.fillRect(xR, ry0, wR, 1, gridLine);
    p.fillRect(xR + 108, ry0, 1, rh, gridLine);
    p.text(xR + 10, ry0 + 22, rows[i].tag, 18, labelCol, -1);
    p.text(xR + 10, ry0 + 48, rows[i].detail, 15, mutedText, -1);
    p.text(xR + wR - 64, ry0 + rh / 2 + 2, rows[i].val, 52, rows[i].vCol, 1);
    p.text(xR + wR - 56, ry0 + rh / 2 + 12, rows[i].unit, 13, mutedText, -1);
  }
}

void drawP1(Canvas &p, const View &v) {
  drawShell(p, v, p.tr("FUEL  P1", "FAHRT  P1"));
  const int X = 82, Y = 40, Win = 1116, H_IN = 414;
  p.rectOutline(X, Y, Win, H_IN, majorLine, 1);
  bool idleFuel = !valid(v, 24) && valid(v, 25);
  const int wL = 370, hTop = 316, xR = X + wL, wR = Win - wL;
  p.fillRect(xR, Y, 1, hTop, majorLine);
  p.fillRect(X, Y + hTop, Win, 1, majorLine);

  for (int i = 0; i < 3; ++i) {
    int ry = Y + (i * hTop) / 3, rh = ((i + 1) * hTop) / 3 - (i * hTop) / 3;
    if (i > 0) p.fillRect(X, ry, wL, 1, gridLine);
    if (i == 0) {
      bool lowF = valid(v, 20) && v.v[20] < 7.0;
      if (lowF) p.fillRect(X + 1, ry + 1, wL - 1, rh - 1, red);
      p.text(X + 12, ry + 26, p.tr("ONBOARD", "TANKINHALT"), 18, lowF ? 0x000000 : labelCol, -1);
      p.text(X + 12, ry + 56, p.tr("剩余油量 L", "L"), 15, lowF ? 0x000000 : mutedText, -1);
      p.text(X + wL - 16, ry + rh / 2 + 4, Num(v, 20, 1).s, 66, lowF ? 0x000000 : white, 1);
    } else if (i == 1) {
      p.text(X + 12, ry + 26, p.tr("RANGE", "REICHWEITE"), 18, labelCol, -1);
      p.text(X + 12, ry + 56, p.tr("预计续航 km", "km"), 15, mutedText, -1);
      p.text(X + wL - 16, ry + rh / 2 + 4, Num(v, 21, 0).s, 66, cyan, 1);
    } else {
      p.text(X + 12, ry + 26, p.tr("INST", "MOMENTAN"), 18, labelCol, -1);
      p.text(X + 12, ry + 56, idleFuel ? p.tr("瞬时 L/h", "L/h") : p.tr("瞬时 L/100", "L/100 km"), 15, mutedText, -1);
      p.text(X + wL - 16, ry + rh / 2 + 4, idleFuel ? Num(v, 25, 1).s : Num(v, 24, 1).s, 66, neonYel, 1);
    }
  }

  p.text(xR + 14, Y + 20, p.tr("5-MIN CONSUMPTION TRACE (L/100)", "VERBRAUCH (L/100 km)"), 13, labelCol, -1);
  p.text(X + Win - 14, Y + 20, p.tr("近 5 分钟趋势", "Letzte 5 Minuten"), 15, mutedText, 1);
  const int gx = xR + 48, gy = Y + 42, gw = wR - 66, gh = hTop - 72;
  for (int k = 1; k <= 3; ++k) {
    int ly = gy + gh - (int)(gh * (k * 5.0 / 20.0));
    for (int xx = gx; xx < gx + gw; xx += 6) p.fillRect(xx, ly, 3, 1, 0x2c3440);
  }
  const int nB = 30; double bg = 4.0, bw = (gw - bg * (nB - 1)) / nB;
  for (int i = 0; i < nB; ++i) {
    int bx = (int)(gx + i * (bw + bg));
    if (!v.historyOk[i] || !(v.history[i] >= 0.0 && v.history[i] < 1e12)) { p.fillRect(bx, gy + gh - 3, (int)bw, 3, 0x202630); continue; }
    double val = hi(0.0, lo(20.0, v.history[i]));
    int bh = (int)hi(4.0, (val / 20.0) * gh);
    Color c = val < 7.5 ? green : (val < 12.0 ? neonYel : red);
    p.fillRect(bx, gy + gh - bh, (int)bw, bh, c);
  }
  if (valid(v, 22) && v.v[22] > 0) p.fillRect(gx, gy + gh - (int)(sat(v.v[22] / 20.0) * gh), gw, 2, magenta);
  p.text(gx - 8, gy + 6, "20", 11, labelCol, 1);
  p.text(gx - 8, gy + gh / 2, "10", 11, labelCol, 1);
  p.text(gx - 8, gy + gh - 2, "0", 11, labelCol, 1);
  p.text(gx, Y + hTop - 12, p.tr("-5m", "-5 min"), 11, mutedText, -1);
  p.text(gx + gw, Y + hTop - 12, p.tr("NOW", "JETZT"), 11, labelCol, 1);

  const int yB = Y + hTop, hB = H_IN - hTop, bw4 = Win / 4;
  char dur[24]; fmtDuration(v, dur, sizeof dur);
  Num n0(v, 26, 1), n2(v, 22, 1), n3(v, 23, 2);
  const char *tags[4] = {p.tr("TRIP DIST (km)", "STRECKE (km)"), p.tr("DURATION (h:m)", "FAHRZEIT (h:min)"), p.tr("TRIP AVG (L/100)", "Ø VERBRAUCH (L/100 km)"), p.tr("FUEL USED (L)", "VERBRAUCHT (L)")};
  const char *vals[4] = {n0.s, dur, n2.s, n3.s};
  Color cols[4] = {white, white, magenta, orange};
  for (int i = 0; i < 4; ++i) {
    int bx = X + i * bw4;
    if (i > 0) p.fillRect(bx, yB, 1, hB, gridLine);
    p.text(bx + 12, yB + 18, tags[i], 13, labelCol, -1);
    p.text(bx + bw4 / 2, yB + 60, vals[i], 52, cols[i], 0);
  }
  drawCredit(p, 1196, 464);
}

void drawP2(Canvas &p, const View &v) {
  bool running = valid(v, 29);
  drawShell(p, v, running ? p.tr("RUN  P2", "MESSUNG  P2") : p.tr("TIMING  P2", "ZEITEN  P2"));
  const int X = 82, Y = 40, Win = 1116, H_IN = 414;
  p.rectOutline(X, Y, Win, H_IN, majorLine, 1);
  const int wL = 496, xR = X + wL, wR = Win - wL;
  p.fillRect(xR, Y, 1, H_IN, majorLine);

  if (running) {
    p.fillRect(X + 1, Y + 1, wL - 1, 38, green);
    p.text(X + wL / 2, Y + 20, p.tr("RUNNING  //  0–100 km/h", "MESSUNG LÄUFT  //  0–100 km/h"), 18, 0x000000, 0);
  } else {
    p.text(X + 14, Y + 20, p.tr("0–100 km/h ACCEL", "BESCHLEUNIGUNG 0–100 km/h"), 15, labelCol, -1);
    p.text(X + wL - 14, Y + 20, p.tr("REF 6.1s", "WERK 6,1 s"), 13, mutedText, 1);
  }
  char mainT[32];
  if (running) snprintf(mainT, sizeof mainT, "%.2fs", v.v[29]);
  else if (valid(v, 31)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[31]);
  else if (valid(v, 30)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[30]);
  else strcpy(mainT, "—");
  p.text(X + wL / 2, Y + 142, mainT, 104, running ? green : neonYel, 0);

  double spd = valid(v, 28) ? v.v[28] : 0;
  p.rectOutline(X + 18, Y + 224, wL - 36, 28, gridLine, 1);
  int fw = (int)((wL - 40) * sat(spd / 100.0));
  if (fw > 0) p.fillRect(X + 20, Y + 226, fw, 24, running ? green : blue);
  char sbuf[56]; snprintf(sbuf, sizeof sbuf, "%s km/h", Num(v, 28, 0).s);
  p.text(X + wL / 2, Y + 238, sbuf, 18, white, 0);

  p.fillRect(X, Y + 282, wL, 1, gridLine);
  p.fillRect(X + wL / 2, Y + 282, 1, H_IN - 282, gridLine);
  p.text(X + 14, Y + 302, p.tr("BEST  最佳", "BESTZEIT"), 15, magenta, -1);
  p.text(X + wL / 4, Y + 358, Num(v, 31, 2, "s").s, 52, magenta, 0);
  p.text(X + wL / 2 + 14, Y + 302, p.tr("LAST  上次", "LETZTE ZEIT"), 15, cyan, -1);
  p.text(X + (wL * 3) / 4, Y + 358, Num(v, 30, 2, "s").s, 52, cyan, 0);

  struct Split { const char *en; const char *cn; int id; int prec; const char *u; Color col; };
  Split sp[4] = {
    {"60–100 km/h", p.tr("中段加速", "Zwischensprint"),     32, 2, "s", cyan},
    {"80–120 km/h", p.tr("高速超车", "Überholbeschleunigung"),     33, 2, "s", green},
    {p.tr("100–0 BRAKE", "100–0 km/h"), p.tr("百公里制动", "Bremsweg"),   34, 1, "m", red},
    {p.tr("1/4 MILE", "¼ MEILE"),    p.tr("四分之一英里", "Zeit aus dem Stand"), 35, 2, "s", magenta},
  };
  for (int i = 0; i < 4; ++i) {
    int ry0 = Y + (i * H_IN) / 4, rh = ((i + 1) * H_IN) / 4 - (i * H_IN) / 4;
    if (i > 0) p.fillRect(xR, ry0, wR, 1, gridLine);
    p.text(xR + 18, ry0 + 34, sp[i].en, 24, labelCol, -1);
    p.text(xR + 18, ry0 + 68, sp[i].cn, 15, mutedText, -1);
    bool has = valid(v, sp[i].id);
    p.text(xR + wR - 20, ry0 + rh / 2 + 2, has ? Num(v, sp[i].id, sp[i].prec, sp[i].u).s : "—",
           66, has ? sp[i].col : mutedText, 1);
  }
  drawCredit(p, 1196, 464);
}

void drawP3(Canvas &p, const View &v) {
  drawShell(p, v, p.tr("SYS  P3", "FAHRZEUG  P3"));
  const int X = 82, Y = 40, Win = 1116, H_IN = 414;
  p.rectOutline(X, Y, Win, H_IN, majorLine, 1);
  const int wL = 376, wM = 384, wR = Win - wL - wM;
  const int xM = X + wL, xR = xM + wM;
  p.fillRect(xM, Y, 1, H_IN, majorLine);
  p.fillRect(xR, Y, 1, H_IN, majorLine);

  p.text(X + 14, Y + 20, p.tr("STEERING", "LENKWINKEL"), 15, labelCol, -1);
  p.text(X + wL - 14, Y + 20, p.tr("方向盘转角", "Grad"), 15, mutedText, 1);
  double deg = clampedSteer(v);
  double cx = X + wL / 2.0, cy = Y + 166.0, r = 106.0;
  p.ringArc(cx, cy, r, 0, 359, 0x3b4654, 3.5, 235);
  p.fillRect((int)cx - 2, (int)(cy - r - 8), 4, 14, neonYel);
  if (valid(v, 38) && fabs(deg) >= 2.0) {
    double sw = lo(175.0, fabs(deg));
    p.ringArc(cx, cy, r, -90.0, deg > 0 ? -90.0 - sw : -90.0 + sw, cyan, 6.0, 255);
  }
  const double rad = 3.141592653589793 / 180.0;
  double rot = -deg * rad, wr = r * 0.64;
  p.ringArc(cx, cy, wr, 0, 359, 0x7b8898, 6.5, 240);
  p.ringArc(cx, cy, wr, -90.0 - deg - 7.0, -90.0 - deg + 7.0, red, 8.5, 255);
  double spk[3] = {170.0, 10.0, 90.0};
  for (int i = 0; i < 3; ++i) {
    double a = spk[i] * rad + rot;
    p.thickLine(cx + 18 * cos(a), cy + 18 * sin(a), cx + (wr - 4) * cos(a), cy + (wr - 4) * sin(a), 0x566270, 5.5);
  }
  p.dot(cx, cy, 19.0, 0x10141a);
  p.ringArc(cx, cy, 19.0, 0, 359, 0x5c6876, 1.5);
  double clampedDeg = hi(-175.0, lo(175.0, deg));
  double topA = (-90.0 - clampedDeg) * rad;
  p.dot(cx + r * cos(topA), cy + r * sin(topA), 6.0, red);
  p.dot(cx + r * cos(topA), cy + r * sin(topA), 3.0, white);
  p.fillRect(X, Y + 306, wL, 1, gridLine);
  char stTxt[32];
  if (valid(v, 38)) {
    int d = (int)(fabs(deg) + 0.5);
    if (d < 2) strcpy(stTxt, p.tr("0° 回正", "0° MITTE"));
    else snprintf(stTxt, sizeof stTxt, "%s %d°", deg > 0 ? "L" : "R", d);
  } else strcpy(stTxt, "—");
  p.text(X + wL / 2, Y + 362, stTxt, 52, cyan, 0);

  struct TSpec { const char *en; const char *cn; int id; Color col; };
  TSpec ts[3] = {
    {p.tr("EXTERNAL", "AUSSEN"), p.tr("车外温度", "Lufttemperatur °C"),   39, cyan},
    {p.tr("INTERIOR", "INNEN"), p.tr("车内温度", "Innenraum °C"),   40, neonYel},
    {p.tr("A/C EVAP", "VERDAMPFER"), p.tr("空调蒸发箱", "Klimaanlage °C"), 41, white},
  };
  for (int i = 0; i < 3; ++i) {
    int ty = Y + (i * H_IN) / 3, th = ((i + 1) * H_IN) / 3 - (i * H_IN) / 3;
    if (i > 0) p.fillRect(xM, ty, wM, 1, gridLine);
    p.text(xM + 16, ty + 42, ts[i].en, 24, labelCol, -1);
    p.text(xM + 16, ty + 78, ts[i].cn, 15, mutedText, -1);
    p.text(xM + wM - 16, ty + th / 2 + 4, Num(v, ts[i].id, 1, "°").s, 66, ts[i].col, 1);
  }

  int eng = engineCode(v);
  bool engOn = (eng == 2);
  const int hE = 126, hB = 140;
  if (engOn) p.fillRect(xR + 1, Y + 1, wR - 2, hE - 1, green);
  p.text(xR + 14, Y + 20, p.tr("ENGINE", "MOTOR"), 13, engOn ? 0x000000 : labelCol, -1);
  const char *engStr = eng == 2 ? p.tr("RUN  运行中", "LÄUFT") : (eng == 1 ? p.tr("START  启动", "STARTET") : (eng == 0 ? p.tr("OFF  已熄火", "AUS") : "—"));
  p.text(xR + wR / 2, Y + 72, engStr, 32, engOn ? 0x000000 : (eng < 0 ? mutedText : orange), 0);
  p.fillRect(xR, Y + hE, wR, 1, majorLine);

  bool lowB = valid(v, 42) && v.v[42] < 40.0;
  if (lowB) p.fillRect(xR + 1, Y + hE + 1, wR - 2, hB - 1, red);
  p.text(xR + 14, Y + hE + 20, p.tr("12V BATT", "12-V-BATTERIE"), 13, lowB ? 0x000000 : labelCol, -1);
  p.text(xR + wR / 2, Y + hE + 80, Num(v, 42, 0, "%").s, 66, lowB ? 0x000000 : green, 0);
  p.fillRect(xR, Y + hE + hB, wR, 1, majorLine);

  const int yBC = Y + hE + hB, hBC = H_IN - hE - hB;
  p.fillRect(xR + wR / 2, yBC, 1, hBC, gridLine);
  p.text(xR + wR / 4, yBC + 26, p.tr("BC AVG", "Ø L/100 km"), 13, labelCol, 0);
  p.text(xR + wR / 4, yBC + 84, Num(v, 44, 1).s, 52, magenta, 0);
  p.text(xR + (wR * 3) / 4, yBC + 26, p.tr("BC SPD", "Ø km/h"), 13, labelCol, 0);
  p.text(xR + (wR * 3) / 4, yBC + 84, Num(v, 45, 1).s, 52, cyan, 0);
  drawCredit(p, 1196, 464);
}
} // namespace f1

// =====================================================================================================================
// THEME 3: WRC RALLY1 (STAGE MODE) — 12 chunky shift blocks, 3px unbroken white grid, 184px green->red flip gear
// =====================================================================================================================
namespace wrc {
const Color white     = 0xffffff;
const Color heavyLine = 0xd4dce4;
const Color subLine   = 0x45505e;
const Color labelCol  = 0xa4b0be;
const Color mutedText = 0x6c7886;
const Color rallyGrn  = 0x18f060;
const Color rallyYel  = 0xffdc14;
const Color rallyRed  = 0xff2226;
const Color rallyBlu  = 0x1ea8ff;
const Color rallyOrg  = 0xff7c18;
const Color magenta   = 0xe44aff;

void drawShell(Canvas &p, const View &v, bool showShiftBlocks, const char *rightTag) {
  const int X0 = 46, Y0 = 4, W_ALL = 1188, H_ALL = 472;
  p.fillRect(X0, Y0, W_ALL, H_ALL, 0x000000, 255);
  p.rectOutline(X0, Y0, W_ALL, H_ALL, 0x303844, 1);

  int gear = valid(v, 4) && v.v[4] >= 1 && v.v[4] <= 12 ? (int)v.v[4] : 0;
  bool stageMode = (gear >= 4) || (valid(v, 28) && v.v[28] >= 5.0);
  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  double rpmFrac = sat(rpm / 7000.0);
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  bool shiftNow = (rpm >= 6200.0) || (hint == 1);

  p.fillRect(X0 + 14, Y0 + 8, 128, 30, stageMode ? rallyGrn : rallyYel);
  p.text(X0 + 78, Y0 + 23, stageMode ? p.tr("STAGE", "ETAPPE") : p.tr("ROAD", "STRASSE"), 24, 0x000000, 0);

  if (showShiftBlocks) {
    const int nBlk = 12, gap = 8, xStart = 204, span = 872;
    const int bw = (span - gap * (nBlk - 1)) / nBlk;
    for (int i = 0; i < nBlk; ++i) {
      int bx = xStart + i * (bw + gap);
      double thr = (3800.0 + (i / (double)(nBlk - 1)) * 2650.0) / 7000.0;
      Color bc = i < 4 ? rallyGrn : (i < 8 ? rallyYel : rallyRed);
      bool lit = shiftNow ? true : (rpmFrac >= thr);
      if (shiftNow) bc = rallyRed;
      p.fillRect(bx, Y0 + 9, bw, 28, lit ? bc : 0x181d24);
      p.rectOutline(bx, Y0 + 9, bw, 28, lit ? white : 0x323b48, 1);
    }
  } else {
    p.text(X0 + W_ALL / 2, Y0 + 23, p.tr("WRC  RALLY  TELEMETRY", "WRC  RALLYE  TELEMETRIE"), 18, white, 0);
  }

  if (rightTag && *rightTag) {
    p.fillRect(X0 + W_ALL - 142, Y0 + 8, 128, 30, 0x1c222a);
    p.rectOutline(X0 + W_ALL - 142, Y0 + 8, 128, 30, 0x525e6e, 1);
    p.text(X0 + W_ALL - 78, Y0 + 23, rightTag, 18, white, 0);
  }
}

void drawP0(Canvas &p, const View &v) {
  drawShell(p, v, true, "WRC P0");
  const int X = 60, Y = 48, Win = 1160, H_IN = 418;
  double rpm = valid(v, 46) ? v.v[46] : 0.0;
  int gear = valid(v, 4) && v.v[4] >= 1 && v.v[4] <= 12 ? (int)v.v[4] : 0;
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  const char *gNames[] = {"—", "N", "R", "P", "D", "1", "2", "3", "4", "5", "6", "7", "8"};
  bool stageMode = (gear >= 4) || (valid(v, 28) && v.v[28] >= 5.0);
  bool shiftNow  = (rpm >= 6200.0) || (hint == 1);
  bool braking   = valid(v, 3) && v.v[3] > 0.0;
  bool hotOil    = valid(v, 1) && v.v[1] >= 120.0;
  bool hotWater  = valid(v, 0) && v.v[0] >= 112.0;

  p.rectOutline(X, Y, Win, H_IN, heavyLine, 3);
  const int wL = 376, wM = 408, wR = Win - wL - wM;
  const int xM = X + wL, xR = xM + wM;
  p.fillRect(xM, Y, 3, H_IN, heavyLine);
  p.fillRect(xR, Y, 3, H_IN, heavyLine);

  {
    const int h1 = 154;
    p.text(X + 16, Y + 22, p.tr("SPEED", "TEMPO"), 18, rallyYel, -1);
    p.text(X + wL - 14, Y + 22, p.tr("车速 km/h", "km/h"), 15, labelCol, 1);
    p.text(X + wL / 2, Y + 94, Num(v, 28, 0).s, 96, white, 0);
    p.fillRect(X, Y + h1, wL, 3, heavyLine);
  }
  {
    const int y2 = Y + 154, h2 = 138, hw = wL / 2;
    p.fillRect(X + hw, y2, 2, h2, subLine);
    if (hotOil) p.fillRect(X + 3, y2 + 3, hw - 3, h2 - 3, rallyRed);
    p.text(X + 14, y2 + 22, p.tr("OIL", "ÖL"), 18, hotOil ? 0x000000 : rallyYel, -1);
    p.text(X + hw - 10, y2 + 22, p.tr("机油", "°C"), 15, hotOil ? 0x000000 : labelCol, 1);
    p.text(X + hw / 2, y2 + 86, Num(v, 1, 0, "°").s, 66, hotOil ? 0x000000 : white, 0);

    if (hotWater) p.fillRect(X + hw + 2, y2 + 3, hw - 5, h2 - 3, rallyRed);
    p.text(X + hw + 14, y2 + 22, p.tr("WTR", "KÜHLMITTEL"), 18, hotWater ? 0x000000 : rallyBlu, -1);
    p.text(X + wL - 12, y2 + 22, p.tr("水温", "°C"), 15, hotWater ? 0x000000 : labelCol, 1);
    p.text(X + hw + hw / 2, y2 + 86, Num(v, 0, 0, "°").s, 66, hotWater ? 0x000000 : white, 0);
    p.fillRect(X, y2 + h2, wL, 3, heavyLine);
  }
  {
    const int y3 = Y + 292, h3 = H_IN - 292;
    double thr = valid(v, 2) ? sat(v.v[2] / 100.0) : 0.0;
    double brk = valid(v, 3) ? sat(v.v[3]) : 0.0;
    p.text(X + 14, y3 + 28, p.tr("THR", "GAS"), 18, rallyGrn, -1);
    p.fillRect(X + 74, y3 + 14, 214, 28, 0x121c16);
    p.rectOutline(X + 74, y3 + 14, 214, 28, 0x354a3e, 1);
    int tw = (int)(210 * thr);
    if (tw > 0) p.fillRect(X + 76, y3 + 16, tw, 24, rallyGrn);
    p.text(X + wL - 14, y3 + 28, Num(v, 2, 0, "%").s, 24, white, 1);

    int yb = y3 + h3 / 2;
    p.fillRect(X + 3, yb, wL - 3, 1, subLine);
    if (braking) p.fillRect(X + 3, yb + 1, wL - 3, h3 - h3 / 2 - 4, rallyRed);
    p.text(X + 14, yb + 30, p.tr("BRK", "BREMSE"), p.german ? 13 : 18, braking ? 0x000000 : rallyRed, -1);
    p.fillRect(X + 74, yb + 16, 214, 28, braking ? 0x700c10 : 0x1c1214);
    int bw = (int)(210 * brk);
    if (bw > 0) p.fillRect(X + 76, yb + 18, bw, 24, braking ? white : rallyRed);
    p.text(X + wL - 14, yb + 30, valid(v, 3) ? (braking ? p.tr("ON", "EIN") : p.tr("OFF", "AUS")) : "—", 24, braking ? 0x000000 : mutedText, 1);
  }
  {
    const int hGear = 292, yRpm = Y + hGear, hRpm = H_IN - hGear;
    Color gearCol = shiftNow ? rallyRed : (hint == 2 ? rallyBlu : (stageMode ? rallyGrn : white));
    if (shiftNow) {
      p.fillRect(xM + 8, Y + 10, 26, hGear - 20, rallyRed);
      p.fillRect(xR - 34, Y + 10, 26, hGear - 20, rallyRed);
      p.fillRect(xM + 42, Y + 10, wM - 84, 34, rallyRed);
      p.text(xM + wM / 2, Y + 27, p.tr("↑ SHIFT UP 升挡 ↑", "↑ HOCHSCHALTEN ↑"), 24, white, 0);
    } else if (hint == 2) {
      p.fillRect(xM + 8, Y + 10, 26, hGear - 20, rallyBlu);
      p.fillRect(xR - 34, Y + 10, 26, hGear - 20, rallyBlu);
      p.fillRect(xM + 42, Y + 10, wM - 84, 34, rallyBlu);
      p.text(xM + wM / 2, Y + 27, p.tr("↓ DOWNSHIFT 降挡 ↓", "↓ ZURÜCKSCHALTEN ↓"), 24, 0x000000, 0);
    } else {
      p.text(xM + 18, Y + 22, p.tr("GEAR", "GANG"), 18, labelCol, -1);
      p.text(xR - 18, Y + 22, gear >= 5 ? "AUTO D" : p.tr("挡位", "Stufe"), 15, labelCol, 1);
    }
    p.text(xM + wM / 2, Y + (shiftNow || hint == 2 ? 172 : 156), gNames[gear], 184, gearCol, 0);

    p.fillRect(xM, yRpm, wM, 3, heavyLine);
    if (rpm >= 6200.0) p.fillRect(xM + 3, yRpm + 3, wM - 3, hRpm - 6, rallyRed);
    p.text(xM + 18, yRpm + 22, p.tr("RPM", "DREHZAHL"), 18, rpm >= 6200 ? 0x000000 : rallyYel, -1);
    p.text(xR - 18, yRpm + 22, p.tr("转速", "U/min"), 15, rpm >= 6200 ? 0x000000 : labelCol, 1);
    p.text(xM + wM / 2, yRpm + 70, Num(v, 46, 0).s, 66, rpm >= 6200 ? 0x000000 : white, 0);
  }
  {
    const int h1 = 154, hw = wR / 2;
    p.fillRect(xR + hw, Y, 2, h1, subLine);
    p.text(xR + 14, Y + 22, p.tr("TRQ", "DREHMOMENT"), 18, rallyOrg, -1);
    p.text(xR + hw - 10, Y + 22, p.tr("扭矩 Nm", "Nm"), 15, labelCol, 1);
    p.text(xR + hw / 2, Y + 92, Num(v, 6, 0).s, 66, white, 0);

    p.text(xR + hw + 14, Y + 22, p.tr("PWR", "LEISTUNG"), 18, rallyBlu, -1);
    p.text(xR + wR - 14, Y + 22, p.tr("功率 kW", "kW"), 15, labelCol, 1);
    p.text(xR + hw + hw / 2, Y + 92, Num(v, 7, 0).s, 66, white, 0);
    p.fillRect(xR, Y + h1, wR, 3, heavyLine);
  }
  {
    const int y2 = Y + 154, h2 = 138;
    bool liveG = valid(v, 8) && valid(v, 9);
    double gx = liveG ? v.v[8] : 0.0, gyv = liveG ? v.v[9] : 0.0, gMag = sqrt(gx * gx + gyv * gyv);
    double gMax = 0; bool hasMax = false;
    for (int k = 10; k <= 13; ++k) if (valid(v, k)) { hasMax = true; if (v.v[k] > gMax) gMax = v.v[k]; }
    p.text(xR + 16, y2 + 22, p.tr("G-FORCE", "G-KRAFT"), 18, rallyYel, -1);
    char gm[32];
    if (hasMax) snprintf(gm, sizeof gm, "MAX %.2fg", gMax); else strcpy(gm, "MAX —");
    p.text(xR + wR - 14, y2 + 22, gm, 15, rallyOrg, 1);
    char gb[24];
    if (liveG) snprintf(gb, sizeof gb, "%.2fg", gMag); else strcpy(gb, "—");
    p.text(xR + wR / 2, y2 + 60, gb, 52, gMag >= 0.7 ? rallyYel : white, 0);
    int bx = xR + 34, bw = wR - 68, by = y2 + 106, bh = 18;
    p.text(xR + 16, by + 9, "L", 13, labelCol, 0);
    p.text(xR + wR - 16, by + 9, "R", 13, labelCol, 0);
    p.fillRect(bx, by, bw, bh, 0x161c24);
    p.rectOutline(bx, by, bw, bh, 0x45505e, 1);
    int midX = bx + bw / 2;
    p.fillRect(midX - 1, by - 3, 2, bh + 6, white);
    int gW = (int)((bw / 2 - 2) * sat(fabs(gx) / 1.2));
    if (gW > 0) {
      Color gc = fabs(gx) >= 0.65 ? rallyYel : rallyBlu;
      if (gx > 0) p.fillRect(midX - gW, by + 2, gW, bh - 4, gc);
      else        p.fillRect(midX + 1,  by + 2, gW, bh - 4, gc);
    }
    p.fillRect(xR, y2 + h2, wR, 3, heavyLine);
  }
  {
    const int y3 = Y + 292, h3 = H_IN - 292, hw = wR / 2;
    p.fillRect(xR + hw, y3, 2, h3, subLine);
    bool lowF = valid(v, 20) && v.v[20] < 8.0;
    if (lowF) p.fillRect(xR + 3, y3 + 3, hw - 3, h3 - 6, rallyYel);
    p.text(xR + 14, y3 + 22, p.tr("FUEL", "TANK"), 18, lowF ? 0x000000 : rallyGrn, -1);
    p.text(xR + hw - 10, y3 + 22, p.tr("余油 L", "L"), 15, lowF ? 0x000000 : labelCol, 1);
    p.text(xR + hw / 2, y3 + 74, Num(v, 20, 1).s, 52, lowF ? 0x000000 : white, 0);

    bool lowB = valid(v, 42) && v.v[42] < 40.0;
    if (lowB) p.fillRect(xR + hw + 2, y3 + 3, hw - 5, h3 - 6, rallyRed);
    p.text(xR + hw + 14, y3 + 22, "BATT", 18, lowB ? 0x000000 : rallyBlu, -1);
    p.text(xR + wR - 14, y3 + 22, p.tr("电瓶 %", "%"), 15, lowB ? 0x000000 : labelCol, 1);
    p.text(xR + hw + hw / 2, y3 + 74, Num(v, 42, 0).s, 52, lowB ? 0x000000 : white, 0);
  }
}

void drawP1(Canvas &p, const View &v) {
  drawShell(p, v, false, p.tr("FUEL P1", "FAHRT P1"));
  const int X = 60, Y = 48, Win = 1160, H_IN = 408;
  p.rectOutline(X, Y, Win, H_IN, heavyLine, 3);
  bool idleFuel = !valid(v, 24) && valid(v, 25);
  const int hTop = 148, hMid = 170;
  p.fillRect(X, Y + hTop, Win, 3, heavyLine);
  p.fillRect(X, Y + hTop + hMid, Win, 3, heavyLine);

  const int cw = Win / 4;
  for (int i = 1; i < 4; ++i) p.fillRect(X + i * cw, Y, 2, hTop, subLine);
  p.text(X + 14, Y + 22, p.tr("FUEL REM", "TANKINHALT"), 18, rallyGrn, -1);
  p.text(X + cw - 12, Y + 22, p.tr("余油 L", "L"), 15, labelCol, 1);
  p.text(X + cw / 2, Y + 90, Num(v, 20, 1).s, 66, white, 0);
  p.text(X + cw + 14, Y + 22, p.tr("RANGE", "REICHWEITE"), 18, rallyBlu, -1);
  p.text(X + 2 * cw - 12, Y + 22, p.tr("续航 km", "km"), 15, labelCol, 1);
  p.text(X + cw + cw / 2, Y + 90, Num(v, 21, 0).s, 66, white, 0);
  p.text(X + 2 * cw + 14, Y + 22, p.tr("STAGE AVG", "Ø ETAPPE"), 18, rallyYel, -1);
  p.text(X + 3 * cw - 12, Y + 22, p.tr("均耗", "L/100 km"), 15, labelCol, 1);
  p.text(X + 2 * cw + cw / 2, Y + 90, Num(v, 22, 1).s, 66, rallyYel, 0);
  p.text(X + 3 * cw + 14, Y + 22, p.tr("INSTANT", "AKTUELL"), 18, rallyOrg, -1);
  p.text(X + Win - 14, Y + 22, idleFuel ? "L/h" : p.tr("L/100", "L/100 km"), 13, labelCol, 1);
  p.text(X + 3 * cw + cw / 2, Y + 90, idleFuel ? Num(v, 25, 1).s : Num(v, 24, 1).s, 66, rallyOrg, 0);

  const int y2 = Y + hTop;
  p.text(X + 16, y2 + 20, p.tr("5-MIN STAGE CONSUMPTION (L/100)", "ETAPPENVERBRAUCH · LETZTE 5 MINUTEN (L/100 km)"), 15, labelCol, -1);
  const int gx = X + 52, gy = y2 + 36, gw = Win - 72, gh = hMid - 54;
  const int nB = 30; double bg = 5.0, bw = (gw - bg * (nB - 1)) / nB;
  for (int i = 0; i < nB; ++i) {
    int bx = (int)(gx + i * (bw + bg));
    if (!v.historyOk[i] || !(v.history[i] >= 0.0 && v.history[i] < 1e12)) { p.fillRect(bx, gy + gh - 4, (int)bw, 4, 0x202630); continue; }
    double val = hi(0.0, lo(20.0, v.history[i]));
    int bh = (int)hi(5.0, (val / 20.0) * gh);
    Color c = val < 7.5 ? rallyGrn : (val < 12.0 ? rallyYel : rallyRed);
    p.fillRect(bx, gy + gh - bh, (int)bw, bh, c);
  }
  if (valid(v, 22) && v.v[22] > 0) p.fillRect(gx, gy + gh - (int)(sat(v.v[22] / 20.0) * gh), gw, 2, white);
  p.text(gx - 8, gy + 6, "20", 11, labelCol, 1);
  p.text(gx - 8, gy + gh / 2, "10", 11, labelCol, 1);
  p.text(gx - 8, gy + gh - 2, "0", 11, labelCol, 1);

  const int y3 = Y + hTop + hMid, h3 = H_IN - hTop - hMid, w3 = Win / 3;
  char dur[24]; fmtDuration(v, dur, sizeof dur);
  p.fillRect(X + w3, y3, 2, h3, subLine);
  p.fillRect(X + 2 * w3, y3, 2, h3, subLine);
  p.text(X + 16, y3 + 20, p.tr("TRIP  本次里程", "STRECKE"), 15, labelCol, -1);
  p.text(X + w3 - 18, y3 + 50, Num(v, 26, 1, " km").s, 44, white, 1);
  p.text(X + w3 + 16, y3 + 20, p.tr("TIME  行驶时长", "FAHRZEIT"), 15, labelCol, -1);
  p.text(X + 2 * w3 - 18, y3 + 50, dur, 44, white, 1);
  p.text(X + 2 * w3 + 16, y3 + 20, p.tr("USED  已耗燃油", "VERBRAUCHT"), 15, labelCol, -1);
  p.text(X + Win - 18, y3 + 50, Num(v, 23, 2, " L").s, 44, rallyYel, 1);
  drawCredit(p, 1218, 466);
}

void drawP2(Canvas &p, const View &v) {
  bool running = valid(v, 29);
  drawShell(p, v, false, running ? p.tr("RUN P2", "MESSUNG P2") : p.tr("STAGE P2", "ZEITEN P2"));
  const int X = 60, Y = 48, Win = 1160, H_IN = 408;
  p.rectOutline(X, Y, Win, H_IN, heavyLine, 3);
  const int wL = 510, xR = X + wL, wR = Win - wL;
  p.fillRect(xR, Y, 3, H_IN, heavyLine);

  if (running) {
    p.fillRect(X + 3, Y + 3, wL - 3, 42, rallyGrn);
    p.text(X + wL / 2, Y + 24, p.tr("STAGE LAUNCH  计时中", "MESSUNG LÄUFT"), 24, 0x000000, 0);
  } else {
    p.fillRect(X + 3, Y + 3, wL - 3, 42, rallyYel);
    p.text(X + wL / 2, Y + 24, p.tr("0–100 km/h  ACCEL", "BESCHLEUNIGUNG 0–100 km/h"), 24, 0x000000, 0);
  }
  char mainT[32];
  if (running) snprintf(mainT, sizeof mainT, "%.2fs", v.v[29]);
  else if (valid(v, 31)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[31]);
  else if (valid(v, 30)) snprintf(mainT, sizeof mainT, "%.2fs", v.v[30]);
  else strcpy(mainT, "—");
  p.text(X + wL / 2, Y + 150, mainT, 104, running ? rallyGrn : white, 0);

  double spd = valid(v, 28) ? v.v[28] : 0;
  p.fillRect(X + 18, Y + 230, wL - 36, 30, 0x161c24);
  p.rectOutline(X + 18, Y + 230, wL - 36, 30, heavyLine, 2);
  int fw = (int)((wL - 42) * sat(spd / 100.0));
  if (fw > 0) p.fillRect(X + 21, Y + 233, fw, 24, running ? rallyGrn : rallyBlu);
  char sb[56]; snprintf(sb, sizeof sb, "%s km/h", Num(v, 28, 0).s);
  p.text(X + wL / 2, Y + 245, sb, 18, white, 0);

  p.fillRect(X, Y + 286, wL, 3, heavyLine);
  p.fillRect(X + wL / 2, Y + 286, 2, H_IN - 286, subLine);
  p.text(X + wL / 4, Y + 310, p.tr("BEST  最佳", "BESTZEIT"), 18, rallyGrn, 0);
  p.text(X + wL / 4, Y + 362, Num(v, 31, 2, "s").s, 52, rallyGrn, 0);
  p.text(X + (wL * 3) / 4, Y + 310, p.tr("LAST  上次", "LETZTE ZEIT"), 18, rallyYel, 0);
  p.text(X + (wL * 3) / 4, Y + 362, Num(v, 30, 2, "s").s, 52, white, 0);

  struct Split { const char *en; const char *cn; int id; int prec; const char *u; Color col; };
  Split sp[4] = {
    {"60–100 km/h", p.tr("中段加速", "Zwischensprint"),     32, 2, "s", rallyBlu},
    {"80–120 km/h", p.tr("高速超车", "Überholbeschleunigung"),     33, 2, "s", rallyGrn},
    {p.tr("100–0 BRAKE", "100–0 km/h"), p.tr("百公里制动", "Bremsweg"),   34, 1, "m", rallyRed},
    {p.tr("1/4 MILE", "¼ MEILE"),    p.tr("四分之一英里", "Zeit aus dem Stand"), 35, 2, "s", rallyYel},
  };
  for (int i = 0; i < 4; ++i) {
    int ry0 = Y + (i * H_IN) / 4, rh = ((i + 1) * H_IN) / 4 - (i * H_IN) / 4;
    if (i > 0) p.fillRect(xR, ry0, wR, 3, heavyLine);
    p.fillRect(xR + 3, ry0 + 3, 10, rh - 6, sp[i].col);
    p.text(xR + 24, ry0 + 34, sp[i].en, 24, sp[i].col, -1);
    p.text(xR + 24, ry0 + 68, sp[i].cn, 15, labelCol, -1);
    bool has = valid(v, sp[i].id);
    p.text(xR + wR - 20, ry0 + rh / 2 + 2, has ? Num(v, sp[i].id, sp[i].prec, sp[i].u).s : "—",
           66, has ? white : mutedText, 1);
  }
  drawCredit(p, 1218, 466);
}

void drawP3(Canvas &p, const View &v) {
  drawShell(p, v, false, p.tr("SYS P3", "FAHRZEUG P3"));
  const int X = 60, Y = 48, Win = 1160, H_IN = 408;
  p.rectOutline(X, Y, Win, H_IN, heavyLine, 3);
  const int wL = 390, wM = 400, wR = Win - wL - wM;
  const int xM = X + wL, xR = xM + wM;
  p.fillRect(xM, Y, 3, H_IN, heavyLine);
  p.fillRect(xR, Y, 3, H_IN, heavyLine);

  p.text(X + 16, Y + 22, p.tr("STEERING", "LENKWINKEL"), 18, rallyYel, -1);
  p.text(X + wL - 16, Y + 22, p.tr("方向盘转角", "Grad"), 15, labelCol, 1);
  double deg = clampedSteer(v);
  double cx = X + wL / 2.0, cy = Y + 166.0, r = 104.0;
  p.ringArc(cx, cy, r, 0, 359, 0x45505e, 4.5, 240);
  p.fillRect((int)cx - 2, (int)(cy - r - 9), 5, 16, rallyYel);
  if (valid(v, 38) && fabs(deg) >= 2.0) {
    double sw = lo(175.0, fabs(deg));
    p.ringArc(cx, cy, r, -90.0, deg > 0 ? -90.0 - sw : -90.0 + sw, rallyGrn, 7.5, 255);
  }
  const double rad = 3.141592653589793 / 180.0;
  double rot = -deg * rad, wr = r * 0.64;
  p.ringArc(cx, cy, wr, 0, 359, 0x8a96a4, 7.5, 240);
  p.ringArc(cx, cy, wr, -90.0 - deg - 8.0, -90.0 - deg + 8.0, rallyYel, 10.0, 255);
  double spk[3] = {170.0, 10.0, 90.0};
  for (int i = 0; i < 3; ++i) {
    double a = spk[i] * rad + rot;
    p.thickLine(cx + 18 * cos(a), cy + 18 * sin(a), cx + (wr - 4) * cos(a), cy + (wr - 4) * sin(a), 0x627080, 6.5);
  }
  p.dot(cx, cy, 20.0, 0x10141a);
  p.ringArc(cx, cy, 20.0, 0, 359, 0x6c7886, 2.0);
  double clampedDeg = hi(-175.0, lo(175.0, deg));
  double topA = (-90.0 - clampedDeg) * rad;
  p.dot(cx + r * cos(topA), cy + r * sin(topA), 6.5, rallyYel);
  p.fillRect(X, Y + 302, wL, 3, heavyLine);
  char stTxt[32];
  if (valid(v, 38)) {
    int d = (int)(fabs(deg) + 0.5);
    if (d < 2) strcpy(stTxt, p.tr("0° 回正", "0° MITTE"));
    else snprintf(stTxt, sizeof stTxt, "%s %d°", deg > 0 ? "L" : "R", d);
  } else strcpy(stTxt, "—");
  p.text(X + wL / 2, Y + 356, stTxt, 52, white, 0);

  struct TSpec { const char *en; const char *cn; int id; Color col; };
  TSpec ts[3] = {
    {p.tr("EXTERNAL", "AUSSEN"), p.tr("车外温度", "Lufttemperatur °C"),   39, rallyBlu},
    {p.tr("INTERIOR", "INNEN"), p.tr("车内温度", "Innenraum °C"),   40, rallyYel},
    {p.tr("A/C EVAP", "VERDAMPFER"), p.tr("空调蒸发箱", "Klimaanlage °C"), 41, white},
  };
  for (int i = 0; i < 3; ++i) {
    int ty = Y + (i * H_IN) / 3, th = ((i + 1) * H_IN) / 3 - (i * H_IN) / 3;
    if (i > 0) p.fillRect(xM, ty, wM, 3, heavyLine);
    p.text(xM + 18, ty + 42, ts[i].en, 24, ts[i].col, -1);
    p.text(xM + 18, ty + 78, ts[i].cn, 15, labelCol, -1);
    p.text(xM + wM - 18, ty + th / 2 + 4, Num(v, ts[i].id, 1, "°").s, 66, white, 1);
  }

  int eng = engineCode(v);
  bool engOn = (eng == 2);
  const int hE = 128, hB = 138;
  if (engOn) p.fillRect(xR + 3, Y + 3, wR - 6, hE - 3, rallyGrn);
  p.text(xR + 16, Y + 22, p.tr("ENGINE", "MOTOR"), 15, engOn ? 0x000000 : labelCol, -1);
  const char *engStr = eng == 2 ? p.tr("RUN  运行中", "LÄUFT") : (eng == 1 ? p.tr("START  启动", "STARTET") : (eng == 0 ? p.tr("OFF  已熄火", "AUS") : "—"));
  p.text(xR + wR / 2, Y + 74, engStr, 32, engOn ? 0x000000 : (eng < 0 ? mutedText : rallyYel), 0);
  p.fillRect(xR, Y + hE, wR, 3, heavyLine);

  bool lowB = valid(v, 42) && v.v[42] < 40.0;
  if (lowB) p.fillRect(xR + 3, Y + hE + 3, wR - 6, hB - 3, rallyRed);
  p.text(xR + 16, Y + hE + 22, p.tr("12V BATT", "12-V-BATTERIE"), 15, lowB ? 0x000000 : rallyBlu, -1);
  p.text(xR + wR / 2, Y + hE + 80, Num(v, 42, 0, "%").s, 66, lowB ? 0x000000 : white, 0);
  p.fillRect(xR, Y + hE + hB, wR, 3, heavyLine);

  const int yBC = Y + hE + hB, hBC = H_IN - hE - hB;
  p.fillRect(xR + wR / 2, yBC, 2, hBC, subLine);
  p.text(xR + wR / 4, yBC + 24, p.tr("BC AVG", "Ø L/100 km"), 15, labelCol, 0);
  p.text(xR + wR / 4, yBC + 82, Num(v, 44, 1).s, 52, magenta, 0);
  p.text(xR + (wR * 3) / 4, yBC + 24, p.tr("BC SPD", "Ø km/h"), 15, labelCol, 0);
  p.text(xR + (wR * 3) / 4, yBC + 82, Num(v, 45, 1).s, 52, rallyBlu, 0);
  drawCredit(p, 1218, 466);
}
} // namespace wrc

} // anonymous namespace

void drawTheme(int theme, int screen, const View &v, unsigned char *rgb) {
  if (!rgb) return;
  if (theme <= kThemeJcwRing || theme >= kThemeCount) {
    draw(screen, v, rgb);
    return;
  }
  // Free any 2.4 MB JCW Ring 3D backdrop cache when rendering a dead-black motorsport theme.
  releaseCache();
  memset(rgb, 0, (size_t)W * H * 4);
  Canvas p(rgb, v.german);
  int page = screenToPage(screen);
  if (theme == kThemeM4Gt4) {
    if (page == 0) gt4::drawP0(p, v);
    else if (page == 1) gt4::drawP1(p, v);
    else if (page == 2) gt4::drawP2(p, v);
    else gt4::drawP3(p, v);
  } else if (theme == kThemeF1Pcu8d) {
    if (page == 0) f1::drawP0(p, v);
    else if (page == 1) f1::drawP1(p, v);
    else if (page == 2) f1::drawP2(p, v);
    else f1::drawP3(p, v);
  } else {
    if (page == 0) wrc::drawP0(p, v);
    else if (page == 1) wrc::drawP1(p, v);
    else if (page == 2) wrc::drawP2(p, v);
    else wrc::drawP3(p, v);
  }
}
} // namespace jcw
