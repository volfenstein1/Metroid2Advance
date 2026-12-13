#include "logic.h"
uint8_t ram[0x8000] __attribute__((section(".ewram.ram")));
#ifdef WIDE_HUD
#include "wide_gameplay.h"

unsigned arrival_frame __attribute__((section(".ewram")));

static unsigned arrival_platform __attribute__((section(".ewram")));

/* The raised lift spans the 16-pixel opening. Retire it when Samus
   first steps or jumps clear so later visits use the cartridge hatch. */
unsigned wide_on_arrival_platform(void) {
    if (!arrival_platform) return 0;
    unsigned x = rd(0xffc2) | rd(0xffc3) << 8;
    unsigned y = rd(0xffc0) | rd(0xffc1) << 8;
    return rd(0xd058) == 15 && y == 1908 && x >= 1524 && x <= 1548;
}

/* LoadA consumes the freshly initialized World save buffer. Set its
   camera before the room streamer loads the two halves of the gunship. */
static unsigned arrival_input(unsigned mode, unsigned keys) {
    if (mode == 2 && !rd(0xd079)) {
        wr(0xd800, 1956 & 255);
        /* The hatch spans X=1536..1551. Samus is drawn eight pixels
           to the right of her stored origin. */
        wr(0xd802, 1536 & 255);
        wr(0xd803, 1536 >> 8);
        wr(0xd804, 1968 & 255);
        wr(0xd806, 1544 & 255);
        wr(0xd807, 1544 >> 8);
        arrival_frame = 1;
        arrival_platform = 0;
    } else if (arrival_frame && mode == 4) {
        /* The arrival replaces the cartridge's blinking spawn delay. */
        if (arrival_frame == arrival_lift) {
            wr(0xd066, 0);
            wr(0xd067, 0);
        }
        if (arrival_frame >= arrival_lift && arrival_frame < arrival_roof)
            wr(0xffc0, rd(0xffc0) - 1);
        if (++arrival_frame > arrival_roof + 8) {
            arrival_frame = 0;
            arrival_platform = 1;
        }
        return 0;
    } else if (mode != 3 && mode != 2) {
        arrival_frame = 0;
    }
    if (arrival_platform && mode != 8 && (mode != 4 || !wide_on_arrival_platform()))
        arrival_platform = 0;
    return keys;
}

/* World owns the wave channel while a health warning plays. Silence it
   between bursts and resume the original playback routine on the next beat.
   A new warning or cancellation goes directly to the cartridge handler. */
unsigned wide_wait_between_beeps(void) {
    enum { wave_timer = 0xcfe8, wave_length = 0xcfe9, wave_volume = 0xff1c };
    unsigned timer = rd(wave_timer), length = rd(wave_length);
    if (timer == 1) {
        wr(wave_volume, 0);
        wr(wave_timer, 4 * length);
        return 1;
    }
    if (timer <= length) return 0;
    if (timer == length + 1) {
        wr(wave_timer, 1);
        return 0;
    }
    wr(wave_timer, timer - 1);
    return 1;
}

#endif

Registers regs;
uint32_t dirty_tiles[16];
uint8_t map_bank;
const uint8_t *level_bank;
unsigned buttons_held;
static uint16_t resume_pc;
enum { interrupt_return = 0xfffe };

/* When a busy gameplay update runs through the next VBlank, the DMG
   interrupts it before the main loop reaches HALT. Resume the unfinished
   routine after the next interrupt and preserve the original input cadence. */
static unsigned run(unsigned pc, unsigned limit) {
    while (pc < FRAME_WAIT) {
        if (pc == interrupt_return) return pc;
        if (limit && dmg_ticks >= limit && (rd(0xff40) & 128)) return pc;
        if (pc == 0xffa0) {
            /* The cartridge copies shadow OAM to the display via HRAM DMA. */
            /* Door scripts can request DMA immediately after a frame wait. */
            transfer_sprites();
            dmg_ticks += 680;
            A = 0; N = Z = 1; HC = 0;
            pc = pop();
        } else {
            unsigned bank = pc < 0x4000 ? 0 : map_bank;
            /* Keep the common path compact in IWRAM. The final portion of a
               busy update uses native blocks with instruction-boundary clocks. */
            Page page = limit && dmg_ticks + 8192 >= limit
                ? timed_pages[bank][(pc >> 8) & 63]
                : pages[bank][(pc >> 8) & 63];
            if (!page || pc >= 0x8000) return missing(pc);
            pc = page(pc);
        }
    }
    return pc & 0xffff;
}

/* Long LCD-off transfers use elapsed clocks without adding work to the
   timing-critical ordinary dispatcher. No sprite DMA occurs inside the
   room-loading routines; interrupt delivery still uses run() above. */
