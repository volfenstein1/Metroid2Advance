#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0E spawn flags and their saved copies. */
enum {
    alpha_flag = 0xc548, alpha_saved = 0xca48,
    tank_flag = 0xc56a, tank_saved = 0xca6a
};

static unsigned alpha_health;

static void check_pillar(bool complete, unsigned energy) {
    expect_position(1207, 1420);
    expect_field(0xd058, 1, 0x0e);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd04d, 1, 4);  /* Active Plasma Beam */
    expect_field(0xd055, 1, 4);
    expect_field(0xd050, 1, complete ? 2 : 1);
    expect_field(0xd051, 2, energy);
    expect_field(0xd053, 2, 0x12);
    expect_field(0xd081, 2, 0x70);
    expect_field(0xd089, 1, complete ? 0x31 : 0x32);
    expect_field(0xd09a, 1, complete ? 0x23 : 0x24);
    expect_field(0xca47, 1, 2);  /* Lower Gamma from the preceding checkpoint */
    expect_field(0xca63, 1, 2);  /* Space Jump orb */
    expect_field(alpha_saved, 1, complete ? 2 : 0xff);
    expect_field(tank_saved, 1, complete ? 2 : 0xff);
}

static void check_alpha(void) {
    expect_field(0xc61d, 1, 0x48);
    equal_field(0xc601, 2);
    equal_field(0xc603, 1);
    equal_field(0xc60c, 1);
    unsigned health = get(&world, 0xc60c, 1);
    if (health == alpha_health) return;
    if (!alpha_health || health != alpha_health - 1) fail("Unexpected Alpha health change");
    expect_field(0xd04d, 1, 8);
    alpha_health = health;
}

static void check_route(void) {
    compare_ruins_state();
    equal_field(alpha_flag, 1);
    equal_field(tank_flag, 1);
    expect_field(0xd09a, 1, frame < 4011 ? 0x24 : 0x23);
    if (frame >= 2190 && frame <= 2740) expect_field(0xd051, 2, 0x16);
    if (frame >= 3863 && frame <= 4011) check_alpha();
    switch (frame) {
    case 1228: expect_position(1411, 2708); break;
    case 1435: expect_field(0xd053, 2, 0x17); break;  /* Autoad missile drop */
    case 2190: expect_position(2226, 2772); break;   /* Spike shaft foot */
    case 2532:
        expect_position(2232, 2479);
        expect_field(0xd020, 1, 2);  /* Spin Jump */
        expect_field(0xd026, 1, 0x6c);
        break;
    case 2740: expect_position(2011, 2948); break;   /* Across the east door */
    case 3319:
        expect_position(1405, 2889);
        expect_field(0xdd30, 1, 1);  /* Bomb armed */
        break;
    case 3414: expect_field(0xdd30, 1, 2); break;
    case 3442:
        expect_position(1365, 2884);  /* Rolled past the block */
        expect_field(0xd020, 1, 5);
        break;
    case 3863:
        expect_field(alpha_flag, 1, 1);
        expect_field(0xc60c, 1, 5);
        break;
    case 4011:
        expect_field(alpha_flag, 1, 2);
        expect_field(0xd053, 2, 0x12);
        break;
    case 5713:
        expect_position(158, 2833);
        expect_field(0xd020, 1, 0x0b); /* Spider Ball on the ceiling */
        expect_field(0xc603, 1, 0x97);
        break;
    case 5745: expect_field(0xd050, 1, 1); break;
    case 5746:
        expect_position(158, 2876);
        expect_field(0xd050, 1, 2);
        expect_field(0xd051, 2, 0x299);
        expect_field(0xd093, 1, 0x0c);
        break;
    case 6099: expect_field(tank_flag, 1, 2); break;
    case 8280: expect_field(0xdd30, 1, 2); break;    /* Open the rebuilt block */
    case 8328: expect_position(1411, 2927); break;
    case 9139: expect_position(2038, 2436); break;  /* Return from the east door */
    case 10654: expect_position(1389, 2516); break; /* Back above the sand */
    case 11878: expect_position(1143, 1577); break;
    case 12145:
        expect_position(1207, 1420);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 12146: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_resume(void) {
    compare_ruins_state();
    expect_field(alpha_flag, 1, 2);
    expect_field(tank_flag, 1, 2);
    expect_field(0xd050, 1, 2);
    expect_field(0xd09a, 1, 0x23);
    if (frame == 2) {
        expect_field(0xdd00, 1, 4); /* Plasma projectile */
        expect_field(0xdd01, 1, 1); /* Fired to the right */
    }
}

void verify_spike_shaft_alpha(const char *route, const char *resume,
                              const char *world_rom, const char *port_rom,
                              const char *flame_alternate, const char *autrack_alternate) {
    if (flame_alternate) {
        cold_boot_saved_pair(world_rom, port_rom);
        frame = 0;
        check_pillar(false, 0x24);
        play_recording_through(route, 2830, compare_ruins_state);
        play_recording(flame_alternate, compare_ruins_state);
        if (frame != 2906) fail("Incomplete alternate flame corridor replay");
        puts("Flame corridor alternate: all 2906 frames match through the former delays.");
    }
    if (autrack_alternate) {
        cold_boot_saved_pair(world_rom, port_rom);
        frame = 0;
        check_pillar(false, 0x24);
        play_recording_through(route, 11438, compare_ruins_state);
        play_recording(autrack_alternate, compare_ruins_state);
        if (frame != 11718) fail("Incomplete alternate Autrack replay");
        expect_position(1148, 1683);
        puts("Autrack alternate: all 11718 frames match through the former delay.");
    }

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(false, 0x24);
    alpha_health = 5;

    play_recording(route, check_route);
    if (frame != 12205 || alpha_health) fail("Incomplete spike shaft Alpha route");
    check_pillar(true, 0x237);
    printf("Spike shaft Alpha: all %u hunt frames match through the Alpha, Energy Tank and pillar save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(true, 0x237);
    expect_field(alpha_flag, 1, 2);
    expect_field(tank_flag, 1, 2);
    play_recording(resume, check_resume);
    if (frame != 36) fail("Incomplete spike shaft Alpha reload");
    expect_position(1235, 1428);
    puts("All 8192 World save bytes match. File 1 restores 23 Metroids, the Alpha defeat and two Energy Tanks.");
    puts("All 36 cold-boot frames match through a Plasma Beam shot.");
}
