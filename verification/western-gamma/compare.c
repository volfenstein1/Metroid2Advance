#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0B stores spawn $46 in $C986. */
enum { gamma_spawn = 0x46, gamma_flag = 0xc546, gamma_saved = 0xc986 };
enum { gamma_defeat_frame = 7832, route_frames = 9295, resume_frames = 840 };
static unsigned gamma_health;

static void check_progress(unsigned remaining) {
    expect_field(0xd09a, 1, remaining);
    expect_field(0xd089, 1, remaining == 0x23 ? 0x31 : 0x30);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd050, 1, 2);
    expect_field(0xd055, 1, 4);
    expect_field(0xd081, 2, 0x70);
    expect_field(0xca48, 1, 2);  /* Spike shaft Alpha */
    expect_field(0xca6a, 1, 2);  /* Second Energy Tank */
}

static void check_gamma(void) {
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xc61d, 1, gamma_spawn);
    expect_field(0xd051, 2, 0x202);
    equal_field(0xc601, 2);
    equal_field(0xc603, 1);
    equal_field(0xc60c, 1);
    equal_field(0xc41c, 1);
    equal_field(0xc463, 1);
    equal_field(0xc465, 1);
    equal_field(gamma_flag, 1);
    unsigned health = get(&world, 0xc60c, 1);
    if (health == gamma_health) return;
    if (!gamma_health || health != gamma_health - 1) fail("Unexpected Gamma health change");
    expect_field(0xd04d, 1, 8);
    gamma_health = health;
}

static void check_route(void) {
    compare_ruins_state();
    check_progress(frame < gamma_defeat_frame ? 0x23 : 0x22);
    if (frame >= 7327 && frame <= gamma_defeat_frame) check_gamma();
    if (get(&world, 0xd020, 1) == 2) equal_field(0xd026, 1);
    switch (frame) {
    case 795:
        expect_position(3200, 1738);
        expect_field(0xd058, 1, 9);
        break;
    case 961: expect_position(3118, 1684); break;  /* Ruins roof */
    case 5559: expect_position(1496, 132); break;  /* Approach shaft */
    case 6198: expect_position(1405, 596); break;
    case 6366:
        expect_position(3058, 3204);
        expect_field(0xd058, 1, 0x0b);
        expect_field(0xd08e, 2, 0x14d);  /* Middle exit to the hunting grounds */
        break;
    case 6821:
        expect_position(910, 2627);
        expect_field(0xd058, 1, 0x0c);
        break;
    case 7077:
        expect_position(768, 3204);
        expect_field(0xd08e, 2, 0x0b6);  /* West exit from the hunting shaft */
        break;
    case 7327:
        expect_field(0xc603, 1, 0xa3);
        expect_field(0xc60c, 1, 10);
        break;
    case 7375:
        expect_field(0xc463, 1, 1);
        expect_field(0xcedd, 1, 0x0c);  /* Encounter music */
        break;
    case 7502:
        expect_field(0xc603, 1, 0xad);
        expect_field(0xc463, 1, 0);
        expect_field(gamma_flag, 1, 4);
        break;
    case 7574:
        expect_field(gamma_flag, 1, 5);
        expect_field(0xced6, 1, 0x14);  /* Lightning sound request */
        break;
    case gamma_defeat_frame:
        expect_field(gamma_flag, 1, 2);
        expect_field(0xd053, 2, 2);
        break;
    case 8258:
        expect_field(0xd08e, 2, 0x1c7);  /* Return exit to the hunting shaft */
        break;
    case 8321:
        expect_position(797, 3204);
        expect_field(gamma_saved, 1, 2);
        break;
    case 9095:
        expect_position(3705, 3272);
        expect_field(0xd058, 1, 0x0b);  /* Back in the pillar room */
        break;
    case 9235:
        expect_position(3756, 3228);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 9236: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_pillar(void) {
    check_progress(0x22);
    expect_position(3756, 3228);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd04d, 1, 4);
    expect_field(0xd051, 2, 0x198);
    expect_field(0xd053, 2, 2);
    expect_field(gamma_flag, 1, 2);
    expect_field(gamma_saved, 1, 2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x22);
    expect_field(gamma_saved, 1, 2);
    expect_field(0xc465, 1, 0);
    expect_field(0xd053, 2, 2);
    if (frame == 114) {
        expect_position(896, 2570);
        expect_field(0xd058, 1, 0x0c);
    }
    if (frame == 415) {
        expect_position(768, 3204);
        expect_field(0xd08e, 2, 0x0b6);
    }
    if (frame == 422) {
        expect_position(2303, 2692);
        expect_field(0xd058, 1, 0x0b);
    }
    if (get(&world, 0xd058, 1) != 0x0b) return;
    /* The west door loads the bank before restoring its live spawn flags. */
    if (frame < 415 || frame >= 422) expect_field(gamma_flag, 1, 2);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 0x1d, 1) == gamma_spawn) fail("Defeated western Gamma respawned");
    }
}

void verify_western_gamma(const char *route, const char *resume,
                           const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_progress(0x23);
    expect_position(1207, 1420);
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd051, 2, 0x237);
    expect_field(0xd053, 2, 0x12);
    expect_field(gamma_saved, 1, 0xff);
    gamma_health = 10;

    play_recording(route, check_route);
    if (frame != route_frames || gamma_health) fail("Incomplete western Gamma route");
    check_pillar();
    printf("Western Gamma: all %u hunt frames match through the middle exit, fight and hunting grounds save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume, check_resume);
    if (frame != resume_frames) fail("Incomplete western Gamma reload");
    expect_position(2014, 2708);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd051, 2, 0x186);
    puts("All 8192 World save bytes match. File 1 restores 22 Metroids and the western Gamma defeat.");
    printf("All %u cold-boot frames match through the empty western chamber.\n", frame);
}
