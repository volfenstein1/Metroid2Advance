"""SM83 clock cost through the last bus cycle, excluding taken-branch penalties."""

def ticks(op, operand):
    dst, src = op >> 3 & 7, op & 7
    if op < 0x40:
        if src in (4, 5): return 12 if dst == 6 else 4
        if src == 6: return 12 if dst == 6 else 8
        if src == 1: return 12 if op & 15 == 1 else 8
        if src in (2, 3): return 8
        if src == 7: return 4
        if op == 0x08: return 20
        if op == 0x18: return 12
        return 8 if op >= 0x20 else 4
    if op < 0x80:
        return 8 if op != 0x76 and 6 in (dst, src) else 4
    if op < 0xc0:
        return 8 if src == 6 else 4
    if op == 0xcb:
        if operand & 7 != 6: return 8
        return 12 if 0x40 <= operand < 0x80 else 16
    if op in (0xc9, 0xd9): return 16
    if op < 0xe0 and src == 0: return 8
    if op < 0xe0 and src in (2, 4): return 12
    if op == 0xc3: return 16
    if op == 0xcd: return 24
    if src == 7: return 16
    if op & 15 == 1: return 12
    if op & 15 == 5: return 16
    if src == 6: return 8
    return {
        0xe0:12, 0xf0:12, 0xe2:8, 0xf2:8, 0xea:16, 0xfa:16,
        0xe9:4, 0xf9:8, 0xe8:16, 0xf8:12, 0xf3:4, 0xfb:4,
    }[op]
