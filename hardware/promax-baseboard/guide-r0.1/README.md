# Baseboard r0.1: the soldering and test guide

English | [简体中文](README_cn.md)

Last edited: 2026-12-05

The source of a printed guide, in Chinese, for the person who finishes an
assembled r0.1 baseboard by hand: solder the three lights and the OLED's
cable, measure a list of points without power and with it, then let the
board test itself and fill in a record sheet. Eight A4 pages.

| File | What it is |
|---|---|
| `guide.html` | The guide. A browser prints it |
| `annotate.py` | Marks the test points, the lights and the OLED's plug on a render of the board. Its positions are KiCad's, in millimetres |
| `oled.py`, `font.json` | Draw what the self-test shows on the OLED. The glyphs are those of the X.Org 5x8 fixed font, which is in the public domain |
| `build.sh` | Renders the board, runs the two scripts and prints the PDF |

```bash
./build.sh        # writes out/guide-r0.1.pdf
```

It needs `kicad-cli`, Python with Pillow, the Noto Sans CJK fonts and Google
Chrome. `out/` is not committed. The render is ray-traced and comes out with
slightly different noise each time; the marks land in the same places.

The self-test of the guide's section 5, started by holding STOP at power-on,
is not on `main`: it was merged and taken out again the same day, and the
guide describes it as it was then. What the boards did on the bench is in
[TEST-r0.1.md](../TEST-r0.1.md).
