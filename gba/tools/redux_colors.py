"""Generate native palette banks and tile assignments from the two disassemblies."""
from collections import Counter
from pathlib import Path
import re
from random import Random
import struct
import subprocess
import sys
import tempfile
from diagonal_art import diagonal_frames, ledge_frames
from redux_art import advance_title_tiles, credits_art, pose_art, terrain_tiles, tiles as split_tiles

redux, world, output = map(Path, sys.argv[1:4])
aim_parts = []
gfx = redux / "gfx"
symbols = dict((name, int(addr, 16)) for addr, name in re.findall(
    r"^\w\w:(\w{4}) (\w+)$", (world / "out/M2RoS.sym").read_text(), re.M))


def values(line):
    return [int(x, 16) for x in re.findall(r"\$([a-fA-F0-9]+)", line)]


def tile_ids(path):
    return [v for line in path.read_text().splitlines() if line.strip().startswith("db ")
            for v in values(line.partition(";")[0])]


def array(name, data, kind="uint8_t", section=None):
    attr = f' __attribute__((section("{section}")))' if section else ""
    rows = [", ".join(map(str, data[i:i+16])) for i in range(0, len(data), 16)]
    return f"static const {kind} {name}[]{attr} = {{\n" + ",\n".join(rows) + "\n};\n"


def assignments(tiles, colors):
    counts = [Counter() for _ in range(256)]
    for tile, color in zip(tiles, colors, strict=True):
        counts[tile][color & 7] += 1
    return [c.most_common(1)[0][0] if c else 7 for c in counts]


def image_data(path, palette, *flags):
    with tempfile.TemporaryDirectory() as tmp:
        attrs = Path(tmp) / "ids"
        args = ["rgbgfx", "-a", str(attrs), "-o", str(Path(tmp) / "tiles")]
        if palette:
            args += ["-c", "gbc:" + str(palette), "-n", "16"]
        subprocess.run(args + list(flags) + [str(path)], check=True)
        return (Path(tmp) / "tiles").read_bytes(), [v & 7 for v in attrs.read_bytes()]


def image_ids(path, palette, *flags):
    return image_data(path, palette, *flags)[1]


def rgb555(rgb):
    return ((rgb >> 19) & 31) | (((rgb >> 11) & 31) << 5) | (((rgb >> 3) & 31) << 10)


# Lighting for the wide edition. Keep index zero and the mod's palette
# assignments, including the dedicated visor, damage and freeze banks.
wide_materials = {
    "surface": {
        1: (0xE7AC61, 0xB96C3B, 0x633944),  # Gunship plating
        3: (0xAEBC82, 0x627E58, 0x294638),  # Surface vegetation
        6: (0xA1D4DF, 0x386A82, 0x18283E),  # Glass and engines
    },
    "caveFirst": {
        0: (0x393B43, 0x252A35, 0x141820),  # Recessed stone
        1: (0xA2B8B8, 0x68828C, 0x394857),  # Exposed rock
    },
}
parts = []
names = []
families = {}
for match in re.finditer(r"^palettes_(\w+):(.*?)(?=^palettes_|\Z)",
                         (redux / "colors.asm").read_text(), re.M | re.S):
    name, body = match.groups()
    include = re.search(r'include "([^"]+)"', body)
    if include:
        path = redux / include[1]
        families.setdefault(path.parent.name, []).append(name)
        body = path.read_text()
    words = []
    for line in body.splitlines():
        line = line.partition(";")[0].strip()
        if line.startswith("Palette "):
            words.extend(rgb555(c) for c in values(line))
        elif line.startswith("dw "):
            words.extend(values(line))
        elif line.startswith("incbin "):
            raw = (redux / line.split('"')[1]).read_bytes()
            words.extend(struct.unpack(f"<{len(raw)//2}H", raw))
    if name == "Title":
        # Redux uploads a full 32-word BG block before reading OBJ colors.
        # Its shorter title table therefore starts OBJ bank 0 at color 32.
        words += [0]*(64-len(words))
    if len(words) != 64:
        raise ValueError(f"{name}: {len(words)} colors")
    if include:
        graded = words.copy()
        for bank, shades in wide_materials.get(name, {}).items():
            graded[bank*4+1:bank*4+4] = [rgb555(c) for c in shades]
        # Turn the armor's magenta midtone toward red-orange; the secondary
        # visor and cannon greens remain the region-specific Redux colors.
        graded[53:56] = [rgb555(c) for c in (0xF5BD52, 0xCF553A, 0x6A2537)]
        parts.append("#ifdef WIDE_HUD")
        parts.append(array("colors_" + name, graded, "uint16_t"))
        parts.append("#else")
    parts.append(array("colors_" + name, words, "uint16_t"))
    if include:
        parts.append("#endif")
    names.append(name)

