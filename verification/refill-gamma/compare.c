#include "compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"

/* Bank $0C, spawn $40 is stored in file 1 at offset $10C0. */
enum { gamma_spawn=0x40, gamma_flag=0xc540, gamma_saved=0xc9c0 };
enum { defeat_frame=9227, route_frames=16298, resume_frames=5466 };
static unsigned gamma_health;

static void check_progress(unsigned remaining) {
    expect_field(0xd09a,1,remaining);
    expect_field(0xd089,1,remaining==0x19 ? 0x27 : 0x26);
    expect_field(0xd045,1,0x69);
    expect_field(0xd050,1,2);
    expect_field(0xd055,1,4);
    expect_field(0xd081,2,0x70);
    expect_field(0xc983,1,2);
    expect_field(0xc984,1,2);
    expect_field(0xc986,1,2);
    expect_field(0xc98f,1,2);
}

static void check_gamma(void) {
    if (get(&world,0xd058,1)!=0x0c) return;
    for (unsigned slot=0xc600; slot<0xc800; slot+=0x20) {
        if (get(&world,slot,1)==0xff || get(&world,slot+0x1d,1)!=gamma_spawn) continue;
        equal_field(slot,1);
        equal_field(slot+1,2);
        equal_field(slot+3,1);
        equal_field(slot+0x0c,1);
        equal_field(0xc463,1);
        equal_field(0xc465,1);
        equal_field(gamma_flag,1);
        unsigned health=get(&world,slot+0x0c,1);
        if (health!=gamma_health) {
            if (!gamma_health || health!=gamma_health-1) fail("Unexpected refill shaft Gamma health change");
            expect_field(0xd04d,1,8);
            gamma_health=health;
        }
    }
}

static void check_route(void) {
    compare_ruins_state();
    check_progress(frame<defeat_frame ? 0x19 : 0x18);
    if (frame>=5296 && frame<=defeat_frame) check_gamma();
    if (frame>=13806) expect_field(gamma_saved,1,2);
    switch(frame) {
    case 5298:
        expect_field(0xc463,1,1);
        expect_field(0xc603,1,0xa3);
        expect_field(0xcedd,1,0x0c);
        break;
    case 5424:
        expect_field(0xc463,1,0);
        expect_field(0xc603,1,0xad);
        expect_field(gamma_flag,1,4);
        break;
    case 5438: expect_field(0xc60c,1,9); break;
    case 6534: expect_field(0xd051,2,2); break;
    case 6535:
        expect_position(2275,2404);
        expect_field(0xd051,2,0x299);
        expect_field(0xd053,2,0x24);
        break;
    case defeat_frame:
        expect_field(0xc60c,1,0);
        expect_field(gamma_flag,1,2);
        expect_field(0xd051,2,0x203);
        expect_field(0xd053,2,1);
        break;
    case 12376: expect_position(2420,340); break;
    case 16238:
        expect_position(3756,3228);
        expect_field(0xd07d,1,0xff);
        expect_field(0xff9b,1,9);
        break;
    case 16239: expect_field(0xcec1,1,0x1c); break;
    }
}

static void check_pillar(void) {
    check_progress(0x18);
    expect_position(3756,3228);
    expect_field(0xd058,1,0x0b);
    expect_field(0xd0a3,1,0);
    expect_field(0xd04d,1,4);
    expect_field(0xd051,2,0x199);
    expect_field(0xd053,2,1);
    expect_field(gamma_saved,1,2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x18);
    expect_field(gamma_saved,1,2);
    expect_field(0xc465,1,0);
    if (get(&world,0xd058,1)!=0x0c) return;
    for (unsigned slot=0xc600; slot<0xc800; slot+=0x20) {
        equal_field(slot,1);
        if (get(&world,slot,1)==0xff) continue;
        equal_field(slot+0x1d,1);
        if (get(&world,slot+0x1d,1)==gamma_spawn) fail("Defeated refill shaft Gamma respawned");
    }
}

void verify_refill_gamma(const char *route, const char *resume,
                         const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_progress(0x19);
    expect_position(3756,3228);
    expect_field(0xd051,2,0x10);
    expect_field(0xd053,2,0x27);
    expect_field(gamma_saved,1,0xff);
    gamma_health=10;
    play_recording(route,check_route);
    if (frame!=route_frames || gamma_health) fail("Incomplete refill shaft Gamma route");
    check_pillar();
    printf("Refill shaft Gamma: all %u hunt frames match through the evolution, energy refill, ten hits and pillar save.\n",frame);
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume,check_resume);
    if (frame!=resume_frames) fail("Incomplete refill shaft Gamma reload");
    expect_position(2148,2180);
    expect_field(0xd058,1,0x0c);
    expect_field(gamma_flag,1,2);
    expect_field(0xd051,2,0x195);
    expect_field(0xd053,2,1);
    puts("All 8192 World save bytes match. File 1 restores 18 Metroids and the refill shaft Gamma defeat.");
    printf("All %u cold-boot frames match through the empty Gamma shaft.\n",frame);
}
