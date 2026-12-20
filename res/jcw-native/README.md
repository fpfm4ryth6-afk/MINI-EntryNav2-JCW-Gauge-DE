The native JCW and motorsport displays use compiled 4-bit coverage atlases for all labels and tabular numeric values, with no OEM fonts or runtime font loaders:

- `atlas.inc`: compiled from [Noto Sans SC](https://github.com/notofonts/noto-cjk) (SIL OFL 1.1, see `OFL.txt`) for Theme 0 (`JCW 圆环`, `src/jcw_draw.cpp`).
- `race_atlas.inc`: compiled from [Noto Sans SC](https://github.com/notofonts/noto-cjk) + [Barlow Condensed Bold](https://github.com/jpt/barlow) (SIL OFL 1.1, see `OFL.txt` and `make_race_atlas.py`) for Themes 1–3 (`BMW M4 GT4`, `F1 PCU-8D`, `WRC Rally1`, `src/jcw_themes.cpp`).

No `.ttf`/`.otf` font binaries are distributed in this repository. Both atlases are compiled directly into `libGaugeApp.so` and render onto a 1280×480 RGBA8888 canvas (with on-demand allocation and zero idle RAM when hidden).

## German glyph supplements

`atlas_de.inc` and `race_atlas_de.inc` supply missing glyphs only when German is selected. The renderer reuses the original 4-bit glyph maps first. Supplementary glyphs include Ä, Ö, Ü, ä, ö, ü, ß, Ø and the decimal comma. Font credits and the SIL OFL 1.1 text are in [OFL.txt](OFL.txt).

The checked-in tables were generated with Python 3.12, Pillow 13.0.0, Noto Sans CJK SC Regular 2.004 (face 2 of NotoSansCJK-Regular.ttc) and Barlow Condensed Bold 1.408. To regenerate from this directory, supply local copies of both fonts.

```sh
python3 make_de_atlas.py /path/to/NotoSansCJK-Regular.ttc /path/to/BarlowCondensed_700Bold.ttf --face 2
```

The build and previews use the committed data directly. No font files or runtime font libraries are required.
