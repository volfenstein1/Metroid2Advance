#include "compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"

enum { gamma_spawn=0x41, gamma_flag=0xc541, gamma_saved=0xc9c1 };
enum { acquired_tank=20075, acquired_missiles=20844, defeated=25989, hunt_frames=74348 };
static unsigned gamma_health, seen_gamma;
static const unsigned hit_frames[]={24927,25353,25393,25439,25495,25513,25669,25807,25835,defeated};

static void check_progress(unsigned remaining) {
    expect_field(0xd09a,1,remaining);
    expect_field(0xd089,1,remaining==0x17 ? 0x25 : 0x24);
    expect_field(0xd045,1,0x69);
    expect_field(0xd055,1,4);
    static const unsigned previous[]={0xc981,0xc983,0xc984,0xc986,0xc98f,0xc9c0};
    for (unsigned i=0; i<sizeof(previous)/sizeof(*previous); i++) expect_field(previous[i],1,2);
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
        if (!seen_gamma++) {
            if (frame!=24780) fail("Unexpected exterior Gamma appearance");
            expect_field(slot+3,1,0xa3);
            expect_field(0xc463,1,0); /* This enemy is already a Gamma. */
        }
        unsigned health=get(&world,slot+0x0c,1);
        if (health!=gamma_health) {
            if (!gamma_health || health!=gamma_health-1) fail("Unexpected exterior Gamma health change");
            expect_field(0xd04d,1,8);
            if (frame!=hit_frames[9-health]) fail("Unexpected exterior Gamma hit timing");
            gamma_health=health;
        }
    }
}

static void check_hunt(void) {
    compare_ruins_state();
    equal_field(0xd083,1);
    equal_field(0xd091,1);
    equal_field(0xcede,2);
    equal_field(0xff42,1);
    equal_field(0xca64,1);
    equal_field(0xc922,1);
    equal_field(gamma_saved,1);
    check_gamma();
    check_progress(frame<defeated ? 0x17 : 0x16);
    expect_field(0xd050,1,frame<acquired_tank ? 2 : 3);
    expect_field(0xd081,2,frame<acquired_missiles ? 0x70 : 0x80);
    expect_field(0xca64,1,frame<20775 ? 0xff : 2);
    expect_field(0xc922,1,frame<21072 ? 0xff : 2);
    expect_field(gamma_saved,1,frame<28444 ? 0xff : 2);
    unsigned timer=frame<defeated || frame>=26645 ? 0 : frame<26133 ? 3 : frame<26389 ? 2 : 1;
    expect_field(0xd091,1,timer);
    unsigned shake=frame<26645 || frame>=27153 ? 0 : (27154-frame)/2;
    expect_field(0xd083,1,shake);
    switch (frame) {
    case acquired_tank:
        expect_position(1340,1618);
        expect_field(0xd051,2,0x399);
        break;
    case acquired_missiles:
        expect_position(3380,2196);
        expect_field(0xd053,2,0x80);
        break;
    case defeated:
        expect_field(gamma_flag,1,2);
        expect_field(0xd051,2,0x279);
        expect_field(0xd053,2,0x56);
        break;
    case 74288:
        expect_position(3754,3228);
        expect_field(0xff9b,1,9);
        expect_field(0xd07d,1,0xff);
        break;
    }
}

static void check_pillar(bool after) {
    check_progress(after ? 0x16 : 0x17);
    expect_position(after ? 3754 : 3756,3228);
    expect_field(0xd058,1,0x0b);
    expect_field(0xd0a3,1,0);
    expect_field(0xd04d,1,4);
    expect_field(0xd050,1,after ? 3 : 2);
    expect_field(0xd081,2,after ? 0x80 : 0x70);
    expect_field(0xd051,2,after ? 0x204 : 0x133);
    expect_field(0xd053,2,after ? 0x80 : 0x30);
    expect_field(gamma_saved,1,after ? 2 : 0xff);
    expect_field(0xca64,1,after ? 2 : 0xff);
    expect_field(0xc922,1,after ? 2 : 0xff);
}

enum { approach_frames=22465, crossing_frames=960 };
static void check_before(void) {
    compare_ruins_state();
    check_progress(0x17);
    expect_field(gamma_saved,1,0xff);
}
static void check_after(void) {
    compare_ruins_state();
    check_progress(0x16);
    expect_field(gamma_saved,1,2);
    expect_field(0xd050,1,3);
    expect_field(0xd081,2,0x80);
    expect_field(0xca64,1,2);
    expect_field(0xc922,1,2);
}
static void check_passage_sample(bool after) {
    if (frame!=approach_frames) fail("Incomplete approach to the fourth quake passage");
    expect_position(after ? 214 : 726,2324);
    expect_field(0xd058,1,0x0a);
    expect_field(0xd80d,2,0x5480);
    expect_field(0xd062,1,after ? 0 : 0x40);
    expect_field(0xd051,2,after ? 0x138 : 0x48);
    expect_field(0xd053,2,after ? 0x80 : 0x30);
}
static void check_crossing(void) {
    check_after();
    expect_field(0xd058,1,0x0a);
    expect_field(0xd062,1,0);
    expect_field(0xd051,2,0x138);
}

void verify_fourth_quake(const char *before, const char *route,
                         const char *crossing,
                         const char *world_rom, const char *port_rom) {
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar(false);
    play_recording(before,check_before);
    check_passage_sample(false);
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    gamma_health=10; seen_gamma=0;
    play_recording(route,check_hunt);
    if (frame!=hunt_frames || gamma_health || !seen_gamma) fail("Incomplete fourth quake hunt");
    check_pillar(true);
    printf("Fourth quake: all %u hunt frames match, including both expansions, ten missile hits and the quake.\n",frame);
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar(true);
    play_recording(before,check_after);
    check_passage_sample(true);
    play_recording(crossing,check_crossing);
    if (frame!=approach_frames+crossing_frames) fail("Incomplete fourth quake crossing");
    expect_position(404,2724);
    puts("Both 22465-frame approaches match: the old shaft causes acid damage, and the fourth quake opens the dry western shaft.");
    puts("All 960 crossing frames match through the lower cavern without acid contact.");
    cold_boot_saved_pair(world_rom,port_rom);
    frame=0;
    compare_playfield_and_state();
    check_pillar(true);
    puts("All 8192 World save bytes match. File 1 restores 16 Metroids, three Energy Tanks and 80 missiles.");
}
