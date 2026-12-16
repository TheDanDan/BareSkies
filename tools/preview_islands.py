#!/usr/bin/env python3
"""Render the PC generator's actual surface heights. Requires Pillow and island_map."""
import argparse
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageColor, ImageDraw, ImageFont

from gen_data import BIOMES

COLORS = ["aecb61", "559a58", "e9c476", "dae5ef", "ed99b7", "a6cb78", "347060",
          "cfad47", "d66e38", "299469", "b98cb4", "85c744", "83c6e3"]
SHAPES = ["Ridge", "Mesa", "Plateau", "Spires", "Crescent"]


def main():
    root = Path(__file__).resolve().parents[1]
    binary = "island_map.exe" if sys.platform == "win32" else "island_map"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("seed", nargs="?", type=lambda arg: int(arg, 0))
    parser.add_argument("-o", "--output", type=Path, default=Path("islands.png"))
    parser.add_argument("--generator", type=Path, default=root / "build_pc" / binary)
    args = parser.parse_args()
    cmd = [args.generator]
    if args.seed is not None:
        if not 0 <= args.seed < 2**32:
            parser.error("seed must be a 32-bit unsigned integer")
        cmd.append(str(args.seed))
    if not args.generator.is_file():
        parser.error("Build the PC target island_map first or pass --generator")
    lines = subprocess.check_output(cmd, text=True).splitlines()
    islands, terrain = [], {}
    for line in lines[1:]:
        if line.startswith("island "):
            index, x, z, base, biome, shape = map(int, line.split()[1:])
            islands.append((x, z, biome, shape))
        else:
            x, z, height, water = map(int, line.split())
            terrain[x, z] = height, water, biome

    xs, zs = zip(*terrain)
    left, north = min(xs) - 14, min(zs) - 21
    w, h = max(xs) - left + 15, max(zs) - north + 15
    scale = max(2, min(5, 1600 // max(w, h)))
    sea = "#101e30"
    view = Image.new("RGB", (w, h), sea)
    palette = [ImageColor.getrgb("#" + color) for color in COLORS]
    for (x, z), (y, water, biome) in terrain.items():
        west = terrain.get((x - 1, z), (-4,))[0]
        up = terrain.get((x, z - 1), (-4,))[0]
        slope = max(-5, min(5, 2*y - west - up))
        light = 0.89 + y * 0.012 + slope * 0.065
        color = tuple(min(255, round(c * light)) for c in palette[biome])
        if water:
            color = (32, 164 - 14*water, 221)
        if y < 0:
            color = (230, 147, 255)
        view.putpixel((x - left, z - north), color)

    width, height = w * scale, h * scale
    image = Image.new("RGB", (width + 365, max(height, 820)), sea)
    image.paste(view.resize((width, height), Image.Resampling.NEAREST))
    draw = ImageDraw.Draw(image)
    title, font, small = (ImageFont.load_default(size=n) for n in (30, 18, 15))
    white, muted = "#f7fafc", "#acc1d5"
    draw.rectangle((width, 0, image.width, image.height), fill="#182b42")
    draw.text((width+26, 26), "BareSkies", white, title)
    draw.text((width+26, 69), f"Seed {lines[0]}    /    North up", muted, font)
    for i, (x, z, biome, shape) in enumerate(islands):
        # Place numbers above the rim so small entrances remain visible.
        rim = min(tz for (tx, tz), (_, _, b) in terrain.items() if b == biome)
        for px, py in [((x-left)*scale, (rim-north)*scale-18), (width+41, 130+i*46)]:
            draw.ellipse((px-14, py-14, px+14, py+14), fill=sea, outline=palette[biome], width=2)
            draw.text((px, py), str(i), white, small, anchor="mm")
        draw.text((width+70, 130+i*46), BIOMES[biome].replace("_", " ").title(),
                  white, font, anchor="lm")
        draw.text((width+335, 130+i*46), SHAPES[shape], muted, small, anchor="rm")
    for i, (label, color) in enumerate([("Grotto entrance", "#e693ff"), ("Pond", "#2088dd")]):
        px = width + 28 + i*191
        draw.rectangle((px, 730, px+14, 744), fill=color)
        draw.text((px+24, 737), label, muted, small, anchor="lm")
    draw.line((width+28, 780, width+28+32*scale, 780), fill=white, width=3)
    draw.text((width+40+32*scale, 780), "32 blocks", muted, small, anchor="lm")
    image.save(args.output)
    print(args.output.resolve())


if __name__ == "__main__":
    main()
