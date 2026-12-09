#include "compare.h"
#include "../replay.h"

void compare_ruins_state(void) {
    static const unsigned words[] = {
        0xd051, 0xd053, 0xd081, 0xd084, 0xd086, 0xd80d
    };
    static const unsigned bytes[] = {
        0xc562, 0xc563, 0xc564, 0xd045, 0xd04d, 0xd050, 0xd055,
        0xd062, 0xd06c, 0xd06d, 0xd07d,
        0xd089, 0xd093, 0xd09a, 0xcedd, 0xcec1, 0xced6
    };
    for (unsigned i = 0; i < sizeof(words)/sizeof(*words); i++) equal_field(words[i], 2);
    for (unsigned i = 0; i < sizeof(bytes)/sizeof(*bytes); i++) equal_field(bytes[i], 1);
    /* Each bomb has its own fuse, map coordinates and explosion timer. */
    for (unsigned slot = 0xdd30; slot < 0xdd60; slot += 0x10) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot+1, 1);
        equal_field(slot+2, 2);
    }
}

/* This 16 x 16 block occupies two rows of the Game Boy tilemap. */
static void tunnel_block(bool intact) {
    expect_field(0x9ada, 2, intact ? 0x4b4a : 0xffff);
    expect_field(0x9afa, 2, intact ? 0x4b4a : 0xffff);
}

static void bomb_slot(unsigned state, unsigned timer) {
    expect_field(0xdd30, 1, state);
    expect_field(0xdd31, 1, timer);
}

static void check_ruins_frame(void) {
    compare_ruins_state();
    if (frame >= 10858 && frame <= 11049) {
        expect_position(2499, 932);
        expect_field(0xd020, 1, 5);
        tunnel_block(true);
    }
    switch (frame) {
    case 3063:
        /* This column of the large cavern is submerged before the second quake. */
        expect_position(2755, 189);
        expect_field(0xd058, 1, 0x0a);
        expect_field(0xd80d, 2, 0x5480);
        expect_field(0xd062, 1, 0x40);
        break;
    case 7411:
        expect_position(1523, 660);
        expect_field(0xd058, 1, 0x0d);
        break;
    case 8635:
        expect_field(0xc564, 1, 2);  /* opened missile door */
        expect_field(0xd053, 2, 1);
        break;
    case 8861: expect_field(0xd045, 1, 0); break;
    case 8862:
        expect_position(1117, 1124);
        expect_field(0xd045, 1, 1);
        expect_field(0xd093, 1, 5);   /* Bombs pickup message */
        break;
    case 10955:
        bomb_slot(1, 95);
        expect_field(0xdd32, 2, 0xd3ca);
        break;
    case 11049: bomb_slot(1, 1); break;
    case 11050: case 12312:
        bomb_slot(2, 8);
        tunnel_block(false);
        expect_field(0xd020, 1, 0x12);  /* blast lifts Samus */
        break;
    case 11074:
        expect_position(2535, 932);
        tunnel_block(false);
        break;
    case 11241:
        expect_field(0xd050, 1, 0);
        expect_field(0xd051, 2, 0x11);
        break;
    case 11242:
        expect_position(2653, 886);
        expect_field(0xd050, 1, 1);
        expect_field(0xd051, 2, 0x199);
        expect_field(0xd093, 1, 0x0c);
        break;
    case 12217:
        expect_position(2526, 932);
        tunnel_block(true);  /* rebuilt during the trip to the tank */
        bomb_slot(1, 95);
        break;
    case 13898:
        expect_position(1675, 636);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 13899: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void saved_inventory(void) {
    expect_field(0xd045, 1, 1);       /* Bombs */
    expect_field(0xd050, 1, 1);       /* one Energy Tank */
    expect_field(0xd051, 2, 0x184);
    expect_field(0xd055, 1, 0);       /* original beam */
    expect_field(0xd053, 2, 1);
    expect_field(0xd081, 2, 0x30);
    expect_field(0xd089, 1, 0x46);
    expect_field(0xd09a, 1, 0x38);
    expect_field(0xc562, 1, 2);       /* collected tank, Bombs and open missile door */
    expect_field(0xc563, 1, 2);
    expect_field(0xc564, 1, 2);
}

static void check_reloaded(void) {
    compare_ruins_state();
    switch (frame) {
    case 61: expect_field(0xd020, 1, 5); break;
    case 68: bomb_slot(1, 95); break;
    case 162: bomb_slot(1, 1); break;
    case 163:
        bomb_slot(2, 8);
        expect_field(0xd020, 1, 0x12);
        break;
    case 171: bomb_slot(0xff, 0); break;
    }
}

void verify_first_ruins(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    if (frame != 710) fail("Expected the replayed pillar save at the drained passage");
    expect_position(3475, 211);
    expect_field(0xd045, 1, 0);
    expect_field(0xd050, 1, 0);
    play_recording(route, check_ruins_frame);
    if (frame != 13953) fail("Incomplete ruins route");
    expect_position(1675, 636);
    saved_inventory();
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    expect_position(1675, 636);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd80d, 2, 0x4a80);
    expect_field(0xd0a3, 1, 0);
    saved_inventory();
    play_recording(resume, check_reloaded);
    if (frame != 189) fail("Incomplete ruins cold-boot route");
    expect_position(1648, 629);
    saved_inventory();
    puts("First ruins: all 13243 additional frames match, including Bombs, both tunnel blasts and the first Energy Tank.");
    puts("Ruins cold boot: all 8192 save bytes match. File 1 restores 184 energy, one tank and one missile.");
    puts("All 189 frames after reloading match, including a working Morph Ball bomb.");
}