static __attribute__((noinline)) unsigned run_loading(unsigned pc) {
    while (pc < FRAME_WAIT) {
        if (pc == interrupt_return) return pc;
        if (lcd_load_active && dmg_ticks >= lcd_load_boundary) return pc;
        if (warm_boot && !lcd_load_active && frame_limit && dmg_ticks >= frame_limit) return pc;
        unsigned bank = pc < 0x4000 ? 0 : map_bank;
        Page page = pages[bank][(pc >> 8) & 63];
        if (!page || pc >= 0x8000) return missing(pc);
        pc = page(pc);
    }
    return pc & 0xffff;
}

/* The Queen is the cartridge's only STAT interrupt user. Execute her original
   handler at each LYC event, including waking the main loop's HALT. Keep this
   scheduler out of the ordinary gameplay dispatcher. */
static __attribute__((noinline, minsize)) unsigned run_queen(unsigned pc) {
    unsigned last_event = 0;
    unsigned lyc = rd(0xff45);
    unsigned event = lyc ? (10+lyc)*456 : 9*456+4;
    for (;;) {
        if (lyc >= 144 || event <= last_event) event = 70224;
        queen_event_limit = event;
        /* The next deadline is fixed until a STAT handler changes LYC.
           Keep interrupt setup out of the per-block dispatch path. */
        while (pc < FRAME_WAIT && dmg_ticks < event) {
            if ((pc == 0x031d || pc == 0x2c64) && !rd(0xff82)) break;
            if (pc == 0xffa0) {
                transfer_sprites();
                dmg_ticks += 680;
                A = 0; N = Z = 1; HC = 0;
                pc = pop();
            } else {
                unsigned bank = pc < 0x4000 ? 0 : map_bank;
                Page page = dmg_ticks + 8192 >= 70224
                    ? timed_pages[bank][(pc >> 8) & 63]
                    : pages[bank][(pc >> 8) & 63];
                if (!page || pc >= 0x8000) return missing(pc);
                pc = page(pc);
            }
        }
        /* STAT wakes HALT, but these original 28-clock polls still wait
           for VBlank. Keep their instruction-boundary interrupt delay. */
        unsigned polling = (pc == 0x031d || pc == 0x2c64) && !rd(0xff82);
        unsigned poll_start = pc;
        if (dmg_ticks >= 70224) return pc & 0xffff;
        if (polling && dmg_ticks < event)
            pc = advance_queen_poll(pc, event) | FRAME_WAIT;
        if (pc >= FRAME_WAIT && event == 70224) {
            frame_irq_delay = dmg_ticks > event ? dmg_ticks-event : 0;
            return pc & 0xffff;
        }
        /* Door scripts can disable STAT after this frame started. */
        if (!(rd(0xffff) & 2) || !(rd(0xff41) & 0x40) ||
            !(rd(0xff40) & 0x80)) {
            lyc = 144;
            continue;
        }
        if (dmg_ticks < event) dmg_ticks = event;
        last_event = event;
        dmg_ticks += 20;
        push(interrupt_return);
        unsigned limit = frame_limit;
        frame_limit = 0;
        queen_event_limit = 0;
        run(0x48, 0);
        frame_limit = limit;
        update_raster_line(lyc+1);
        lyc = rd(0xff45);
        event = lyc ? (10+lyc)*456 : 9*456+4;
        if (!(rd(0xffff) & 2) || !(rd(0xff41) & 0x40) ||
            !(rd(0xff40) & 0x80)) event = 70224;
        pc &= 0xffff;
        if (polling) {
            /* STAT leaves FF82 clear: finish the interrupted poll, then wait
               at its first instruction. VBlank above retains the exact PC. */
            if (pc != poll_start) {
                dmg_ticks += pc == poll_start+2 ? 16 : 12;
                A = 0; Z = HC = 1; N = CY = 0;
            }
            pc = poll_start;
        }
    }
}

void service_lcd_interrupt(void) {
    if (!lcd_interrupt_pending || !(rd(0xffff) & 1)) return;
    lcd_interrupt_pending = 0;
    dmg_ticks += 20;
    push(interrupt_return);
    run(0x40, 0);
}

void scene_init(void) {
    cartridge_init();
    /* The native entry skips the DMG boot ROM and its initial LY poll.
       Anchor the divider to the World boot trace. From here LCD restarts
       include the actual time spent loading the selected save and room. */
    divider_phase = 0x4488;
    set_bank(1);
    /* Enter via the original initialization code and its new-file menu. */
    resume_pc = run(0x100, 0);
}

