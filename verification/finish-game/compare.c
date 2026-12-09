#include "compare.h"
#include "../replay.h"
#include "../first-ruins/compare.h"
#include <stdlib.h>

static unsigned gamma_health=10, seen_gamma;
static void check_supplies(void) {
    compare_ruins_state();
    equal_field(0xd083,1);equal_field(0xd091,1);equal_field(0xff42,1);
    equal_field(0xcede,2);equal_field(0xc9c0,1);
    expect_field(0xd045,1,0x69);expect_field(0xd055,1,4);
    expect_field(0xd050,1,3);expect_field(0xd081,2,0x80);
    expect_field(0xd09a,1,0x16);expect_field(0xd089,1,0x24);
    if(frame==6802) {
        expect_position(2269,2516);expect_field(0xd051,2,0x399);
    }
    if(frame==14973) {
        expect_position(3754,3228);expect_field(0xff9b,1,9);
    }
}
void verify_ending_supplies(const char *route,const char *world_rom,const char *port_rom) {
    frame=0;compare_playfield_and_state();expect_position(3754,3228);
    expect_field(0xd051,2,0x204);expect_field(0xd053,2,0x80);
    play_recording(route,check_supplies);
    if(frame!=15033)fail("Ending supply loop incomplete");
    expect_position(3754,3228);expect_field(0xd051,2,0x379);expect_field(0xd053,2,0x73);
    cold_boot_saved_pair(world_rom,port_rom);frame=0;
    compare_playfield_and_state();expect_position(3754,3228);
    check_supplies();expect_field(0xd051,2,0x379);expect_field(0xd053,2,0x73);
    puts("Ending supplies: 15,033 frames, all battery bytes and the fresh-core reload match.");
}
static const unsigned hits[]={31650,31778,31798,31856,31928,31948,32009,32029,32191,32417};
static void check(void) {
    compare_ruins_state();
    equal_field(0xd083,1); equal_field(0xd091,1); equal_field(0xff42,1);
    equal_field(0xcede,2); equal_field(0xc985,1);
    expect_field(0xd045,1,0x69); expect_field(0xd055,1,4);
    expect_field(0xd050,1,3); expect_field(0xd081,2,0x80);
    expect_field(0xd09a,1,frame<32417?0x16:0x15);
    expect_field(0xd089,1,frame<32417?0x24:0x23);
    if(get(&world,0xd058,1)!=0x0b)return;
    for(unsigned a=0xc600;a<0xc800;a+=32) {
        if(get(&world,a,1)==255||get(&world,a+29,1)!=0x45)continue;
        seen_gamma++;
        equal_field(a,1);equal_field(a+1,2);equal_field(a+3,1);
        equal_field(a+12,1);equal_field(0xc545,1);
        unsigned health=get(&world,a+12,1);
        if(health!=gamma_health) {
            if(!gamma_health||health!=gamma_health-1||frame!=hits[9-health])fail("Phase five Gamma hit differs");
            gamma_health=health;
        }
    }
}
void verify_phase_five(const char *approach,const char *crossing,const char *route) {
    frame=0;gamma_health=10;seen_gamma=0;
    compare_playfield_and_state();expect_position(3754,3228);
    play_recording(approach,check);play_recording(crossing,check);
    expect_position(404,2724);
    play_recording(route,check);
    if(frame!=33625||gamma_health||!seen_gamma)fail("Phase five route incomplete");
    expect_position(1188,1236);expect_field(0xd051,2,0x87);expect_field(0xd053,2,0x51);
    expect_field(0xc545,1,2);expect_field(0xd091,1,0);expect_field(0xd083,1,0);
    printf("Phase five: all %u frames match through both Octroll halls, ten Gamma hits and the fifth quake.\n",frame);
}

