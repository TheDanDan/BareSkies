#!/usr/bin/env python3
"""Render the PC generator's actual surface heights. Requires Pillow and island_map."""
import argparse
from pathlib import Path
import subprocess
import sys

from PIL import Image, ImageColor, ImageDraw, ImageFont

from gen_data import BIOMES

COLORS = ["cddd91", "559a58", "eef8ff", "ce6247", "ed99b7", "67b9df", "37a577",
          "96ad75", "d66e38", "b7a3f0", "b98cb4", "85c744", "83c6e3"]
SHAPES = ["Ridge", "Mesa", "Plateau", "Spires", "Crescent"]


def main():
    root = Path(__file__).resolve().parents[1]
    binary = "island_map.exe" if sys.platform == "win32" else "island_map"
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("seed", nargs="?", type=lambda arg: int(arg, 0))
    parser.add_argument("-o", "--output", type=Path, default=Path("islands.png"))
    parser.add_argument("--iso", type=Path, help="Also render the relief of each island")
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
        # Place numbers above the rim to leave the terrain unobscured.
        rim = min(tz for (tx, tz), (_, _, b) in terrain.items() if b == biome)
        for px, py in [((x-left)*scale, (rim-north)*scale-18), (width+41, 130+i*46)]:
            draw.ellipse((px-14, py-14, px+14, py+14), fill=sea, outline=palette[biome], width=2)
            draw.text((px, py), str(i), white, small, anchor="mm")
        draw.text((width+70, 130+i*46), BIOMES[biome].replace("_", " ").title(),
                  white, font, anchor="lm")
        draw.text((width+335, 130+i*46), SHAPES[shape], muted, small, anchor="rm")
    draw.rectangle((width+28, 730, width+42, 744), fill="#2088dd")
    draw.text((width+52, 737), "Lake", muted, small, anchor="lm")
    draw.line((width+28, 780, width+28+32*scale, 780), fill=white, width=3)
    draw.text((width+40+32*scale, 780), "32 blocks", muted, small, anchor="lm")
    image.save(args.output)
    print(args.output.resolve())
    if args.iso:
        # Draw only sampled relief down to the surface base. The map exporter
        # does not report trees, underground features or keel depths.
        sheet = Image.new("RGB", (1500, 1340), sea)
        pen = ImageDraw.Draw(sheet)
        pen.text((40, 50), "BareSkies    /    Surface relief", white, title)
        pen.text((40, 102), f"Seed {lines[0]}    /    Terrain above base level", muted, font)
        for i, (_, _, biome, shape) in enumerate(islands):
            ox, oy = (i+2) % 3 * 500, (i+2) // 3 * 268
            points = [(x-z, x+z, y) for (x, z), (y, _, b) in terrain.items() if b == biome]
            us, vs, _ = zip(*points)
            mid_u, mid_v = (min(us)+max(us))//2, (min(vs)+max(vs))//2
            # Use a 2:1 dimetric projection, sorting columns back to front.
            scale = min(4, 448/(max(us)-min(us)), 390/(max(vs)-min(vs)+2*max(p[2] for p in points)))
            for u, v, h in sorted(points, key=lambda p: p[1]):
                x, z = (v+u)//2, (v-u)//2
                c = view.getpixel((x-left, z-north))
                a, b = ox+250+(u-mid_u)*scale, oy+134+(v-mid_v)*scale/2
                top = b - h*scale
                for side, shade in [(-1, 0.66), (1, 0.46)]:
                    shadow = tuple(round(channel*shade) for channel in c)
                    pen.polygon([(a, top+scale/2), (a+side*scale, top),
                                 (a+side*scale, b), (a, b+scale/2)], shadow)
                pen.polygon([(a-scale, top), (a, top-scale/2), (a+scale, top), (a, top+scale/2)], c)
            name = BIOMES[biome].replace("_", " ").title()
            pen.text((ox+250, oy+237), f"{i}   {name}    /    {SHAPES[shape]}", white, font, anchor="mm")
        sheet.save(args.iso)
        print(args.iso.resolve())


if __name__ == "__main__":
    main()
