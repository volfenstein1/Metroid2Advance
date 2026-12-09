#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0E stores spawn $46 in $CA46. */
enum { gamma_spawn = 0x46, gamma_flag = 0xc546, gamma_saved = 0xca46 };

static bool defeated, saw_lightning;
static unsigned health_remaining;

static void check_progress(unsigned remaining) {
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd089, 1, remaining == 0x26 ? 0x34 : 0x33);
    expect_field(0xd09a, 1, remaining);
    expect_field(0xca04, 1, 2);  /* Roof Alpha */
    expect_field(0xca06, 1, 2);  /* West-wall Alpha */
    expect_field(0xca63, 1, 2);  /* Space Jump orb */
    expect_field(0xd045, 1, 0x69);
}

static void check_pillar(unsigned remaining, unsigned energy, unsigned missiles) {
    check_progress(remaining);
    expect_position(1207, 1420);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd055, 1, 1);  /* Ice Beam */
    expect_field(0xd050, 1, 1);  /* Energy Tank */
    expect_field(0xd081, 2, 0x60);
    expect_field(0xd051, 2, energy);
    expect_field(0xd053, 2, missiles);
    expect_field(gamma_saved, 1, remaining == 0x26 ? 0xff : 2);
}

static void check_encounter(void) {
    equal_field(0xc41c, 1);  /* Metroid AI state */
    equal_field(0xc463, 1);  /* Transformation or defeat sequence */
    equal_field(0xc465, 1);  /* Fight in progress */
    equal_field(0xc46a, 1);  /* Stun timer */
    equal_field(gamma_flag, 1);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 1, 2);
        equal_field(slot + 3, 1);
        equal_field(slot + 0x0c, 1);
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 3, 1) == 0xae) saw_lightning = true;
        if (get(&world, slot + 0x1d, 1) != gamma_spawn) continue;
        unsigned health = get(&world, slot + 0x0c, 1);
        if (health == health_remaining) continue;
        if (!health_remaining || health != health_remaining - 1) fail("Unexpected Gamma health change");
        expect_field(0xd04d, 1, 8);
        health_remaining = health;
        if (!health) {
            expect_field(gamma_flag, 1, 2);
            expect_field(0xced6, 1, 0x0d);
            defeated = true;
        }
    }
}

static void check_route(void) {
    compare_ruins_state();
    equal_field(gamma_saved, 1);
    if (frame >= 513 && !defeated) {
        expect_field(0xd051, 2, 0x62);
        check_encounter();
    }
    check_progress(defeated ? 0x25 : 0x26);
    if (get(&world, 0xd020, 1) == 2) equal_field(0xd026, 1);
    switch (frame) {
    case 440: expect_position(1282, 1924); break;
    case 519:
        expect_position(1331, 2042);
        expect_field(0xc463, 1, 1);
        expect_field(0xc603, 1, 0xa3);
        expect_field(0xcedd, 1, 0x0c);
        break;
    case 525: expect_field(0xc603, 1, 0xad); break;
    case 646:
        expect_field(0xc463, 1, 0);
        expect_field(0xc603, 1, 0xad);
        expect_field(gamma_flag, 1, 4);
        break;
    case 2392:
        expect_position(1410, 2244);
        expect_field(0xd09a, 1, 0x25);
        expect_field(0xd053, 2, 7);
        break;
    case 3334: expect_position(1223, 1923); break;
    case 4049:
        expect_position(1207, 1420);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 4050: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x25);
    expect_field(gamma_saved, 1, 2);
    expect_field(gamma_flag, 1, 2);
    expect_field(0xc465, 1, 0);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 0x1d, 1) == gamma_spawn) fail("Defeated Gamma respawned");
    }
}

void verify_lower_ruins_gamma(const char *route, const char *resume,
                             const char *world_rom, const char *port_rom,
                             const char *alternate) {
    if (alternate) {
        cold_boot_saved_pair(world_rom, port_rom);
        frame = 0;
        check_pillar(0x26, 0x70, 0x18);
        play_recording(alternate, compare_ruins_state);
        if (frame != 1685) fail("Incomplete alternate Gamma replay");
        expect_position(1390, 2279);
        puts("Lower ruins Gamma alternate: all 1685 frames match through the former delay.");
    }

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x26, 0x70, 0x18);
    expect_field(gamma_flag, 1, 0xff);

    defeated = saw_lightning = false;
    health_remaining = 10;
    play_recording(route, check_route);
    if (frame != 4109 || health_remaining || !defeated || !saw_lightning)
        fail("Incomplete lower ruins Gamma fight and save");
    check_pillar(0x25, 0x62, 7);
    printf("Lower ruins Gamma: all %u hunt frames match through the evolution, ten hits and pillar save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x25, 0x62, 7);
    expect_field(gamma_flag, 1, 2);
    play_recording(resume, check_resume);
    if (frame != 569) fail("Incomplete return to the lower ruins arena");
    expect_position(1331, 2192);
    expect_field(0xd051, 2, 0x54);
    puts("All 8192 World save bytes match. File 1 restores 25 Metroids and the Gamma defeat.");
    puts("All 569 cold-boot frames match through the empty arena.");
}
