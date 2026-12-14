"""Compile the M2RoS gameplay assembly to C basic blocks for the native target.

RGBDS supplies instruction boundaries (including macro expansions). Read operands
from the verified image so relocations, inline pointer tables and computed calls
retain their original addresses. The GBA executes the resulting ARM7TDMI code.
"""
import argparse
import hashlib
import re
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path

from timing import ticks

BANKS = (0, 1, 2, 3, 4, 5, 8)
MNEMONIC = re.compile(
    r"^(\s*(?:[.\w]+::?\s*)?)(adc|add|and|bit|call|ccf|cp|cpl|daa|dec|di|ei|"
    r"halt|inc|jp|jr|ld|ldh|nop|or|pop|push|res|ret|reti|rl|rla|rlc|rlca|rr|"
    r"rra|rrc|rrca|rst|sbc|scf|set|sla|sra|srl|sub|swap|xor)\b", re.I)


def instruction_sites(src):
    with tempfile.TemporaryDirectory() as temp:
        directory = Path(temp)
        for name in ["macros.asm", *(f"bank_{b:03x}.asm" for b in BANKS)]:
            lines = []
            for line in (src / name).read_text().splitlines():
                match = MNEMONIC.match(line.split(";")[0])
                # One of the frame waits is spelled as a literal opcode upstream.
                if match or line.strip().lower() == "db $76 ; halt":
                    if match and match[1].strip():
                        lines.append(match[1].strip())
                        line = "    " + line[len(match[1]):]
                    lines.append('    PRINTLN STRFMT("%x %x", BANK(@), @)')
                lines.append(line)
            (directory / name).write_text("\n".join(lines) + "\n")
        listing = subprocess.check_output(
            ["rgbasm", "-X3", "-I", str(src) + "/", str(src / "game.asm")],
            cwd=directory, text=True)
    return {tuple(int(v, 16) for v in line.split()) for line in listing.splitlines()}


REG = ["B", "C", "D", "E", "H", "L", "rd(HL)", "A"]
PAIR = ["BC", "DE", "HL", "SP"]
COND = ["!Z", "Z", "!CY", "CY"]


def assign(index, value):
    if index == 6:
        return f"wr(HL, {value});"
    return f"{REG[index]} = {value};"


