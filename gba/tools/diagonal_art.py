"""Build diagonal aim sprites from the remaster's colored animation frames."""
from redux_art import pixels, sprite_entries


def angle_arm(canvas, muzzle, tip_x, tip_y, left, down):
    """Turn the assembled World forearm around its cuff in local coordinates."""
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
    for v in range(-12,13):
        for u in range(-5,14):
            x = (181*(u+slope*v)+128)//256
            y = (181*(v-slope*u)+128)//256
            if (x,y) in barrel:
                canvas[elbow_x+facing*u,elbow_y+v] = barrel[x,y]
    # The shot starts at the centerline of the actual muzzle opening.
    end = max(x for x,y in barrel if abs(y) <= 1)
    reach = (181*end+128)//256
    return elbow_x+facing*reach, elbow_y+slope*reach


def diagonal_frames(src, base):
    text = (src / "data/sprites_samus.asm").read_text()
    frames, muzzles = [], []
    for missile in range(2):
        weapon = "cannonMissile" if missile else "cannonBeam"
        muzzle = (src / "gfx/samus" / (weapon+".chr")).read_bytes()[16:32]
        for down in range(2):
            for left in range(2):
                side = "Left" if left else "Right"
                poses = ["Stand"+side, *[f"Run{side}Shooting_frame{i}" for i in (1,2,3)],
                         "Jump"+side, "Crouch"+side]
                for name in poses:
                    entries = sprite_entries(text, "sprite_samus"+name)
                    canvas = {}
                    for y,x,t,a in reversed(entries):
                        if t == 9:
                            tip_x, tip_y = x, y
                            continue
                        bank, rows = base[t]
                        for row, bits in enumerate(rows):
                            for col in range(8):
                                v = (bits >> (4*col)) & 15
                                if not v:
                                    continue
                                v += (bank-5)*4
                                canvas[x+(7-col if a&32 else col),y+(7-row if a&64 else row)] = v
                    muzzles.extend(angle_arm(canvas, muzzle, tip_x, tip_y, left, down))
                    assert all(-32 <= x < 32 and -32 <= y < 32 and 0 < v < 12
                               for (x,y),v in canvas.items())
                    frames.append([sum(canvas.get((tx+x,ty+y),0) << (4*x) for x in range(8))
                                   for ty in range(-32,32,8) for tx in range(-32,32,8)
                                   for y in range(8)])
    return frames, muzzles