void scene_step(unsigned keys) {
    uint8_t mode = rd(0xff9b);
#ifdef WIDE_HUD
    if (wide_arrival_enabled) keys = arrival_input(mode, keys);
    if (keys & 512) keys |= buttons_held & AIM_DOWN;
#endif
    buttons_held = keys;
#ifdef WIDE_HUD
    if (mode != 8 && (!wide_playfield() || rd(0xc463) || rd(0xd063))) wide_reset_ledge();
    wide_missile_key(keys);
    if (keys & 256) buttons_held &= ~4u;
    /* Up and Down select the angle while aiming. Keep it out of the original
       crouch/morph transition and remember it independently of the D-pad. */
    if (aim_enabled()) {
        buttons_held &= ~192u;
        if (keys & 64u) buttons_held &= ~AIM_DOWN;
        else if (keys & 128u) buttons_held |= AIM_DOWN;
    }
#endif
    unsigned budget = ((mode == 4 && !rd(0xd08e)) || mode == 7) ? 70224 : 0;
    frame_limit = budget;
    if (lcd_load_active || warm_boot || mode == 7 || loads_full_screen(mode)) resume_pc = run_loading(resume_pc);
    else if (rd(0xd08b) == 0x11) resume_pc = run_queen(resume_pc);
    else resume_pc = run(resume_pc, budget);
    frame_limit = 0;
    queen_event_limit = 0;
}

void scene_vblank(void) {
    queen_event_limit = 0;
    if (lcd_load_active) {
        /* No VBlank interrupt is delivered while IE is masked or LCDC is off.
           The LCD-off display still has frame boundaries, without game ticks. */
        lcd_load_boundary += 70224;
        return;
    }
    begin_sprite_frame();
    advance_divider_frame();
    dmg_ticks = 20 + frame_irq_delay;
    frame_irq_delay = frame_irq_extend = 0;
    push(interrupt_return);
    run(0x40, 0);
    finish_sprite_frame();
}

static unsigned next_interrupt_limit(void) {
    if (queen_event_limit && (!frame_limit || queen_event_limit < frame_limit))
        return queen_event_limit;
    return frame_limit;
}

/* The enemy dispatcher copies fixed WRAM slots to and from HRAM. Preserve
   the final registers, flags and elapsed time of its five-instruction loops. */
unsigned copy_enemy_bytes(unsigned to_hram) {
    unsigned count = B;
    unsigned limit = next_interrupt_limit();
    /* The original increments only E and can wrap within its page. Leave
       unusual ranges, including the 256-byte B=0 case, to the cartridge. */
    if (!count || E+count > 256 || DE < 0xff80 || DE+count > 0xffff ||
        HL < 0xc000 || HL+count > 0xe000 ||
        (limit && dmg_ticks+36*count-12 >= limit)) return 0;
    uint8_t *work = ram + (DE - 0x8000);
    uint8_t *slot = ram + (HL - 0x8000);
    uint8_t *dst = to_hram ? work : slot;
    const uint8_t *src = to_hram ? slot : work;
    for (unsigned i = 0; i < count; i++) dst[i] = src[i];
    A = dst[count-1];
    HL += count;
    E += count;
    B = 0;
    Z = N = 1;
    HC = 0;
    dmg_ticks += 36 * count - 4 - 8; /* first load already charged */
    return 1;
}

/* The collision routines visit every enemy slot, even in an empty shaft.
   Skip the vacant slots together while charging each pass through the loop. */
__attribute__((minsize)) unsigned skip_inactive_slots(unsigned active, unsigned end) {
    unsigned addr = HL;
    unsigned limit = next_interrupt_limit();
    while ((ram[addr-0x8000] & 15) != 0) {
        if (limit && dmg_ticks+72 >= limit) break;
        addr += 32;
        DE = 32;
        dmg_ticks += 72;
        if (addr == 0xc800) {
            HL = addr;
            A = H;
            compare8(0xc8);
            dmg_ticks -= 12;  /* first load charged, final branch falls through */
            return end;
        }
    }
    if (addr != HL) { A = addr >> 8; compare8(0xc8); }
    HL = addr;
    A = ram[addr-0x8000];
    return active;
}

/* 01:4B86 expands four-byte entries into shadow OAM. The sentinel read
   leaves DE at the terminator and sets flags with CP $FF. */
