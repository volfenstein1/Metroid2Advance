#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

enum { acquired = 21049, orb_spawn = 0x63, orb_save_flag = 0xca63 };

static void check_progress(void) {
    expect_field(0xd089, 1, 0x34);
    expect_field(0xd09a, 1, 0x26);
    expect_field(0xca04, 1, 2);  /* Roof Alpha */
    expect_field(0xca06, 1, 2);  /* West-wall Alpha */
}

static void compare_jump(void) {
    compare_ruins_state();
    check_progress();
    if (get(&world, 0xd020, 1) == 2) equal_field(0xd026, 1);
}

static void check_approach(void) {
    compare_jump();
    expect_field(0xd045, 1, 0x61);
    expect_field(orb_save_flag, 1, 0xff);
}

static void check_retrigger(void) {
    expect_field(0xd020, 1, 2);     /* Spin jump */
    expect_field(0xd026, 1, 0x28);  /* Reset to the rising part of the arc */
    expect_field(0xff81, 1, 1 | (get(&world, 0xff81, 1) & 0x30));
    expect_field(0xcec1, 1, 1);
}

static void check_route(void) {
    static const unsigned boosts[] = {
        23475, 23592, 23661, 23730, 23799, 23868, 23937,
        24006, 24075, 24144, 24213, 24282, 24351, 24420
    };
    compare_jump();
    expect_field(0xd045, 1, frame < acquired ? 0x61 : 0x69);
    expect_field(orb_save_flag, 1, frame < 22595 ? 0xff : 2);
    for (unsigned i = 0; i < sizeof(boosts) / sizeof(*boosts); i++) {
        if (frame == boosts[i] - 1) {
            expect_field(0xd020, 1, 2);
            expect_field(0xd026, 1, 0x6c);
        }
        if (frame == boosts[i]) check_retrigger();
    }

    switch (frame) {
    case 9461:
        expect_position(1010, 132);
        expect_field(0xd058, 1, 0x0c);
        expect_field(0xcedd, 1, 7);
        break;
    case 12211:
        expect_position(1280, 1156);
        expect_field(0xd058, 1, 0x0c);
        break;
    case 15198:
        expect_position(1633, 608);
        expect_field(0xd058, 1, 0x0b);
        break;
    case 16698:
        expect_position(1537, 2144);
        expect_field(0xd058, 1, 9);
        break;
    case 20705:
        expect_field(0xd058, 1, 0x0e);
        expect_field(0xc61d, 1, orb_spawn);
        expect_field(0xc603, 1, 0x90);
        break;
    case 20992:
        expect_field(0xc61d, 1, orb_spawn);
        expect_field(0xc603, 1, 0x91);
        break;
    case acquired:
        expect_position(346, 1604);
        expect_field(0xd06c, 1, 9);  /* Space Jump pickup */
        break;
    case 21050: expect_field(0xcedd, 1, 0x0a); break;
    case 21402: expect_field(0xc500 + orb_spawn, 1, 2); break;
    case 24558:
        expect_position(2763, 1668);
        expect_field(0xd058, 1, 9);
        expect_field(0xd051, 2, 0x76);  /* No damage during the ascent */
        break;
    case 25434:
        expect_position(1403, 1332);
        expect_field(0xd058, 1, 0x0e);
        break;
    case 26290:
        expect_position(1207, 1420);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 26291: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_pillar(void) {
    expect_position(1207, 1420);
    check_progress();
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd045, 1, 0x69);  /* Varia, Spider Ball, Space Jump and Bombs */
    expect_field(0xd055, 1, 1);     /* Ice Beam */
    expect_field(0xd050, 1, 1);     /* Energy Tank */
    expect_field(0xd051, 2, 0x70);
    expect_field(0xd053, 2, 0x18);
    expect_field(0xd081, 2, 0x60);
    expect_field(orb_save_flag, 1, 2);
    expect_field(0xc500 + orb_spawn, 1, 2);
}

static void check_resume(void) {
    compare_jump();
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd051, 2, 0x70);
    expect_field(orb_save_flag, 1, 2);
    switch (frame) {
    case 226:
        expect_position(1182, 1572);
        expect_field(0xd020, 1, 2);
        expect_field(0xd026, 1, 0x6c);
        break;
    case 227:
        expect_position(1182, 1572);
        check_retrigger();
        break;
    case 245:
        expect_position(1200, 1542);
        expect_field(0xd020, 1, 2);
        break;
    }
}

void verify_space_jump(const char *shaft, const char *crossing, const char *route,
                        const char *resume, const char *world_rom, const char *port_rom) {
    frame = 0;
    compare_playfield_and_state();
    check_approach();
    expect_position(402, 1340);  /* Reloaded 26-Metroid save from the previous check */
    play_recording(shaft, check_approach);
    if (frame != 7032) fail("Incomplete approach to the drained shaft");
    expect_position(1302, 1526);
    expect_field(0xd80d, 2, 0x5594);
    play_recording(crossing, check_approach);
    if (frame != 8247) fail("Incomplete crossing to the third ruins");
    expect_position(868, 2164);
    play_recording(route, check_route);
    if (frame != 26360) fail("Incomplete Space Jump route");
    check_pillar();

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume, check_resume);
    if (frame != 245) fail("Incomplete Space Jump reload route");
    puts("Space Jump: 26360 frames match from the 26-Metroid save through the third ruins, pickup, ascent and pillar save.");
    puts("All 8192 World save bytes match. File 1 restores Space Jump, 26 Metroids, 70 energy and 18 of 60 missiles.");
    puts("All 245 cold-boot frames match, including a renewed midair jump rising 30 pixels.");
}
