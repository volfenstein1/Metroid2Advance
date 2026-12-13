#include "../replay.h"
#include <stdlib.h>
#include <string.h>

enum { jump = 1, fire = 2, pause_key = 8, right = 16, left = 32, up = 64, down = 128 };

static void advance(unsigned keys, unsigned count) {
    while (count--) {
        step(&port, keys);
        ++frame;
    }
}

static void shared_approach(unsigned keys, unsigned count) {
    while (count--) {
        both(keys);
        ++frame;
        compare_state();
    }
}

static void *snapshot(void) {
    void *state = malloc(port.core->stateSize(port.core));
    if (!state || !port.core->saveState(port.core, state)) fail("Could not save ledge fixture");
    return state;
}

static void at(unsigned x, unsigned y, unsigned pose) {
    if (get(&port, 0xffc2, 2) != x || get(&port, 0xffc0, 2) != y ||
        get(&port, 0xd020, 1) != pose || get(&port, 0xd058, 1) != 15) {
        fprintf(stderr, "Expected (%u,%u) pose %u, got (%u,%u) pose %u\n", x, y, pose,
                get(&port, 0xffc2, 2), get(&port, 0xffc0, 2), get(&port, 0xd020, 1));
        fail("Incorrect ship ledge position");
    }
}

static void restore(const void *state, unsigned x, unsigned y, unsigned pose) {
    if (!port.core->loadState(port.core, state)) fail("Could not restore ledge fixture");
    at(x, y, pose);
    if (get(&port, 0xd045, 1) || get(&port, 0xd09a, 1) != 0x39 ||
        get(&port, 0xd051, 2) != 0x99 || get(&port, 0xd053, 2) != 0x30)
        fail("Unexpected ship inventory");
}

static void write_byte(unsigned address, unsigned value) {
    port.core->busWrite8(port.core, port.base + address, value);
}

static int grip_frame(void) {
    for (unsigned obj = 0xc000; obj < 0xc0a0; obj += 4)
        if ((get(&port, obj+3, 1) & 0x4f) == 0x4d)
            return get(&port, obj+2, 1) % 10;
    return -1;
}

static int resting_pose(void) {
    return grip_frame() == ((get(&port, 0xd045, 1) & 64) ? 5 : 0);
}

/* Compare the oriented 32x64 object to displayed pixels in both directions.
   The fingers at the lip and the suit's visor use different palette ramps. */
static void check_picture(unsigned facing_left) {
    unsigned obj = 0x07000000;
    while (obj < 0x07000140 && (port.core->busRead16(port.core, obj+4) & 1023) != 512)
        obj += 8;
    if (obj == 0x07000140) fail("Missing hanging sprite in hardware OAM");
    unsigned a0 = port.core->busRead16(port.core, obj);
    unsigned a1 = port.core->busRead16(port.core, obj+2);
    if ((a0 & 0xc200) != 0x8000 || (a1 & 0xf000) != 0xc000)
        fail("Incorrect hanging sprite shape or facing");
    int missile = get(&port, 0xd04d, 1) == 8;
    /* Advance beam mode retains World's starting suit tip (issue #2). */
    unsigned tip = missile ? 0x4030 : 0x43b0;
    int cuff_x = facing_left ? 13 : 9;
    int cuff_y = facing_left ? 36 : 34;
    unsigned matched = 0, visor = 0, fingers = 0, barrel = 0, bottom = 0;
    for (unsigned y = 0; y < 64; ++y) {
        for (unsigned x = 0; x < 32; ++x) {
            unsigned tile = (y/8)*4 + x/8;
            unsigned row = port.core->busRead32(port.core, 0x06014000 + 32*tile + 4*(y%8));
            unsigned ink = (row >> (4*(x%8))) & 15;
            /* Trace the hanging tip back to the selected cartridge tile. The
               far side can be covered by the suit, and transparent pixels
               at the base of either muzzle can reveal the adjoining sleeve. */
            int u = facing_left ? cuff_x - (int)x : (int)x - cuff_x;
            int v = (int)y - cuff_y;
            int mx = ((49*u + 251*v + 128) >> 8) - 4;
            int my = ((49*v - 251*u + 128) >> 8) + 3;
            if ((unsigned)mx < 8 && (unsigned)my < 8 &&
                (!facing_left || (ink >= 5 && ink <= 7))) {
                unsigned lo = world.core->rawRead8(world.core, tip+2*my, 6);
                unsigned hi = world.core->rawRead8(world.core, tip+2*my+1, 6);
                unsigned shade = ((lo >> (7-mx)) & 1) | (((hi >> (7-mx)) & 1) << 1);
                if (shade && ink != 4+shade) fail("Ledge muzzle differs from equipped cartridge tile");
            }
            unsigned sx = (a1 & 511) + x, sy = (a0+y) & 255;
            if (!ink || sx >= 240 || sy >= 160) continue;
            color_t color = mColorFrom555(port.core->busRead16(port.core, 0x050002a0+2*ink));
            if ((port.pixels[256*sy+sx] & M_COLOR_WHITE) == color) {
                ++matched;
                bottom = y;
                if (ink == 9) ++visor;
                if (ink >= 5 && ink <= 7) ++barrel;
                unsigned grip_x = facing_left ? 31-x : x;
                if (y == 17 && ink == 1 && (grip_x == 23 || grip_x == 24 || grip_x == 26)) ++fingers;
            }
        }
    }
    /* In profile the far barrel peeks out below the left gripping arm. */
    if (facing_left ? barrel < 4 || barrel >= 50 : barrel < 55)
        fail("Incorrect cannon visibility for the hanging facing");
    if (bottom != 55) fail("Incorrect hanging boot height");
    if (matched < 200 || visor < 4 || fingers < 3)
        fail("Hanging suit or gripping hand was not visible at the ledge");
}

