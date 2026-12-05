import sys
from PIL import Image, ImageDraw, ImageFont

D = sys.argv[1]
K = 3000 / 2245
FONT = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"


def font(size):
    return ImageFont.truetype(FONT, size, index=2)


def px(x, y):
    return ((320 + (x - 100) * 16.05) * K, (248 + (y - 60) * 16.04) * K)


def ring(d, x, y, r, colour, w=6):
    cx, cy = px(x, y)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=colour, width=w)
    return cx, cy


def tag(d, x, y, text, colour, size=44, fg="white"):
    f = font(size)
    l, t, r, b = d.textbbox((x, y), text, font=f, anchor="mm")
    d.rounded_rectangle([l - 12, t - 8, r + 12, b + 8], radius=10, fill=colour)
    d.text((x, y), text, font=f, fill=fg, anchor="mm")


# ---- overview with numbered test points ----
img = Image.open(D + "/top.png").convert("RGB")
d = ImageDraw.Draw(img)
RED, BLK, BLU, ORG = (220, 30, 30), (20, 20, 20), (20, 90, 220), (230, 120, 0)
points = [  # number, x, y, label offset (dx, dy) in px
    ("1", 119.5, 114.0, (-100, 40)),    # VJACK, D1 right pad
    ("2", 135.8, 109.5, (-110, -40)),   # VIN, C1 +
    ("3", 166.0, 110.3, (-90, -85)),    # UVLO, R4 pad 1
    ("4", 155.94, 126.8, (0, 90)),      # 5V_BASE, C13 pad 1
    ("5", 188.0, 63.4, (0, -75)),       # VSYS, D3 pad 1
    ("6", 149.5, 86.2, (-100, 50)),     # V_SERVO, C26 +
    ("7", 174.3, 103.73, (-100, 0)),    # 3V3_B, J9 pin 2
    ("8", 109.5, 96.4, (-100, -40)),    # VBAT_RTC
]
for n, x, y, (dx, dy) in points:
    cx, cy = ring(d, x, y, 34, RED)
    tag(d, cx + dx, cy + dy, n, RED, 50)
cx, cy = ring(d, 174.3, 71.46, 34, BLK)
tag(d, cx - 130, cy, "GND", BLK, 44)
cx, cy = ring(d, 161.8, 113.5, 40, ORG)
tag(d, cx + 30, cy + 100, "JP1 须断开", ORG, 38)
for pin, lab in [(19, "A"), (16, "B")]:
    y = {19: 63.9, 16: 71.52}[pin]
    cx, cy = ring(d, 196.38, y, 30, BLU)
    tag(d, cx + 100, cy, lab, BLU, 44)
img.save(D + "/overview.png")
img.resize((1500, 1100)).save(D + "/overview_small.png")

# ---- LED close-up ----
img = Image.open(D + "/top.png").convert("RGB")
d = ImageDraw.Draw(img)
for name, x in [("D4", 121.27), ("D5", 129.27), ("D6", 137.27)]:
    ccx, ccy = ring(d, x, 65.5, 26, (30, 30, 230), 6)       # square pad, cathode
    acx, acy = ring(d, x - 2.54, 65.5, 26, RED, 6)          # round pad, anode
    tag(d, acx, acy + 58, "+", RED, 38)
    tag(d, ccx, ccy + 58, "−", (30, 30, 230), 38)
box = [int(v) for v in (*px(113, 57.5), *px(146, 70.3))]
crop = img.crop(box)
crop.save(D + "/led.png")

# ---- J5 close-up ----
img = Image.open(D + "/top.png").convert("RGB")
d = ImageDraw.Draw(img)
for n, x, lab, col in [("1", 125.75, "GND", BLK), ("2", 123.25, "3V3", RED), ("3", 120.75, "SCL", BLU), ("4", 118.25, "SDA", (0, 140, 60))]:
    cx, cy = ring(d, x, 70.5, 20, col, 5)
    tag(d, cx, cy - 75, n, col, 40)
box = [int(v) for v in (*px(112, 66), *px(132, 76))]
img.crop(box).save(D + "/j5.png")
