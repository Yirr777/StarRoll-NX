"""Draws switch/icon.jpg (the .nro's and the NSP's 256x256 icon) and switch/art/icon-star.png: the project's dice icon
(icons/512.png) with a yellow star in place of its red pip, for Star Roll. Original art only.
    python switch/art/make_icon.py
"""
import math, os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SS = 4

def star(cx, cy, r_out, r_in, rot=-90):
    pts = []
    for i in range(10):
        r = r_out if i % 2 == 0 else r_in
        a = math.radians(rot + i * 36)
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts

def make():
    base = Image.open(os.path.join(ROOT, "icons", "512.png")).convert("RGBA").resize((512 * SS, 512 * SS), Image.LANCZOS)
    d = ImageDraw.Draw(base)
    cx, cy = 255.5 * SS, 207.5 * SS
    # Cover the pip with the die's face colour, then the star with a dark outline, as the icon's other shapes have.
    d.ellipse([cx - 34 * SS, cy - 34 * SS, cx + 34 * SS, cy + 34 * SS], fill=(242, 244, 250, 255))
    d.polygon(star(cx, cy + 4 * SS, 66 * SS, 28 * SS, rot=-98), fill=(20, 40, 110, 255))
    d.polygon(star(cx, cy, 64 * SS, 27 * SS, rot=-98), fill=(255, 206, 38, 255), outline=(200, 120, 0, 255),
              width=3 * SS)
    d.polygon(star(cx - 6 * SS, cy - 8 * SS, 30 * SS, 12 * SS, rot=-98), fill=(255, 236, 140, 255))
    return base.resize((512, 512), Image.LANCZOS)

icon = make()
icon.save(os.path.join(HERE, "icon-star.png"), optimize=True)
bg = Image.new("RGB", icon.size, (255, 255, 255))
bg.paste(icon, mask=icon.getchannel("A"))
bg.resize((256, 256), Image.LANCZOS).save(os.path.join(ROOT, "switch", "icon.jpg"), quality=95)
print("icon.jpg and icon-star.png written")
