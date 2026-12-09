#include "logic.h"

/* Gameplay uses LY as a deadline, including after each active enemy.
   Time starts at line 144 on entry to the frame interrupt. */
unsigned dmg_ticks, divider_phase;
unsigned frame_limit, frame_irq_delay, frame_irq_batch_end, frame_irq_extend;
unsigned queen_event_limit;

/* Return the exact instruction after a neck-loop interrupt boundary. */
static unsigned neck_boundary(unsigned next) {
    if (frame_limit && dmg_ticks >= frame_limit) {
        frame_irq_delay = dmg_ticks-frame_limit;
        frame_irq_extend = 0;
        frame_irq_batch_end = dmg_ticks;
    }
    return next;
}

/* 03:71EE walks backwards over neck OAM. Bulk-process complete iterations
   before the next interrupt, then stop at the exact original instruction.
   This avoids replaying the entire loop on the slow path near STAT. */
unsigned adjust_queen_neck(void) {
    unsigned low = HL & 255;
    if (HL < 0xc000 || HL >= 0xe000 || low <= 5 || (low & 3) != 1) return 0;
    unsigned count = (low-5)/4, clocks = 72*count-12;
    unsigned limit = frame_limit;
    if (queen_event_limit && (!limit || queen_event_limit < limit)) limit = queen_event_limit;
    if (limit && dmg_ticks-8 >= limit) {
        dmg_ticks -= 8; /* first LD was charged but has not executed */
        return neck_boundary(0x71ee);
    }
    unsigned safe = count;
    if (limit && dmg_ticks+clocks >= limit) safe = (limit-(dmg_ticks-8)-1)/72;
    if (safe) {
        uint8_t *neck = ram + (HL-0x8000);
        for (unsigned i = 0; i < safe; i++, neck -= 4) {
            neck[0] -= B;
            neck[-1] -= C;
        }
        HL -= 4*safe;
        A = 5; compare8(L);
        dmg_ticks += 72*safe-8;
        if (safe == count) { dmg_ticks -= 4; return 0x71fb; }
        dmg_ticks += 8; /* first LD of the boundary iteration */
    }
    A = ram[HL-0x8000];
    if (dmg_ticks >= limit) return neck_boundary(0x71ef);
    dmg_ticks += 4; sub8(B);
    if (dmg_ticks >= limit) return neck_boundary(0x71f0);
    dmg_ticks += 8; ram[HL-- -0x8000] = A;
    if (dmg_ticks >= limit) return neck_boundary(0x71f1);
    dmg_ticks += 8; A = ram[HL-0x8000];
    if (dmg_ticks >= limit) return neck_boundary(0x71f2);
    dmg_ticks += 4; sub8(C);
    if (dmg_ticks >= limit) return neck_boundary(0x71f3);
    dmg_ticks += 8; ram[HL-- -0x8000] = A;
    if (dmg_ticks >= limit) return neck_boundary(0x71f4);
    dmg_ticks += 4; L = dec8(L);
    if (dmg_ticks >= limit) return neck_boundary(0x71f5);
    dmg_ticks += 4; L = dec8(L);
    if (dmg_ticks >= limit) return neck_boundary(0x71f6);
    dmg_ticks += 8; A = 5;
    if (dmg_ticks >= limit) return neck_boundary(0x71f8);
    dmg_ticks += 4; compare8(L);
    if (dmg_ticks >= limit) return neck_boundary(0x71f9);
    dmg_ticks += Z ? 8 : 12;
    return neck_boundary(Z ? 0x71fb : 0x71ee);
}

/* 03:7200/720F call the same two-coordinate adjustment for three actors.
   Keep the slow instruction path if an interrupt can split the calls. */