static unsigned expedition_health;
static const unsigned expedition_hits[]={30342,30440,30478,30522,30558,30598,30620,30690,30710,30734};
static void check_expedition(void) {
    compare_ruins_state();
    equal_field(0xd083,1);equal_field(0xd091,1);equal_field(0xff42,1);
    equal_field(0xcede,2);equal_field(0xc985,1);
    equal_field(0xc463,1);equal_field(0xc46a,1);
    expect_field(0xd045,1,0x69);expect_field(0xd055,1,4);
    expect_field(0xd050,1,3);expect_field(0xd081,2,0x80);
    expect_field(0xd09a,1,frame<30734?0x16:0x15);
    expect_field(0xd089,1,frame<30734?0x24:0x23);
    for(unsigned a=0xc600;a<0xc800;a+=32) {
        equal_field(a,1);
        if(get(&world,a,1)==255)continue;
        equal_field(a+1,2);equal_field(a+3,1);equal_field(a+12,1);
        equal_field(a+15,2);equal_field(a+29,1);
        if(get(&world,0xd058,1)!=0xb||get(&world,a+29,1)!=0x45)continue;
        unsigned health=get(&world,a+12,1);
        if(health!=expedition_health) {
            if(!expedition_health||health!=expedition_health-1||frame!=expedition_hits[9-health])
                fail("Refilled expedition Gamma hit differs");
            expedition_health=health;
        }
    }
}
void verify_to_alpha_refill(const char *route) {
    frame=0;expedition_health=10;
    compare_playfield_and_state();expect_position(3754,3228);
    expect_field(0xd051,2,0x379);expect_field(0xd053,2,0x73);
    play_recording(route,check_expedition);
    if(frame!=50476||expedition_health)fail("Alpha refill approach incomplete");
    expect_position(1549,372);expect_field(0xd058,1,0xa);
    expect_field(0xd051,2,0x399);expect_field(0xd053,2,0x36);
    expect_field(0xc985,1,2);expect_field(0xd091,1,0);expect_field(0xd083,1,0);
    puts("Ending expedition: all 50,476 frames match through the fifth quake, return and next energy refill.");
}

static unsigned alpha_health, next_gamma_health;
static const unsigned alpha_hits[]={51266,51312,51970,51996,52012};
static const unsigned next_gamma_hits[]={61880,61901,61923,61970,61988,62024,62070,62139,62185,62204};
static void check_sixth_quake(void) {
    compare_ruins_state();
    equal_field(0xd083,1);equal_field(0xd091,1);equal_field(0xff42,1);
    equal_field(0xcede,2);equal_field(0xc463,1);
    equal_field(0xc464,1);equal_field(0xc46a,1);
    expect_field(0xd045,1,0x69);expect_field(0xd055,1,4);
    expect_field(0xd050,1,3);expect_field(0xd081,2,0x80);
    expect_field(0xd09a,1,frame<52012?0x15:frame<62204?0x14:0x13);
    expect_field(0xd089,1,frame<52012?0x23:frame<62204?0x22:0x21);
    for(unsigned a=0xc600;a<0xc800;a+=32) {
        equal_field(a,1);if(get(&world,a,1)==255)continue;
        equal_field(a+1,2);equal_field(a+3,1);equal_field(a+12,1);
        equal_field(a+15,2);equal_field(a+29,1);
        if(get(&world,0xd058,1)!=0xa)continue;
        unsigned spawn=get(&world,a+29,1),health=get(&world,a+12,1);
        unsigned *previous=spawn==0x40?&alpha_health:spawn==0x41?&next_gamma_health:NULL;
        if(!previous||health==*previous)continue;
        unsigned maximum=spawn==0x40?5:10;
        const unsigned *expected=spawn==0x40?alpha_hits:next_gamma_hits;
        if(!*previous||health!=*previous-1||frame!=expected[maximum-1-health])
            fail("Sixth quake Metroid hit differs");
        *previous=health;
    }
}
void verify_sixth_quake(const char *route) {
    if(frame!=50476)fail("Expected the phase six energy refill");
    alpha_health=5;next_gamma_health=10;
    play_recording(route,check_sixth_quake);
    if(frame!=63412||alpha_health||next_gamma_health)fail("Sixth quake route incomplete");
    expect_position(1613,884);expect_field(0xd058,1,0xa);
    expect_field(0xd051,2,0x226);expect_field(0xd053,2,0x63);
    expect_field(0xc540,1,2);expect_field(0xc541,1,2);
    expect_field(0xd091,1,0);expect_field(0xd083,1,0);
    puts("Sixth quake: 12,936 frames match through the Alpha, both Flitt halls, missile refill, Gamma and quake.");
}

