#ifndef M2_LOGIC_H
#define M2_LOGIC_H
#include <stdint.h>

/* Register pairs are little endian on ARM7TDMI. Flags are kept as booleans. */
typedef union { uint16_t word; struct { uint8_t low, high; } byte; } Pair;
typedef struct {
    Pair bc, de, hl;
    uint16_t sp;
    uint8_t a, zero, subtract, half, carry;
} Registers;

extern Registers regs;
extern uint8_t ram[0x8000];
extern const uint8_t cartridge[];
extern const uint8_t *level_bank;
extern uint8_t map_bank;
extern uint32_t dirty_tiles[16];
extern unsigned buttons_held, dmg_ticks;
extern unsigned frame_limit, frame_irq_delay, frame_irq_batch_end, frame_irq_extend;
void capture_frame_boundary(unsigned before, const unsigned char *cycles);
/* Preserve the current SM83 instruction's tail when VBlank interrupts a busy
   update. The uncommon crossing path reads the translator's cycle boundaries. */
static inline void charge_frame_ticks(unsigned clocks, const unsigned char *cycles) {
    unsigned before = dmg_ticks;
    dmg_ticks += clocks;
    if (before < frame_limit && dmg_ticks >= frame_limit)
        capture_frame_boundary(before, cycles);
}
static inline void extend_frame_ticks(unsigned clocks) {
    unsigned before = dmg_ticks;
    dmg_ticks += clocks;
    if (before < frame_limit && dmg_ticks >= frame_limit) {
        frame_irq_delay = dmg_ticks - frame_limit;
        frame_irq_batch_end = dmg_ticks;
        frame_irq_extend = 1;
    } else if (frame_limit && frame_irq_extend && before == frame_irq_batch_end) {
        frame_irq_delay += clocks;
        frame_irq_batch_end = dmg_ticks;
    }
}
void cartridge_init(void);
void write_sound(unsigned addr, uint8_t value);
extern unsigned save_enabled;
extern uint8_t sprite_fetch_ticks[144];
extern unsigned divider_phase;
unsigned display_divider(void);
void advance_divider_frame(void);
void write_lcd_control(unsigned value);
void blank_lcd_load(void);
void fill_boot_map(unsigned index, unsigned count, unsigned tile);
void mask_reboot_screen(unsigned line);
void clear_boot_tiles(unsigned low, unsigned high);
unsigned load_screen_table(unsigned pc, unsigned end);
void copy_boot_map(unsigned index, const uint8_t *src, unsigned count);
void present_lcd(void);
static inline int loads_full_screen(unsigned mode) {
    return mode == 3 || mode == 5 || mode == 0x12;
}
unsigned load_screen_vram(unsigned clear, unsigned pc);
unsigned load_credits_text(void);
unsigned copy_credits_bytes(unsigned address, const uint8_t *src, unsigned count);
unsigned wait_for_lcd_disable(void);
extern unsigned warm_boot;
unsigned wait_for_boot_line(void);
unsigned clear_boot_page(unsigned pc);
extern unsigned lcd_interrupt_pending;
extern unsigned lcd_load_active, lcd_load_boundary;
void service_lcd_interrupt(void);
unsigned display_line(void);
unsigned display_status(void);
unsigned wait_hblank(unsigned period);
unsigned advance_queen_poll(unsigned pc, unsigned deadline);
void queen_lcd_handler(void);
unsigned copy_queen_oam(void);
unsigned adjust_queen_wall(void);
extern unsigned queen_event_limit;
unsigned adjust_queen_neck(void);
unsigned adjust_queen_actors(unsigned stride);
unsigned draw_samus_entries(void);
unsigned draw_enemy_entries(void);
unsigned skip_enemy_draw_slots(unsigned active, unsigned end);
unsigned copy_song_state(void);
unsigned skip_inactive_slots(unsigned active, unsigned end);
unsigned copy_enemy_bytes(unsigned to_hram);

#define A regs.a
#define BC regs.bc.word
#define B regs.bc.byte.high
#define C regs.bc.byte.low
#define DE regs.de.word
#define D regs.de.byte.high
#define E regs.de.byte.low
#define HL regs.hl.word
#define H regs.hl.byte.high
#define L regs.hl.byte.low
#define SP regs.sp
#define Z regs.zero
#define N regs.subtract
#define HC regs.half
#define CY regs.carry
#define FRAME_WAIT 0x10000u

typedef unsigned (*Page)(unsigned);
extern const Page pages[16][64];
extern const Page timed_pages[16][64];
unsigned missing(unsigned pc);
void transfer_sprites(void);
void begin_sprite_frame(void);
void finish_sprite_frame(void);
void write_window_y(uint8_t value);
void update_raster_line(unsigned line);
void prepare_queen_raster(void);
void sync_block_display(unsigned address);
void write_block_display(unsigned address, unsigned first, unsigned increment);
void write_map_tile(unsigned index, uint8_t tile);
void scene_init(void);
void scene_vblank(void);
void scene_step(unsigned keys);

static inline void set_bank(unsigned value) {
    map_bank = value & 15;
    if (!map_bank) map_bank = 1;
    level_bank = cartridge + map_bank * 0x4000;
}

