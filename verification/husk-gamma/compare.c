#include "compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"

/* Bank $0B, spawn $41: file 1 persistent flag at offset $1081. */
enum { gamma_spawn=0x41, gamma_flag=0xc541, gamma_saved=0xc981 };
enum { route_frames=39740, resume_frames=16151 };
static unsigned gamma_health, seen_gamma, evolving;
static const unsigned hit_frames[]={22477,22501,22573,22631,22651,23038,23097,23117,23135,23159};

static void check_progress(unsigned remaining) {
    expect_field(0xd09a,1,remaining);
    expect_field(0xd089,1,remaining==0x18 ? 0x26 : 0x25);
    expect_field(0xd045,1,0x69);
    expect_field(0xd050,1,2);
    expect_field(0xd055,1,4);
    expect_field(0xd081,2,0x70);
    expect_field(0xc983,1,2);
    expect_field(0xc984,1,2);
    expect_field(0xc986,1,2);
    expect_field(0xc98f,1,2);
    expect_field(0xc9c0,1,2);
}

static void check_gamma(void) {
    if (get(&world,0xd058,1)!=0x0b) return;
    for (unsigned slot=0xc600; slot<0xc800; slot+=0x20) {
        if (get(&world,slot,1)==0xff || get(&world,slot+0x1d,1)!=gamma_spawn) continue;
        equal_field(slot,1);
        equal_field(slot+1,2);
        equal_field(slot+3,1);
        equal_field(slot+0x0c,1);
        equal_field(0xc463,1);
        equal_field(0xc465,1);
        equal_field(gamma_flag,1);
        if (!seen_gamma++) {
            if (frame!=21240) fail("Unexpected husk Gamma appearance timing");
            expect_field(slot+3,1,0xa3);
        }
        if (!evolving && get(&world,0xc463,1)) {
            if (frame!=21261) fail("Unexpected husk Gamma evolution timing");
            evolving=1;
        }
        unsigned health=get(&world,slot+0x0c,1);
        if (health!=gamma_health) {
            if (!gamma_health || health!=gamma_health-1) fail("Unexpected husk Gamma health change");
            expect_field(0xd04d,1,8);
            if (frame!=hit_frames[9-health]) fail("Unexpected husk Gamma hit timing");
            gamma_health=health;
        }
    }
}

static void check_route(void) {
    compare_ruins_state();
    equal_field(gamma_saved,1);
    equal_field(0xd083,1);
    equal_field(0xd091,1);
    equal_field(0xcede,2);
    check_gamma();
    check_progress(gamma_health ? 0x18 : 0x17);
    expect_field(0xd083,1,0);
    expect_field(0xd091,1,0); /* The next quake threshold is real count $24, HUD 16. */
    if (frame>=24842) expect_field(gamma_saved,1,2);
    switch (frame) {
    case 6699: expect_field(0xd053,2,0x70); break;
    case 14752:
        expect_position(2173,2170);
        expect_field(0xd051,2,0x283);
        expect_field(0xd053,2,0x63);
        break;
    case 22259: expect_position(3530,572); break;
    case 23159:
        expect_field(gamma_flag,1,2);
        expect_field(0xd051,2,0x149);
        expect_field(0xd053,2,0x34);
        break;
    }
    if (frame==39680) {
        expect_position(3756,3228);
        expect_field(0xff9b,1,9);
        expect_field(0xd07d,1,0xff);
    }
}

static void check_pillar(void) {
    check_progress(0x17);
    expect_position(3756,3228);
    expect_field(0xd058,1,0x0b);
    expect_field(0xd0a3,1,0);
    expect_field(0xd04d,1,4);
    expect_field(0xd051,2,0x133);
    expect_field(0xd053,2,0x30);
    expect_field(gamma_saved,1,2);
}

static void check_resume(void) {
    compare_ruins_state();
    check_progress(0x17);
    expect_field(gamma_saved,1,2);
    expect_field(0xc465,1,0);
    if (get(&world,0xd058,1)!=0x0b) return;
    for (unsigned slot=0xc600; slot<0xc800; slot+=0x20) {
        equal_field(slot,1);
        if (get(&world,slot,1)==0xff) continue;
        equal_field(slot+0x1d,1);
        if (get(&world,slot+0x1d,1)==gamma_spawn) fail("Defeated husk Gamma respawned");
    }
}

void verify_husk_gamma(const char *route, const char *resume,
                       const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_progress(0x18);
    expect_position(3756,3228);
    expect_field(0xd051,2,0x199);
    expect_field(0xd053,2,1);
    expect_field(gamma_saved,1,0xff);
    gamma_health=10; seen_gamma=evolving=0;
    play_recording(route,check_route);
    if (frame!=route_frames || gamma_health || !seen_gamma || !evolving) fail("Incomplete husk Gamma route");
    check_pillar();
    printf("Husk Gamma: all %u hunt frames match through the evolution, ten hits and pillar save.\n",frame);
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar();
    play_recording(resume,check_resume);
    if (frame!=resume_frames) fail("Incomplete husk Gamma reload");
    expect_position(3637,660);
    expect_field(0xd058,1,0x0b);
    expect_field(gamma_flag,1,2);
    expect_field(0xd051,2,0x191);
    expect_field(0xd053,2,0x23);
    puts("All 8192 World save bytes match. File 1 restores 17 Metroids and the husk Gamma defeat.");
    printf("All %u cold-boot frames match through the empty Gamma chamber.\n",frame);
}
