#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0E spawn flags and their saved copies. */
enum {
    gamma_flag = 0xc547, gamma_saved = 0xca47,
    door_flag = 0xc569, door_saved = 0xca69,
    tank_flag = 0xc570, tank_saved = 0xca70
};

static unsigned gamma_health;

static void check_pillar(bool plasma, unsigned energy, unsigned missiles) {
    expect_position(1207, 1420);
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd045, 1, 0x69);  /* Space Jump and earlier equipment */
    expect_field(0xd050, 1, 1);     /* Energy Tank */
    expect_field(0xd051, 2, energy);
    expect_field(0xd053, 2, missiles);
    expect_field(0xd081, 2, plasma ? 0x70 : 0x60);
    expect_field(0xd055, 1, plasma ? 4 : 1);
    expect_field(0xd089, 1, plasma ? 0x32 : 0x33);
    expect_field(0xd09a, 1, plasma ? 0x24 : 0x25);
    expect_field(0xca46, 1, 2);    /* Gamma from the preceding checkpoint */
    expect_field(0xca63, 1, 2);    /* Space Jump orb */
    expect_field(gamma_saved, 1, plasma ? 2 : 0xff);
    expect_field(door_saved, 1, plasma ? 2 : 0xff);
    expect_field(tank_saved, 1, plasma ? 2 : 0xff);
}

static void check_gamma(void) {
    expect_field(0xc61d, 1, 0x47);
    equal_field(0xc601, 2);
    equal_field(0xc603, 1);
    equal_field(0xc60c, 1);
    equal_field(0xc463, 1);
    equal_field(0xc465, 1);
    unsigned health = get(&world, 0xc60c, 1);
    if (health == gamma_health) return;
    if (!gamma_health || health != gamma_health - 1) fail("Unexpected Gamma health change");
    expect_field(0xd04d, 1, 8);
    gamma_health = health;
}

static void check_route(void) {
    compare_ruins_state();
    equal_field(gamma_flag, 1);
    equal_field(door_flag, 1);
    equal_field(tank_flag, 1);
    expect_field(0xd09a, 1, frame < 3124 ? 0x25 : 0x24);
    if (frame >= 2496 && frame <= 3124) check_gamma();
    switch (frame) {
    case 913: expect_position(1411, 2516); break;  /* Sand floor */
    case 1228: expect_position(1411, 2708); break; /* Beneath the sand */
    case 1593: expect_field(0xd053, 2, 7); break;
    case 1594: expect_field(0xd053, 2, 0x12); break; /* Autoad drop */
    case 1742: expect_field(0xd081, 2, 0x60); break;
    case 1743:
        expect_position(1649, 2708);
        expect_field(0xd081, 2, 0x70);
        expect_field(0xd053, 2, 0x22);
        break;
    case 2536:
        expect_field(0xc603, 1, 0xa3);
        expect_field(0xc463, 1, 1);
        break;
    case 2658:
        expect_field(0xc603, 1, 0xad);
        expect_field(gamma_flag, 1, 4);
        break;
    case 3124:
        expect_field(gamma_flag, 1, 2);
        expect_field(0xd053, 2, 0x12);
        break;
    case 4477:
        expect_position(282, 2692);
        expect_field(0xc643, 1, 0xf8);
        expect_field(door_flag, 1, 1);
        expect_field(0xd053, 2, 0x12);
        break;
    case 4606:
        expect_field(door_flag, 1, 2);
        expect_field(0xd053, 2, 7);
        break;
    case 4689: expect_field(0xc603, 1, 0x80); break; /* Chozo orb */
    case 4765: expect_field(0xc603, 1, 0x81); break; /* Exposed item */
    case 4819: expect_field(0xd055, 1, 1); break;
    case 4820:
        expect_position(95, 2632);
        expect_field(0xd055, 1, 4);
        expect_field(0xd093, 1, 1);  /* Plasma Beam pickup message */
        break;
    case 4821: expect_field(0xd04d, 1, 4); break;
    case 5776:
        expect_position(709, 2756);
        expect_field(0xd053, 2, 0x12);
        break;
    case 6652: expect_position(1410, 2516); break; /* Back above the sand */
    case 7850: expect_position(1143, 1573); break;
    case 8117:
        expect_position(1207, 1420);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 8118: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_resume(void) {
    compare_ruins_state();
    expect_field(0xd09a, 1, 0x24);
    expect_field(0xd04d, 1, 4);
    if (frame == 2) {
        expect_field(0xdd00, 1, 4);  /* Plasma projectile */
        expect_field(0xdd01, 1, 1);  /* Fired to the right */
    }
}

void verify_plasma_beam(const char *route, const char *resume,
                        const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(false, 0x62, 7);
    gamma_health = 10;

    play_recording(route, check_route);
    if (frame != 8177 || gamma_health) fail("Incomplete Plasma Beam route");
    check_pillar(true, 0x24, 0x12);
    printf("Plasma Beam: all %u hunt frames match through the Gamma, pickup and pillar save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(true, 0x24, 0x12);
    expect_field(gamma_flag, 1, 2);
    expect_field(door_flag, 1, 2);
    expect_field(tank_flag, 1, 2);
    expect_field(0xd04d, 1, 4);
    play_recording(resume, check_resume);
    if (frame != 36) fail("Incomplete Plasma Beam reload");
    expect_position(1235, 1428);
    puts("All 8192 World save bytes match. File 1 restores 24 Metroids, Plasma Beam, and the defeated Gamma.");
    puts("All 36 cold-boot frames match through a Plasma Beam shot.");
}