static void check_finish_frame(void) {
    compare_ruins_state();
    equal_field(0xd083,1);equal_field(0xd091,1);equal_field(0xff42,1);
    equal_field(0xcede,2);
    static const unsigned boss_fields[]={0xc41c,0xc462,0xc463,0xc464,0xc465,0xc46a,0xc46c,0xc473,0xc474,0xc475,0xd08b,0xd090};
    for(unsigned i=0;i<sizeof(boss_fields)/sizeof(*boss_fields);i++)equal_field(boss_fields[i],1);
    for(unsigned a=0xc600;a<0xc800;a+=32) {
        equal_field(a,1);if(get(&world,a,1)==255)continue;
        equal_field(a+1,2);equal_field(a+3,1);equal_field(a+12,1);
        equal_field(a+15,2);equal_field(a+29,1);
        /* Freeze, latch, stun and projectile reactions matter during the nest. */
        for(unsigned offset=5;offset<=11;offset++)equal_field(a+offset,1);
        equal_field(a+30,2);
    }
    if(get(&world,0xd08b,1)&0x10) {
        /* Queen raster split, neck, health and eating/bomb state. */
        for(unsigned a=0xc3a0;a<=0xc3e0;a++)if(a!=0xc3a5)equal_field(a,1);
        for(unsigned a=0xc3e3;a<=0xc3f4;a++)equal_field(a,1);
    }
    if(get(&world,0xff9b,1)==6||get(&world,0xff9b,1)==7)
        fail("The ending route died before its checkpoint");
}

static void check_credits_frame(void) {
    check_finish_frame();
    equal_field(0xd066,2); /* fade and animation countdown */
    equal_field(0xd073,2); /* original credits text pointer */
    equal_field(0xd076,1);
    equal_field(0xd097,1);
    equal_field(0xd098,2); /* naturally accumulated completion time */
    equal_field(0xd09c,2);
    equal_field(0xd09f,1);
    for(unsigned a=0xd600;a<0xd620;a++)equal_field(a,1);
}

/* Exercise the three other hour thresholds from the first credits frame.
   The main playthrough resumes with its naturally accumulated clock. */
static void check_credits_and_endings(void) {
    check_credits_frame();
    if (frame != 248694) return;
    expect_field(0xff9b, 1, 0x13);
    struct game *games[] = {&world, &port};
    void *states[2];
    unsigned start = frame;
    for (unsigned i = 0; i < 2; i++) {
        struct mCore *core = games[i]->core;
        states[i] = malloc(core->stateSize(core));
        if (!states[i] || !core->saveState(core, states[i]))
            fail("Could not save credits fixture");
    }
    const unsigned stages[] = {0x14, 1, 0};
    for (unsigned variant = 0; variant < 3; variant++) {
        unsigned hours = 3 + variant*2;
        for (unsigned i = 0; i < 2; i++) {
            struct game *game = games[i];
            game->core->busWrite8(game->core, game->base + 0xd099, hours);
        }
        while (frame < 256299) {
            both(0);
            frame++;
            compare_playfield_and_state();
            check_credits_frame();
        }
        expect_field(0xd097, 1, stages[variant]);
        expect_field(0xd09f, 1, 1);
        for (unsigned i = 0; i < 2; i++)
            if (!games[i]->core->loadState(games[i]->core, states[i]))
                fail("Could not restore credits fixture");
        frame = start;
    }
    free(states[0]);
    free(states[1]);
}