unsigned adjust_queen_actors(unsigned stride) {
    unsigned count = D, clocks = (stride == 32 ? 112 : 96)*count-28;
    unsigned end = HL+stride*count;
    if (!count || (stride != 32 && stride != 2) || HL < 0xc000 || end >= 0xe000 ||
        (stride == 32 && (HL & 255)+stride*count >= 256) ||
        SP < 0xc002 || SP > 0xe000 || (SP-2 < end && SP > HL) ||
        (frame_limit && dmg_ticks+clocks >= frame_limit) ||
        (queen_event_limit && dmg_ticks+clocks >= queen_event_limit)) return 0;
    /* CALL/RET leave the return address below SP, despite restoring SP. */
    ram[SP-1-0x8000] = 0x72;
    ram[SP-2-0x8000] = stride == 32 ? 3 : 0x12;
    uint8_t *actor = ram+(HL-0x8000);
    unsigned last = 0;
    for (unsigned i = 0; i < count; i++, actor += stride) {
        actor[0] -= C;
        last = actor[1];
        actor[1] = last-B;
    }
    HL = end;
    A = stride == 32 ? L : last-B;
    CY = stride == 32 ? 0 : last < B;
    D = 0; Z = N = 1; HC = 0;
    dmg_ticks += clocks;
    return 1;
}

/* 03:721A adjusts the twelve wall sprites for the camera before rendering.
   INC L stays within this WRAM page; keep the instruction path otherwise. */
unsigned adjust_queen_wall(void) {
    unsigned count = D, clocks = 64*count - 12;
    if (!count || HL < 0xc000 || HL >= 0xe000 || (HL & 255)+4*count >= 256 ||
        (frame_limit && dmg_ticks + clocks >= frame_limit)) return 0;
    uint8_t *wall = ram + (HL-0x8000);
    unsigned last = 0;
    for (unsigned i = 0; i < count; i++) {
        wall[4*i] -= C;
        last = wall[4*i+1];
        wall[4*i+1] = last-B;
    }
    A = last-B; CY = last < B;
    HL += 4*count; D = 0;
    Z = N = 1; HC = 0;
    dmg_ticks += clocks;
    return 1;
}

/* The Queen copies neck and wall entries with LD [HL+] / LD [DE] / INC DE /
   DEC B / JR NZ. Preserve the final DEC flags and each iteration's clocks. */
unsigned copy_queen_oam(void) {
    unsigned count = B ? B : 256;
    unsigned clocks = 40*count - 12; /* last JR not taken; first LD charged */
    if (HL < 0xc000 || HL+count > 0xe000 || DE < 0xc000 || DE+count > 0xe000 ||
        (frame_limit && dmg_ticks + clocks >= frame_limit)) return 0;
    uint8_t *dst = ram + (DE-0x8000);
    const uint8_t *src = ram + (HL-0x8000);
    for (unsigned i = 0; i < count; i++) dst[i] = src[i];
    A = dst[count-1];
    DE += count; HL += count; B = 0;
    Z = N = 1; HC = 0;
    dmg_ticks += clocks;
    return 1;
}

/* 03:7C7F. The Queen's STAT handler restores all registers. Interpret its
   small display list directly, retaining stack writes and original clocks,
   so the corresponding HBlank table is ready before the GBA reaches it. */
void queen_lcd_handler(void) {
    unsigned stack = SP;
    push(flags() | A << 8);
    push(BC); push(DE); push(HL);
    unsigned p = rd(0xc3aa) | rd(0xc3ab) << 8;
    unsigned clocks = 104 - 16; /* four pushes and pointer loads; first push charged */
    for (;;) {
        unsigned token = rd(p), kind = token & 127;
        if (token == 255) { clocks += 28; break; }
        if (kind == 1) {
            ram[0x7f43] = rd(0xc3a1);
            unsigned color = rd(0xc3d2);
            if (color) ram[0x7f47] = color;
            clocks += 52 + (color ? 88 : 64);
        } else if (kind == 2) {
            ram[0x7f43] = rd(0xc206);
            ram[0x7f47] = 0x93;
            clocks += 68 + 56;
        } else {
            push(p); SP += 2;
            ram[0x7f40] &= ~32;
            if (kind == 3) clocks += 84 + 68;
            else {
                ram[0x7f43] = 0;
                ram[0x7f42] = 0x70;
                p = (p & 0xff00) | ((p+1) & 255);
                clocks += 80 + 116;
                break;
            }
        }
        if (!(token & 128)) {
            p = (p & 0xff00) | ((p+1) & 255);
            ram[0x7f45] = rd(p);
            p = (p & 0xff00) | ((p+1) & 255);
            clocks += 52;
            break;
        }
        p = (p & 0xff00) | ((p+2) & 255);
        clocks += 40;
    }
    ram[0x43aa] = p;
    ram[0x43ab] = p >> 8;
    SP = stack;
    dmg_ticks += clocks + 104;
}

