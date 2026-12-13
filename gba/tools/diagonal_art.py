"""Assemble the Advance movement and aiming sprites from the colored suit tiles."""
from pathlib import Path
from struct import unpack_from

from redux_art import pixels, sprite_entries


def take_cannon(canvas, muzzle, tip_x, tip_y, left):
    """Detach the sleeve from the body tiles and fit the equipped World muzzle."""
    facing = -1 if left else 1
    # Define +x toward the muzzle in either facing. The swappable tip is
    # only the last tile of the cannon, with the cuff in the body tiles.
    root_x = tip_x + (11 if left else -4)
    root_y = tip_y + 3
    barrel = {}
    for y in range(-3, 5):
        for x in range(-1, 12):
            pos = root_x + facing*x, root_y + y
            ink = canvas.get(pos, 0)
            if 5 <= ink <= 7:
                barrel[x,y] = canvas.pop(pos)
    for x,y,shade in pixels(muzzle):
        if shade:
            barrel[x+4,y-3] = 4+shade

    return root_x, root_y, barrel


def turned_cannon(barrel, cosine, sine):
    """Sample the rigid forearm about its cuff using 8.8 fixed-point angles."""
    for v in range(-13, 14):
        for u in range(-5, 14):
            x = (cosine*u + sine*v + 128)//256
            y = (cosine*v - sine*u + 128)//256
            if (x,y) in barrel:
                yield u, v, barrel[x,y]


def angle_arm(canvas, muzzle, tip_x, tip_y, left, down):
    facing = -1 if left else 1
    root_x, root_y, barrel = take_cannon(canvas, muzzle, tip_x, tip_y, left)
    if down:
        # Lowering the forearm exposes armor that World drew as part of the
        # horizontal cuff. Rebuild its collar and lower seam behind the arm.
        for v, shades in ((-3, "1223"), (-2, "2123"), (3, "23")):
            for u, shade in enumerate(shades, start=-1):
                if (u, v) in barrel:
                    canvas.setdefault((root_x+facing*u, root_y+v), int(shade))
    # Raise or lower the elbow with the aim. Keep a short segment of the
    # upper arm in front of the torso, with a bright shoulder and shaded cuff.
    elbow_x = root_x + facing*2
    elbow_y = root_y + (0 if down else -2)
    sleeve = (" 33233 ", "3122123", " 322223", "  3333 ") if down else (
             "   333 ", " 311123", "3222223", " 33333 ")
    for row,line in enumerate(sleeve):
        for col,ink in enumerate(line):
            if ink != " ":
                canvas[elbow_x+facing*(col-5),elbow_y+row-1] = int(ink)

    # Inverse sample pixel centers. The round contour, grip rings and
    # missile prongs all come from the same artwork as horizontal aiming.
    slope = 1 if down else -1
    for u,v,ink in turned_cannon(barrel, 181, slope*181):
        canvas[elbow_x+facing*u,elbow_y+v] = ink
    # The shot starts at the centerline of the actual muzzle opening.
    end = max(x for x,y in barrel if abs(y) <= 1)
    reach = (181*end+128)//256
    return elbow_x+facing*reach, elbow_y+slope*reach


def suit_pixels(entries, base, muzzle=None):
    canvas = {}
    for y, x, tile, attr in reversed(entries):
        if tile == 9:
            if muzzle is not None:
                for col,row,shade in pixels(muzzle):
                    if shade:
                        px = x + (7-col if attr & 32 else col)
                        py = y + (7-row if attr & 64 else row)
                        canvas[px,py] = 4+shade
            continue
        bank, rows = base[tile]
        for row, bits in enumerate(rows):
            for col in range(8):
                ink = (bits >> (4*col)) & 15
                if ink:
                    px = x + (7-col if attr & 32 else col)
                    py = y + (7-row if attr & 64 else row)
                    canvas[px, py] = ink + (bank-5)*4
    return canvas


