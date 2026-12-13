"""Pack weapon wakes into GBA 4bpp OBJ tiles, in three firing orientations."""

from math import sqrt
from pathlib import Path
import sys


# Pixel coordinates are relative to the center of a shot traveling right.
# Each pair of inks in OBJ palette 7 supplies a highlight and a shadow.
AMBER, OCHRE, FROST, SLATE, VIOLET, INDIGO = range(4, 10)
COPPER, RUST, LIME, MOSS, FLAME, ASH = range(10, 16)
ANCHORS = [(26, 15), (15, 26), (21, 21)]


def power_frame(tiles, phase, orientation):
    """Shrink the live two-tone tile into two successively smaller amber echoes."""
    anchor = ANCHORS[orientation]
    pixels = [[0] * 32 for _ in range(32)]
    core = COPPER if phase == 3 else AMBER
    far_columns = (2, 4) if orientation == 2 else (1, 4)
    # Offsets leave one empty pixel between opaque edges, including diagonals.
    diagonal = orientation == 2
    stamps = (
        (5 if diagonal else 6, (1, 3, 5), (2, 4, 6), core, RUST),
        (8 if diagonal else 9, far_columns, (1, 4), COPPER, OCHRE),
    )
    for back, columns, rows, highlight, rim in stamps:
        x0 = anchor[0] - len(columns)//2 - (back if orientation != 1 else 0)
        y0 = anchor[1] - len(rows)//2 - (back if orientation != 0 else 0)
        for y, source_y in enumerate(rows):
            for x, source_x in enumerate(columns):
                sx, sy = source_x, source_y
                if orientation == 2:
                    # show_wide_sprite samples an up-right bolt. The canonical
                    # wake points down-right and hardware flips it for up shots.
                    row = 7-source_y
                    sx = (181*(source_x-row) + 1024) >> 8
                    sy = (181*(source_x+row-7) + 1024) >> 8
                if not (0 <= sx < 8 and 0 <= sy < 8):
                    continue
                addr = 16*(orientation == 1) + 2*sy
                shift = 7-sx
                shade = ((tiles[addr] >> shift) & 1) | (((tiles[addr+1] >> shift) & 1) << 1)
                if shade:
                    pixels[y0+y][x0+x] = highlight if shade == 1 else rim
    return anchor, pixels


def ice(draw, phase):
    # Keep the bevel close to the bolt. The frost grains recede along its axis.
    draw(SLATE, (-7, 1), (-3, 1))
    draw(SLATE, (-12, 0), (-3, 0))
    draw(FROST, (-7, 0), (-3, 0))
    draw(SLATE, (-15-phase, 0), (-14-phase, 0))
    draw(INDIGO, (-21-phase, 0), (-20-phase, 0))


