#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* These spawn numbers belong to map bank $0B. */
enum { first_alpha = 0x53, first_gamma = 0x54, second_gamma = 0x55, second_alpha = 0x56 };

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

static void check_saved_defeats(unsigned flags) {
    expect_field(0xc940 + first_alpha, 1, flags);
    expect_field(0xc940 + first_gamma, 1, 2);
    expect_field(0xc940 + second_gamma, 1, flags);
    expect_field(0xc940 + second_alpha, 1, flags);
}

static void check_supplies(void) {
    compare_ruins_state();
    expect_field(0xd09a, 1, 0x31);
    if (frame == 5973) expect_field(0xff9b, 1, 9);  /* Start accepted */
}

static void replay_supplies(const char *path, unsigned missiles_before, unsigned missiles_after) {
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x31, missiles_before, 7);
    check_saved_defeats(0xff);
    play_recording(path, check_supplies);
    if (frame != 6028) fail("Incomplete ammunition run for the second Gamma");
    check_pillar(0x31, missiles_after, 7);
}

static void check_fight(unsigned spawn, unsigned first_frame, const unsigned *hits, unsigned hit_count) {
    if (frame < first_frame || frame > hits[hit_count - 1]) return;
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xc61d, 1, spawn);
    equal_field(0xc600, 1);  /* enemy slot status */
    equal_field(0xc601, 2);  /* screen Y and X */
    equal_field(0xc603, 1);  /* sprite */
    equal_field(0xc41c, 1);  /* Metroid AI state */
    equal_field(0xc463, 1);  /* cutscene in progress */
    equal_field(0xc465, 1);  /* fight in progress */
    equal_field(0xc46a, 1);  /* Gamma stun timer */
    equal_field(0xc500 + spawn, 1);

    unsigned landed = 0;
    while (landed < hit_count && frame >= hits[landed]) landed++;
    expect_field(0xc60c, 1, hit_count - landed);
    if (landed && frame == hits[landed - 1]) expect_field(0xd04d, 1, 8);
    if (landed == hit_count) expect_field(0xc500 + spawn, 1, 2);
    expect_field(0xd051, 2, 5);
}

static void check_route(void) {
    static const unsigned first_hits[] = {3200, 3232, 3260, 3310, 3357};
    static const unsigned second_hits[] = {7887, 7915, 7945, 7967, 7987};
    static const unsigned gamma_hits[] = {
        16253, 16287, 16331, 16361, 16418, 16475, 16509, 16563, 16593, 16649
    };
    compare_ruins_state();
    check_fight(first_alpha, 3141, first_hits, 5);
    check_fight(second_alpha, 7777, second_hits, 5);
    check_fight(second_gamma, 15718, gamma_hits, 10);

    unsigned remaining = 0x31;
    if (frame >= 3357) remaining = 0x30;
    if (frame >= 7987) remaining = 0x29;
    if (frame >= 16649) remaining = 0x28;
    expect_field(0xd09a, 1, remaining);
    switch (frame) {
    case 3357: expect_field(0xd053, 2, 0x23); break;
    case 7987: expect_field(0xd053, 2, 0x18); break;
    case 16001:
        expect_position(1222, 3697);
        expect_field(0xc463, 1, 1);
        expect_field(0xc603, 1, 0xa3);  /* Alpha form */
        expect_field(0xcedd, 1, 0x0c);
        break;
    case 16005: expect_field(0xc603, 1, 0xad); break;
    case 16125:
        expect_field(0xc463, 1, 0);
        expect_field(0xc41c, 1, 1);
        expect_field(0xc603, 1, 0xad);
        expect_field(0xc555, 1, 4);
        break;
    case 16166:
        expect_field(0xc623, 1, 0xae);  /* lightning */
        expect_field(0xced6, 1, 0x14);
        break;
    case 16649:
        expect_field(0xd053, 2, 8);
        expect_field(0xced6, 1, 0x0d);
        break;
    case 17989: expect_field(0xd051, 2, 5); break;
    case 17990:
        expect_position(843, 3729);
        expect_field(0xd051, 2, 0x199);  /* energy restored by the refill */
        expect_field(0xc603, 1, 0x9b);
        break;
    case 31704: expect_field(0xff9b, 1, 9); break;
    case 31705: expect_field(0xcec1, 1, 0x1c); break;
    }
}

static void check_resume(void) {
    compare_ruins_state();
    expect_field(0xd09a, 1, 0x28);
    check_saved_defeats(2);
    if (frame < 3141) return;
    expect_field(0xd058, 1, 0x0b);
    for (unsigned spawn = first_alpha; spawn <= second_alpha; spawn++)
        expect_field(0xc500 + spawn, 1, 2);
    expect_field(0xc465, 1, 0);
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        unsigned spawn = get(&world, slot + 0x1d, 1);
        if (spawn >= first_alpha && spawn <= second_alpha) fail("Defeated Metroid respawned on reload");
    }
}

void verify_second_gamma(const char *supplies, const char *route, const char *resume,
                         const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    replay_supplies(supplies, 8, 0x18);
    cold_boot_saved_pair(world_rom, port_rom);
    replay_supplies(supplies, 0x18, 0x28);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x31, 0x28, 7);
    check_saved_defeats(0xff);
    play_recording(route, check_route);
    if (frame != 31759) fail("Incomplete second Gamma route");
    check_pillar(0x28, 8, 0x197);
    check_saved_defeats(2);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar(0x28, 8, 0x197);
    check_saved_defeats(2);
    play_recording(resume, check_resume);
    if (frame != 3298) fail("Incomplete return to the Alpha arena");
    expect_position(2478, 3476);
    puts("Second Gamma: two 6028-frame supply runs and 31759 hunt frames match, including both Alphas, the Gamma and the energy refill.");
    puts("All 8192 World save bytes match. File 1 restores 28 Metroids, 197 energy and 8 of 60 missiles.");
    puts("All 3298 frames after cold boot match, including the return to the empty Alpha chamber.");
}
