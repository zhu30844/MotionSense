#!/usr/bin/env python3
"""Draws what the self-test shows on the OLED. Usage: oled.py <output directory>"""
import json
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1]
GLYPHS = json.load(open(os.path.join(HERE, "font.json")))  # 5x8, one number per column, from the space on
S = 4  # screen pixels to picture pixels


def screen(lines, name):
    im = Image.new("RGB", (128 * S + 24, 64 * S + 24), (20, 20, 20))
    d = ImageDraw.Draw(im)
    for row, line in enumerate(lines[-8:]):
        for i, ch in enumerate(line[:21]):
            cols = GLYPHS[ord(ch) - 32]
            for x in range(5):
                for y in range(8):
                    if cols[x] >> y & 1:
                        px, py = 12 + (i * 6 + x) * S, 12 + (row * 8 + y) * S
                        d.rectangle([px, py, px + S - 2, py + S - 2], fill=(150, 220, 255))
    im.save(os.path.join(OUT, "oled_%s.png" % name))


def row(label, verdict, detail=""):
    return "%-6s%-5s%s" % (label, verdict, detail)


screen(["SELF TEST", "", "release STOP"], "start")
done = [row("RTC", "OK"), row("MAC", "OK"), row("T/RH", "OK", "24C 51%"), row("VIN", "OK", "11.6V"),
        row("SD", "OK", "21MB/s")]
screen(done + ["LED blue,red blink"], "led")
screen(done + ["press NET now"], "key")
screen(["ALL PASS  STOP=again"] + done + [row("KEYS", "OK"), row("SERVO", "OK")], "pass")
bad = [row("RTC", "OK"), row("MAC", "OK"), row("T/RH", "FAIL"), row("VIN", "OK", "11.6V"), row("SD", "FAIL"),
       row("KEYS", "FAIL", "STOP? "), row("SERVO", "OK")]
screen(["FAIL 3  STOP=again"] + bad, "fail")
