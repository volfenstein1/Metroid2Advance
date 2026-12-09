#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0D stores spawn $40 at $CA00. Its working flags start at $C540. */
enum { alpha = 0x45, varia = 0x69, missile_door = 0x6a, missile_tank = 0x78 };
static const unsigned spawns[] = {alpha, varia, missile_door, missile_tank};

static void expect_ruins_flags(unsigned value) {
    for (unsigned i = 0; i < sizeof(spawns)/sizeof(*spawns); i++) {
        expect_field(0xc500 + spawns[i], 1, value);
        expect_field(0xca00 + spawns[i] - 0x40, 1, value);
    }
}

static void compare_area_state(void) {
    compare_ruins_state();
    equal_field(0xc465, 1);  /* Metroid fight state */
    equal_field(0xd03d, 1);  /* Spider Ball contact */
    equal_field(0xd042, 1);  /* Spider Ball direction */
    equal_field(0xd08c, 1);  /* Varia transformation */
    for (unsigned i = 0; i < sizeof(spawns)/sizeof(*spawns); i++) {
        equal_field(0xc500 + spawns[i], 1);
        equal_field(0xca00 + spawns[i] - 0x40, 1);
    }
    /* Slot zero holds the tank, Alpha, missile door and Varia orb in turn. */
    equal_field(0xc600, 1);
    if (get(&world, 0xc600, 1) != 0xff) {
        equal_field(0xc61d, 1);  /* spawn number */
        equal_field(0xc601, 2);  /* screen Y and X */
        equal_field(0xc603, 1);  /* sprite */
        equal_field(0xc60c, 1);  /* health */
    }
}

/* With ice selected, the entire suit tile set comes straight from bank 6. */
static void expect_suit_tiles(unsigned source) {
    for (unsigned i = 0; i < 0x7b0; i++)
        expect_field(0x8000 + i, 1, world.core->rawRead8(world.core, source + i, 6));
}

static void check_fight(void) {
    static const unsigned hit_frames[] = {4952, 4986, 5018, 5036, 5058};
    unsigned hits = 0;
    while (hits < 5 && frame >= hit_frames[hits]) hits++;
    expect_field(0xc61d, 1, alpha);
    expect_field(0xc60c, 1, 5 - hits);
    expect_field(0xd09a, 1, hits == 5 ? 0x32 : 0x33);
    if (hits && frame == hit_frames[hits-1]) {
        expect_field(0xd04d, 1, 8);  /* missiles selected */
        expect_field(0xd053, 2, 0x18 - hits);
    }
}