parts.append("enum { " + ", ".join("set_"+n for n in names) + " };")
parts.append("static const uint16_t *const color_sets[] = {" +
             ", ".join("colors_"+n for n in names) + "};")
landings = []
doors = [255]*512
for door, body in re.findall(r"^door([\dA-F]{3}):(.*?)(?=^door|\Z)",
                             (redux / "maps/doors.asm").read_text(), re.M | re.S):
    color = re.search(r"LOAD_COLOR palettes_(\w+)", body)
    if color:
        doors[int(door, 16)] = names.index(color[1])
        warp = re.search(r"WARP \$(\w+), \$(\w+)", body)
        if warp:
            landings.append((int(warp[1],16), int(warp[2],16), names.index(color[1])))
parts.append(array("door_colors", doors))
parts.append("static const uint8_t entrances[][3] = {" +
             ",".join("{%d,%d,%d}" % entry for entry in landings) + "};")
for family, members in families.items():
    parts.append("static const uint32_t family_" + family + " = " +
                 " | ".join("(1u << set_"+m+")" for m in members) + ";")

terrain_cases = []
family_cases = []
cases = []
for table in sorted((world / "SRC/tilesets").glob("*_metatiles.asm")):
    name = table.name.split("_")[0]
    family = "lavaCaves" if name.startswith("lavaCaves") else name
    suffix = "_" + name[9:].lower() if family != name else ""
    ids = tile_ids(redux / "tilesets" / family / ("colorid"+suffix+".asm"))
    tiles = tile_ids(table)
    banks = assignments(tiles, ids[:len(tiles)])
    parts.append(array("tiles_"+name, banks))
    mapped = tile_ids(redux / "tilesets" / family / ("metatiles"+suffix+".asm"))
    variants = ["A","B","C"] if family == "lavaCaves" else [""]
    for variant in variants:
        asset = family + variant if variant else {"surface":"surfaceBG", "queen":"queenBG"}.get(family, family)
        original = (world / "SRC/tilesets" / (asset+".chr")).read_bytes()
        path = "BG_"+variant if variant else "BG"
        colored = (redux / "tilesets" / family / (path+".chr")).read_bytes()
        art = terrain_tiles(original, colored, tiles, mapped, ids, banks)
        label = "art_"+name+variant
        parts.append(array(label, art))
        key = (symbols["metatiles_"+name] << 16) | symbols["gfx_"+asset]
        terrain_cases.append(f"case {key}u: return {label};")
    family_cases.append(f'case {symbols["metatiles_"+name]}: return family_{family};')
    cases.append(f'case {symbols["metatiles_"+name]}: return tiles_{name};')
parts.append("static const uint8_t *area_tiles(unsigned address) { switch(address) {" +
             "".join(cases) + "default: return tiles_surface; }}")

parts.append("static uint32_t area_family(unsigned address) { switch(address) {" + "".join(family_cases) + "default: return family_surface; }}")

parts.append("static const uint8_t *terrain_art(uint32_t key) { switch(key) {" +
             "".join(terrain_cases) + "default: return 0; }}")
cases = []
for path in sorted((gfx / "enemies").glob("*.png")):
    name = path.stem
    palette = path.parent / "queen_all.pal" if name == "queenSPR" else gfx / "color_all.pal"
    parts.append(array("obj_"+name, image_ids(path, palette)))
    cases.append(f'case {symbols["gfx_"+name]}: return obj_{name};')
parts.append("static const uint8_t *enemy_tiles(unsigned address) { switch(address) {" +
             "".join(cases) + "default: return obj_surfaceSPR; }}")
