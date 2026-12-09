"""Transfer Redux shading to World tile slots while preserving World silhouettes."""
import re
from collections import Counter


def tiles(data):
    return [data[i:i+16] for i in range(0, len(data), 16)]


def flip(tile, attr):
    rows = [tile[i:i+2] for i in range(0, 16, 2)]
    if attr & 0x40:
        rows.reverse()
    data = b"".join(rows)
    return bytes(REVERSE[b] for b in data) if attr & 0x20 else data


REVERSE = [int(f"{b:08b}"[::-1], 2) for b in range(256)]


def advance_title_tiles(background):
    """Letter the wide title's 48×8 strip using its existing palette."""
    letters = (
        "..##.. ....## ..... ..... ..... ..... .....",
        ".####. ....## ..... ..... ..... ..... .....",
        "##..## .##### ##.## .###. ####. .#### .###.",
        "##..## ##..## ##.## ...## ##.## ##... ##.##",
        "###### ##..## ##.## .#### ##.## ##... #####",
        "##..## ##..## .###. ##.## ##.## ##... ##...",
        "##..## .##### ..#.. .#### ##.## .#### .####",
    )
    cream, gold, copper, plum = 0x12, 0x42, 0x52, 0x54
    face = (cream, gold, cream, gold, gold, copper, copper)
    strip = [
        bytearray(b"".join(tile[8*y:8*y+8] for tile in background))
        for y in range(8)
    ]
    for y, row in enumerate(letters):
        lean = (7-y)//3
        for x, pixel in enumerate(row):
            if pixel == "#":
                col = 2 + x + lean
                strip[y+1][col+1] = plum
                strip[y][col] = face[y]
    return [b"".join(row[x:x+8] for row in strip) for x in range(0, 48, 8)]


def shade_inside(original, color):
    out = bytearray()
    for i in range(0, 16, 2):
        a, b = original[i:i+2]
        c, d = color[i:i+2]
        mask = a | b
        out.extend(((c & mask) | (a & ~(c | d)), (d & mask) | (b & ~(c | d))))
    return out


def terrain_tiles(original, colored, world_ids, redux_ids, attrs, banks):
    source, target = tiles(original), tiles(colored)
    uses = [Counter() for _ in source]
    for old, new, attr in zip(world_ids, redux_ids, attrs):
        if old < len(source) and new < len(target) and (attr & 7) == banks[old]:
            uses[old][(new, attr)] += 1
    art = bytearray()
    for tile, choices in zip(source, uses):
        if choices:
            (idx, attr), _ = choices.most_common(1)[0]
            replacement = flip(target[idx], attr)
            art.extend(shade_inside(tile, replacement))
        else:
            art.extend(tile)
    return art


def sprite_entries(text, label):
    body = text.split("\n" + label + ":", 1)[1].split("db METASPRITE_END", 1)[0]
    return [(int(y), int(x), int(t, 16), int(a, 16)) for y, x, t, a in
            re.findall(r"db\s+(-?\d+),\s*(-?\d+),\s*\$(\w+),\s*\$(\w+)", body)]


def pixels(tile):
    for y in range(8):
        lo, hi = tile[2*y:2*y+2]
        for x in range(8):
            bit = 7-x
            yield x, y, ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1)