def diagonal_frames(src, base):
    text = (src / "data/sprites_samus.asm").read_text()
    frames, muzzles, bounds = [], [], []
    for missile in range(2):
        weapon = "cannonMissile" if missile else "cannonBeam"
        muzzle = ((src / "gfx/samus/cannonMissile.chr").read_bytes()[16:32]
                  if weapon == "cannonMissile" else
                  (src / "gfx/samus/samusPowerSuit.chr").read_bytes()[9*16:10*16])
        for down in range(2):
            for left in range(2):
                side = "Left" if left else "Right"
                poses = ["Stand"+side, *[f"Run{side}Shooting_frame{i}" for i in (1,2,3)],
                         "Jump"+side, "Crouch"+side]
                for name in poses:
                    entries = sprite_entries(text, "sprite_samus"+name)
                    canvas = suit_pixels(entries, base)
                    tip_x, tip_y = next((x, y) for y, x, t, a in entries if t == 9)
                    muzzles.extend(angle_arm(canvas, muzzle, tip_x, tip_y, left, down))
                    assert all(-32 <= x < 32 and -32 <= y < 32 and 0 < v < 12
                               for (x,y),v in canvas.items())
                    xs, ys = zip(*canvas)
                    bounds.extend((min(xs)+32, min(ys)+32, max(xs)+33, max(ys)+33))
                    frames.append([sum(canvas.get((tx+x,ty+y),0) << (4*x) for x in range(8))
                                   for ty in range(-32,32,8) for tx in range(-32,32,8)
                                   for y in range(8)])
    return frames, muzzles, bounds


# Cuff positions in the oriented 32x64 body cells, measured from the left
# and top. The last two columns give the barrel angle (cos, sin) in 8.8.
# Master-sheet column, near cuff, far cuff, rotation. Keep the hang,
# pull, tuck, weight transfer and standing silhouettes for each facing.
ledge_mounts = (
    (0,  (9,34),  (13,36), (49,251)),
    (2,  (9,33),  (13,35), (66,247)),
    (6,  (11,35), (12,37), (139,215)),
    (10, (15,38), (12,40), (199,161)),
    (15, (18,28), (14,28), (256,0)),
)


def ledge_frames(src, base, suit_row):
    """Composite the equipped cannon with the indexed body, then tile each OBJ."""
    sheet = (Path(__file__).resolve().parents[1] / "art/samus-ledge.bmp").read_bytes()
    offset, = unpack_from("<I", sheet, 10)
    width, height, planes, depth, compression = unpack_from("<iiHHI", sheet, 18)
    if (sheet[:2] != b"BM" or (width, abs(height), planes, depth, compression)
            != (512, 256, 1, 8, 0) or len(sheet) < offset + width * abs(height)):
        raise ValueError("samus-ledge.bmp must be a 512×256 uncompressed 8-bit indexed BMP")
    pixels = sheet[offset:offset + width * abs(height)]
    if set(pixels) - {0, 1, 2, 3, 9, 10, 11}:
        raise ValueError("ledge body contains a pixel outside its armor and visor ramps")

    text = (src / "data/sprites_samus.asm").read_text()
    words = []
    for weapon in ("cannonBeam", "cannonMissile"):
        muzzle = ((src / "gfx/samus/cannonMissile.chr").read_bytes()[16:32]
                  if weapon == "cannonMissile" else
                  (src / "gfx/samus/samusPowerSuit.chr").read_bytes()[9*16:10*16])
        for left, side in enumerate(("Right","Left")):
            entries = sprite_entries(text, "sprite_samusStand"+side)
            tip_x, tip_y = next((x,y) for y,x,t,a in entries if t == 9)
            _, _, barrel = take_cannon(suit_pixels(entries, base), muzzle, tip_x, tip_y, left)
            standing = suit_pixels(entries, base, muzzle)
            facing = -1 if left else 1
            for frame, near, far, angle in ledge_mounts:
                body = []
                for y in range(64):
                    row = (2*suit_row+left)*64+y
                    if height > 0:
                        row = height-1-row
                    start = row*width+32*frame
                    body.append(bytearray(pixels[start:start+32]))
                if frame == 15:
                    # Restore the complete native standing pose and its original
                    # OAM overlap order on the last update of the climb.
                    for (x,y), ink in standing.items():
                        body[y+32][x+16] = ink
                else:
                    cx,cy = far if left else near
                    for u,v,ink in turned_cannon(barrel, *angle):
                        x,y = cx+facing*u,cy+v
                        if not (0 <= x < 32 and 0 <= y < 64):
                            raise ValueError(f"{side} ledge cannon exceeds cell {frame}")
                        if not left or not body[y][x]:
                            body[y][x] = ink
                for ty in range(0,64,8):
                    for tx in range(0,32,8):
                        for row in body[ty:ty+8]:
                            words.append(sum(ink << (4*x) for x,ink in enumerate(row[tx:tx+8])))
    return words
