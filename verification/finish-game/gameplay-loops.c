/* Run the original enemy and Samus loops against the native services. */
#include "../replay.h"
#include "../../gba/src/logic.h"
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/sm83/sm83.h>
#include <stdlib.h>
#include <string.h>

const uint8_t cartridge[0x4000] = {0};
static uint8_t sprite_bank[0x4000];
static struct GB *gb;
static struct SM83Core *cpu;
static int32_t started;

static void begin(unsigned bank, unsigned pc) {
    world.core->busWrite8(world.core, 0x2000, bank);
    world.core->busWrite8(world.core, 0xffff, 0);
    gb->memory.ime = 0;
    cpu->irqPending = cpu->halted = 0;
    cpu->pc = pc;
    cpu->bc = BC;
    cpu->de = DE;
    cpu->hl = HL;
    cpu->sp = SP = 0xdfe0;
    cpu->af = (A << 8) | flags();
    cpu->executionState = SM83_CORE_FETCH;
    cpu->memory.setActiveRegion(cpu, pc);
    frame_limit = queen_event_limit = 0;
    dmg_ticks = 8;
    started = mTimingCurrentTime(&gb->timing);
}

static void store(unsigned addr, unsigned value) {
    ram[addr-0x8000] = value;
    world.core->busWrite8(world.core, addr, value);
}

static void finish(unsigned end) {
    unsigned steps = 0;
    do {
        world.core->step(world.core);
        if (++steps > 2000) fail("Gameplay loop did not return");
    } while (cpu->pc != end);
    unsigned clocks = (mTimingCurrentTime(&gb->timing)-started)/2;
    if (clocks != dmg_ticks || cpu->af != ((A<<8) | flags()) ||
        cpu->bc != BC || cpu->de != DE || cpu->hl != HL || cpu->sp != SP)
        fail("Gameplay loop registers or clocks differ");
}

static void memory_matches(unsigned address, unsigned size) {
    for (unsigned i = 0; i < size; i++)
        if (ram[address+i-0x8000] != get(&world, address+i, 1))
            fail("Gameplay loop writes differ");
}

static void enemy_transfers(void) {
    const unsigned pcs[] = {0x43dd, 0x43f3, 0x442c};
    for (unsigned n = 0; n < 3; n++) {
        unsigned count = n == 1 ? 4 : 15;
        B = count;
        HL = 0xc600;
        DE = 0xffe0;
        for (unsigned i = 0; i < count; i++) {
            store(HL+i, i+23);
            store(DE+i, 219-i);
        }
        begin(2, pcs[n]);
        Registers before = regs;
        frame_limit = 36*count-4;
        if (copy_enemy_bytes(n<2) || memcmp(&before,&regs,sizeof(regs)) || dmg_ticks != 8)
            fail("Enemy transfer crossed VBlank");
        queen_event_limit = frame_limit;
        frame_limit = 0;
        if (copy_enemy_bytes(n<2)) fail("Enemy transfer crossed STAT");
        queen_event_limit = 0;
        if (!copy_enemy_bytes(n<2)) fail("Enemy transfer unexpectedly declined");
        finish(pcs[n]+6);
        memory_matches(0xc600,count);
        memory_matches(0xffe0,count);
    }
    B = 0;
    if (copy_enemy_bytes(1)) fail("Zero count requires the original wrapping loop");
}

static void collision_slots(void) {
    for (unsigned which = 0; which < 2; which++) {
        unsigned pc = which ? 0x3311 : 0x31d5;
        unsigned end = which ? 0x3323 : 0x31e8;
        for (unsigned vacant = 0; vacant <= 16; vacant++) {
            HL = 0xc600;
            DE = 0xfeda;
            A = 13;
            Z = N = HC = CY = 0;
            for (unsigned i = 0; i < 16; i++) store(HL+i*32, i < vacant ? 0xff : 0x20);
            begin(0, pc);
            unsigned next = skip_inactive_slots(pc+1,end);
            /* pc+1 occurs at every slot. Advance the reference until its HL
               reaches the same slot before checking that final LD A,[HL]. */
            while (cpu->hl != HL) world.core->step(world.core);
            finish(next);
        }
    }
}