unsigned advance_queen_poll(unsigned pc, unsigned deadline) {
    unsigned clocks = deadline-dmg_ticks, phase = clocks % 28;
    unsigned elapsed = clocks + (!phase ? 0 : phase <= 12 ? 12-phase : phase <= 16 ? 16-phase : 28-phase);
    /* LDH A,[FF82] / AND A / JR Z. An interrupt may resume at AND or JR,
       so keeping only its entry delay loses 12 or 16 clocks after VBlank. */
    if (elapsed) A = 0;
    if (elapsed >= 16) { Z = HC = 1; N = CY = 0; }
    dmg_ticks += elapsed;
    return pc + (phase && phase <= 12 ? 2 : phase > 12 && phase <= 16 ? 3 : 0);
}

void capture_frame_boundary(unsigned before, const unsigned char *cycles) {
    unsigned end = before;
    while (*cycles) {
        end += 4 * *cycles++;
        if (end >= frame_limit) {
            frame_irq_delay = end - frame_limit;
            frame_irq_batch_end = dmg_ticks;
            frame_irq_extend = !*cycles;
            return;
        }
    }
}

/* SM83 data reads occur on the final machine cycle, four T-clocks before
   the next opcode. The translator has already charged the whole instruction. */
static unsigned sample_ticks(void) { return dmg_ticks - 4; }

/* A rising LCDC enable restarts the scan at line zero. mGBA's DMG
   starts the first line four clocks short. The data bus write precedes
   the end of the instruction by another four clocks. */
static unsigned restart_ticks;
static unsigned lcd_restarted;
unsigned lcd_interrupt_pending;
unsigned lcd_load_active, lcd_load_boundary;
unsigned warm_boot;

void write_lcd_control(unsigned value) {
    if (warm_boot && value == 0x80 && (ram[0x7f40] & 128))
        mask_reboot_screen(display_line());
    if (!(value & 128) && (ram[0x7f40] & 128)) {
        if (warm_boot || loads_full_screen(ram[0x7f9b])) {
            lcd_load_active = 1;
            blank_lcd_load();
        }
        if (lcd_load_active) lcd_load_boundary = dmg_ticks - 4 + 70224;
    }
    if ((value & 128) && !(ram[0x7f40] & 128)) {
        restart_ticks = dmg_ticks;
        lcd_restarted = 1;
        unsigned display_loaded_screen = lcd_load_active && (warm_boot || loads_full_screen(ram[0x7f9b]));
        lcd_load_active = 0;
        ram[0x7f40] = value;
        if (display_loaded_screen) present_lcd();
        if (warm_boot && value != 0x80) warm_boot = 0;
        return;
    }
    ram[0x7f40] = value;
}

/* The credits and Game Over screen share these LCD-off transfer loops. Stop at
   an original loop boundary; no interrupts occur while the LCD is disabled. */