void verify_queen_to_credits(const char *const routes[6]) {
    if(frame!=237153)fail("Expected the verified final-larva checkpoint");
    verify_finish_segment(routes[0],238294,1);
    expect_field(0xc3d3,1,150);
    verify_finish_segment(routes[1],241979,0);
    expect_field(0xc3d3,1,0);expect_field(0xc3c3,1,0x16);
    expect_field(0xd051,2,0x499);expect_field(0xd053,2,0x31);
    expect_field(0xd089,1,0);
    verify_finish_segment(routes[2],242311,0);
    expect_position(2264,2692);expect_field(0xd08b,1,0);
    static const unsigned nest_flags[]={0xca00,0xca01,0xca02,0xca03,0xca07,0xca41,0xca42,0xca44};
    for(unsigned i=0;i<sizeof(nest_flags)/sizeof(*nest_flags);i++)expect_field(nest_flags[i],1,2);
    verify_finish_segment(routes[3],242675,0);
    expect_position(1978,2708);expect_field(0xc41c,1,2);
    expect_field(0xc463,1,0);expect_field(0xc465,1,1);
    play_recording(routes[4],check_finish_frame);
    if(frame!=248455)fail("Incomplete ship return");
    expect_field(0xff9b,1,0x12);expect_position(3585,1452);
    expect_field(0xd058,1,0xf);expect_field(0xd089,1,0);
    expect_field(0xd09a,1,0);expect_field(0xd098,2,0x0248);
    play_recording(routes[5],check_credits_and_endings);
    if(frame!=256299)fail("Incomplete credits recording");
    expect_field(0xff9b,1,0x13);expect_field(0xd097,1,0x15);
    expect_field(0xd09f,1,1);expect_field(0xd098,2,0x0248);
    puts("Queen, hatchling, ship and complete 2:48 ending match the World cartridge.");
}
void verify_finish_segment(const char *route,unsigned last_frame,unsigned remaining) {
    unsigned first=frame;
    play_recording(route,check_finish_frame);
    if(frame!=last_frame)fail("Incomplete ending segment");
    expect_field(0xd09a,1,remaining);expect_field(0xff9b,1,4);
    printf("Ending segment: %u frames match; count=%02x at (%u,%u), bank %x, energy=%03x missiles=%02x.\n",
        frame-first,remaining,get(&world,0xffc2,2),get(&world,0xffc0,2),get(&world,0xd058,1),get(&world,0xd051,2),get(&world,0xd053,2));
}

/* A reload is a separate branch: preserve the ordinary-input continuation's
   CPU state, verify fresh cores carrying only SRAM, then restore that branch.
   Cold boot changes animation timing, so its inputs are not interchangeable. */
static void check_saved_reload(const char *world_rom, const char *port_rom) {
    static const unsigned addresses[] = {
        0xffc2,0xffc0,0xd058,0xd045,0xd055,0xd050,
        0xd081,0xd051,0xd053,0xd089,0xd09a
    };
    static const unsigned widths[] = {2,2,1,1,1,1,2,2,2,1,1};
    unsigned values[sizeof(addresses)/sizeof(*addresses)];
    for (unsigned i=0;i<sizeof(addresses)/sizeof(*addresses);i++) {
        equal_field(addresses[i],widths[i]);
        values[i]=get(&world,addresses[i],widths[i]);
    }
    struct game *games[]={&world,&port};
    void *states[2];
    void *battery[2]={NULL,NULL};
    size_t sizes[2];
    for (unsigned i=0;i<2;i++) {
        states[i]=malloc(games[i]->core->stateSize(games[i]->core));
        if (!states[i] || !games[i]->core->saveState(games[i]->core,states[i]))
            fail("Could not preserve the ending continuation");
        sizes[i]=games[i]->core->savedataClone(games[i]->core,&battery[i]);
        if (!battery[i] || sizes[i]!=(i ? 32768u : 8192u))
            fail("Could not preserve the ending battery");
    }
    cold_boot_saved_pair(world_rom,port_rom);
    compare_playfield_and_state();
    compare_ruins_state();
    for (unsigned i=0;i<sizeof(addresses)/sizeof(*addresses);i++)
        expect_field(addresses[i],widths[i],values[i]);
    for (unsigned i=0;i<2;i++) {
        struct VFile *save=VFileMemChunk(battery[i],sizes[i]);
        if (!save || !games[i]->core->loadSave(games[i]->core,save))
            fail("Could not restore the ending battery");
        free(battery[i]);
        if (!games[i]->core->loadState(games[i]->core,states[i]))
            fail("Could not restore the ending continuation");
        free(states[i]);
    }
    printf("Ending save at frame %u: all SRAM bytes and fresh-core position/inventory match.\n",frame);
}

