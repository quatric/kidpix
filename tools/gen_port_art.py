#!/usr/bin/env python3
"""Icons and boot screens for the Wii U (.wuhb) and Switch (.nro) builds, from the 1991 logo.

usage: tools/gen_port_art.py   (writes data/)
"""

from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
logo = Image.open(ROOT / "icon.png").convert("RGBA")
src = Image.open(ROOT / "tools/icon/1991kidpixlogo.webp").convert("RGBA")


def card(w, h, art):
    img = Image.new("RGBA", (w, h), (255, 255, 255, 255))
    scale = min(w * 0.9 / art.width, h * 0.6 / art.height)
    big = art.resize((int(art.width * scale), int(art.height * scale)), Image.LANCZOS)
    img.alpha_composite(big, ((w - big.width) // 2, (h - big.height) // 2))
    return img.convert("RGB")


out = ROOT / "data"
out.mkdir(exist_ok=True)
card(128, 128, src).save(out / "wiiu-icon.png")
card(1280, 720, src).save(out / "wiiu-tv-splash.png")
card(854, 480, src).save(out / "wiiu-drc-splash.png")
card(256, 256, src).save(out / "switch-icon.jpg", quality=92)