unsigned draw_samus_entries(void) {
    const uint8_t *src = level_bank + (DE & 0x3fff);
    uint8_t *dst = ram + (HL-0x8000);
    unsigned palette = rd(0xffc7) ? 0x10 : 0;
    unsigned priority = rd(0xd057) ? 0 : 0x80;
    unsigned cost = 216 + (palette ? 16 : 0) + (priority ? 20 : 0);
    unsigned limit = next_interrupt_limit();
    unsigned max_bytes = 64;
    unsigned partial = 0;
    /* The translator verifies all 69 original sprite pointers. When a list
       overlaps an IRQ, finish its safe prefix and translate just the tail. */
    if (limit && dmg_ticks+16*cost+36 >= limit) {
        max_bytes = 0;
        unsigned next = dmg_ticks+cost;
        while (src[max_bytes] != 0xff && next < limit) {
            max_bytes += 4;
            next += cost;
        }
        partial = src[max_bytes] != 0xff || next-cost+36 >= limit;
    }
    unsigned bytes = 0;
    while (bytes < max_bytes && src[bytes] != 0xff) {
        dst[bytes] = src[bytes]+B;
        dst[bytes+1] = src[bytes+1]+C;
        dst[bytes+2] = src[bytes+2];
        dst[bytes+3] = src[bytes+3] | palette | priority;
        bytes += 4;
    }
    DE += bytes;
    HL += bytes;
    if (bytes) wr(0xff8d, L);
    if (partial) {
        if (bytes) {
            Z = priority != 0; HC = 1; N = CY = 0;
            dmg_ticks += (bytes/4)*cost;
        }
        return 0;
    }
    A = 0xff;
    compare8(A);
    dmg_ticks += (bytes/4)*cost + 28 + 16 - 8;
    return 1;
}

/* Expand the enemy metasprite's four-byte entries without translating every
   load and flag operation. A flipped axis adds 20 SM83 clocks per entry.
   Keep the original instruction path whenever this loop could cross VBlank. */
#ifdef WIDE_HUD
__attribute__((section(".text.wide_draw_enemy_entries")))
#endif
unsigned draw_enemy_entries(void) {
    const uint8_t *src = level_bank + (DE & 0x3fff);
    unsigned attr = rd(0xc431), bytes = 0;
    while (src[bytes] != 0xff) bytes += 4;
#ifdef WIDE_HUD
    if (wide_playfield() && L + bytes > 160) return 0;
#endif
    unsigned cost = 276 + ((attr & 0x40) ? 20 : 0) + ((attr & 0x20) ? 20 : 0);
    unsigned clocks = (bytes/4)*cost + 44 - 8;
    if (frame_limit && dmg_ticks + clocks >= frame_limit) return 0;
    uint8_t *dst = ram + (HL - 0x8000);
    for (unsigned i = 0; i < bytes; i += 4) {
        unsigned y = src[i], x = src[i+1];
        if (attr & 0x40) y = -8 - y;
        if (attr & 0x20) x = -8 - x;
        dst[i] = y + B;
        dst[i+1] = x + C;
#ifdef WIDE_HUD
        if (wide_playfield()) dst[i+1] = wide_enemy_tile_x(C, x);
#endif
        dst[i+2] = src[i+2];
        dst[i+3] = src[i+3] ^ attr;
    }
    DE += bytes;
    HL += bytes;
    if (bytes) wr(0xff8d, L);
    A = 0xff;
    compare8(A);
    dmg_ticks += clocks;
    return 1;
}

/* Inactive enemies have no metasprite. Preserve the dispatcher's pointer,
   registers and loop clocks while skipping their repeated WRAM bookkeeping. */
unsigned skip_enemy_draw_slots(unsigned active, unsigned end) {
    unsigned addr = HL;
    while (ram[addr - 0x8000]) {
        /* The first LD A,[HL] was already charged at the service entry. */
        if (frame_limit && dmg_ticks + 144 >= frame_limit) break;
        addr += 32;
        DE = 32;
        ram[0x4454] = addr;
        ram[0x4455] = addr >> 8;
        dmg_ticks += 144;
        if (addr == 0xc800) {
            HL = addr;
            A = H;
            compare8(0xc8);
            dmg_ticks -= 12; /* no next load; final JR is not taken */
            return end;
        }
    }
    HL = addr;
    A = ram[addr - 0x8000];
    return active;
}

/* The sequencer copies each channel's nine-byte processing state several
   times per update. AND A after DEC B leaves zero/non-subtract flags. */
unsigned copy_song_state(void) {
    unsigned count = B, clocks = 48*count + 4;
    if (!count || DE < 0x8000 || HL < 0x8000 ||
        (frame_limit && dmg_ticks + clocks >= frame_limit)) return 0;
    for (unsigned i = 0; i < count; i++)
        ram[HL - 0x8000 + i] = ram[DE - 0x8000 + i];
    HL += count;
    DE += count;
    A = B = 0;
    Z = HC = 1;
    N = CY = 0;
    dmg_ticks += clocks; /* first load already charged; includes final RET */
    return 1;
}
