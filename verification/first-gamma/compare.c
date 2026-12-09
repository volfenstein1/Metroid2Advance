#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0B stores the Gamma's spawn $54 at $C994. */
enum { gamma_spawn = 0x54, gamma_flag = 0xc554, gamma_saved = 0xc994 };

static void check_pillar(unsigned count, unsigned missiles, unsigned energy) {
    expect_position(397, 1340);
    expect_field(0xd058, 1, 0x0d);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd045, 1, 0x61);  /* Varia, Spider Ball and Bombs */
    expect_field(0xd055, 1, 1);     /* Ice Beam */
    expect_field(0xd050, 1, 1);     /* Energy Tank */
    expect_field(0xd081, 2, 0x60);
    expect_field(0xd09a, 1, count);
    expect_field(0xd051, 2, energy);
    expect_field(0xd053, 2, missiles);
}

static void check_supplies(void) {
    compare_ruins_state();
    expect_field(0xd09a, 1, 0x32);
    switch (frame) {
    case 2463: expect_field(0xd053, 2, 0x13); break;
    case 2611: expect_field(0xd053, 2, 0x18); break;
    case 5973: expect_field(0xff9b, 1, 9); break;  /* Start accepted */
    case 5974: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void compare_encounter(void) {
    equal_field(0xc41c, 1);  /* Metroid AI state */
    equal_field(0xc463, 1);  /* cutscene in progress */
    equal_field(0xc465, 1);  /* fight in progress */
    equal_field(0xc46a, 1);  /* missile stun timer */
    equal_field(0xced5, 1);  /* noise sound request */
    equal_field(gamma_flag, 1);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 1, 2);    /* screen Y and X */
        equal_field(slot + 3, 1);    /* sprite */
        equal_field(slot + 0xc, 1);  /* health */
        equal_field(slot + 0x1d, 1); /* spawn number */
    }
}

static void check_gamma_route(void) {
    static const unsigned hit_frames[] = {
        4747, 4795, 4825, 4849, 4873, 4933, 4953, 4975, 5013, 5035
    };
    static const unsigned ammo_after_hit[] = {
        0x17, 0x16, 0x15, 0x14, 0x13, 0x12, 0x11, 0x10, 9, 8
    };
    compare_ruins_state();
    if (frame >= 4577 && frame <= 5124) compare_encounter();
    if (frame >= 4577 && frame <= 5035) {
        expect_field(0xc61d, 1, gamma_spawn);
        unsigned hits = 0;
        while (hits < 10 && frame >= hit_frames[hits]) hits++;
        expect_field(0xc60c, 1, 10 - hits);
        if (hits && frame == hit_frames[hits - 1]) {
            expect_field(0xd04d, 1, 8);  /* missiles selected */
            expect_field(0xd053, 2, ammo_after_hit[hits - 1]);
        }
        expect_field(0xd051, 2, 0x13);
    }
    expect_field(0xd09a, 1, frame < 5035 ? 0x32 : 0x31);
    switch (frame) {
    case 4602:
        expect_position(3881, 3476);
        expect_field(0xc463, 1, 1);
        expect_field(0xc603, 1, 0xa3);  /* Alpha form */
        expect_field(0xcedd, 1, 0x0c);
        break;
    case 4604: expect_field(0xc603, 1, 0xad); break;
    case 4612: expect_field(0xc603, 1, 0xa3); break;
    case 4725:
        expect_field(0xc463, 1, 0);
        expect_field(0xc41c, 1, 1);
        expect_field(0xc603, 1, 0xad);
        expect_field(gamma_flag, 1, 4);  /* evolution completed */
        break;
    case 4781:
        expect_field(0xc623, 1, 0xae);  /* lightning */
        expect_field(0xced6, 1, 0x14);
        break;
    case 5035:
        expect_field(gamma_flag, 1, 2);
        expect_field(0xced6, 1, 0x0d);
        break;
    case 10501: expect_field(0xff9b, 1, 9); break;
    case 10502: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_empty_arena(void) {
    compare_ruins_state();
    expect_field(0xd09a, 1, 0x31);
    expect_field(gamma_saved, 1, 2);
    if (frame < 4577) return;
    expect_field(0xd058, 1, 0x0b);
    expect_field(gamma_flag, 1, 2);
    expect_field(0xc465, 1, 0);
    compare_encounter();
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        if (get(&world, slot, 1) != 0xff && get(&world, slot + 0x1d, 1) == gamma_spawn)
            fail("Gamma respawned on reload");
    }
    if (frame == 4617) expect_position(3905, 3479);
}

void verify_first_gamma(const char *supplies, const char *route, const char *resume,
                        const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x32, 8, 0x13);
    expect_field(gamma_saved, 1, 0xff);
    play_recording(supplies, check_supplies);
    if (frame != 6028) fail("Incomplete ammunition run");
    check_pillar(0x32, 0x18, 0x13);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x32, 0x18, 0x13);
    expect_field(gamma_saved, 1, 0xff);
    play_recording(route, check_gamma_route);
    if (frame != 10556) fail("Incomplete first Gamma route");
    check_pillar(0x31, 8, 7);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x31, 8, 7);
    expect_field(gamma_saved, 1, 2);
    play_recording(resume, check_empty_arena);
    if (frame != 4737) fail("Incomplete return to the Gamma arena");
    expect_position(3905, 3532);
    puts("First Gamma: 6028 supply frames and 10556 hunt and save frames match, including evolution, lightning and ten missile hits.");
    puts("All 8192 World save bytes match. File 1 restores 31 Metroids, 7 energy and 8 of 60 missiles.");
    puts("All 4737 frames after cold boot match, including the return to the defeated Gamma's chamber.");
}