static void check_route(void) {
    compare_area_state();
    if (frame >= 4897 && frame <= 5058) check_fight();
    if (frame >= 9598 && frame <= 9791) {
        /* The transformation writes tile rows over successive VBlanks. */
        for (unsigned addr = 0x8000; addr < 0x87b0; addr += 2) equal_field(addr, 2);
    }
    switch (frame) {
    case 3788: case 3789:
        expect_position(155, 2097);
        expect_field(0xc61d, 1, missile_tank);
        expect_field(0xd020, 1, 0x0b);  /* Spider Ball */
        expect_field(0xd053, 2, frame == 3788 ? 8 : 0x18);
        expect_field(0xd081, 2, frame == 3788 ? 0x50 : 0x60);
        expect_field(0xd093, 1, frame == 3788 ? 0 : 0x0d);
        break;
    case 3886: expect_field(0xc500 + missile_tank, 1, 2); break;
    case 4924: expect_position(792, 2516); break;
    case 4930: expect_field(0xcedd, 1, 0x0c); break;  /* fight music */
    case 5058:
        expect_field(0xc500 + alpha, 1, 2);
        expect_field(0xd089, 1, 0x40);
        expect_field(0xced6, 1, 0x0d);  /* defeat sound */
        break;
    case 5625:
        expect_position(883, 2268);
        expect_field(0xd020, 1, 0x0b);  /* climbing the pipe */
        break;
    case 6988:
        expect_field(0xc500 + missile_door, 1, 2);
        expect_field(0xd053, 2, 8);
        break;
    case 9179: case 9189:
        expect_field(0xc61d, 1, varia);
        expect_field(0xc603, 1, frame == 9179 ? 0x8c : 0x8d);
        expect_field(0xdd00, 1, frame == 9179 ? 1 : 0xff);  /* ice shot opens orb */
        break;
    case 9246:
        expect_position(64, 1742);
        expect_field(0xd093, 1, 7); /* Varia pickup message */
        expect_field(0xd045, 1, 0x21);
        break;
    case 9598:
        expect_field(0xd045, 1, 0x61);
        expect_field(0xd020, 1, 0x80); /* facing the screen */
        break;
    case 9599:
        expect_field(0xd08c, 1, 0xff);
        expect_field(0xcec1, 1, 0x1d); /* transformation sound */
        break;
    case 9758: expect_field(0xd08c, 1, 0); break;
    case 9791:
        expect_field(0xc500 + varia, 1, 2);
        expect_suit_tiles(0x4e20);
        break;
    case 13731: case 14223:
        /* Varia shifts the packed damage byte before the BCD subtraction. */
        expect_field(0xc424, 1, frame == 13731 ? 0x10 : 0x12);
        expect_field(0xd051, 2, frame == 13731 ? 0x22 : 0x13);
        break;
    case 16265:
        expect_position(397, 1340);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9); /* Start accepted */
        break;
    case 16266: expect_field(0xcec1, 1, 0x1c); break; /* save sound */
    }
}

static void check_saved_pillar(void) {
    expect_position(397, 1340);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd0a3, 1, 0);    /* file 1 */
    expect_field(0xd045, 1, 0x61); /* Varia, Spider Ball and Bombs */
    expect_field(0xd055, 1, 1);    /* Ice Beam */
    expect_field(0xd050, 1, 1);    /* Energy Tanks */
    expect_field(0xd051, 2, 0x13);
    expect_field(0xd053, 2, 8);
    expect_field(0xd081, 2, 0x60);
    expect_field(0xd089, 1, 0x40);
    expect_field(0xd09a, 1, 0x32);
    expect_ruins_flags(2);
    expect_suit_tiles(0x4e20);
}

static void check_resume(void) {
    compare_area_state();
    expect_field(0xd045, 1, 0x61);
    expect_field(0xd09a, 1, 0x32);
    if (frame < 1351) return;
    expect_field(0xd058, 1, 0x0d);
    expect_ruins_flags(2);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        unsigned spawn = get(&world, slot + 0x1d, 1);
        if (spawn == missile_tank || spawn == alpha) fail("Tank or Alpha respawned on reload");
    }
    if (frame == 1706) expect_position(155, 2097);
    if (frame >= 2664) expect_position(792, 2516);
}

void verify_varia_suit(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    /* The preceding reload ends in the sixth Alpha's chamber. Start at its pillar save. */
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    expect_position(1888, 1340);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd09a, 1, 0x33);
    expect_field(0xd045, 1, 0x21);
    expect_ruins_flags(0xff);
    expect_suit_tiles(0x4320);

    play_recording(route, check_route);
    if (frame != 16320) fail("Incomplete Varia Suit route");
    check_saved_pillar();
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_saved_pillar();
    play_recording(resume, check_resume);
    if (frame != 2784) fail("Incomplete return to the tank and Alpha chamber");
    puts("Varia Suit: all 16320 frames match through the missile tank, seventh Alpha, transformation and western pillar save.");
    puts("All 8192 World save bytes match. File 1 restores Varia, 32 Metroids, 13 energy and 8 of 60 missiles.");
    puts("All 2784 frames after cold boot match, including the empty tank alcove and defeated Alpha's chamber.");
}