static void samus_sprites(void) {
    for (unsigned palette = 0; palette < 2; palette++) {
        for (unsigned priority = 0; priority < 2; priority++) {
            DE = 0x429c; /* sprite_samusStandRight */
            HL = 0xc000;
            BC = 0x3a7c;
            store(0xffc7, palette);
            store(0xd057, priority);
            store(0xdfe0, 0);
            store(0xdfe1, 1);
            begin(1,0x4b86);
            for (unsigned i = 0; i < sizeof(sprite_bank); i++)
                sprite_bank[i] = get(&world,0x4000+i,1);
            level_bank = sprite_bank;
            Registers before = regs;
            queen_event_limit = 32;
            if (draw_samus_entries() || memcmp(&regs,&before,sizeof(regs)) || dmg_ticks != 8)
                fail("Samus metasprite crossed STAT");
            unsigned cost = 216 + (palette ? 16 : 0) + (priority ? 0 : 20);
            queen_event_limit = 8+cost+4;
            if (draw_samus_entries() || DE != 0x42a0 || HL != 0xc004)
                fail("Samus metasprite prefix missed its deadline");
            A = rd(DE); /* the translated first LD of the next entry */
            while (cpu->hl != HL) world.core->step(world.core);
            finish(0x4b87);
            memory_matches(0xc000,4);
            memory_matches(0xff8d,1);
            DE = 0x429c; HL = 0xc000;
            begin(1,0x4b86);
            queen_event_limit = 0;
            if (!draw_samus_entries() || pop() != 0x100) fail("Samus metasprite return");
            finish(0x100);
            memory_matches(0xc000,48);
            memory_matches(0xff8d,1);
        }
    }
}

/* Hardware upload is covered by the frame replay. These fixtures inspect the
   SM83-visible memory, registers and timing of the bulk transfers. */
void fill_boot_map(unsigned index, unsigned count, unsigned tile) {
    if (index+count > 2048 || tile > 255) fail("Invalid reboot map range");
}

void clear_boot_tiles(unsigned low, unsigned high) {
    if (low < 0x8000 || high >= 0x9800 || low > high) fail("Invalid reboot tile range");
}

void copy_boot_map(unsigned index, const uint8_t *src, unsigned count) {
    if (index+count > 2048) fail("Invalid title map range");
    memcpy(ram+0x1800+index,src,count);
}

static void boot_transfers(void) {
    static const unsigned clear_pc[] = {0x203,0x255,0x265,0x274};
    static const unsigned clear_top[] = {0xdfff,0xcfff,0xcaff,0x9fff};
    static const unsigned deadlines[] = {40,148,1000,70224};
    world.core->busWrite8(world.core,0xff40,0);
    warm_boot = lcd_load_active = 1;
    for (unsigned kind = 0; kind < 4; kind++) {
        for (unsigned i = 0; i < 4; i++) {
            HL = clear_top[kind];
            B = 0; C = 4;
            A = kind == 2 ? 255 : 0;
            for (unsigned j = 0; j < 256; j++) store(HL-j,0x55);
            begin(1,clear_pc[kind]);
            lcd_load_boundary = deadlines[i];
            unsigned next = clear_boot_page(clear_pc[kind]);
            while (cpu->hl != HL) world.core->step(world.core);
            finish(next);
            memory_matches(clear_top[kind]-255,256);
        }
    }
    const unsigned table_pc[] = {0x40b4,0x3cb,0x3db};
    const unsigned end[] = {0x9c00,0xdc00,0xdd00};
    for (unsigned kind = 0; kind < 3; kind++) {
        for (unsigned i = 0; i < 4; i++) {
            DE = end[kind]-64;
            HL = 0x5000;
            begin(5,table_pc[kind]);
            for (unsigned j = 0; j < 64; j++) {
                sprite_bank[0x1000+j] = get(&world,HL+j,1);
                store(DE+j,0x55);
            }
            level_bank = sprite_bank;
            lcd_load_boundary = deadlines[i];
            unsigned next = load_screen_table(table_pc[kind],end[kind]);
            while (cpu->de != DE) world.core->step(world.core);
            finish(next);
            memory_matches(end[kind]-64,64);
        }
    }
    warm_boot = lcd_load_active = 0;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world, argv[1], 0);
    boot_to_game(&world, 1);
    gb = world.core->board;
    cpu = gb->cpu;
    enemy_transfers();
    collision_slots();
    samus_sprites();
    boot_transfers();
    stop(&world);
    mLogSetDefaultLogger(NULL);
    mStandardLoggerDeinit(&logger);
    puts("Enemy transfers, collision scans, Samus metasprites and 28 boot transfer fixtures match World registers, memory and clocks.");
    return 0;
}
