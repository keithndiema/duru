#!/usr/bin/env python3
"""Generate Alba's original app icon: Nakato's face on a murram-red background.

Drawn at 1024 px with PIL, then downsampled (smooth edges) into:
  * android/app/src/main/res/mipmap-*/ic_launcher.png        (legacy icons)
  * android/app/src/main/res/mipmap-*/ic_launcher_foreground.png (adaptive icon layer)
  * assets/icon.png (desktop window icon) and web/icon.png (favicon)

Usage:  python3 tools/make_icon.py
"""
import os
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = 1024

MURRAM = (154, 68, 38)
MURRAM_DARK = (107, 42, 24)
SKIN = (244, 182, 162)
SHADE = (217, 138, 120)
LINE = (122, 51, 40)
TOOTH = (255, 246, 216)
INK = (26, 16, 22)
DAWN = (255, 179, 92)
KITENGE = [(232, 80, 31), (255, 194, 26), (31, 58, 147), (255, 243, 220)]


def ellipse(d, cx, cy, rx, ry, fill):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=fill)


def draw_face(img, scale=1.0, dx=0, dy=0):
    """Nakato's face, centred; `scale` shrinks it for the adaptive safe zone."""
    d = ImageDraw.Draw(img)

    def E(cx, cy, rx, ry, fill):
        ellipse(d, dx + 512 + (cx - 512) * scale, dy + 512 + (cy - 512) * scale, rx * scale, ry * scale, fill)

    def R(x0, y0, x1, y1, fill, r):
        d.rounded_rectangle([dx + 512 + (x0 - 512) * scale, dy + 512 + (y0 - 512) * scale,
                             dx + 512 + (x1 - 512) * scale, dy + 512 + (y1 - 512) * scale],
                            radius=r * scale, fill=fill)

    # ears
    E(300, 330, 74, 74, LINE); E(300, 330, 58, 58, SHADE)
    E(724, 330, 74, 74, LINE); E(724, 330, 58, 58, SHADE)
    # head + snout (outline first, then fill)
    E(512, 470, 330, 300, LINE)
    E(512, 640, 250, 190, LINE)
    E(512, 470, 310, 280, SKIN)
    E(512, 640, 232, 172, SKIN)
    # forehead wrinkles
    for i, y in enumerate((270, 310)):
        d.arc([dx + 512 + (380 - 512) * scale, dy + 512 + (y - 512) * scale,
               dx + 512 + (644 - 512) * scale, dy + 512 + (y + 90 - 512) * scale],
              200, 340, fill=SHADE, width=int(14 * scale))
    # cheeks
    E(320, 560, 60, 36, (242, 123, 107)); E(704, 560, 60, 36, (242, 123, 107))
    # eyes with sparkles
    for x in (395, 629):
        E(x, 445, 42, 48, INK)
        E(x + 14, 428, 14, 14, (255, 255, 255))
    # nose
    E(512, 560, 54, 38, (201, 86, 106))
    E(496, 548, 16, 10, (255, 200, 210))
    # buck teeth
    R(462, 640, 506, 770, TOOTH, 18)
    R(518, 640, 562, 770, (240, 228, 200), 18)
    # whiskers
    for sgn in (-1, 1):
        for k, (ya, yb) in enumerate(((600, 570), (630, 640))):
            d.line([dx + 512 + sgn * 180 * scale, dy + 512 + (ya - 512) * scale,
                    dx + 512 + sgn * 330 * scale, dy + 512 + (yb - 512) * scale],
                   fill=LINE, width=int(9 * scale))


def background(size_img):
    """Murram red with a dawn glow and a kitenge zig-zag band."""
    img = Image.new("RGBA", (S, S), MURRAM + (255,))
    for r in range(520, 0, -8):  # dawn glow from the top, blended layer by layer
        glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        ImageDraw.Draw(glow).ellipse([512 - r * 1.4, -r * 0.9, 512 + r * 1.4, r * 0.9], fill=DAWN + (6,))
        img = Image.alpha_composite(img, glow)
    d = ImageDraw.Draw(img)
    # zig-zag band at the bottom
    y0 = 880
    d.rectangle([0, y0, S, S], fill=KITENGE[0])
    step = 96
    for x in range(-step, S + step, step):
        d.polygon([(x, S), (x + step / 2, y0 + 20), (x + step, S)], fill=KITENGE[1])
        d.ellipse([x - 10, y0 + 14, x + 10, y0 + 34], fill=KITENGE[3])
    d.rectangle([0, S - 26, S, S], fill=KITENGE[2])
    return img


def save(img, path, size):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.resize((size, size), Image.LANCZOS).save(path)
    print("wrote", os.path.relpath(path, ROOT))


def main():
    full = background(S)
    draw_face(full, 0.82, 0, -30)
    # Rounded-square legacy icon
    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, S - 1, S - 1], radius=200, fill=255)
    legacy = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    legacy.paste(full, (0, 0), mask)

    # Adaptive icon: transparent foreground (face inside the 66% safe zone)
    fg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    draw_face(fg, 0.55, 0, -10)

    res = os.path.join(ROOT, "android", "app", "src", "main", "res")
    for name, px in (("mdpi", 48), ("hdpi", 72), ("xhdpi", 96), ("xxhdpi", 144), ("xxxhdpi", 192)):
        save(legacy, os.path.join(res, f"mipmap-{name}", "ic_launcher.png"), px)
        save(fg, os.path.join(res, f"mipmap-{name}", "ic_launcher_foreground.png"), px * 108 // 48)
    save(legacy, os.path.join(ROOT, "assets", "icon.png"), 256)
    save(legacy, os.path.join(ROOT, "web", "icon.png"), 192)
    save(legacy, os.path.join(ROOT, "docs", "screenshots", "icon.png"), 512)


if __name__ == "__main__":
    main()
