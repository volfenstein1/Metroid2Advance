#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0D stores defeat flags for spawns $40 and up starting at $CA00. */
enum { west_alpha = 0x46, roof_alpha = 0x44, west_defeat = 6337, roof_defeat = 8436 };

static void check_count(unsigned total, unsigned hud) {
    expect_field(0xd089, 1, total);
    expect_field(0xd09a, 1, hud);
}

static void check_flags(unsigned west, unsigned roof) {
    expect_field(0xca00 + west_alpha - 0x40, 1, west);
    expect_field(0xca00 + roof_alpha - 0x40, 1, roof);
}

static void check_pillar(unsigned x, unsigned energy, unsigned missiles) {
    expect_position(x, 1340);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd045, 1, 0x61);  /* Varia, Spider Ball and Bombs */
    expect_field(0xd055, 1, 1);     /* Ice Beam */
    expect_field(0xd050, 1, 1);     /* Energy Tank */
    expect_field(0xd081, 2, 0x60);
    expect_field(0xd051, 2, energy);
    expect_field(0xd053, 2, missiles);
}

static void check_supplies(void) {
    compare_ruins_state();
    check_count(0x36, 0x28);
    if (frame == 5973) expect_field(0xff9b, 1, 9);
}

static void check_fight(unsigned spawn, unsigned start, const unsigned hits[5], unsigned energy) {
    if (frame < start || frame > hits[4]) return;
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xc61d, 1, spawn);
    equal_field(0xc600, 1);  /* Enemy slot status */
    equal_field(0xc601, 2);  /* Screen Y and X */
    equal_field(0xc603, 1);  /* Sprite */
    equal_field(0xc41c, 1);  /* Metroid AI state */
    equal_field(0xc463, 1);  /* Cutscene in progress */
    equal_field(0xc465, 1);  /* Fight in progress */
    equal_field(0xc500 + spawn, 1);
    expect_field(0xd051, 2, energy);

    unsigned landed = 0;
    while (landed < 5 && frame >= hits[landed]) landed++;
    expect_field(0xc60c, 1, 5 - landed);
    if (landed && frame == hits[landed - 1]) expect_field(0xd04d, 1, 8);
    if (landed == 5) {
        expect_field(0xc500 + spawn, 1, 2);
        expect_field(0xced6, 1, 0x0d);
    }
}

static void check_route(void) {
    static const unsigned west_hits[] = {6147, 6217, 6263, 6293, west_defeat};
    static const unsigned roof_hits[] = {8306, 8348, 8378, 8400, roof_defeat};
    compare_ruins_state();
    equal_field(0xd083, 1);  /* Screen shake */
    equal_field(0xd091, 1);  /* Next quake timer */
    equal_field(0xcede, 2);  /* Music state and queued track */
    equal_field(0xff42, 1);  /* Vertical background scroll */
    check_fight(west_alpha, 6101, west_hits, 0x197);
    check_fight(roof_alpha, 8018, roof_hits, 0x191);

    if (frame < west_defeat) check_count(0x36, 0x28);
    else if (frame < roof_defeat) check_count(0x35, 0x27);
    else check_count(0x34, 0x26);

    switch (frame) {
    case west_defeat: expect_field(0xd053, 2, 0x13); break;
    case 8018:
        expect_position(1643, 1859);
        expect_field(0xc463, 1, 1);
        expect_field(0xc603, 1, 0xa0);
        expect_field(0xcedd, 1, 0x0c);
        break;
    case 8082: expect_field(0xc603, 1, 0xa1); break;
    case 8290:
        expect_field(0xc463, 1, 0);
        expect_field(0xc603, 1, 0xa3);
        expect_field(0xc500 + roof_alpha, 1, 4);
        break;
    case roof_defeat:
        expect_field(0xd053, 2, 8);
        expect_field(0xd091, 1, 3);
        break;
    case 8981:
        expect_field(0xd091, 1, 0);
        expect_field(0xd083, 1, 0xfe);
        expect_field(0xcedf, 1, 0x0e);
        break;
    case 8982: expect_field(0xcedd, 1, 0x0e); break;
    case 9487: expect_field(0xd083, 1, 1); break;
    case 9489: expect_field(0xd083, 1, 0); break;
    case 11633:
        expect_position(402, 1340);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 11634: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_before_quake(void) {
    compare_ruins_state();
    check_count(0x36, 0x28);
    check_flags(0xff, 0xff);
}

static void check_after_quake(void) {
    compare_ruins_state();
    check_count(0x34, 0x26);
    check_flags(2, 2);
}

static void check_crossing(void) {
    check_after_quake();
    expect_field(0xd058, 1, 0x0a);
    expect_field(0xd062, 1, 0);
    switch (frame) {
    case 7087:
        expect_position(1355, 1570);
        expect_field(0xd80d, 2, 0x5594);
        break;
    case 8030:
        expect_position(1080, 2116);
        expect_field(0xd80d, 2, 0x5594);
        break;
    case 8247:
        expect_position(868, 2164);
        expect_field(0xd80d, 2, 0x5480);
        break;
    }
}

static void check_shaft_sample(bool drained) {
    if (frame != 7032) fail("Incomplete third quake shaft approach");
    expect_position(1302, 1526);
    expect_field(0xd058, 1, 0x0a);
    expect_field(0xd80d, 2, drained ? 0x5594 : 0x5480);
    expect_field(0xd062, 1, drained ? 0 : 0x40);
    expect_field(0xd051, 2, drained ? 0x161 : 0x190);
}

static void check_saved_pillar(void) {
    check_pillar(402, 0x161, 8);
    check_count(0x34, 0x26);
    check_flags(2, 2);
}

void verify_third_quake(const char *supplies, const char *shaft, const char *route,
                        const char *crossing, const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(397, 0x197, 8);
    check_flags(0xff, 0xff);
    play_recording(supplies, check_supplies);
    if (frame != 6028) fail("Incomplete supply run for the third quake");
    check_pillar(397, 0x197, 0x18);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    check_pillar(397, 0x197, 0x18);
    play_recording(shaft, check_before_quake);
    check_shaft_sample(false);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    play_recording(route, check_route);
    if (frame != 11688) fail("Incomplete third quake hunt");
    check_saved_pillar();

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_saved_pillar();
    play_recording(shaft, check_after_quake);
    check_shaft_sample(true);
    play_recording(crossing, check_crossing);
    if (frame != 8247) fail("Incomplete crossing of the third quake passage");

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_saved_pillar();
    puts("Third quake: all 6028 supply frames and 11688 hunt frames match, including both five-hit Alphas, the hatch and the quake.");
    puts("Both 7032-frame approaches match. The shaft damages Samus before the quake and stays dry through the 1215-frame crossing afterward.");
    puts("All 8192 World save bytes match. File 1 restores 26 Metroids, both defeats, 161 energy and 8 of 60 missiles.");
}