unsigned load_screen_vram(unsigned clear, unsigned pc) {
    unsigned count = BC, period = clear ? 44 : 52;
    if (!count || !lcd_load_active || (ram[0x7f40] & 128) || (!warm_boot && !loads_full_screen(ram[0x7f9b])))
        return 0;
    if (clear) {
        if (HL >= 0xa000 || HL+1 < 0x9800+count) return 0;
    } else if (DE < 0x8000 || DE+count > 0x9800 || HL >= 0x8000 ||
               (HL < 0x4000 && HL+count > 0x4000) || HL+count > 0x8000) return 0;
    unsigned work = count;
    if (lcd_load_boundary > dmg_ticks &&
        dmg_ticks+period*work-12 >= lcd_load_boundary)
        work = clear ? (lcd_load_boundary-dmg_ticks+51)/44
                     : (lcd_load_boundary-dmg_ticks+59)/52;
    else if (dmg_ticks >= lcd_load_boundary) work = 1;
    if (work > count) work = count;
    if (clear) {
        if (warm_boot) {
            unsigned low = HL+1-work;
            for (unsigned addr = low; addr <= HL; addr++) ram[addr-0x8000] = 255;
            fill_boot_map(low-0x9800,work,255);
            HL -= work;
        } else {
            for (unsigned i = 0; i < work; i++) {
                ram[HL-0x8000] = 255;
                write_map_tile(HL-0x9800, 255);
                HL--;
            }
        }
    } else {
        const uint8_t *src = HL < 0x4000 ? cartridge+HL : level_bank+(HL & 0x3fff);
        uint8_t *dst = ram+DE-0x8000;
        for (unsigned i = 0; i < work; i++) dst[i] = src[i];
        for (unsigned tile = (DE-0x8000)/16; tile <= (DE+work-1-0x8000)/16; tile++)
            dirty_tiles[tile >> 5] |= 1u << (tile & 31);
        HL += work; DE += work;
    }
    BC -= work; A = B | C; Z = BC == 0; N = HC = CY = 0;
    dmg_ticks += period*work-8-(BC ? 0 : 4);
    return BC ? pc : pc+8;
}

/* 00:3C7D copies the banked credits text to SRAM until its F0 terminator. */
unsigned load_credits_text(void) {
    if (!lcd_load_active || (ram[0x7f40] & 128) || ram[0x7f9b] != 0x12 ||
        !save_enabled || HL < 0x4000 || HL >= 0x8000 || DE < 0xa000 || DE >= 0xc000)
        return 0;
    unsigned max = lcd_load_boundary > dmg_ticks ? (lcd_load_boundary-dmg_ticks+51)/44 : 1;
    if (max > 0x8000-HL) max = 0x8000-HL;
    if (max > 0xc000-DE) max = 0xc000-DE;
    const uint8_t *src = level_bank+(HL & 0x3fff);
    unsigned count = copy_credits_bytes(DE, src, max);
    A = src[count-1];
    HL += count; DE += count;
    compare8(0xf0);
    dmg_ticks += 44*count-8-(Z ? 4 : 0);
    return Z ? 0x3c84 : 0x3c7d;
}

void advance_divider_frame(void) {
    divider_phase += lcd_restarted ? restart_ticks + 144*456 - 8 : 70224;
    lcd_restarted = 0;
}

static unsigned frame_dot(void) {
    unsigned now = sample_ticks();
    return lcd_restarted ? (now - restart_ticks + 8) % 70224 : (144*456 + now) % 70224;
}

/* A reboot clears WRAM and VRAM in descending 256-byte pages. The branch
   following DEC C remains in the translated ROM and charges its own clocks. */
unsigned clear_boot_page(unsigned pc) {
    if (!warm_boot) return 0;
    unsigned count = B ? B : 256;
    unsigned limit = lcd_load_active ? lcd_load_boundary : frame_limit;
    unsigned work = count;
    if (limit && dmg_ticks+24*count-12 >= limit) {
        work = dmg_ticks < limit ? (limit-dmg_ticks+23)/24 : 1;
        if (!work) work = 1;
        if (work > count) work = count;
    }
    unsigned low = HL+1-work;
    uint8_t *dst = ram+low-0x8000;
    for (unsigned i = 0; i < work; i++) dst[i] = A;
    if (HL < 0xa000) {
        if (HL >= 0x9800) {
            /* The boot ROM clears whole aligned pages within each map. */
            fill_boot_map(low-0x9800,work,A);
        } else {
            clear_boot_tiles(low, HL);
        }
    }
    HL -= work;
    B -= work;
    Z = !B; N = 1; HC = (B & 15) == 15;
    dmg_ticks += 24*work-8-(B ? 0 : 4);
    return B ? pc : pc+4;
}

/* Title map, metatile and collision loads share LD A,[HL+] through CP D.
   File setup copies fixed WRAM tables while the title remains visible. */
