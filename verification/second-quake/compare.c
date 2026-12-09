#include "compare.h"
#include <stdlib.h>
#include <string.h>
#include "../first-ruins/compare.h"
#include "../replay.h"

static void compare_quake_state(void) {
    compare_ruins_state();
    static const unsigned bytes[] = {
        0xc465, 0xc550, 0xc551, 0xc552, 0xc990, 0xc991, 0xc992,
        0xd083, 0xd091, 0xcede, 0xcedf, 0xff42
    };
    for (unsigned i = 0; i < sizeof(bytes)/sizeof(*bytes); i++) equal_field(bytes[i], 1);
    equal_field(0xc600, 1);
    if (get(&world, 0xc600, 1) == 0) {
        equal_field(0xc61d, 1);
        equal_field(0xc60c, 1);
    }
}

/* Each nest uses slot zero. Follow its spawn number so a different enemy
   occupying the slot cannot satisfy a missile-hit checkpoint. */
static void check_fights(void) {
    static const struct {
        unsigned spawn, hud, missiles;
        unsigned frames[6];
    } fights[] = {
        {0x50, 0x36, 0x16, {8800, 9037, 9057, 9085, 9109, 9133}},
        {0x52, 0x35, 0x11, {11169, 11277, 11301, 11319, 11335, 11363}},
        {0x51, 0x34, 0x06, {12779, 12851, 12885, 12905, 12921, 12941}}
    };
    for (unsigned i = 0; i < 3; i++) {
        for (unsigned hit = 0; hit <= 5; hit++) {
            if (frame != fights[i].frames[hit]) continue;
            expect_field(0xc61d, 1, fights[i].spawn);
            expect_field(0xc60c, 1, 5-hit);
            if (hit == 5) {
                expect_field(0xc500 + fights[i].spawn, 1, 2);
                expect_field(0xd09a, 1, fights[i].hud);
                expect_field(0xd053, 2, fights[i].missiles);
            }
        }
    }
}

static void check_route(void) {
    compare_quake_state();
    check_fights();
    switch (frame) {
    case 5222: expect_field(0xd051, 2, 0x199); break;
    case 6161: expect_field(0xd053, 2, 0x16); break;
    case 7151: expect_field(0xd053, 2, 0x21); break;
    case 12941: expect_field(0xd091, 1, 3); break;
    case 13589:
        expect_field(0xd091, 1, 0);
        expect_field(0xd083, 1, 0xfe);
        expect_field(0xcedf, 1, 0x0e);
        break;
    case 13590: expect_field(0xcedd, 1, 0x0e); break;
    case 14114: expect_field(0xd083, 1, 1); break;
    case 14115: expect_field(0xd083, 1, 0); break;
    case 21025:
        /* Within one pixel of the column touched on the pre-quake ruins trip. */
        expect_position(2754, 468);
        expect_field(0xd058, 1, 0x0a);
        expect_field(0xd80d, 2, 0x5594);
        expect_field(0xd062, 1, 0);
        break;
    case 21567:
        expect_position(634, 494);
        expect_field(0xd80d, 2, 0x5594);
        break;
    case 21672:
        expect_position(634, 596);
        expect_field(0xd058, 1, 0x0a);
        expect_field(0xd062, 1, 0);
        break;
    case 28758:
        expect_position(1142, 172);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    }
}

static void saved_progress(void) {
    expect_field(0xd089, 1, 0x42);
    expect_field(0xd09a, 1, 0x34);
    for (unsigned flag = 0xc990; flag <= 0xc992; flag++) expect_field(flag, 1, 2);
    expect_field(0xd045, 1, 0x21);
    expect_field(0xd055, 1, 1);
    expect_field(0xd050, 1, 1);
    expect_field(0xd081, 2, 0x50);
}

static void check_pillar(void) {
    saved_progress();
    expect_position(1142, 172);
    expect_field(0xd058, 1, 0x0f);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd051, 2, 0x40);
    expect_field(0xd053, 2, 0x11);
}

static void check_resume(void) {
    compare_quake_state();
    if (frame == 3063 || frame == 3213) {
        expect_position(2755, frame == 3063 ? 189 : 228);
        expect_field(0xd058, 1, 0x0a);
        expect_field(0xd80d, 2, 0x5594);
        expect_field(0xd062, 1, 0);
        expect_field(0xd051, 2, 0x45);
        saved_progress();
    }
}