void verify_finish_game(const char *directory, const char *world_rom, const char *port_rom) {
    char path[512];
    #define ROUTE(name) (snprintf(path,sizeof(path),"%s/%s.txt",directory,name),path)
    verify_ending_supplies(ROUTE("supplies"),world_rom,port_rom);
    verify_to_alpha_refill(ROUTE("to-alpha-refill"));
    verify_sixth_quake(ROUTE("sixth-quake"));
    static const struct { const char *name; unsigned end,count,x,y; } segments[] = {
        {"to-phase-seven", 77572, 0x13, 227, 3719},
        {"to-tower-pillar", 86924, 0x12, 2699, 2668},
        {"tower-roof-energy", 96590, 0x12, 629, 676},
        {"roof-gamma", 105616, 0x11, 1213, 3956},
        {"to-first-zeta", 116070, 0x10, 2675, 739},
        {"screw-attack", 119470, 0x10, 2912, 612},
        {"screw-to-platform-gamma", 126508, 0x09, 2267, 124},
        {"to-sand-zeta", 135720, 0x08, 2408, 3926},
        {"sand-zeta-to-pillar", 142594, 0x08, 2699, 2668},
        {"to-final-gamma", 146232, 0x07, 374, 163},
        {"to-final-zeta", 150338, 0x06, 1140, 66},
        {"tower-quake-and-ice", 157297, 0x06, 2651, 2124},
        {"ice-to-pillar", 161833, 0x06, 2699, 2668},
        {"omega-refills", 167657, 0x06, 2064, 196},
        {"to-omega-shaft", 172060, 0x06, 1698, 2708},
        {"to-final-alpha", 178377, 0x05, 1686, 1700},
        {"to-first-omega", 183391, 0x05, 3489, 2149},
        {"first-omega", 184513, 0x04, 3452, 2196},
        {"to-omega-tunnels", 190112, 0x04, 2982, 3748},
        {"to-plant-tunnels", 191728, 0x04, 3288, 3204},
        {"to-second-omega", 197759, 0x04, 84, 2996},
        {"second-omega", 199232, 0x03, 127, 2996},
        {"to-third-omega", 202969, 0x03, 1588, 1836},
        {"third-omega", 204469, 0x02, 1653, 1956},
        {"to-final-omega", 211536, 0x02, 127, 3646},
        {"final-omega", 213245, 0x01, 211, 3796},
        {"to-final-pit", 215834, 0x01, 1142, 2084},
        {"to-final-cave", 218619, 0x01, 3800, 3204},
        {"to-final-save", 225396, 0x01, 2480, 2412},
        {"to-final-cavern", 225701, 0x01, 3264, 65492},
        {"final-refills", 227746, 0x01, 938, 3443},
        {"to-final-lab", 229814, 0x01, 216, 900},
        {"to-nest-trigger", 230775, 0x09, 440, 708},
        {"first-larva", 231624, 0x08, 781, 964},
        {"second-larva", 233087, 0x07, 668, 1236},
        {"third-larva", 233832, 0x06, 922, 980},
        {"fourth-larva", 234511, 0x05, 862, 676},
        {"fifth-larva", 235062, 0x04, 1492, 132},
        {"sixth-larva", 235612, 0x03, 997, 164},
        {"seventh-larva", 236520, 0x02, 108, 204},
        {"last-larva", 237153, 0x01, 134, 420}
    };
    for (unsigned i=0;i<sizeof(segments)/sizeof(*segments);i++) {
        verify_finish_segment(ROUTE(segments[i].name),segments[i].end,segments[i].count);
        expect_position(segments[i].x,segments[i].y);
        if (frame==86924 || frame==142594 || frame==161833 || frame==225396)
            check_saved_reload(world_rom,port_rom);
    }
    const char *names[]={"to-queen","queen","queen-exit","hatchling","return-to-ship","credits"};
    char paths[6][512];const char *routes[6];
    for (unsigned i=0;i<6;i++) {
        snprintf(paths[i],sizeof(paths[i]),"%s/%s.txt",directory,names[i]);
        routes[i]=paths[i];
    }
    verify_queen_to_credits(routes);
    #undef ROUTE
}