static void check_missile_switch(unsigned facing_left) {
    advance(256, 2);
    if (get(&port, 0xd04d, 1) != 8) fail("R did not select missiles on the ledge");
    check_picture(facing_left);
    advance(0, 2);
    if (get(&port, 0xd04d, 1) == 8) fail("R release did not restore the beam");
    check_picture(facing_left);
}

static void check_static_hold(unsigned x, unsigned facing_left) {
    /* Hold past the old 64-update idle cycle and sample every pose change. */
    for (unsigned i = 0; i < 80; ++i) {
        advance(0, 1);
        at(x, 1981, 7);
        if (!resting_pose()) fail("Hanging pose changed during a stationary hold");
    }
    check_picture(facing_left);
}

static void climb(unsigned x, unsigned direction, unsigned key) {
    int suit_base = (get(&port, 0xd045, 1) & 64) ? 5 : 0;
    for (unsigned i = 1; i <= 16; ++i) {
        advance(i == 1 ? key : key & 256, 1);
        unsigned inset = i > 11 ? 2*(i-11) : 0;
        at(direction == right ? x+inset : x-inset, 1981-3*(i < 11 ? i : 11), i == 16 ? 0 : 7);
        static const int poses[] = {1,1,1,1, 2,2,2,2, 3,3,3,3, 4,4,4};
        int expected = i == 16 ? -1 : suit_base + poses[i-1];
        if (grip_frame() != expected) fail("Incorrect pull-up animation");
    }
    advance(0, 8);
    at(direction == right ? x+10 : x-10, 1948, 0);
}

static unsigned tile_at(int x, int y) {
    unsigned map = (get(&port, 0xc219, 1) & 8) ? 0x9c00 : 0x9800;
    return map + ((y & 248) << 2) + ((x & 255) >> 3);
}

static void check_ledge_jumps(const void *held, unsigned x, unsigned away) {
    restore(held, x, 1981, 7);
    advance(jump, 1);
    at(x, 1979, 1);
    advance(0, 12);
    if (get(&port, 0xffc2, 2) != x || get(&port, 0xffc0, 2) >= 1970 || grip_frame() >= 0)
        fail("Neutral ledge hop did not rise vertically");
    const unsigned lead_updates[] = {0, 1, 24};
    for (unsigned i = 0; i < sizeof lead_updates / sizeof lead_updates[0]; i++) {
        restore(held, x, 1981, 7);
        advance(away, lead_updates[i]);
        at(x, 1981, 7);
        advance(jump | away, 1);
        if (get(&port, 0xd020, 1) != 2 || get(&port, 0xd02b, 1) != (away == right))
            fail("Jump away from the ledge did not turn into a spin");
        advance(jump, 11);
        int dx = (int)get(&port, 0xffc2, 2) - (int)x;
        if ((away == right ? dx : -dx) < 10 || get(&port, 0xffc0, 2) >= 1960 || grip_frame() >= 0)
            fail("Ledge spin jump lost its outward momentum");
        advance(0, 85);
        if (get(&port, 0xd020, 1) != 0 || get(&port, 0xffc0, 2) != 2004)
            fail("Ledge jump failed to land beside the hull");
    }
}