static inline uint8_t rd(uint16_t addr) {
    if (addr < 0x4000) return cartridge[addr];
    if (addr >= 0x8000) return ram[addr - 0x8000];
    return level_bank[addr & 0x3fff];
}

static inline unsigned read_joypad(void) {
    unsigned select = ram[0x7f00];
    unsigned held = (select & 16) ? buttons_held : buttons_held >> 4;
    return 0xc0 | (select & 0x30) | (~held & 15);
}

static inline void wr(uint16_t addr, uint8_t value) {
    if (addr < 0x8000) {
        if (addr >= 0x2000 && addr < 0x4000) set_bank(value);
        if (addr < 0x2000) save_enabled = (value & 15) == 10;
        return;
    }
    if (addr >= 0xa000 && addr < 0xc000) {
        if (!save_enabled) return;
        ((volatile uint8_t *)0x0e000000)[addr-0xa000] = value;
    }
    if (addr >= 0xff10 && addr < 0xff40) write_sound(addr, value);
    ram[addr - 0x8000] = value;
    if (addr < 0x9800) {
        unsigned tile = (addr - 0x8000) >> 4;
        dirty_tiles[tile >> 5] |= 1u << (tile & 31);
    } else if (addr < 0xa000) {
        write_map_tile(addr - 0x9800, value);
    }
}

static inline void store16(uint16_t addr, uint16_t v) {
    wr(addr, v);
    wr(addr + 1, v >> 8);
}

static inline void push(uint16_t value) {
    SP -= 2;
    /* M2RoS allocates its stack in WRAM at $DFFF. */
    ram[SP-0x8000] = value;
    ram[SP-0x8000+1] = value >> 8;
}

static inline uint16_t pop(void) {
    uint16_t value = ram[SP-0x8000] | (ram[SP-0x8000+1] << 8);
    SP += 2;
    return value;
}

static inline uint8_t flags(void) { return Z << 7 | N << 6 | HC << 5 | CY << 4; }
static inline void pop_af(void) {
    uint16_t v = pop();
    A = v >> 8;
    Z = v >> 7 & 1; N = v >> 6 & 1; HC = v >> 5 & 1; CY = v >> 4 & 1;
}

static inline uint8_t inc8(uint8_t v) {
    HC = (v & 15) == 15; Z = v == 255; N = 0;
    return v + 1;
}
static inline uint8_t dec8(uint8_t v) {
    HC = (v & 15) == 0; Z = v == 1; N = 1;
    return v - 1;
}
static inline void add_carry(uint8_t v, unsigned carry) {
    unsigned result = A + v + carry;
    HC = (A & 15) + (v & 15) + carry > 15;
    CY = result > 255; A = result; Z = !A; N = 0;
}
static inline void add8(uint8_t v) { add_carry(v, 0); }
static inline void adc8(uint8_t v) { add_carry(v, CY); }
static inline uint8_t subtract(uint8_t v, unsigned borrow) {
    int result = A - v - borrow;
    HC = (A & 15u) < (v & 15u) + borrow;
    CY = result < 0; Z = !(uint8_t)result; N = 1;
    return result;
}
static inline void sub8(uint8_t v) { A = subtract(v, 0); }
static inline void sbc8(uint8_t v) { A = subtract(v, CY); }
static inline void compare8(uint8_t v) { (void)subtract(v, 0); }
static inline void add_hl(uint16_t v) {
    unsigned sum = HL + v;
    HC = (HL & 4095) + (v & 4095) > 4095; CY = sum > 65535; N = 0;
    HL = sum;
}
static inline uint16_t offset_sp(uint8_t v) {
    HC = (SP & 15) + (v & 15) > 15; CY = (SP & 255) + v > 255; N = Z = 0;
    return SP + (int8_t)v;
}
static inline void decimal_adjust(void) {
    unsigned adjust = 0;
    if (CY || (!N && A > 0x99)) { adjust = 0x60; CY = 1; }
    if (HC || (!N && (A & 15) > 9)) adjust |= 6;
    A = N ? A - adjust : A + adjust;
    Z = !A; HC = 0;
}
static inline void and8(uint8_t v) { A &= v; Z = !A; N = CY = 0; HC = 1; }
static inline void or8(uint8_t v)  { A |= v; Z = !A; N = CY = HC = 0; }
static inline void xor8(uint8_t v) { A ^= v; Z = !A; N = CY = HC = 0; }
static inline uint8_t rotated(uint8_t value, uint8_t carry) {
    CY = carry; Z = !value; HC = N = 0;
    return value;
}
static inline uint8_t rlc8(uint8_t v) { return rotated(v << 1 | v >> 7, v >> 7); }
static inline uint8_t rrc8(uint8_t v) { return rotated(v >> 1 | v << 7, v & 1); }
static inline uint8_t rl8(uint8_t v) { return rotated(v << 1 | CY, v >> 7); }
static inline uint8_t rr8(uint8_t v) { return rotated(v >> 1 | CY << 7, v & 1); }
static inline uint8_t sla8(uint8_t v) { return rotated(v << 1, v >> 7); }
static inline uint8_t srl8(uint8_t v) { return rotated(v >> 1, v & 1); }
static inline uint8_t sra8(uint8_t v) { return rotated((v >> 1) | (v & 128), v & 1); }
static inline uint8_t swap8(uint8_t v) { return rotated(v << 4 | v >> 4, 0); }
#endif
