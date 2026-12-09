#include "compare.h"
#include "../first-ruins/compare.h"
#include "../replay.h"

/* Bank $0B stores spawn $4F in $C98F and the western Gamma in $C986. */
enum { gamma_spawn = 0x4f, gamma_flag = 0xc54f, gamma_saved = 0xc98f, west_saved = 0xc986 };
enum { defeat_frame = 8370, route_frames = 10242, resume_frames = 1111 };
static unsigned gamma_health;

static void check_progress(unsigned remaining) {
    expect_field(0xd09a, 1, remaining);
    expect_field(0xd089, 1, remaining == 0x22 ? 0x30 : 0x29);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd050, 1, 2);
    expect_field(0xd055, 1, 4);
    expect_field(0xd081, 2, 0x70);
    expect_field(west_saved, 1, 2);
}

static void check_gamma(void) {
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xc61d, 1, gamma_spawn);
    equal_field(0xc601, 2);
    equal_field(0xc603, 1);
    equal_field(0xc60c, 1);
    equal_field(0xc463, 1);
    equal_field(0xc465, 1);
    equal_field(gamma_flag, 1);
    unsigned health = get(&world, 0xc60c, 1);
    if (health == gamma_health) return;
    if (!gamma_health || health != gamma_health - 1) fail("Unexpected eastern Gamma health change");
    expect_field(0xd04d, 1, 8);
    gamma_health = health;
}

static void check_route(void) {
    compare_ruins_state();
    check_progress(frame < defeat_frame ? 0x22 : 0x21);
    if (frame >= 7922 && frame <= defeat_frame) check_gamma();
    if (frame >= 8710) expect_field(gamma_saved, 1, 2);
    switch (frame) {
    case 593:
        expect_position(1532, 643);
        expect_field(0xd058, 1, 0x0c);
        break;
    case 3336:
        expect_position(1575, 2692);
        expect_field(0xd058, 1, 9);
        expect_field(0xd053, 2, 0x70);  /* Missile refill below the ruins */
        break;
    case 6699:
        expect_field(0xd08e, 2, 0x14d);  /* Hunting grounds middle exit */
        break;
    case 7838:
        expect_position(1010, 3460);
        expect_field(0xd08e, 2, 0x0bc);  /* East exit from the hunting shaft */
        break;
    case 7922:
        expect_field(0xc463, 1, 1);
        expect_field(0xc603, 1, 0xa3);
        expect_field(0xcedd, 1, 0x0c);
        break;
    case 8046:
        expect_field(0xc463, 1, 0);
        expect_field(0xc603, 1, 0xad);
        expect_field(gamma_flag, 1, 4);
        expect_field(0xd053, 2, 0x70);
        break;
    case 8150:
        expect_field(gamma_flag, 1, 5);
        expect_field(0xced6, 1, 0x14);  /* Lightning sound request */
        break;
    case defeat_frame:
        expect_field(gamma_flag, 1, 2);
        expect_field(0xd053, 2, 0x60);
        expect_field(0xd051, 2, 0x122);
        break;
    case 8687:
        expect_field(0xd08e, 2, 0x091);  /* Return exit to the hunting shaft */
        break;
    case 10182:
        expect_position(3756, 3228);
        expect_field(0xd07d, 1, 0xff);
        expect_field(0xff9b, 1, 9);
        break;
    case 10183:
        expect_field(0xcec1, 1, 0x1c);  /* Save sound request */
        break;
    }
}

static void check_pillar(void) {
    check_progress(0x21);
    expect_position(3756, 3228);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd0a3, 1, 0);
    expect_field(0xd04d, 1, 4);
    expect_field(0xd051, 2, 0x122);
    expect_field(0xd053, 2, 0x60);
    expect_field(gamma_flag, 1, 2);
    expect_field(gamma_saved, 1, 2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x21);
    expect_field(gamma_saved, 1, 2);
    expect_field(0xc465, 1, 0);
    expect_field(0xd053, 2, 0x60);
    if (get(&world, 0xd058, 1) != 0x0b) return;
    for (unsigned slot = 0xc600; slot < 0xc800; slot += 0x20) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        equal_field(slot + 0x1d, 1);
        if (get(&world, slot + 0x1d, 1) == gamma_spawn) fail("Defeated eastern Gamma respawned");
    }
}

void verify_eastern_gamma(const char *route, const char *resume,
                          const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_progress(0x22);
    expect_position(3756, 3228);
    expect_field(0xd058, 1, 0x0b);
    expect_field(0xd051, 2, 0x198);
    expect_field(0xd053, 2, 2);
    expect_field(gamma_saved, 1, 0xff);
    gamma_health = 10;

    play_recording(route, check_route);
    if (frame != route_frames || gamma_health) fail("Incomplete eastern Gamma route");
    check_pillar();
    printf("Eastern Gamma: all %u hunt frames match through the refill, fight and hunting grounds save.\n", frame);

    cold_boot_saved_pair(world_rom, port_rom);
    frame = 0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume, check_resume);
    if (frame != resume_frames) fail("Incomplete eastern Gamma reload");
    expect_position(2959, 2708);
    expect_field(0xd058, 1, 0x0b);
    expect_field(gamma_flag, 1, 2);
    expect_field(0xd051, 2, 0x118);
    puts("All 8192 World save bytes match. File 1 restores 21 Metroids and both hunting grounds Gamma defeats.");
    printf("All %u cold-boot frames match through the empty eastern chamber.\n", frame);
}