def translate(rom, bank, pc, entries):
    offset = bank * 0x4000 + (pc & 0x3fff)
    op, byte, high = rom[offset:offset+3]
    word = byte | high << 8
    dst, src = (op >> 3) & 7, op & 7
    pair = PAIR[(op >> 4) & 3]

    def branch(addr):
        target_bank = 0 if addr < 0x4000 else bank
        entries.add((target_bank, addr))
        if (addr >> 8) == (pc >> 8):
            return f"goto l{addr:04x};"
        return f"return {addr};"

    if op == 0x76:
        entries.add((bank, pc+1))
        return 1, f"return FRAME_WAIT | {pc+1};"
    if 0x40 <= op <= 0x7f:
        return 1, assign(dst, REG[src])
    if 0x80 <= op <= 0xbf or op & 0xc7 == 0xc6:
        immediate = op >= 0xc0
        operation = ["add8", "adc8", "sub8", "sbc8", "and8", "xor8", "or8", "compare8"][dst]
        return 1 + immediate, f"{operation}({byte if immediate else REG[src]});"
    if op < 0x40:
        if src in (4, 5):
            return 1, assign(dst, f"{'inc8' if src == 4 else 'dec8'}({REG[dst]})")
        if src == 6:
            return 2, assign(dst, byte)
        if op & 15 == 1:
            return 3, f"{pair} = {word};"
        if op & 15 == 9:
            return 1, f"add_hl({pair});"
        if op & 15 in (3, 11):
            return 1, f"{pair}{'++' if op & 15 == 3 else '--'};"
        if op & 7 == 2:
            index = op >> 4
            addr = ["BC", "DE", "HL", "HL"][index]
            statement = f"A = rd({addr});" if op & 8 else f"wr({addr}, A);"
            return 1, statement + ["", "", "HL++;", "HL--;"][index]
        if op == 0x08:
            return 3, f"store16({word}, SP);"
        if op == 0x18 or op >= 0x20 and src == 0:
            action = branch(pc + 2 + int.from_bytes(bytes([byte]), signed=True))
            if op != 0x18:
                action = f"if ({COND[dst-4]}) {{ dmg_ticks += 4; {action} }}"
            return 2, action
        return 1, {
            0: "", 0x07:"A = rlc8(A); Z = 0;", 0x0f:"A = rrc8(A); Z = 0;",
            0x17:"A = rl8(A); Z = 0;", 0x1f:"A = rr8(A); Z = 0;",
            0x27:"decimal_adjust();", 0x2f:"A = ~A; N = HC = 1;",
            0x37:"CY = 1; N = HC = 0;", 0x3f:"CY = !CY; N = HC = 0;"
        }[op]
    if op == 0xcb:
        reg = byte & 7
        bit = byte >> 3 & 7
        if byte < 0x40:
            name = ["rlc8", "rrc8", "rl8", "rr8", "sla8", "sra8", "swap8", "srl8"][bit]
            return 2, assign(reg, f"{name}({REG[reg]})")
        if byte < 0x80:
            return 2, f"Z = !({REG[reg]} & {1 << bit}); HC = 1; N = 0;"
        mask = 1 << bit
        return 2, assign(reg, f"{REG[reg]} {'|' if byte >= 0xc0 else '&'} {mask if byte >= 0xc0 else 255-mask}")
    if op in (0xc3, 0xcd) or op < 0xe0 and src in (2, 4):
        call = op == 0xcd or src == 4
        action = branch(word)
        if call:
            entries.add((bank, pc+3))
            action = f"push({pc+3}); " + action
        if op not in (0xc3, 0xcd):
            action = f"if ({COND[dst & 3]}) {{ dmg_ticks += {12 if call else 4}; {action} }}"
        return 3, action
    if op in (0xc9, 0xd9):
        return 1, "return pop();"
    if op < 0xe0 and src == 0:
        return 1, f"if ({COND[dst & 3]}) {{ dmg_ticks += 12; return pop(); }}"
    if src == 7:
        entries.add((bank, pc+1))
        return 1, f"push({pc+1}); " + branch(op & 0x38)
    if op & 15 in (1, 5):
        if pair == "SP":
            return 1, "push(flags() | A << 8);" if src == 5 else "pop_af();"
        return 1, f"push({pair});" if src == 5 else f"{pair} = pop();"
    return {
        0xe0:(2,f"wr({0xff00+byte}, A);"), 0xf0:(2,f"A = rd({0xff00+byte});"),
        0xe2:(1,"wr(0xff00+C, A);"),0xf2:(1,"A = rd(0xff00+C);"),
        0xea:(3,f"wr({word}, A);"),0xfa:(3,f"A = rd({word});"),
        0xe9:(1,"return HL;"),0xf9:(1,"SP = HL;"),
        0xe8:(2,f"SP = offset_sp({byte});"),0xf8:(2,f"HL = offset_sp({byte});"),
        0xf3:(1,""),0xfb:(1,"")
    }[op]