def pose_art(world_src, redux_src, original, sheet, banks, variant=None):
    """Project materials from the equivalent animation frame onto the World pixels."""
    src = (world_src / "data/sprites_samus.asm").read_text()
    pointers = (world_src / "data/sprites_samusPointers.asm").read_text()
    world_names = re.findall(r"^\s*dw (\w+)", pointers, re.M)
    redux = (redux_src / "data/sprites_samus.asm").read_text()
    names = re.findall(r"^\s*dw (sprite\w+) ;", redux, re.M)
    loader = (redux_src / "bank_006.asm").read_text()
    frames = {name: [int(v, 16) for v in re.findall(r"\$(\w+)", data)]
              for name, data in re.findall(r"^\s*\.(\w+):[^\n]*\n\s*db ([^\n]+)", loader, re.M)}
    atlas = tiles(sheet)
    world_tiles = tiles(original)
    votes = {}
    for pose, world_name in enumerate(world_names[:0x3f]):
        if pose == 0x2a or 0x31 <= pose < 0x37 or pose == 13:
            continue
        if pose < 26:
            side = "R" if pose < 13 else "L"
            frame = ["FacingScreen", "Standing"+side, "StandingUp"+side,
                     "Run1", "Run2", "Run3", *[f"Run{i}Shoot{side}" for i in (1,2,3)],
                     "Jump"+side, "JumpUp"+side, "Crouch"+side, "JumpDown"][pose % 13]
        elif 0x2b <= pose <= 0x30:
            side = "R" if pose < 0x2e else "L"
            frame = f"Run{(pose-0x2b)%3+1}ShootUp{side}"
        elif pose in range(0x1a,0x1e) or pose in range(0x22,0x26):
            frame = "Spin"
        else:
            frame = "Ball"
        if variant:
            if frame != ("Spin" if variant.startswith("Spin") else "Ball"):
                continue
            frame = variant
        canvas = {}
        for y, x, slot, attr in reversed(sprite_entries(redux, names[pose])):
            if slot in (14, 15):  # Independently loaded cannon tip.
                continue
            index = frames[frame][slot]
            for col, row, shade in pixels(flip(atlas[index], attr)):
                if shade:
                    canvas[x+col, y+row] = (banks[index], shade)
        world_pose = sprite_entries(src, world_name)
        # World draws the muzzle as a swappable tile, but draws the sleeve
        # of the barrel into the adjoining body tile. Both use cannon green.
        barrel = set()
        for y, x, slot, attr in world_pose:
            if slot == 9:
                left = x if attr & 32 else x-5
                right = x+13 if attr & 32 else x+8
                barrel.update((px,py) for py in range(y,y+7) for px in range(left,right))
            elif slot == 8:
                barrel.update((px,py) for py in range(y,y+11) for px in range(x,x+8))
        # Downward aim has no separate muzzle tile. Follow the stepped
        # barrel outline in the World frame, reflected for the left pose.
        if frame == "JumpDown":
            for y, (left, right) in enumerate(((2,5),(1,5),(0,5),(0,5),
                                                (0,5),(0,5),(1,4),(1,4)), 8):
                barrel.update((x if pose == 12 else -1-x, y) for x in range(left,right+1))
        for y, x, slot, attr in world_pose:
            if slot in (8, 9):
                continue
            counters = votes.setdefault(slot, [Counter() for _ in range(64)])
            for col, row, shade in pixels(world_tiles[slot]):
                if not shade:
                    continue
                pos = x+(7-col if attr & 32 else col), y+(7-row if attr & 64 else row)
                sample = (6, shade) if pos in barrel else canvas.get(pos)
                if sample:
                    counters[8*row+col][sample] += 1
    result = {}
    for slot, counters in votes.items():
        materials = Counter()
        for counter in counters:
            for (bank, _), n in counter.items():
                materials[bank] += n
        primary = materials.most_common(1)[0][0] if materials else 5
        mixed = set(materials) <= {5,6,7} and len(materials) > 1
        rows = [0]*8
        for x, y, shade in pixels(world_tiles[slot]):
            if not shade:
                continue
            counter = counters[8*y+x]
            bank, color = counter.most_common(1)[0][0] if counter else (primary, shade)
            value = color + (4*(bank-5) if mixed else 0)
            rows[y] |= value << (4*x)
        assert all(bool((rows[y] >> (4*x)) & 15) == bool(shade)
                   for x,y,shade in pixels(world_tiles[slot]))
        result[slot] = (5 if mixed else primary, rows)
    return result


def credits_art(world_src, redux_src, sheets):
    """Project the Redux 8x16 ending sprites onto the World 8x8 sprite tiles."""
    world_text = (world_src / "data/sprites_credits.asm").read_text()
    pointers = (world_src / "data/sprites_creditsPointers.asm").read_text()
    world_names = re.findall(r"^\s*dw (\w+)", pointers, re.M)
    redux_text = (redux_src / "data/sprites_credits.asm").read_text()
    redux_names = re.findall(r"^\s*dw (\w+)", redux_text, re.M)
    original = tiles((world_src / "gfx/titleCredits/creditsSprTiles.chr").read_bytes())[:0xf0]
    votes = [[Counter() for _ in range(64)] for _ in original]
    for world_pose, redux_pose in zip(world_names, redux_names, strict=True):
        if not world_pose.startswith("sprite_credits") or "Unused" in world_pose:
            continue
        sheet = "Suitless" if "Suitless" in world_pose else "Varia"
        atlas, banks = sheets[sheet]
        canvas = {}
        for y, x, slot, attr in reversed(sprite_entries(redux_text, redux_pose)):
            for half in range(2):
                tile = (slot & ~1) + half
                top = y + 8*(half ^ bool(attr & 64))
                for col, row, shade in pixels(flip(atlas[tile], attr)):
                    if shade:
                        canvas[x+col, top+row] = 4*banks[tile & ~1] + shade
        for y, x, slot, attr in sprite_entries(world_text, world_pose):
            for col, row, shade in pixels(original[slot]):
                if shade:
                    pos = x+(7-col if attr & 32 else col), y+(7-row if attr & 64 else row)
                    if pos in canvas:
                        votes[slot][8*row+col][canvas[pos]] += 1

    # Preserve the World silhouette where the two drawings differ.
    colors = []
    for tile, samples in zip(original, votes):
        materials = Counter()
        for sample in samples:
            for ink, count in sample.items():
                materials[ink//4] += count
        material = materials.most_common(1)[0][0] if materials else 0
        inks = []
        for (_, _, shade), sample in zip(pixels(tile), samples):
            ink = sample.most_common(1)[0][0] if sample else 4*material+shade
            inks.append(ink if shade else 0)
        colors.append(inks)

    # Four three-shade materials fit in one GBA 4bpp bank. Suited and
    # suitless tiles use disjoint material groups in the Redux artwork.
    rows, banks = [], []
    for inks in colors:
        groups = {ink//16 for ink in inks if ink}
        assert len(groups) <= 1
        banks.append(1+next(iter(groups), 0))
        for y in range(8):
            rows.append(sum((inks[8*y+x] & 15) << (4*x) for x in range(8)))
    return rows, banks
