#include "../replay.h"

enum { jump = 1, fire = 2, right = 16, left = 32, up = 64, down = 128 };
enum { pose = 0xd020, items = 0xd045, jump_counter = 0xd026, x_pos = 0xffc2, y_pos = 0xffc0 };
enum { hi_jump = 2, space_jump = 8, spring_ball = 16, bombs = 1 };

static void hold(struct game *g, unsigned keys, unsigned n) {
    for (unsigned i = 0; i < n; ++i) step(g, keys);
}

static void equip(struct game *g, unsigned equipment) {
    g->core->busWrite8(g->core, g->base+items, equipment);
}

static void open_floor(struct game *g, unsigned equipment) {
    boot_to_ship(g);
    hold(g, up, 1);
    hold(g, right, 43);
    hold(g, 0, 4);
    if (get(g, pose, 1) != 0 || get(g, y_pos, 2) != 2004 ||
        get(g, 0xd058, 1) != 15 || get(g, items, 1) != 0 ||
        get(g, 0xd09a, 1) != 0x39 || get(g, 0xd051, 2) != 0x99 ||
        get(g, 0xd053, 2) != 0x30)
        fail("Expected open floor east of the gunship in a fresh file");
    equip(g, equipment);
}

struct arc {
    unsigned rise, apex, land, fall_speed, drop_to_gate;
};

/* Compare actual airborne displacements, excluding floor snapping. */
static void check_descent(unsigned update, unsigned pixels) {
    unsigned expected = update <= 4 ? 1 : update <= 7 ? 2 : update <= 10 ? 3 : 4;
    if (pixels != expected) {
        fprintf(stderr, "Descent update %u moved %u pixels, expected %u\n",
                update, pixels, expected);
        fail("Heavy Physics descent differed from the walk-off curve");
    }
}

static struct arc measure(struct game *g, unsigned equipment, unsigned held, bool morph) {
    open_floor(g, equipment);
    if (morph) {
        hold(g, down, 1); hold(g, 0, 2); hold(g, down, 1); hold(g, 0, 3);
        if (get(g, pose, 1) != 5) fail("Expected grounded Morph Ball");
    }
    unsigned floor = get(g, y_pos, 2), prev = floor;
    unsigned last_rise = 0, descent_updates = 0;
    struct arc arc = {0};
    for (unsigned f = 1; f <= 155; f++) {
        frame = f;
        unsigned phase = get(g, jump_counter, 1);
        step(g, f <= held ? (equipment == bombs ? fire : jump) : 0);
        unsigned y = get(g, y_pos, 2);
        unsigned next_phase = get(g, jump_counter, 1);
        if (equipment != bombs && g == &port) {
            if (phase >= 0x40 && phase < 0x56 && y < prev && prev-y > last_rise) {
                fprintf(stderr, "Jump phase $%02x sped up from %u to %u px/update\n",
                        phase, last_rise, prev-y);
                fail("Heavy Physics accelerated into the curved rise");
            }
            if (floor > y + 4 && (descent_updates || y > prev))
                check_descent(++descent_updates, y-prev);
        }
        if (y < prev) last_rise = prev-y;
        if (y < floor && floor-y > arc.rise) {
            arc.rise = floor-y;
            arc.apex = f;
        }
        if (next_phase == 0x6c && phase != next_phase && y < floor)
            arc.drop_to_gate = y+arc.rise-floor;
        if (y > prev && y-prev > arc.fall_speed && get(g, pose, 1) != (morph ? 5 : 0))
            arc.fall_speed = y-prev;
        if (arc.rise && get(g, pose, 1) == (morph ? 5 : 0) && y == floor) {
            arc.land = f;
            return arc;
        }
        prev = y;
    }
    fail("Jump did not return to open floor");
    return arc;
}

static void compare_arc(const char *label, unsigned equipment, unsigned held, bool morph) {
    struct arc a = measure(&world, equipment, held, morph);
    struct arc b = measure(&port, equipment, held, morph);
    printf("%s: World %u px, apex %u, land %u, fall %u | Heavy %u px, apex %u, land %u, fall %u\n",
           label, a.rise, a.apex, a.land, a.fall_speed, b.rise, b.apex, b.land, b.fall_speed);
    if (a.rise != b.rise) fail("Heavy Physics changed jump height");
    if (equipment != bombs && a.drop_to_gate != b.drop_to_gate)
        fail("Heavy Physics changed the descent to the Space Jump window");
    if (equipment == bombs) {
        if (a.apex != b.apex || a.land != b.land) fail("Bomb jump timing changed");
    } else if (a.land < b.land + 8 || b.fall_speed > 4) {
        fail("Jump did not land materially sooner with a four-pixel fall cap");
    }
}