static void check_continue_input(unsigned keys) {
    both(keys);
    frame++;
    compare_playfield_and_state();
}

struct death_snapshot {
    unsigned frame;
    void *state[2], *battery[2];
    size_t size[2];
};

static void save_death_snapshot(struct death_snapshot *snapshot) {
    struct game *games[] = {&world, &port};
    snapshot->frame = frame;
    for (unsigned i = 0; i < 2; i++) {
        struct mCore *core = games[i]->core;
        snapshot->state[i] = malloc(core->stateSize(core));
        snapshot->size[i] = core->savedataClone(core, &snapshot->battery[i]);
        if (!snapshot->state[i] || !snapshot->battery[i] ||
            !core->saveState(core, snapshot->state[i]))
            fail("Could not preserve the death branch");
    }
}

static void restore_death_snapshot(struct death_snapshot *snapshot) {
    struct game *games[] = {&world, &port};
    for (unsigned i = 0; i < 2; i++) {
        struct mCore *core = games[i]->core;
        struct VFile *save = VFileMemChunk(snapshot->battery[i], snapshot->size[i]);
        if (!save || !core->loadSave(core, save) || !core->loadState(core, snapshot->state[i]))
            fail("Could not restore the death branch");
        free(snapshot->state[i]);
        free(snapshot->battery[i]);
    }
    frame = snapshot->frame;
}

static void check_file_reload(void) {
    expect_field(0xff9b, 1, 1);
    check_continue_input(8);
    for (unsigned i = 0; i < 201; i++) check_continue_input(0);
    expect_field(0xff9b, 1, 4);
    expect_position(1667, 636);
    expect_field(0xd09a, 1, 0x37);
    expect_field(0xd045, 1, 0x21);
    expect_field(0xd051, 2, 0x110);
    expect_field(0xd053, 2, 0x11);
}

/* Both early Start and the ordinary countdown lead back to a playable save. */
static void check_death_branch(const char *route) {
    struct death_snapshot before = {0}, game_over = {0};
    save_death_snapshot(&before);
    play_recording(route, compare_ruins_state);
    if (frame != 4390) fail("Incomplete death branch");
    expect_field(0xff9b, 1, 7);
    save_death_snapshot(&game_over);

    check_continue_input(0);
    for (unsigned i = 0; i < 8; i++) check_continue_input(8);
    while (frame < 4406) check_continue_input(0);
    check_file_reload();
    restore_death_snapshot(&game_over);

    check_continue_input(0);
    check_continue_input(8);
    for (unsigned i = 0; i < 421; i++) check_continue_input(0);
    check_file_reload();
    restore_death_snapshot(&before);
    puts("Game Over, early Start, countdown reboot and both file reloads match frame by frame.");
}

void verify_second_quake(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    if (frame != 133) fail("Expected the replayed second Alpha save");
    expect_position(1702, 676);
    expect_field(0xd09a, 1, 0x37);
    char death_route[1024];
    const char *slash = strrchr(route, '/');
    size_t directory = slash ? (size_t)(slash + 1 - route) : 0;
    if (directory + sizeof("death.txt") > sizeof(death_route)) fail("Death route path too long");
    memcpy(death_route, route, directory);
    strcpy(death_route + directory, "death.txt");
    check_death_branch(death_route);
    play_recording(route, check_route);
    if (frame != 28813) fail("Incomplete second quake route");
    check_pillar();
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume, check_resume);
    if (frame != 4116) fail("Incomplete second quake cold-boot route");
    expect_position(634, 596);
    expect_field(0xd058, 1, 0x0a);
    expect_field(0xd80d, 2, 0x5594);
    expect_field(0xd062, 1, 0);
    saved_progress();
    puts("Second quake: 28680 additional frames match through three five-hit fights, the quake, the drained shaft and the pillar save.");
    puts("All 8192 World save bytes match. File 1 restores 34 Metroids, all three defeats, 40 energy and 11 of 50 missiles.");
    printf("All %u frames after cold boot match through the formerly submerged column and the far side of the shaft.\n", frame);
}
