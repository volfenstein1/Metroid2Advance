#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* In bank $0B, spawn $43 has a live flag at $C543 and a saved flag at $C983. */
enum { alpha_spawn = 0x43, alpha_flag = 0xc543, alpha_saved = 0xc983 };
enum { spawn_frame = 2891, defeat_frame = 3143, route_frames = 6087, resume_frames = 3124 };
static unsigned alpha_health;

static void check_progress(unsigned remaining) {
    expect_field(0xd09a, 1, remaining);
    expect_field(0xd089, 1, remaining == 0x21 ? 0x29 : 0x28);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd050, 1, 2);
    expect_field(0xd055, 1, 4);
    expect_field(0xd081, 2, 0x70);
    expect_field(0xc986, 1, 2);
    expect_field(0xc98f, 1, 2);
}

static void check_approach(void) {
    switch (frame) {
    case 1111:
        expect_position(2959, 2708);
        expect_field(0xd058, 1, 0x0b);
        expect_field(0xd020, 1, 0x0e);
        break;
    case 1174:
        expect_position(2887, 2708);
        expect_field(0xdd30, 1, 1);
        expect_field(0xdd31, 1, 95);
        expect_field(0xd900, 1, 0);
        break;
    case 1269:
        expect_field(0xdd30, 1, 2);
        expect_field(0xd900, 1, 2);  /* The blast opens the respawning floor block. */
        expect_field(0xd901, 2, 0x57ca);
        break;
    case 1310: expect_position(2880, 2757); break;
    case 1380:
        expect_position(2880, 2772);
        expect_field(0xd020, 1, 5);
        break;
    case 1826: expect_field(0xd08e, 2, 0x092); break;
    case 1908:
        expect_position(1585, 647);
        expect_field(0xd058, 1, 0x0c);
        break;
    case 2746:
        expect_position(1657, 0);
        expect_field(0xd08e, 2, 0x0a4);
        break;
    case 2764:
        expect_position(2169, 1024);
        expect_field(0xd058, 1, 0x0b);
        break;
    }
}

static void check_alpha(void) {
    expect_field(0xd058, 1, 0x0b);
    equal_field(0xc600, 1);
    expect_field(0xc61d, 1, alpha_spawn);
    equal_field(0xc601, 2);
    equal_field(0xc603, 1);
    equal_field(0xc60c, 1);
    equal_field(0xc465, 1);
    equal_field(alpha_flag, 1);
    unsigned health = get(&world, 0xc60c, 1);
    if (health == alpha_health) return;
    if (!alpha_health || health != alpha_health - 1) fail("Unexpected webbed Alpha health change");
    expect_field(0xd04d, 1, 8);
    alpha_health = health;
}

static void check_route(void) {
    compare_ruins_state();
    check_progress(frame < defeat_frame ? 0x21 : 0x20);
    check_approach();
    if (frame >= spawn_frame && frame <= defeat_frame) check_alpha();
    if (frame >= 3519) expect_field(alpha_saved, 1, 2);
    switch (frame) {
    case spawn_frame:
        expect_position(2295, 980);
        expect_field(0xc60c, 1, 5);
        break;
    case 2978:
        expect_field(0xc465, 1, 1);
        expect_field(0xcedd, 1, 0x0c);
        expect_field(0xd051, 2, 0x118);
        expect_field(0xd053, 2, 0x60);
        break;
    case defeat_frame:
        expect_position(2428, 855);
        expect_field(0xc60c, 1, 0);
        expect_field(0xc465, 1, 2);
        expect_field(alpha_flag, 1, 2);
        expect_field(0xd051, 2, 0x94);
        expect_field(0xd053, 2, 0x55);
        break;
    case 3495: expect_field(0xd08e, 2, 0x065); break;
    case 3855: expect_field(0xd08e, 2, 0x0b2); break;
    case 4330:
        expect_position(2884, 2737);
        expect_field(0xdd30, 1, 1);
        expect_field(0xdd31, 1, 95);
        expect_field(0xd900, 1, 0);
        break;
    case 4425:
        expect_field(0xdd30, 1, 2);
        expect_field(0xd900, 1, 2);
        expect_field(0xd901, 2, 0x54c7);
        break;
    case 4469: expect_position(2875, 2708); break;
    case 4537: expect_field(0xd08e, 2, 0x091); break;
    case 6027:
        expect_position(3756, 3228);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 6028: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_pillar(void) {
    check_progress(0x20);
    expect_position(3756, 3228);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd04d, 1, 4);
    expect_field(0xd051, 2, 0x94);
    expect_field(0xd053, 2, 0x55);
    expect_field(alpha_saved, 1, 2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x20);
    check_approach();
    expect_field(alpha_saved, 1, 2);
    expect_field(0xc465, 1, 0);
    expect_field(0xd053, 2, 0x55);
    if (get(&world, 0xd058, 1) != 0x0b) return;
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 0x1d, 1) == alpha_spawn) fail("Defeated webbed Alpha respawned");
    }
}

void verify_webbed_alpha(const char *route, const char *resume,
                         const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_progress(0x21);
    expect_position(3756, 3228);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd051, 2, 0x122);
    expect_field(0xd053, 2, 0x60);
    expect_field(alpha_saved, 1, 0xff);
    alpha_health = 5;

    play_recording(route, check_route);
    if (frame != route_frames || alpha_health) fail("Incomplete webbed Alpha route");
    check_pillar();
    printf("Webbed Alpha: all %u hunt frames match through the bombed floor, fight and hunting grounds save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume, check_resume);
    if (frame != resume_frames) fail("Incomplete webbed Alpha reload");
    expect_position(2458, 980);
    expect_field(0xd058, 1, 0x0b);
    expect_field(alpha_flag, 1, 2);
    expect_field(0xd051, 2, 0x90);
    puts("All 8192 World save bytes match. File 1 restores 20 Metroids, the webbed Alpha defeat and both hunting grounds Gamma defeats.");
    printf("All %u cold-boot frames match through the empty webbed chamber.\n", frame);
}
