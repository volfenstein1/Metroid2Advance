#include "compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"

enum { gamma_spawn=0x44, gamma_flag=0xc544, gamma_saved=0xc984 };
enum { defeat_frame=5762, route_frames=10796, resume_frames=4590 };
static unsigned gamma_health;

static void check_progress(unsigned remaining) {
    expect_field(0xd09a, 1, remaining);
    expect_field(0xd089, 1, remaining == 0x20 ? 0x28 : 0x27);
    expect_field(0xd045, 1, 0x69);
    expect_field(0xd050, 1, 2);
    expect_field(0xd055, 1, 4);
    expect_field(0xd081, 2, 0x70);
    expect_field(0xc983, 1, 2);
    expect_field(0xc986, 1, 2);
    expect_field(0xc98f, 1, 2);
}

static void check_route(void) {
    compare_ruins_state();
    check_progress(frame < defeat_frame ? 0x20 : 0x19);
    if (frame >= 4410 && frame <= defeat_frame) {
        expect_field(0xc61d, 1, gamma_spawn);
        equal_field(0xc600, 1);
        equal_field(0xc601, 2);
        equal_field(0xc603, 1);
        equal_field(0xc60c, 1);
        equal_field(0xc463, 1);
        equal_field(0xc465, 1);
        equal_field(gamma_flag, 1);
        unsigned health=get(&world, 0xc60c, 1);
        if (health != gamma_health) {
            if (!gamma_health || health != gamma_health-1) fail("Unexpected webbed Gamma health change");
            expect_field(0xd04d, 1, 8);
            gamma_health=health;
        }
    }
    switch(frame) {
    case 4410: expect_position(2831,980); expect_field(0xc60c,1,10); break;
    case 4430:
        expect_field(0xc463,1,1);
        expect_field(0xc603,1,0xa3);
        expect_field(0xcedd,1,0x0c);
        break;
    case 4556:
        expect_field(0xc463,1,0);
        expect_field(0xc603,1,0xad);
        expect_field(gamma_flag,1,4);
        break;
    case 4596:
        expect_field(gamma_flag,1,5);
        expect_field(0xced6,1,0x14);
        break;
    case defeat_frame:
        expect_field(gamma_flag,1,2);
        expect_field(0xd051,2,0x10);
        expect_field(0xd053,2,0x27);
        break;
    case 6741: expect_position(2688,945); break;
    case 6869: expect_position(2699,924); break;
    case 7010: expect_position(2699,884); break;
    case 7540: expect_position(2598,788); break;
    case 10736:
        expect_position(3756,3228);
        expect_field(0xd07d,1,0xff);
        expect_field(0xff9b,1,9);
        break;
    case 10737: expect_field(0xcec1,1,0x1c); break;
    }
}

static void check_pillar(void) {
    check_progress(0x19);
    expect_position(3756,3228);
    expect_field(0xd058,1,0x0b);
    expect_field(0xd0a3,1,0);
    expect_field(0xd04d,1,4);
    expect_field(0xd051,2,0x10);
    expect_field(0xd053,2,0x27);
    expect_field(gamma_saved,1,2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x19);
    expect_field(gamma_saved,1,2);
    expect_field(0xc465,1,0);
    if (get(&world,0xd058,1) != 0x0b) return;
    for (unsigned slot=0xc600; slot<0xc800; slot+=0x20) {
        equal_field(slot,1);
        if (get(&world,slot,1)==0xff) continue;
        equal_field(slot+0x1d,1);
        if (get(&world,slot+0x1d,1)==gamma_spawn) fail("Defeated webbed Gamma respawned");
    }
}

void verify_webbed_gamma(const char *route, const char *resume, const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_progress(0x20);
    expect_position(3756,3228);
    expect_field(gamma_saved,1,0xff);
    gamma_health=10;
    play_recording(route,check_route);
    if (frame!=route_frames || gamma_health) fail("Incomplete webbed Gamma route");
    check_pillar();
    printf("Webbed Gamma: all %u hunt frames match through the roof tunnel, ten hits, bomb jumps and pillar save.\n",frame);
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume,check_resume);
    if (frame!=resume_frames) fail("Incomplete webbed Gamma reload");
    expect_field(gamma_flag,1,2);
    expect_position(2858,980);
    expect_field(0xd058,1,0x0b);
    expect_field(0xd051,2,6);
    expect_field(0xd053,2,0x27);
    puts("All 8192 World save bytes match. File 1 restores 19 Metroids and the webbed Gamma defeat.");
    printf("All %u cold-boot frames match through the empty webbed Gamma approach.\n",frame);
}