ending_sheets = {}
for name in ["samus/samusPowerSuit", "samus/samusVariaSuit", "commonItems","samus/hud",
             "titleCredits/creditsSprTilesVaria", "titleCredits/creditsSprTilesSuitless"]:
    credits = "credits" in name
    palette = gfx / ("titleCredits/creditsSprTiles.pal" if credits else "color_all.pal")
    colored, ids = image_data(gfx/(name+".png"), palette, *(["-Z"] if credits else []))
    short = name.split("/")[-1]
    if short in ("samusPowerSuit", "samusVariaSuit"):
        original = (world / "SRC/gfx" / (name+".chr")).read_bytes()[:0x7b0]
        suit_ids = [5]*0x7b
        base = pose_art(world / "SRC", redux, original, colored, ids)
        frames, muzzles, bounds = diagonal_frames(world / "SRC", base)
        aim_parts.append(array("bounds_"+short, bounds))
        aim_parts.append(array("aim_"+short, [row for frame in frames for row in frame], "uint32_t"))
        aim_parts.append(array("ledge_"+short, ledge_frames(world / "SRC", base, 0 if short == "samusPowerSuit" else 1), "uint32_t", ".ledge_art"))
        if short == "samusPowerSuit":
            aim_parts.append(array("aim_muzzles", muzzles, "int8_t"))
        rows = [0]*(0x7b*8)
        for slot, (bank, tile) in base.items():
            suit_ids[slot] = bank
            rows[slot*8:slot*8+8] = tile
        parts.append(array("pose_"+short, rows, "uint32_t"))
        if short == "samusPowerSuit":
            parts.append(array("pose_used", [int(i in base) for i in range(0x7b)]))
        parts.append(f"enum {{ addr_{short} = {6*0x4000 + symbols['gfx_'+short]-0x4000} }};")
        variants = []
        for frame, asset, first, second in (
                ("SpinScrew","spinScrew",0x50,0x60), ("SpinSpace","spinSpace",0x50,0x60),
                ("SpinSpaceScrew","spinSpaceScrew",0x50,0x60), ("BallSpring","springBall",0x59,0x69)):
            patched = bytearray(original)
            spans = []
            for slot, half in ((first,"Top"), (second,"Bottom")):
                label = asset+half
                data = (world / "SRC/gfx/samus" / (label+".chr")).read_bytes()
                patched[slot*16:slot*16+len(data)] = data
                spans.append((slot,len(data)//16,label))
            art = pose_art(world / "SRC", redux, patched, colored, ids, frame)
            for slot, count, label in spans:
                key = short+"_"+label
                entries = [art[i] for i in range(slot,slot+count)]
                parts.append(array("pose_"+key,[v for _,tile in entries for v in tile],"uint32_t"))
                parts.append(array("bank_"+key,[bank for bank,_ in entries]))
                addr = 6*0x4000 + symbols["gfx_"+label]-0x4000
                variants.append(f"{{{slot},{count},{addr},pose_{key},bank_{key}}}")
        if short == "samusPowerSuit":
            parts.append("struct suit_patch { unsigned first, count, address; "
                         "const uint32_t *rows; const uint8_t *banks; };")
        parts.append("static const struct suit_patch patches_"+short+"[] = {"+",".join(variants)+"};")
        ids = suit_ids
    if credits:
        ending_sheets[short.removeprefix("creditsSprTiles")] = split_tiles(colored), ids
    parts.append(array("obj_"+short, ids))
rows, banks = credits_art(world / "SRC", redux, ending_sheets)
parts += ["#ifdef WIDE_HUD", array("ending_rows", rows, "uint32_t"),
          array("ending_banks", banks), "#endif"]
for weapon in ["cannonBeam", "cannonMissile", "beamIce", "beamWave", "beamSpazer", "beamPlasma"]:
    parts.append(array("obj_"+weapon, image_ids(gfx/("samus/"+weapon+".png"), gfx/"color_all.pal")))
# The first row contains the title objects. The next 18 rows are the
# background, with a separate palette assignment for each tile occurrence.
title_sheet = gfx / "titleCredits/titleScreen.png"
title_bits, title_banks = image_data(title_sheet, gfx / "titleCredits/titleScreen.pal")
def title_pixel(tile, x, y):
    lo, hi = title_bits[16*tile+2*y:16*tile+2*y+2]
    return ((lo >> (7-x)) & 1) | (((hi >> (7-x)) & 1) << 1)

pixels = []
for y in range(144):
    row = []
    for x in range(160):
        tile = (1+y//8)*32 + x//8
        row.append(16*title_banks[tile] + 1 + title_pixel(tile,x%8,y%8))
    pixels.append(row)

# Redux draws the red II across palette boundaries using eight fixed objects.
sprites = (redux / "data/sprites_credits.asm").read_text()
overlay = sprites.split("sprite_title_overlayII:", 1)[1].split("db METASPRITE_END", 1)[0]
for dy, dx, tile_id in re.findall(r"db\s+(-?\d+),\s*(-?\d+), \$([0-9A-F]+), \$00", overlay):
    tile = int(tile_id,16)-0x80
    for y in range(8):
        for x in range(8):
            shade = title_pixel(tile,x,y)
            if shade:
                pixels[0x74-16+int(dy)+y][0x44-8+int(dx)+x] = 16*(1+title_banks[tile])+1+shade

tiles, entries = {}, []
for y in range(0,144,8):
    for x in range(0,160,8):
        block = bytes(p for row in pixels[y:y+8] for p in row[x:x+8])
        entries.append(tiles.setdefault(block,len(tiles)))
title_tiles = list(tiles)

def title_background(blocks):
    assert len(blocks)*64 <= 0x4000
    words = [word for word, in struct.iter_unpack("<I", b"".join(blocks))]
    return array("title_background", words, "uint32_t")

# Extend the sky with the same point stars and four-point glints used in
# the Redux artwork. A fixed seed keeps each build's composition identical.
sky = Random(388)
blank = entries[1]
star_sources = [(0, 0), (2, 0), (13, 0), (0, 13), (7, 0), (18, 0), (12, 0)]
wide_entries = [blank] * (30*20)
for y in range(18):
    start = (y+1)*30 + 5
    wide_entries[start:start+20] = entries[y*20:(y+1)*20]
for columns, rows, count in [(range(5), range(20), 18), (range(25,30), range(20), 18),
                             (range(5,25), (0,19), 7)]:
    cells = [y*30+x for y in rows for x in columns]
    for cell in sky.sample(cells,count):
        x,y = sky.choice(star_sources)
        wide_entries[cell] = entries[y*20+x]
# Tuck the word under the right side of METROID, beside the red numeral.
advance_start = 9*30 + 18  # (144, 72) on the GBA display
advance_cells = slice(advance_start, advance_start + 6)
advance = advance_title_tiles([title_tiles[i] for i in wide_entries[advance_cells]])
wide_title = wide_entries.copy()
wide_title[advance_cells] = range(len(title_tiles), len(title_tiles) + len(advance))
parts.append("#ifdef WIDE_HUD")
parts.append(title_background(title_tiles + advance))
parts.append(array("title_entries", wide_title))
# Reuse the authored stars and their spacing. Copy only matching title cells,
# omitting the logo and lettering. The terrain palette supplies their light.
star_ids = [entries[y*20+x] for x,y in star_sources]
star_ids = list(dict.fromkeys(star_ids))
star_cells = []
for row in range(32):
    for col in range(32):
        tile = wide_entries[((row-12) % 20)*30 + col % 30]
        star_cells.append((6 << 12) | (401 + star_ids.index(tile)) if tile in star_ids else 400)
parts.append(array("landing_sky", star_cells, "uint16_t"))
star_rows = []
for tile in star_ids:
    block = title_tiles[tile]
    for y in range(8):
        star_rows.append(sum(((0, 2, 3, 4)[(pixel-1) % 4]) << (4*x)
                             for x,pixel in enumerate(block[8*y:8*y+8])))
parts.append(array("landing_star_rows", star_rows, "uint32_t"))
parts.append("#else")
parts.append(title_background(title_tiles))
parts.append(array("title_entries", entries))
parts.append("#endif")
parts.append(array("title_object_tiles", title_bits[:17*16]))
parts.append(array("title_object_banks", title_banks[:17]))
credits_bg = [0]*256
for name, start, count in [("theEnd", 0, 16), ("creditsFont", 0x20, 32),
                            ("creditsNumbers", 0xf0, 16)]:
    ids = image_ids(gfx / ("titleCredits/"+name+".png"), gfx / "color_all.pal",
                    *(["-Z"] if name == "creditsNumbers" else []))
    credits_bg[start:start+count] = ids[:count]
parts.append(array("credits_tiles", credits_bg))
output.write_text("\n".join(parts))

if len(sys.argv) > 4:
    Path(sys.argv[4]).write_text("\n".join(aim_parts))