def ice_crystal(draw, phase):
    # A six-point crystal branches out from the contact and fractures at the tips.
    if phase < 4:
        r = (3, 6, 9, 11)[phase]
        draw(FROST, (0, -r), (0, r))
        for side in (-1, 1):
            for up in (-1, 1):
                draw(SLATE, (0, 0), (side*r, up*(r//2)))
                draw(FROST, (side*2, up), (side*r, up*(r//2+1)))
                if phase:
                    draw(FROST, (0, up*(r-3)), (side*3, up*r))
                    draw(FROST, (side*(r-3), up*(r//2-1)), (side*(r-3), up*(r//2+2)))
                    draw(SLATE, (side*(r-3), up*(r//2-1)), (side*r, up*(r//2-2)))
    else:
        r = (9, 11, 13)[phase-4]
        for x, y in ((0,-r), (r,-r//2), (r,r//2), (0,r), (-r,r//2), (-r,-r//2)):
            draw(SLATE, (x*2//3, y*2//3), (x, y))
            if phase < 6:
                draw(FROST, (x, y), (x+1, y-1))


def wave(draw, phase):
    # Trace the last six displacements of the bolt. The phase saved in
    # the projectile slot indexes the NEXT velocity at World 01:5183.
    transverse = (0, 7, 5, 2, 0, -2, -5, -7, 0, -7, -5, -2, 0, 2, 5, 7)
    x = y = 0
    for step, ink in enumerate((VIOLET, VIOLET, VIOLET, INDIGO, INDIGO, INDIGO), 1):
        previous = (x - 2, y - transverse[(phase - step) % 16])
        draw(ink, (x, y), previous)
        if step == 2:
            draw(INDIGO, (x - 1, y), (previous[0] - 1, previous[1]))
        x, y = previous


def spazer(draw, phase):
    # A short afterimage of each bolt narrows to a broken centerline.
    # The three original projectiles already supply the lateral spread.
    tip = (-13, -14, -15, -14)[phase]
    draw(RUST, (-10, 0), (-7, -1), (-4, -1), (-3, 0),
         (-4, 1), (-7, 1), (-10, 0))
    draw(COPPER, (-8, 0), (-4, 0))
    draw(RUST, (tip, 0), (-12, 0))


def plasma(draw, phase):
    # A rotating filament wraps each segment of the long green lance.
    heights = (0, 2, 4, 3, 0, -2, -4, -3)
    path = [(x, heights[(i + 2 * phase) % 8]) for i, x in enumerate(range(-12, 5, 2))]
    draw(MOSS, *path)
    for a, b in zip(path, path[1:]):
        if a[1] + b[1] > 4:
            draw(LIME, a, b)


def exhaust_cone(draw, tip):
    shoulder = -min(6, tip - 1)
    if tip >= 10:
        draw(ASH, (-tip - 1, 0), (shoulder, -2), (-3, -1))
    draw(FLAME, (-tip, 0), (shoulder, -1), (-3, 0),
         (shoulder, 1), (-tip, 0))
    draw(AMBER, (max(-tip + 1, -8), 0), (-4, 0))


def smoke_curl(draw, x, y):
    draw(ASH, (x + 2, y + 1), (x, y + 2), (x - 2, y + 1),
         (x - 3, y - 1), (x - 2, y - 2))


def missile_launch(draw, stage):
    # The nozzle lights first. There is room for the first wisp at stage 3.
    exhaust_cone(draw, (6, 8, 11, 12)[stage])
    if stage == 3:
        smoke_curl(draw, -14, 0)


def missile(draw, phase):
    exhaust_cone(draw, (11, 13, 12, 10)[phase])
    smoke_curl(draw, -13 - phase, (0, -1, -1, 0)[phase])
    x, y = -20 - phase, -1 - phase // 2
    draw(ASH, (x - 2, y + 2), (x - 3, y), (x - 2, y - 2), (x, y - 3), (x + 2, y - 2))


def render(artist, phase, orientation):
    strokes = {}

    def project(x, y):
        if orientation == 1:
            x, y = y, x
        elif orientation == 2:
            x, y = round((x - y) / sqrt(2)), round((x + y) / sqrt(2))
        return x, y

    def paint(ink, *points):
        for (x, y), (end_x, end_y) in zip(points, points[1:]):
            dx, dy = end_x - x, end_y - y
            steps = max(abs(dx), abs(dy), 1)
            for i in range(steps + 1):
                col, row = x + round(i * dx / steps), y + round(i * dy / steps)
                strokes[col, row] = ink

    def draw(ink, *points):
        paint(ink, *(project(x, y) for x, y in points))

    artist(draw, phase)
    anchor = ANCHORS[orientation]
    if artist == ice_crystal:
        anchor = (16, 16)
    elif artist == wave:
        # Either side of the wave crest can fill most of the sprite.
        xs, ys = zip(*strokes)
        anchor = ((31 - max(xs) - min(xs)) // 2, (31 - max(ys) - min(ys)) // 2)
    pixels = [[0] * 32 for _ in range(32)]
    for (x, y), ink in strokes.items():
        col, row = anchor[0] + x, anchor[1] + y
        assert 0 <= col < 32 and 0 <= row < 32, (artist.__name__, phase, col, row)
        pixels[row][col] = ink
    return anchor, pixels


def tile_words(pixels):
    for top in range(0, 32, 8):
        for left in range(0, 32, 8):
            for row in pixels[top:top + 8]:
                yield sum(ink << (4 * i) for i, ink in enumerate(row[left:left + 8]))


def main(output, suit_art):
    with output.open("w") as header:
        # Frames and anchors use the same weapon/phase/orientation ordering.
        weapons = (ice, wave, spazer, plasma, missile_launch, missile)
        tiles = suit_art.read_bytes()[16*0x7e:16*0x80]
        assert len(tiles) == 32
        header.write("enum { power_frame = 0 };\n")
        frames = [[power_frame(tiles, phase, orientation) for orientation in range(3)]
                  for phase in range(4)]
        for weapon in weapons:
            header.write(f"enum {{ {weapon.__name__}_frame = {len(frames)} }};\n")
            count = 16 if weapon == wave else 4
            for phase in range(count):
                frames.append([render(weapon, phase, orientation) for orientation in range(3)])
        header.write("static const uint8_t fx_anchors[][3][2] = {\n")
        for frame in frames:
            header.write("{" + ",".join(f"{{{x},{y}}}" for (x, y), _ in frame) + "},\n")
        header.write("};\nstatic const uint32_t fx_tiles[][3][128] = {\n")
        for frame in frames:
            header.write("{\n")
            for _, pixels in frame:
                header.write("{" + ",".join(hex(word) for word in tile_words(pixels)) + "},\n")
            header.write("},\n")
        header.write("};\n")
        header.write("static const uint32_t impact_tiles[][128] = {\n")
        for phase in range(7):
            _, pixels = render(ice_crystal, phase, 0)
            header.write("{" + ",".join(hex(word) for word in tile_words(pixels)) + "},\n")
        header.write("};\n")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