unsigned load_screen_table(unsigned pc, unsigned end) {
    unsigned title = end == 0x9c00;
    unsigned base = title ? 0x9800 : end == 0xdc00 ? 0xda00 : 0xdc00;
    if ((title && (!warm_boot || !lcd_load_active)) || DE < base || DE >= end ||
        HL < 0x4000 || HL+(end-DE) > 0x8000) return 0;
    unsigned count = end-DE;
    if (title) {
        unsigned available = lcd_load_boundary > dmg_ticks ? (lcd_load_boundary-dmg_ticks+55)/48 : 1;
        if (count > available) count = available;
    }
    const uint8_t *src = level_bank+(HL & 0x3fff);
    if (title) copy_boot_map(DE-0x9800,src,count);
    else {
        uint8_t *dst = ram+DE-0x8000;
        for (unsigned i = 0; i < count; i++) dst[i] = src[i];
    }
    HL += count; DE += count; A = D; compare8(end >> 8);
    dmg_ticks += 48*count-8-(Z ? 4 : 0);
    return Z ? pc+8 : pc;
}

unsigned wait_for_boot_line(void) {
    if (!warm_boot) return 148;
    unsigned dot = frame_dot();
    unsigned begin = 148*456;
    if (dot >= begin && dot < begin+456) return 148;
    unsigned wait = (begin+70224-dot)%70224;
    dmg_ticks += (wait+31)&~31u;
    if (dot < 144*456 || dot >= begin+456) {
        lcd_load_active = 1;
        lcd_load_boundary = 70224;
        return FRAME_WAIT | 148;
    }
    return 148;
}

/* The LCD-off routine masks VBlank, then polls LY in a 32-clock loop.
   An interrupt requested during that wait runs when it restores IE. */
unsigned wait_for_lcd_disable(void) {
    unsigned dot = frame_dot();
    unsigned begin = 145*456;
    if (dot < begin || dot >= begin+456) {
        unsigned wait = (begin + 70224 - dot) % 70224;
        unsigned before = dmg_ticks;
        dmg_ticks += (wait+31) & ~31u;
        lcd_interrupt_pending = dot < 144*456 || dot >= begin+456;
        /* IE is masked while this poll crosses VBlank. Keep that boundary
           observable, then retain the elapsed clock through LCD-off loading. */
        if (warm_boot && lcd_interrupt_pending) {
            lcd_load_active = 1;
            lcd_load_boundary = dmg_ticks - 456;
            return FRAME_WAIT | 145;
        }
        if ((ram[0x7f9b] == 3 || ram[0x7f9b] == 4 || ram[0x7f9b] == 5) && before < 70224 && dmg_ticks >= 70224) {
            lcd_load_active = 1;
            lcd_load_boundary = 70224;
            return FRAME_WAIT | 145;
        }
    }
    return 145;
}

unsigned display_divider(void) {
    return (divider_phase + sample_ticks()) >> 8 & 255;
}

unsigned display_line(void) {
    return frame_dot() / 456;
}
unsigned display_status(void) {
    if (!(ram[0x7f40] & 128)) return 0;
    unsigned line = display_line();
    if (line >= 144) return 1;
    unsigned dot = frame_dot() % 456;
    if (dot < 80) return 2;
    return dot < 252 + sprite_fetch_ticks[line] + (ram[0x7f43] & 7u) ? 3 : 0;
}

/* Skip complete STAT polling iterations. The last sample is the same one
   the original loop observes, including its rounding to 32 or 36 clocks. */
unsigned wait_hblank(unsigned period) {
    if (!(ram[0x7f40] & 128)) return 0;
    unsigned line = display_line(), dot = frame_dot() % 456;
    unsigned threshold = 252 + sprite_fetch_ticks[line >= 144 ? 0 : line] + (ram[0x7f43] & 7u);
    if (line < 144 && dot >= threshold) return 0;
    unsigned wait = threshold + (line >= 144 ? (154-line)*456 : 0) - dot;
    dmg_ticks += period == 32 ? (wait+31) & ~31u : (wait+35)/36*36;
    return 0;
}