static void renew(struct game *g, unsigned target, bool allowed) {
    open_floor(g, space_jump | hi_jump);
    /* From a standstill, Space Jump lets Right+A enter the spin pose.
       Turn around on launch to keep the arc in the open floor fixture. */
    step(g, right | jump);
    for (unsigned f = 0; f < 105; f++) {
        unsigned phase = get(g, jump_counter, 1);
        if (phase == target && get(g, pose, 1) == 2) {
            step(g, right | jump);
            unsigned after = get(g, jump_counter, 1);
            if ((after == 0x18) != allowed || (allowed && get(g, pose, 1) != 2)) {
                fprintf(stderr, "Space Jump at $%02x left phase $%02x\n", target, after);
                fail("Space Jump gate changed");
            }
            if (allowed) {
                unsigned y = get(g, y_pos, 2);
                hold(g, jump, 5);
                if (get(g, y_pos, 2) >= y) fail("Space Jump renewed without lifting Samus");
            }
            return;
        }
        /* Release after the full rise. Reverse every 14 frames so no trial
           can reach the ship hull or the first surface slope. */
        unsigned keys = (f/14)%2 ? right : left;
        if (phase < 0x40) keys |= jump;
        step(g, keys);
    }
    fail("Did not reach the Space Jump test phase");
}

static void climb_and_drop(void) {
    boot_to_ship(&port);
    hold(&port, up, 1);
    hold(&port, right, 43);
    hold(&port, left, 13);
    hold(&port, left | jump, 20);
    hold(&port, left, 16);
    if (get(&port, x_pos, 2) != 1647 || get(&port, y_pos, 2) != 1981 ||
        get(&port, pose, 1) != 7 || (get(&port, 0xc003, 1) & 0x4f) != 0x4d)
        fail("Heavy Physics and Ledge Hang could not catch the east hull");
    hold(&port, up, 1);
    hold(&port, 0, 23);
    if (get(&port, x_pos, 2) != 1637 || get(&port, y_pos, 2) != 1948 ||
        get(&port, pose, 1) != 0)
        fail("Could not climb onto the hull");
    unsigned previous_y = 1948, fall_speed = 0, descent_updates = 0;
    for (unsigned f = 1; f <= 60; ++f) {
        step(&port, right);
        unsigned y = get(&port, y_pos, 2);
        if (get(&port, pose, 1) == 7 && y + 4 < 2004 && (descent_updates || y > previous_y))
            check_descent(++descent_updates, y-previous_y);
        if (get(&port, pose, 1) == 7 && y > previous_y && y-previous_y > fall_speed)
            fall_speed = y-previous_y;
        if (get(&port, pose, 1) == 0 && y == 2004) {
            if (fall_speed != 4) fail("Walking off the hull did not reach the new fall cap");
            printf("Ledge catch and climb passed. Walked off the hull and landed after %u updates.\n", f);
            return;
        }
        previous_y = y;
    }
    fail("Did not land after walking off the hull");
}

int main(int argc, char **argv) {
    if (argc != 3 && (argc != 4 || strcmp(argv[3], "ledge"))) return 2;
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world, argv[1], 0);
    start(&port, argv[2], 1);
    compare_arc("Standing jump", 0, 90, false);
    compare_arc("Short hop", 0, 3, false);
    compare_arc("Hi-Jump", hi_jump, 130, false);
    compare_arc("Spring Ball", spring_ball, 50, true);
    compare_arc("Bomb jump", bombs, 1, true);
    for (unsigned i = 0; i < 2; i++) {
        struct game *g = i ? &port : &world;
        renew(g, 0x6b, false);
        renew(g, 0x6c, true);
        renew(g, 0x7f, true);
        renew(g, 0x80, false);
    }
    puts("Jump and Space Jump checks passed.");
    if (argc == 4) climb_and_drop();
    stop(&world);
    stop(&port);
    mStandardLoggerDeinit(&logger);
    return 0;
}
