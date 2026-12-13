#include "../replay.h"

static void hold(unsigned keys,unsigned frames) {
    for (unsigned i=0;i<frames;i++) both(keys);
}

static void prepare(unsigned spider) {
    boot_to_ship(&world);
    boot_to_ship(&port);
    both(64);
    world.core->busWrite8(world.core,0xd045,32);
    port.core->busWrite8(port.core,port.base+0xd045,32);
    for (unsigned i=0;i<2+spider;i++) {
        both(128);
        hold(0,8);
    }
    expect_field(0xd020,1,spider ? 14 : 5);
}

static void flat_speed(unsigned spider,unsigned left) {
    prepare(spider);
    unsigned key=left ? 32 : 16;
    both(key); /* Select a surface direction before timing. */
    unsigned x[2]={get(&world,0xffc2,2),get(&port,0xffc2,2)};
    unsigned y[2]={get(&world,0xffc0,2),get(&port,0xffc0,2)};
    hold(key,24);
    int a=(int)get(&world,0xffc2,2)-x[0];
    int b=(int)get(&port,0xffc2,2)-x[1];
    if (left) { a=-a; b=-b; }
    printf("%s %s: World %d px, Advance %d px / 24 updates\n",
           spider ? "Spider" : "Morph",left ? "left" : "right",a,b);
    if (a!=(spider ? 24 : 48) || b!=(spider ? 42 : 48) ||
        get(&world,0xffc0,2)!=y[0] || get(&port,0xffc0,2)!=y[1])
        fail("Unexpected flat ball speed");
    hold(0,8);
    unsigned idle=get(&port,0xffc2,2);
    hold(0,8);
    if (get(&port,0xffc2,2)!=idle) fail("Spider or Morph moved without input");
    if (spider) {
        both(1); hold(0,6);
        expect_field(0xd020,1,5);
        unsigned start=get(&port,0xffc2,2);
        hold(16,16);
        if (get(&port,0xffc2,2)-start!=32) fail("Detaching lost normal Morph speed");
    }
}

/* Follow the same one-pixel World path at the new cadence. */
static void surface_path(void) {
    prepare(1);
    both(32);
    unsigned orientations=0, descended=0;
    for (unsigned f=0;f<320;f++) {
        step(&port,32);
        unsigned x=get(&port,0xffc2,2), y=get(&port,0xffc0,2);
        unsigned n=0;
        while (get(&world,0xffc2,2)!=x || get(&world,0xffc0,2)!=y) {
            if (n++==2) fail("Faster Spider skipped the World surface path");
            step(&world,32);
        }
        if (get(&port,0xd020,1)!=11) fail("Spider lost contact at a corner");
        orientations |= 1u<<get(&port,0xd03d,1);
        if (x==1347 && y>=1980) descended=1;
    }
    if (!descended || !(orientations&(1u<<3)) || !(orientations&(1u<<12)))
        fail("Missing wall and outside corner traversal");
    puts("Western walls and outside corners follow the independent World path.");
}

static void ceiling(void) {
    prepare(0);
    world.core->busWrite8(world.core,0xd045,48);
    port.core->busWrite8(port.core,port.base+0xd045,48);
    for (unsigned f=0;f<9;f++) {
        both(1);
        equal_field(0xffc2,2); equal_field(0xffc0,2); equal_field(0xd020,1);
    }
    both(129);
    for (unsigned f=0;f<8;f++) {
        both(1);
        equal_field(0xffc2,2); equal_field(0xffc0,2); equal_field(0xd020,1);
    }
    hold(0,8);
    expect_field(0xd020,1,14);
    if (get(&port,0xd03d,1)!=5) fail("Did not attach under gunship");
    both(32);
    unsigned ceiling_frames=0;
    for (unsigned f=0;f<48;f++) {
        step(&port,32);
        unsigned x=get(&port,0xffc2,2), y=get(&port,0xffc0,2), n=0;
        while (get(&world,0xffc2,2)!=x || get(&world,0xffc0,2)!=y) {
            if (n++==2) fail("Faster Spider skipped the World ceiling path");
            step(&world,32);
        }
        if (get(&port,0xd020,1)!=11) fail("Spider lost ceiling contact");
        ceiling_frames+=get(&port,0xd03d,1)==5;
    }
    if (ceiling_frames<8) fail("Missing sustained ceiling traversal");
    both(0);
    both(1); /* Detach into a fall, preserving World's air control. */
    for (unsigned f=0;f<16;f++) {
        both(16);
        equal_field(0xffc2,2); equal_field(0xffc0,2); equal_field(0xd020,1);
    }
    puts("Gunship underside follows World's path; jump, fall and air control match.");
}

int main(int argc,char **argv) {
    if (argc!=3) return 2;
    struct mStandardLogger logger={0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world,argv[1],0);
    start(&port,argv[2],1);
    for (unsigned spider=0;spider<2;spider++)
        for (unsigned left=0;left<2;left++) flat_speed(spider,left);
    surface_path();
    ceiling();
    stop(&world); stop(&port);
    mStandardLoggerDeinit(&logger);
    puts("Ball speed, idle and detachment checks passed.");
    return 0;
}
