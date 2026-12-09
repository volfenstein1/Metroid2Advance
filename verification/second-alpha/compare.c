#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

static void compare_equipment_and_fight(void) {
    compare_ruins_state();
    static const unsigned bytes[] = {
        0xd03d, 0xd042, 0xd043, 0xd044, /* contact, direction, displacement, rotation */
        0xc464, 0xc465, 0xc549, 0xca49, 0xc568
    };
    for (unsigned i = 0; i < sizeof(bytes)/sizeof(*bytes); i++) equal_field(bytes[i], 1);
    /* Slot zero contains the Chute Leech at the shell and the Alpha in its arena. */
    equal_field(0xc600, 1);
    if (get(&world, 0xc600, 1) == 0) {
        equal_field(0xc603, 1);
        equal_field(0xc606, 1);
        equal_field(0xc60b, 1);
        equal_field(0xc60c, 1);
    }
}

static void spider_motion(unsigned x, unsigned y, unsigned contact, unsigned direction) {
    expect_position(x, y);
    expect_field(0xd020, 1, 0x0b);
    expect_field(0xd03d, 1, contact);
    expect_field(0xd042, 1, direction);
}

static void check_route(void) {
    compare_equipment_and_fight();
    switch (frame) {
    case 2513: expect_field(0xd081, 2, 0x40); break;
    case 7789:
        expect_field(0xc568, 1, 2);
        expect_field(0xd053, 2, 6);
        break;
    case 7996: expect_field(0xd055, 1, 0); break;
    case 7997:
        expect_position(2144, 1380);
        expect_field(0xd055, 1, 1);
        break;
    case 10608: expect_field(0xd081, 2, 0x50); break;
    case 15217: expect_field(0xd045, 1, 1); break;
    case 15218:
        expect_position(841, 436);
        expect_field(0xd045, 1, 0x21);
        break;
    case 17281:
        expect_field(0xdd00, 1, 1); /* live Ice Beam projectile */
        expect_field(0xc60b, 1, 0);
        break;
    case 17282:
        expect_field(0xc603, 1, 0x1d);
        expect_field(0xdd00, 1, 0xff);
        expect_field(0xc606, 1, 0x10);
        expect_field(0xc60b, 1, 1);
        break;
    case 17404: spider_motion(3715, 3650, 3, 4); break;
    case 17573: spider_motion(3777, 3609, 5, 2); break;
    case 17911: spider_motion(3810, 3460, 10, 1); break;
    case 17981: expect_field(0xd058, 1, 0x0e); break;
    case 18180:
        expect_field(0xc60c, 1, 5);
        expect_field(0xd04d, 1, 8);
        expect_field(0xd053, 2, 0x16);
        expect_field(0xd09a, 1, 0x38);
        break;
    case 18235: expect_field(0xc60c, 1, 4); break;
    case 18259: expect_field(0xc60c, 1, 3); break;
    case 18281: expect_field(0xc60c, 1, 2); break;
    case 18301: expect_field(0xc60c, 1, 1); break;
    case 18319:
        expect_field(0xc60c, 1, 0);
        expect_field(0xc549, 1, 2);  /* Alpha's saved spawn flag in bank $0E */
        expect_field(0xd053, 2, 0x11);
        expect_field(0xd09a, 1, 0x37);
        break;
    case 21713:
        expect_position(1667, 636);
        expect_field(0xff9b, 1, 9);
        break;
    }
}

static void saved_inventory(void) {
    expect_field(0xd045, 1, 0x21); /* Spider Ball and Bombs */
    expect_field(0xd055, 1, 1);   /* Ice Beam */
    expect_field(0xd050, 1, 1);
    expect_field(0xd051, 2, 0x110);
    expect_field(0xd053, 2, 0x11);
    expect_field(0xd081, 2, 0x50);
    expect_field(0xd089, 1, 0x45);
    expect_field(0xd09a, 1, 0x37);
    expect_field(0xca49, 1, 2);   /* bank $0E, entry 9 in the saved flag table */
    expect_field(0xc568, 1, 2);   /* Ice Beam missile door */
}

static void check_resume(void) {
    compare_equipment_and_fight();
    switch (frame) {
    case 41:
        expect_field(0xd04d, 1, 1);
        expect_field(0xdd00, 1, 1);
        break;
    case 58:
        expect_field(0xd020, 1, 0x0e);
        expect_field(0xd03d, 1, 10);
        break;
    case 93: spider_motion(1676, 661, 12, 8); break;
    case 133: spider_motion(1702, 676, 10, 1); break;
    }
}

void verify_second_alpha(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    if (frame != 189) fail("Expected the replayed ruins save");
    expect_position(1648, 629);
    expect_field(0xca49, 1, 0xff);
    play_recording(route, check_route);
    if (frame != 21768) fail("Incomplete second Alpha route");
    saved_inventory();
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    expect_position(1667, 636);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd80d, 2, 0x4a80);
    expect_field(0xd0a3, 1, 0);
    saved_inventory();
    play_recording(resume, check_resume);
    if (frame != 133) fail("Incomplete second Alpha cold-boot route");
    saved_inventory();
    puts("Second Alpha: all 21579 additional frames match, including the Ice Beam freeze, Spider Ball climb and five missile hits.");
    puts("All 8192 World save bytes match. File 1 restores 37 Metroids, 110 energy and 11 of 50 missiles.");
    puts("All 133 frames after cold boot match, including firing ice and rolling down the pillar.");
}
