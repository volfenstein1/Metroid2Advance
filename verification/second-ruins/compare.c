#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0B, spawn $40 uses the first entry in that bank's saved flag table. */
enum { alpha_spawn = 0x40, room_flag = 0xc540, saved_flag = 0xc980 };

static void compare_area_state(void) {
    compare_ruins_state();
    equal_field(room_flag, 1);
    equal_field(saved_flag, 1);
    equal_field(0xc465, 1);  /* Metroid fight state */
}

static void arena_position(void) {
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd08e, 2, 0);  /* door transition finished */
    expect_position(720, 692);
}

static void check_fight(void) {
    static const unsigned hit_frames[] = {9025, 9057, 9083, 9123, 9149};
    unsigned hits = 0;
    while (hits < 5 && frame >= hit_frames[hits]) hits++;
    expect_field(0xc61d, 1, alpha_spawn);
    expect_field(0xc60c, 1, 5 - hits);
    expect_field(0xd09a, 1, hits == 5 ? 0x33 : 0x34);
    equal_field(0xc600, 1);  /* slot status */
    equal_field(0xc601, 2);  /* screen Y and X */
    equal_field(0xc603, 1);  /* animation */
    if (hits && frame == hit_frames[hits - 1]) {
        expect_field(0xd04d, 1, 8);  /* missiles selected */
        expect_field(0xd053, 2, 8 - hits);
    }
}

static void check_route(void) {
    compare_area_state();
    if (frame >= 8962 && frame <= 9149) check_fight();
    switch (frame) {
    case 3063: case 4116:
        if (frame == 3063) expect_position(2755, 189);
        else expect_position(634, 596);
        expect_field(0xd058, 1, 0x0a);
        expect_field(0xd80d, 2, 0x5594); /* drained cavern */
        expect_field(0xd062, 1, 0);
        expect_field(0xd053, 2, 8);
        break;
    case 6699:
        expect_position(1340, 1974);
        expect_field(0xd020, 1, 0x0b); /* climbing in Spider Ball form */
        break;
    case 8988:
        arena_position();
        expect_field(0xc600, 1, 0);
        expect_field(0xc603, 1, 0xa3); /* live Alpha in slot zero */
        expect_field(room_flag, 1, 4);
        break;
    case 9001: expect_field(0xcedd, 1, 0x0c); break; /* fight music */
    case 9149:
        expect_field(room_flag, 1, 2);
        expect_field(0xd089, 1, 0x41);
        expect_field(0xced6, 1, 0x0d); /* defeat effect */
        break;
    case 9735:
        expect_position(3997, 1412);
        expect_field(0xd058, 1, 9); /* ruins exterior */
        expect_field(saved_flag, 1, 2);
        break;
    case 9865:
        expect_field(0xd053, 2, 8);
        expect_field(0xcec1, 1, 0x0c); /* missile pickup */
        break;
    case 10266:
        expect_position(2048, 1412);
        expect_field(0xd058, 1, 0x0d); /* ruins interior */
        expect_field(0xd08e, 2, 0x18);
        expect_field(0xcedd, 1, 3);
        break;
    case 10648:
        expect_position(1888, 1340);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9); /* Start accepted on the pillar */
        break;
    case 10649: expect_field(0xcec1, 1, 0x1c); break; /* save sound */
    }
}

static void check_saved_pillar(void) {
    expect_position(1888, 1340);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd80d, 2, 0x4a80);
    expect_field(0xd0a3, 1, 0);    /* file 1 */
    expect_field(0xd089, 1, 0x41);
    expect_field(0xd09a, 1, 0x33); /* HUD count */
    expect_field(saved_flag, 1, 2);
    expect_field(0xd045, 1, 0x21); /* Bombs and Spider Ball */
    expect_field(0xd055, 1, 1);    /* Ice Beam */
    expect_field(0xd050, 1, 1);    /* Energy Tanks */
    expect_field(0xd051, 2, 0x30);
    expect_field(0xd053, 2, 8);
    expect_field(0xd081, 2, 0x50);
}

static void check_resume(void) {
    compare_area_state();
    expect_field(0xd09a, 1, 0x33);
    expect_field(saved_flag, 1, 2);
    if (frame < 715) return;
    expect_field(0xd058, 1, 0x0b);
    expect_field(room_flag, 1, 2);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 0x1d, 1) == alpha_spawn)
            fail("The defeated Alpha spawned on the return visit");
    }
    if (frame >= 1376) arena_position();
}

void verify_second_ruins(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    /* Reopen the 34-Metroid pillar save to take the approach with ammunition. */
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    expect_position(1142, 172);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd09a, 1, 0x34);
    expect_field(0xd053, 2, 0x11);
    expect_field(saved_flag, 1, 0xff);

    play_recording(route, check_route);
    if (frame != 10703) fail("Incomplete route to the second ruins pillar");
    check_saved_pillar();
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_saved_pillar();
    play_recording(resume, check_resume);
    if (frame != 1496) fail("Incomplete return to the sixth Alpha's chamber");
    puts("Second ruins: 10703 frames match through the drained shaft, five missile hits and the new pillar save.");
    puts("All 8192 World save bytes match. File 1 restores 33 Metroids, 30 energy and 8 of 50 missiles.");
    puts("All 1496 frames after cold boot match, including the return to the defeated Alpha's chamber.");
}
