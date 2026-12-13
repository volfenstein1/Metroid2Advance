"""Make synchronized GIF comparisons from the projectile replay's PPM files."""

import argparse
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont


WEAPONS = {
    "power": "Power Beam",
    "ice": "Ice Beam",
    "wave": "Wave Beam",
    "spazer": "Spazer",
    "plasma": "Plasma Beam",
    "missile": "Missile",
}


def load_pair(directory, weapon, update):
    pair = []
    for mode in ("standard", "effects"):
        with Image.open(directory / f"{weapon}-{mode}-{update:02d}.ppm") as image:
            if image.size != (240, 160):
                raise ValueError(f"{weapon} {mode} frame {update} has unexpected dimensions")
            pair.append(image.convert("RGB"))
    return pair


def make_comparison(raw, output, weapon, title):
    updates = {"ice-hit": 44, "wave": 38, "missile": 38}.get(weapon, 26)
    pairs = [load_pair(raw, weapon, update) for update in range(updates)]
    changes = [box for standard, effects in pairs
               if (box := ImageChops.difference(standard, effects).getbbox())]
    if not changes:
        raise ValueError(f"{weapon} has no visible effects")
    # Keep Samus and the full wake in a fixed crop for both panes.
    samus_left = 62 if weapon == "ice-hit" else 112
    crop = (min(samus_left, min(box[0] for box in changes)),
            max(0, min(box[1] for box in changes) - 18),
            min(240, max(box[2] for box in changes) + 18),
            max(149, max(box[3] for box in changes)))
    width, height = (crop[2] - crop[0]) * 3, (crop[3] - crop[1]) * 3
    background = Image.new("RGB", (2 * width + 30, height + 62), (19, 25, 32))
    draw = ImageDraw.Draw(background)
    draw.fontmode = "1"
    draw.text((10, 7), title, font=ImageFont.load_default(size=17), fill=(232, 241, 249))
    panes = (10, width + 20)
    for x, label in zip(panes, ("Standard", "Projectile Effects")):
        draw.text((x, 30), label, font=ImageFont.load_default(size=13), fill=(174, 193, 212))
        draw.rectangle((x - 1, 49, x + width, 50 + height), outline=(52, 65, 78))

    # GIF viewers handle delays of at least two centiseconds consistently.
    # Sampling the four-step Ice cycle on even frames would hide two phases.
    fps = 50 if weapon == "ice" else 30
    samples = [pairs[round(i * 60 / fps)] for i in range(round(len(pairs) * fps / 60))]
    frames = []
    colors = set()
    for pair in samples:
        frame = background.copy()
        for x, image in zip(panes, pair):
            image = image.crop(crop).resize((width, height), Image.Resampling.NEAREST)
            frame.paste(image, (x, 50))
        colors.update(color for _, color in frame.getcolors(frame.width * frame.height))
        frames.append(frame)
    if len(colors) > 256:
        raise ValueError(f"{weapon} has too many colors for a lossless GIF palette")
    palette = Image.new("P", (1, 1))
    palette.putpalette([channel for color in sorted(colors) for channel in color])
    indexed = [frame.quantize(palette=palette, dither=Image.Dither.NONE) for frame in frames]
    durations = [10 * (round((i + 1) * 100 / fps) - round(i * 100 / fps))
                 for i in range(len(frames))]
    durations[0], durations[-1] = 240, 240
    indexed[0].save(output / f"{weapon}.gif", save_all=True, append_images=indexed[1:],
                    duration=durations, loop=0, disposal=1)


def make_sheet(raw, output, stills):
    # The same close-up in both rows keeps the original bolt as a size reference.
    panel_w, panel_h = 54 * 3, 40 * 3
    stride = panel_w + 10
    group_h = 2 * panel_h + 40
    sheet = Image.new("RGB", (78 + 3 * stride, 2 * group_h), (19, 25, 32))
    draw = ImageDraw.Draw(sheet)
    if stills:
        stills.mkdir(parents=True, exist_ok=True)
    for i, (weapon, title) in enumerate(WEAPONS.items()):
        x, y = 78 + (i % 3) * stride, (i // 3) * group_h
        draw.text((x, y + 3), title, fill=(232, 241, 249))
        update = {"ice": 18, "missile": 34}.get(weapon, 17)
        pair = load_pair(raw, weapon, update)
        left, top, right, bottom = ImageChops.difference(*pair).getbbox()
        cx, cy = (left + right) // 2, (top + bottom) // 2
        crop = (cx - 27, cy - 20, cx + 27, cy + 20)
        if stills:
            pair[1].crop(crop).resize((216, 160), Image.Resampling.NEAREST).save(stills / f"{weapon}.png")
        for row, (label, frame) in enumerate(zip(("Standard", "Effects"), pair)):
            top = y + 21 + row * (panel_h + 4)
            if i % 3 == 0:
                draw.text((10, top + panel_h // 2 - 7), label, fill=(174, 193, 212))
            sheet.paste(frame.crop(crop).resize((panel_w, panel_h), Image.Resampling.NEAREST), (x, top))
    sheet.save(output)
    if stills:
        # The crystal first reaches full size on impact fixture update 24.
        _, impact = load_pair(raw, "ice-hit", 24)
        impact.resize((480, 320), Image.Resampling.NEAREST).save(stills / "ice-hit.png")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("raw", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--sheet", type=Path, help="also save the six-weapon still comparison")
    parser.add_argument("--stills", type=Path, help="save individual effects crops alongside the comparison sheet")
    args = parser.parse_args()
    if args.stills and not args.sheet:
        parser.error("--stills requires --sheet")
    args.output.mkdir(parents=True, exist_ok=True)
    for weapon, title in WEAPONS.items():
        make_comparison(args.raw, args.output, weapon, title)
    make_comparison(args.raw, args.output, "ice-hit", "Ice Beam · Enemy impact")
    if args.sheet:
        make_sheet(args.raw, args.sheet, args.stills)


if __name__ == "__main__":
    main()