def widen_gameplay(decoded, symbols):
    def replace(name, offset, old, wide):
        bank, start = symbols[name]
        key = bank, start + offset
        length, code = decoded[key]
        assert code == old, (key, code, old)
        decoded[key] = length, f"if (wide_playfield()) {{ {wide} }} else {{ {old} }}"

    # Insert widescreen-only services at validated World instruction boundaries.
    def before(name, offset, expected, service):
        bank, start = symbols[name]
        key = bank, start + offset
        length, code = decoded[key]
        assert code == expected, (key, code)
        decoded[key] = length, service + " " + code

    # World 00:2249 reloads a different cannon than the starting suit.
    # Redirect only this descriptor's source to the original suit tiles.
    for offset, register, value, advanced in ((11, 65457, 0xa0, 0x224b),
                                             (14, 65458, 0x43, 0x224c)):
        replace("loadGraphics", offset, f"wr({register}, A);",
                f"if (HL == {advanced}) A = {value}; wr({register}, A);")

    # Repeat attached movement as collision-checked one-pixel substeps.
    # Include the shared fall exit so a contact loss also finishes a substep.
    bank, first = symbols["poseFunc_spiderBall.fall"]
    _, end = symbols["poseFunc_spiderRoll.right"]
    for key, (length, code) in list(decoded.items()):
        if key[0] == bank and first <= key[1] < end:
            decoded[key] = length, code.replace("return pop();", "return wide_spider_return();")

    before("collision_samusBottom", 0, "push(HL);",
           "if (wide_arrival_enabled && wide_on_arrival_platform()) { CY = 1; return pop(); }")

    # Keep the original arc counter for Space Jump, landing and ceiling checks.
    for name in ("poseFunc_jump.endIf_A", "poseFunc_spinJump.endIf_B"):
        before(name, 0, "sub8(64);",
               "if (wide_heavy_physics_enabled) A = wide_heavy_jump_phase(A);")
    for name, resume in (("poseFunc_jump.moveVertical", 0x17f6),
                         ("poseFunc_spinJump.endIf_H", 0x1989)):
        before(name, 0, f"push({resume}); return 7502;",
               "if (wide_heavy_physics_enabled) A = wide_heavy_jump_step(A);")
    for name in ("poseFunc_fall.endIf_D", "poseFunc_morphFall.moveVertical"):
        before(name, 11, f"push({symbols[name][1]+14}); return 7502;",
               "if (wide_heavy_physics_enabled) A = wide_heavy_fall_step();")

    # At World 01:5AAD, HL addresses this enemy's stun counter. Carry its
    # damage/freeze state in two DMG-unused OAM bits through metasprite DMA.
    # Drops at slot offset 13 always use their own material, even when the
    # dead enemy had the alternate base palette or a remaining ice counter.
    before("drawEnemySprite_getInfo", 19, "wr(50225, A);",
           "if (rd(HL+7)) A &= ~16; else if (rd(HL)&16) A |= rd(HL+5) ? 2 : 1;")
    # All six tank actors set permanent pickup flags. World stops increasing
    # capacity at five, although health and the save format support six.
    for name in ("pickup_energyTank", "debugPauseMenu.endIf_F"):
        bank, pc = symbols[name]
        assert decoded[bank, pc+3] == (2, "compare8(5);")
        decoded[bank, pc+3] = 2, "compare8(6);"
    # The hidden GB status row has five scratch bytes. The floating HUD
    # draws all six separately from the live capacity and health counters.
    for loop in ("VBlank_updateStatusBar.loop_A", "VBlank_updateStatusBar.loop_B"):
        bank, pc = symbols[loop]
        assert decoded[bank, pc-6] == (1, "B = A;")
        decoded[bank, pc-6] = 1, "B = A>5 ? 5 : A;"
    before("loadSaveFile.loadLoop", 6, "A = 0;",
           "wr(0xd817,wide_saved_tanks(rd(0xd0a3)));")
    # Use a resumable play-clock phase for the carry. The global frame counter
    # still drives animation and input with its original timing.
    before("waitForNextFrame", 11, "and8(A);", "A = wide_tick_play_clock();")
    before("createNewSave", 0, "xor8(A);", "map_load(0);")
    before("loadSaveFile", 6, "A = 10;", "map_load(1);")
    before("samus_handlePose.endIf", 0, "A = rd(53262);",
           "if (wide_update_ledge()) return pop();")
    # Re-arm after recovery even if the next hit returns to the same energy.
    before("miscIngameTasks.else_I", 0, "A = rd(53222);",
           "if (wide_slow_beep_enabled) wr(0xd0a1, 0xff);")
    before("handleChannelSoundEffect_wave.soundEffect0", 9,
           f"HL = {symbols['songSoundEffectPlaybackFunctionPointers_wave'][1]};",
           "if (wide_slow_beep_enabled && wide_wait_between_beeps()) return pop();")
    before("samusShoot", 0, "A = rd(65409);",
           "if (wide_ledge_frame() >= 0) return pop();")
    before("poseFunc_standing.endIf_A", 0, "xor8(A);", "wide_settle_on_pillar();")
    before("drawSamus_standing", 0, "D = 0;",
           f"if (wide_pillar_front()) return {symbols['drawSamus_faceScreen.endIf'][1]};")
    before("saveFileToSRAM", 0, "A = 10;", "wide_save_platform();")
    before("saveFileToSRAM", 54, "A = rd(65480);", "wide_save_pillar_position(HL-2);")
    before("enAI_itemOrb.break", 0, "A = C;", "map_pickup(C);")
    before("queenStateFunc_prepDeath", 6, "A = 80;", "map_queen();")
    # Allow Start in the Queen fight and landing pose. Keep the door and save-pad checks.
    bank, pc = symbols["tryPausing"]
    for offset in (10, 16):
        assert decoded[bank, pc+offset][1].startswith("if (Z)")
        decoded[bank, pc+offset] = (1, "")
    # Leave the song sequencer running when Start opens the wide map.
    bank, pc = symbols["tryPausing.exit"]
    assert decoded[bank, pc+2] == (3, "wr(53191, A);")
    decoded[bank, pc+2] = (3, "")
    # Queen VBlank advances foot/head animation and the death effect even
    # outside the gameplay loop. Freeze both while the pause map is open.
    bank, pc = symbols["VBlank_drawQueen"]
    before("VBlank_drawQueen", 0, f"push({pc+3}); return {symbols['queen_drawFeet'][1]};",
           f"if (rd(0xff9b)==8) return {pc+6};")
    # The World pause screen replaces its HUD Metroid with two counter tiles.
    # Keep the original shadow OAM until the widescreen map takes the display.
    bank, pc = symbols["tryPausing.break"]
    for offset in (5, 9):
        assert decoded[bank, pc+offset] == (1, "wr(HL, A);")
        decoded[bank, pc+offset] = (1, "")
    before("drawSamus_common.endIf", 3, "push(19989); return 19298;",
           "if (emit_wide_pose()) return 19989;")
    # Spin normally has no shot direction. L raises the gun in midair.
    before("samusShoot.spazerLoop", 17, "and8(A);", "if (!A && aim_enabled()) A = 3;")
    for name in ("samusShoot.endIf_C", "samusShoot.endIf_F"):
        before(name, 0, "A = rd(53325);", "init_aim_shot(HL);")
    for name in ("handleProjectiles.commonBranch", "handleProjectiles.endIf_F"):
        before(name, 8, "A = rd(65433);", "rotate_aim_motion(HL);")
    before("drawProjectiles.endIf_A", 0, "A = rd(65477);", "mark_aim_shot(HL);")
    # World has accepted an enemy hit and is about to retire the shot.
    before("handleProjectiles.checkEnemies", 5, "A = 221;",
           "if (rd(0xd08d) == 1 && wide_projectile_fx_enabled) wide_record_ice_impact();")
    # Capture each shot immediately before it is written to shadow OAM.
    before("drawProjectiles", 0, "A = 0;",
           "if (wide_projectile_fx_enabled) wide_reset_projectile_fx();")
    before("drawProjectiles.endIf_A", 0x18, "H = 192;",
           "if (wide_projectile_fx_enabled) wide_record_projectile_fx(HL);")

    # The loader walks at most two adjacent map screens. Keep opposing
    # horizontal seams less than 256 pixels apart even at tile alignment.
    for offset, old, new in ((9, 104, 112), (24, -88, -96),
                             (45, 104, 120), (60, -96, -120)):
        delta = " - view_x_offset" if offset >= 45 else ""
        replace("loadEnemies", offset, f"BC = {old & 65535};", f"BC = {new}{delta};")

    # Scroll history stores bytes. At a 256-pixel seam, borrow alone
    # chooses the opposite edge precisely when the new column needs loading.
    # Compare like coordinates in both samples when the presentation camera
    # stops at a wall while the World camera continues moving.
    for name, offset in (("handleEnemyLoading", 15), ("loadEnemies_horizontal", 3)):
        replace(name, offset, "A = rd(49670);", "A = rd(49670) - view_x_offset;")
    for name in ("loadEnemies_horizontal", "loadEnemies_vertical"):
        replace(name, 6, "sub8(rd(HL));", "sub8(rd(HL)); CY = (int8_t)A < 0;")

    # Offscreen actors retain a relative screen number. Move both sides
    # of the active/inactive handoff into the gap between the GBA edges.
    for name, end in (("reactivateOffscreenEnemy.checkX", "reactivateOffscreenEnemy.exit"),
                      ("deactivateOffscreenEnemy.checkX", "deactivateOffscreenEnemy.prepExit")):
        bank, start = symbols[name]
        for pc in range(start, symbols[end][1]):
            code = decoded.get((bank, pc), (0, ""))[1]
            for old, new in ((192, 210), (216, 216), (240, 222)):
                if code == f"compare8({old});":
                    replace(name, pc-start, code, f"uint8_t raw = A; A += view_x_offset; compare8({new}); A = raw;")

    # Keep an actor's side across camera turns that skip the narrow gap.
    before("loadEnemy_getFirstEmptySlot.findLoop", 3,
           "if (Z) { dmg_ticks += 12; return pop(); }",
           "if (Z) wide_reset_enemy(HL);")
    before("drawEnemySprite_getInfo", 0, "L = inc8(L);",
           "if (wide_playfield()) wide_enemy_draw_x = wide_enemy_x(HL, rd(HL+2));")
    replace("deactivateOffscreenEnemy.checkX", 0, "A = rd(HL);",
            "A = wide_enemy_deactivation_x();")

    # The following conditional branches consume only carry. The wrapped
    # intervals include partially visible 8x8 projectiles at all four edges.
    for offset, old, carry in ((2, 8, "0"), (8, 164, "(uint8_t)(A + view_x_offset + 39) < 247"),
                               (14, 12, "0"), (20, 148, "(uint8_t)(A + view_y_offset - 1) < 167")):
        replace("drawProjectiles.endIf_A", offset, f"compare8({old});", f"CY = {carry};")

    replace("getTileIndex.waitLoop_B", 7, "and8(B);",
            "A = wide_collision_tile(A & B); and8(A);")
    replace("drawEnemySprite.endIf_B", 0, "add8(C);",
            "uint8_t x = wide_enemy_tile_x(C, A); add8(C); A = x;")

    # Hitbox subtraction is already modular. Permit enemies at negative
    # screen X to reach it, while rejecting opposite-edge wraparound hits.
    replace("collision_projectileOneEnemy", 11, "compare8(224);",
            "int dx = wide_sprite_x(A) - wide_sprite_x(rd(0xff99)); CY = dx > -128 && dx < 128;")