static void check_rejected_grabs(const void *approach) {
    unsigned lip = tile_at(1647, 1976);
    unsigned rock = get(&port, lip, 1), air = get(&port, tile_at(1648, 1976), 1);
    for (unsigned property = 4; property <= 16; property *= 2) {
        restore(approach, 1645, 1977, 2);
        write_byte(0xdc00 + rock, property);  /* fall-through, spikes, acid */
        advance(left, 1);
        if (grip_frame() >= 0) fail("Caught a fall-through or dangerous tile");
    }
    restore(approach, 1645, 1977, 2);
    write_byte(lip, air);
    advance(left, 1);
    if (grip_frame() >= 0) fail("Caught a missing tile");
    restore(approach, 1645, 1977, 2);
    for (int y = 1944; y < 1976; y += 8) write_byte(tile_at(1647, y), rock);
    advance(left, 6);
    if (grip_frame() >= 0) fail("Caught an unbroken vertical wall");
    static const unsigned other_poses[] = {0, 3, 5, 6, 8, 11, 12, 13, 14, 15};
    for (unsigned i = 0; i < sizeof other_poses / sizeof other_poses[0]; ++i) {
        restore(approach, 1645, 1977, 2);
        write_byte(0xd020, other_poses[i]);
        advance(left, 1);
        if (grip_frame() >= 0) fail("Caught a ledge from a ground, ball or knockback pose");
    }
    restore(approach, 1645, 1977, 2);
    advance(0, 4);
    if (grip_frame() >= 0) fail("Caught a ledge with neutral input");
    restore(approach, 1645, 1977, 2);
    write_byte(0xd045, 8);  /* Space Jump */
    write_byte(0xd026, 0x6c);  /* first valid renewal in the World arc */
    advance(left | jump, 1);
    if (grip_frame() >= 0 || get(&port, 0xd026, 1) != 0x28)
        fail("Catching the ledge took priority over a Space Jump");
}

static void check_hang_branches(const void *held) {
    const unsigned releases[] = {down | left, right, down | jump};
    for (unsigned i = 0; i < sizeof releases / sizeof releases[0]; ++i) {
        restore(held, 1647, 1981, 7);
        advance(releases[i], 1);
        if (get(&port, 0xffc0, 2) < 1981) fail("Drop input started a jump");
        advance(i == 0 ? left : 0, 14);
        if (get(&port, 0xffc0, 2) <= 1985 || grip_frame() >= 0)
            fail("Dropping failed to clear the original grip");
    }
    restore(held, 1647, 1981, 7);
    advance(pause_key, 1);
    advance(0, 10);
    if (get(&port, 0xff9b, 1) != 8) fail("Could not open map from ledge");
    advance(pause_key, 1);
    advance(0, 10);
    at(1647, 1981, 7);
    if (get(&port, 0xff9b, 1) != 4 || !resting_pose()) fail("Map lost the grip");
    advance(fire, 3);
    if (get(&port, 0xdd00, 1) != 255) fail("Fired during a pull-up or hang");
    advance(0, 1);
    climb(1647, left, left);

    restore(held, 1647, 1981, 7);
    unsigned roof = tile_at(1647, 1944), old = get(&port, roof, 1);
    write_byte(roof, get(&port, tile_at(1647, 1976), 1));
    advance(up, 4);
    at(1647, 1981, 7);
    if (!resting_pose()) fail("Started climbing through a low ceiling");
    advance(right | jump, 8);
    if (get(&port, 0xffc2, 2) <= 1650 || get(&port, 0xffc0, 2) >= 1981)
        fail("Could not jump away from a blocked pull-up");
    restore(held, 1647, 1981, 7);
    if (get(&port, roof, 1) != old) fail("Hull headroom fixture did not restore");
    climb(1647, left, up);

    restore(held, 1647, 1981, 7);
    advance(up, 1);
    advance(0, 4);
    write_byte(tile_at(1647, 1976), get(&port, tile_at(1648, 1976), 1));
    advance(0, 2);
    if (grip_frame() >= 0 || get(&port, 0xd020, 1) != 7) fail("Pulled up on a destroyed lip");

    restore(held, 1647, 1981, 7);
    write_byte(0xc422, 1);  /* normal hurt request */
    write_byte(0xc424, 5);
    advance(0, 1);
    if (grip_frame() >= 0 || get(&port, 0xd051, 1) != 0x94 || !get(&port, 0xd04f, 1))
        fail("Grip suppressed damage or knockback");
}

static int ledge_enabled = 1;

static void check_original_fall(unsigned toward, unsigned frames) {
    shared_approach(toward, frames);
    shared_approach(0, 40);
    if (get(&port, 0xffc0, 2) != 2004 || get(&port, 0xd020, 1) != 0 || grip_frame() >= 0)
        fail("Unpatched Samus did not land back on the floor");
}

static void east_hull(void) {
    boot_to_ship(&world);
    boot_to_ship(&port);
    shared_approach(up, 1);
    shared_approach(right, 43);
    shared_approach(left, 13);
    shared_approach(left | jump, 16);
    shared_approach(left, 17);
    at(1645, 1977, 2);
    if (!ledge_enabled) { check_original_fall(left, 1); return; }
    void *approach = snapshot();
    both(left);
    ++frame;
    at(1647, 1981, 7);
    for (unsigned i = 0; i < 12; ++i) {
        both(0);
        ++frame;
        at(1647, 1981, 7);
        if (grip_frame() != 0) fail("Neutral input lost the hang");
    }
    check_picture(1);
    void *held = snapshot();
    check_missile_switch(1);
    restore(held, 1647, 1981, 7);
    check_static_hold(1647, 1);
    restore(held, 1647, 1981, 7);
    climb(1647, left, up);
    step(&world, up);
    for (unsigned i = 0; i < 23; ++i) step(&world, 0);
    if (get(&world, 0xffc0, 2) != 2004 || get(&world, 0xd020, 1) != 0)
        fail("World reference did not fall back to the floor");
    check_hang_branches(held);
    check_ledge_jumps(held, 1647, right);
    check_rejected_grabs(approach);
    const unsigned airborne[] = {1, 7};
    for (unsigned i = 0; i < sizeof airborne / sizeof airborne[0]; ++i) {
        restore(approach, 1645, 1977, 2);
        write_byte(0xd020, airborne[i]);
        write_byte(0xd045, 64);  /* Varia Suit */
        advance(left | jump, 8);
        at(1647, 1981, 7);
        if (!resting_pose()) fail("Held jump or Varia Suit lost the hanging pose");
        check_static_hold(1647, 1);
        check_missile_switch(1);
        climb(1647, left, up | 256);
    }
    free(held);
    free(approach);
}

static void west_hull(void) {
    boot_to_ship(&world);
    boot_to_ship(&port);
    shared_approach(up, 1);
    shared_approach(down, 1);
    shared_approach(0, 1);
    shared_approach(down, 1);
    shared_approach(left, 100);
    shared_approach(up, 1);
    shared_approach(0, 3);
    shared_approach(up, 1);
    shared_approach(right, 8);
    shared_approach(right | jump, 16);
    shared_approach(right, 17);
    if (!ledge_enabled) { check_original_fall(right, 3); return; }
    advance(right, 3);
    advance(0, 4);
    at(1425, 1981, 7);
    check_picture(0);
    void *held = snapshot();
    check_static_hold(1425, 0);
    check_missile_switch(0);
    write_byte(0xd045, 64);  /* Varia Suit, right-facing artwork */
    advance(0, 3);
    check_static_hold(1425, 0);
    check_missile_switch(0);
    climb(1425, right, jump | right | 256);
    check_ledge_jumps(held, 1425, left);
    restore(held, 1425, 1981, 7);
    free(held);
    climb(1425, right, jump | right);
    advance(jump, 3);
    if (get(&port, 0xffc0, 2) >= 1948) fail("Normal jumping did not resume on top");
}

int main(int argc, char **argv) {
    if (argc == 4 && !strcmp(argv[3], "off")) ledge_enabled = 0;
    else if (argc != 3) fail("Expected World ROM, Advance ROM and optional off");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world, argv[1], 0);
    start(&port, argv[2], 1);
    east_hull();
    west_hull();
    stop(&port);
    stop(&world);
    mStandardLoggerDeinit(&logger);
    if (!ledge_enabled) puts("Both unpatched ship-edge jumps and falls matched World.");
    else puts("Both ship ledges, grip pixels, climbs, vertical hops, spin jumps, drops and interruptions passed.");
    return 0;
}