def generate(ref, out, wide=False):
    rom = (ref / "out/M2RoS.gb").read_bytes()
    if hashlib.sha256(rom).hexdigest() != "3080bcc2eb9965de463f5f4e02f0dabbb13b060e1654a18da8b50948c10af4a6":
        raise ValueError("Rebuild and verify the World ROM first")
    sites = instruction_sites(ref / "SRC")
    symbols = {}
    for line in (ref / "out/M2RoS.sym").read_text().splitlines():
        if line and not line.startswith(";"):
            address, name = line.split(maxsplit=1)
            symbols[name] = tuple(int(v,16) for v in address.split(":"))
    entries = set(symbols.values())
    # Queen STAT wakes these HALTs before VBlank. Resume the precise polling
    # instruction after an interrupt, including AND A and the conditional JR.
    for pc in (0x031d, 0x2c64):
        assert rom[pc:pc+5] == bytes.fromhex("f0 82 a7 28 fb")
        entries.update(((0, pc+2), (0, pc+3)))
    bank, poll = symbols["disableLCD.waitLoop"]
    entries.add((bank, poll+2))
    decoded = {site: translate(rom, *site, entries) for site in sorted(sites)}
    if wide:
        widen_gameplay(decoded, symbols)
    # These bytes are read by Queen STAT. A compiled block may have reached
    # the interrupt before a store, so yield before changing the shared value.
    # Flushing the preceding instruction clocks keeps the store on the correct
    # side of the interrupt (notably the 03:6E59 palette flash).
    raster_writes = set()
    for bank, pc in sites:
        offset = bank*0x4000 + (pc & 0x3fff)
        if rom[offset] == 0xea and int.from_bytes(rom[offset+1:offset+3], 'little') in (0xc206, 0xc3a1, 0xc3d2):
            raster_writes.add((bank, pc))
    entries.update(raster_writes)
    # These hardware services are implemented by the GBA frame driver.
    services = {
        "disableLCD.waitLoop": (
            "{ unsigned line = wait_for_lcd_disable(); A = line; "
            f"if (line & FRAME_WAIT) return FRAME_WAIT | {symbols['disableLCD.waitLoop'][1]+2}; }}"),
        "bootRoutine.waitLoop": (
            "{ unsigned line = wait_for_boot_line(); A = line; "
            f"if (line & FRAME_WAIT) return FRAME_WAIT | {symbols['bootRoutine.waitLoop'][1]+2}; }}"),
        "gameMode_gameOver.reboot": "warm_boot = 1; return 0x01fb;",
    }
    entries.add((0,symbols["bootRoutine.waitLoop"][1]+2))
    for name, end in (("loadTitleScreen.titleTilemapLoop",0x9c00),
                      ("gameMode_LoadA.tiletableLoop",0xdc00),
                      ("gameMode_LoadA.collisionLoop",0xdd00)):
        bank, pc = symbols[name]
        offset = bank*0x4000+(pc & 0x3fff)
        assert rom[offset:offset+8] == bytes((0x2a,0x12,0x13,0x7a,0xfe,end>>8,0x20,0xf8))
        entries.add((bank,pc+8))
        services[name] = (f"{{ unsigned next = load_screen_table({pc},{end}); if (next) return next; }} "
                          + decoded[bank,pc][1])
    for suffix in "ACDE":
        name = f"bootRoutine.clearLoop_{suffix}"
        bank, pc = symbols[name]
        assert rom[pc:pc+7] == bytes.fromhex("32 05 20 fc 0d 20 f9")
        entries.add((bank,pc+4))
        services[name] = (f"{{ unsigned next = clear_boot_page({pc}); if (next) return next; }} "
                          + decoded[bank,pc][1])
    for name, clear, pattern in (
        ("clearTilemaps.loop", 1, "3e ff 32 0b 78 b1 20 f8"),
        ("copyToVram.loop", 0, "2a 12 13 0b 78 b1 20 f8"),
        ("gameMode_dead.loadGfxLoop", 0, "2a 12 13 0b 78 b1 20 f8"),
    ):
        bank, pc = symbols[name]
        code = bytes.fromhex(pattern)
        assert rom[pc:pc+len(code)] == code
        entries.add((bank, pc+len(code)))
        services[name] = (f"{{ unsigned next = load_screen_vram({clear}, {pc}); if (next) return next; }} "
                          + decoded[bank, pc][1])
    bank, pc = symbols["loadCreditsText.loadLoop"]
    assert rom[pc:pc+7] == bytes.fromhex("2a 12 13 fe f0 20 f9")
    entries.add((bank, pc+7))
    services["loadCreditsText.loadLoop"] = (
        "{ unsigned next = load_credits_text(); if (next) return next; } A = rd(HL++);")
    sprite_start = symbols["drawSamusSprite.spriteLoop"][1]
    sprite_end = symbols["drawSamusSprite.exit"][1]
    sprite_steps = {pc for bank,pc in sites if bank == 1 and sprite_start <= pc <= sprite_end}
    entries.update((1,pc) for pc in sprite_steps)
    # The native upper bound avoids a second scan away from interrupt deadlines.
    pointer_table = symbols["samusSpritePointerTable"][1]
    for offset in range(pointer_table, symbols["sprite_samusHudLCounter"][1], 2):
        address = int.from_bytes(rom[offset:offset+2], "little")
        assert any(rom[address+4*n] == 255 for n in range(17))
    services["drawSamusSprite.spriteLoop"] = "if (draw_samus_entries()) return pop(); A = rd(DE);"
    services["LCDCInterruptHandler"] = "queen_lcd_handler(); return pop();"
    for name in ("queen_writeOam.loop_B", "queen_writeOam.loop_C"):
        bank, pc = symbols[name]
        offset = bank * 0x4000 + (pc & 0x3fff)
        assert rom[offset:offset+6] == bytes.fromhex("2a 12 13 05 20 fa")
        entries.add((bank, pc+6))
        services[name] = f"if (copy_queen_oam()) return {pc+6}; A = rd(HL++);"
    bank, pc = symbols["queen_adjustSpritesForCamera.loop_D"]
    offset = bank * 0x4000 + (pc & 0x3fff)
    assert rom[offset:offset+11] == bytes.fromhex("7e 91 22 7e 90 22 2c 2c 15 20 f5")
    entries.add((bank, pc+11))
    services["queen_adjustSpritesForCamera.loop_D"] = (
        f"if (adjust_queen_wall()) return {pc+11}; A = rd(HL);")
    bank, pc = symbols["queen_adjustSpritesForCamera.loop_A"]
    offset = bank * 0x4000 + (pc & 0x3fff)
    assert rom[offset:offset+13] == bytes.fromhex("7e 90 32 7e 91 32 2d 2d 3e 05 bd 20 f3")
    entries.update((bank, pc+n) for n in (1,2,3,4,5,6,7,8,10,11,13))
    services["queen_adjustSpritesForCamera.loop_A"] = (
        "{ unsigned next = adjust_queen_neck(); if (next) return next; } A = rd(HL);")
    for suffix, stride, pattern in (
        ("B", 32, "cd 29 72 7d c6 1e 6f 15 20 f6"),
        ("C", 2, "cd 29 72 15 20 fa"),
    ):
        name = f"queen_adjustSpritesForCamera.loop_{suffix}"
        bank, pc = symbols[name]
        code = bytes.fromhex(pattern)
        offset = bank*0x4000 + (pc & 0x3fff)
        assert rom[offset:offset+len(code)] == code
        entries.add((bank, pc+len(code)))
        services[name] = (f"if (adjust_queen_actors({stride})) return {pc+len(code)}; "
                          + decoded[bank, pc][1])
    services["drawEnemySprite.spriteLoop"] = (
        ("if (L >= 160 && wide_playfield()) return pop(); " if wide else "")
        + "if (draw_enemy_entries()) return pop(); A = rd(DE);")
    services["copyChannelSongProcessingState.loopCopy"] = (
        "if (copy_song_state()) return pop(); A = rd(DE);")
    bank, pc = symbols["drawEnemies.loop"]
    draw_end = symbols["drawEnemySprite"][1] - 1
    entries.update(((bank, pc+1), (bank, draw_end)))
    services["drawEnemies.loop"] = f"return skip_enemy_draw_slots({pc+1}, {draw_end});"
    for name, end in (("collision_projectileEnemies.loop", "collision_projectileEnemies.break"),
                      ("collision_samusEnemies.loop", None)):
        bank, pc = symbols[name]
        # At C8xx the projectile loop restores the caller bank and the
        # Samus loop returns after the final conditional branch.
        loop_end = symbols[end][1] if end else symbols["collision_samusOneEnemy"][1]-1
        entries.update(((bank, pc+1), (bank, loop_end)))
        services[name] = f"return skip_inactive_slots({pc+1}, {loop_end});"
    for name, direction in (("enemy_moveFromWramToHram.loop_A", 1),
                            ("enemy_moveFromWramToHram.loop_B", 1),
                            ("enemy_moveFromHramToWram.loop", 0)):
        bank, pc = symbols[name]
        # ld a,[hl+] / ld [de],a or ld a,[de] / ld [hl+],a,
        # followed by inc e, dec b, jr nz back to the first load.
        offset = bank * 0x4000 + (pc & 0x3fff)
        loads = bytes.fromhex("2a 12" if direction else "1a 22")
        assert rom[offset:offset+6] == loads + bytes.fromhex("1c 05 20 fa")
        entries.add((bank, pc+6))
        services[name] = (f"if (copy_enemy_bytes({direction})) return {pc+6}; "
                          + decoded[bank, pc][1])
    for name, body in services.items():
        key = symbols[name]
        length, _ = decoded[key]
        decoded[key] = (length, body)
    # Restoring IE at the end of disableLCD can deliver the pending VBlank
    # before the function returns to its caller.
    bank, end = symbols["gameMode_LoadA"]
    assert decoded[bank, end-1] == (1, "return pop();")
    decoded[bank, end-1] = (1, "service_lcd_interrupt(); return pop();")
    # The second STAT poll precedes the four tile writes of each block animation.
    block_writes = {}
    for suffix, first, increment in (("B", 255, 0), ("D", 0, 1), ("F", 4, 1), ("H", 8, 1)):
        bank, poll = symbols[f"destroyBlock.waitLoop_{suffix}"]
        # LDH/AND/JR (6 bytes), then XOR A or LD A,imm8 before LD [HL+],A.
        write = poll + 6 + (1 if first == 0 else 2)
        assert rom[bank*0x4000 + (write & 0x3fff)] == 0x22
        block_writes[bank, write] = (first, increment)
    pages = defaultdict(list)
    for bank, pc in sorted(sites):
        pages[bank, pc >> 8].append(pc)
    out.mkdir(parents=True, exist_ok=True)
    # Keep the cartridge address space for pointers and tables. Native code
    # supplies the compiled instructions, including the HRAM DMA service.
    data = bytearray(rom)
    for (bank, pc), (length, _) in decoded.items():
        offset = bank * 0x4000 + (pc & 0x3fff)
        data[offset:offset+length] = bytes(length)
    if not wide:
        (out / "data.bin").write_bytes(data)
    table = ['#include "logic.h"']
    files = []
    for (bank, page), addresses in pages.items():
        name = f"page_{bank:02x}_{page:02x}"
        table.append(f"unsigned {name}(unsigned);")
        table.append(f"unsigned timed_{name}(unsigned);")
        cases = []
        body = []
        pending = 0
        pending_cycles = []
        def clock_charge():
            sequence = ''.join(f'\\{value // 4:03o}' for value in pending_cycles)
            return f'charge_frame_ticks({pending}, (const unsigned char *)"{sequence}");'
        for i, pc in enumerate(addresses):
            length, code = decoded[bank, pc]
            if i == 0 or (bank, pc) in entries or addresses[i-1]+decoded[bank,addresses[i-1]][0] != pc:
                if pending:
                    body.append(clock_charge())
                    pending = 0
                    pending_cycles.clear()
                cases.append(f"case {pc}: goto l{pc:04x};")
                body.append(f"l{pc:04x}:")
            if bank == 1 and pc in sprite_steps:
                body.append(f"if ((frame_limit && dmg_ticks >= frame_limit) || "
                            f"(queen_event_limit && dmg_ticks >= queen_event_limit)) return {pc};")
            if (bank, pc) in raster_writes:
                body.append(f"if (queen_event_limit && dmg_ticks >= queen_event_limit) return {pc};")
            offset = bank * 0x4000 + (pc & 0x3fff)
            cost = ticks(rom[offset], rom[offset + 1])
            pending += cost
            pending_cycles.append(cost)
            # Only control transfers and timing-sensitive I/O observe the clock.
            code = code.replace("rd(65348)", "display_line()").replace("rd(65345)", "display_status()")
            sequence = rom[offset:offset+length+4]
            if sequence in (bytes.fromhex("f0 41 e6 03 20 fa"), bytes.fromhex("fa 41 ff e6 03 20 f9")):
                code = f"A = wait_hblank({cost + 20});"
            if (bank, pc) in block_writes:
                first, increment = block_writes[bank, pc]
                code = f"write_block_display(HL, {first}, {increment}); " + code
            code = code.replace("rd(65284)", "display_divider()")
            code = code.replace("wr(65344, A)", "write_lcd_control(A)")
            code = code.replace("wr(65354, A)", "write_window_y(A)")
            code = code.replace("rd(65280)", "read_joypad()")
            for source in (0xc206, 0xc3a1, 0xc3d2):
                code = code.replace(f"wr({source}, A);", f"{{ unsigned changed = rd({source}) != A; "
                                    f"wr({source}, A); if (changed && queen_event_limit) prepare_queen_raster(); }}")
            if any(token in code for token in ("return ", "goto ", "display_", "wait_hblank", "wait_for_lcd", "write_lcd_control", "dmg_ticks")):
                body.append(clock_charge())
                pending = 0
                pending_cycles.clear()
            code = code.replace("dmg_ticks += 4;", "extend_frame_ticks(4);")
            code = code.replace("dmg_ticks += 12;", "extend_frame_ticks(12);")
            body.append(code)
            end = pc+length
            if i+1 == len(addresses) or addresses[i+1] != end:
                if pending:
                    body.append(clock_charge())
                    pending = 0
                    pending_cycles.clear()
                entries.add((bank,end))
                body.append(f"return {end};")
        annotated = (f"unsigned timed_{name}(unsigned pc) {{\nswitch (pc) {{\n" +
                      "\n".join(cases) + "\ndefault: return missing(pc);\n}\n" +
                      "\n".join(body) + "\n}\n")
        ordinary = re.sub(r'charge_frame_ticks\((\d+), [^;]*\);',
                          r'dmg_ticks += \1;', annotated)
        ordinary = ordinary.replace('extend_frame_ticks(4);', 'dmg_ticks += 4;')
        ordinary = ordinary.replace('extend_frame_ticks(12);', 'dmg_ticks += 12;')
        ordinary = ordinary.replace(f'timed_{name}', name)
        if (bank, page) == (1, 0x4b):
            # Keep the rare interrupt path in ROM. Only the timed page needs
            # entry points for resuming at each original metasprite instruction.
            for pc in sorted(sprite_steps):
                if pc != sprite_start:
                    ordinary = ordinary.replace(f"case {pc}: goto l{pc:04x};", "")
            ordinary = ordinary.replace("default: return missing(pc);",
                f"default: if (pc > {sprite_start} && pc <= {sprite_end}) "
                f"return timed_{name}(pc); return missing(pc);")
            ordinary = ordinary.replace(services["drawSamusSprite.spriteLoop"],
                services["drawSamusSprite.spriteLoop"] + f" return timed_{name}({sprite_start+1});")
            # The fast page always returns from the service. Remove the
            # unreachable original sprite instructions and their local labels.
            after_service = ordinary.index(f"return timed_{name}({sprite_start+1});") + len(
                f"return timed_{name}({sprite_start+1});")
            next_routine = symbols["clearUnusedOamSlots"][1]
            ordinary = ordinary[:after_service] + "\n" + ordinary[ordinary.index(f"l{next_routine:04x}:"):]
            ordinary = f"unsigned timed_{name}(unsigned);\n" + ordinary
        files.append((bank, ordinary + annotated))
    for bank in BANKS:
        if wide and bank > 4:
            continue
        header = '#include "wide_gameplay.h"\n' if wide else '#include "logic.h"\n'
        (out / f"bank{bank}.c").write_text(header +
                                            "\n".join(body for b,body in files if b == bank))
    if wide:
        return
    table.append("const Page pages[16][64] = {")
    for bank, page in pages:
        table.append(f"[{bank}][{page & 63}] = page_{bank:02x}_{page:02x},")
    table.append("};\nconst Page timed_pages[16][64] = {")
    for bank, page in pages:
        table.append(f"[{bank}][{page & 63}] = timed_page_{bank:02x}_{page:02x},")
    (out / "pages.c").write_text("\n".join(table) + "\n};\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--wide", action="store_true")
    args = parser.parse_args()
    generate(args.reference.resolve(), args.output, args.wide)
