#include "../replay.h"

#ifdef CHECK_WIDE
void load_wide_reference(const char *path);
void check_wide_frame(unsigned displayed_samus_x);
void remember_title_stars(void);
void check_title_departure(void);
void finish_wide_check(const char *rom);
enum { surface_highlight = 0x32bc, cave_highlight = 0x5ef4 };
#else
enum { surface_highlight = 0x3f5f, cave_highlight = 0x36dc };
#endif

/* Color is intentional. Compare game state on every frame, then read the
   actual GBA palette RAM at the two ends of the first door transition. */
static void check_colors(unsigned color) {
    if (port.core->busRead16(port.core, 0x05000024) != color) {
        fprintf(stderr, "expected %04x got %04x BGP=%02x door=%03x table=%04x\n", color, port.core->busRead16(port.core,0x05000024),get(&port,0xff47,1),get(&port,0xd08e,2),get(&port,0xd80d,2));
        fail("Unexpected Redux background bank 1 highlight");
    }
}

/* Expected hashes come from the Redux standing metasprites assembled in draw
   order. Normalize the three material ramps so both color editions use the
   same reference. The foreground grass covers the bottom two boot rows. */
static void check_standing_pixels(unsigned x, unsigned height, uint32_t expected) {
    color_t colors[12] = {0};
    for (unsigned bank = 0; bank < 3; bank++) {
        for (unsigned shade = 1; shade <= 3; shade++) {
            unsigned addr = 0x05000200 + 32*(5+bank) + 2*shade;
            colors[4*bank+shade] = mColorFrom555(port.core->busRead16(port.core, addr));
        }
    }
    uint32_t hash = 2166136261u;
    unsigned top=90;
#ifdef CHECK_WIDE
    top+=16; /* The 160-line camera stops at the authored landing floor. */
#endif
    for (unsigned y = top; y < top+height; y++) {
        for (unsigned col = x; col < x+24; col++) {
            color_t pixel = port.pixels[256*y+col] & M_COLOR_WHITE;
            unsigned index = 0;
            for (unsigned i = 1; i < 12; i++)
                if ((i & 3) && pixel == colors[i]) index = i;
            hash = (hash ^ index)*16777619u;
        }
    }
    if (hash != expected) fail("Standing suit or helmet differs from the Redux pose");
}

/* Compare the complete uploaded suit, including the equipped cannon, against
   both original bitplanes. A missing opaque pixel creates a visible hole. */
static void check_suit_tiles(void) {
    for (unsigned tile = 0; tile < 0x7b; ++tile) {
        for (unsigned y = 0; y < 8; ++y) {
            unsigned original = get(&world, 0x8000+16*tile+2*y, 2);
            unsigned mask = (original | (original >> 8)) & 255;
            unsigned pixels = port.core->busRead32(port.core, 0x06010000+32*tile+4*y);
            for (unsigned x = 0; x < 8; ++x)
                if (!!(mask & (128 >> x)) != !!((pixels >> (4*x)) & 15))
                    fail("World and GBA suit tile silhouettes differ");
        }
    }
}

static void check_barrel(unsigned left) {
    unsigned tip = 0xfe00;
    while (tip < 0xfea0 && get(&port, tip+2, 1) != 9) tip += 4;
    if (tip == 0xfea0) fail("Missing standing muzzle");
    int x = get(&port, tip+1, 1) + 32, y = get(&port, tip, 1) - 8;
#ifdef CHECK_WIDE
    y+=16;
#endif
    color_t green[3];
    for (unsigned i = 0; i < 3; ++i)
        green[i] = mColorFrom555(port.core->busRead16(port.core, 0x050002c2+2*i));
    /* Follow the middle of the barrel across the join between OAM tiles. */
    unsigned missile = get(&port, 0xd04d, 1) == 8;
    for (int offset = -3; offset <= (missile ? 3 : 5); ++offset) {
        color_t pixel = port.pixels[256*(y+4)+x+(left ? 7-offset : offset)] & M_COLOR_WHITE;
        if (pixel != green[0] && pixel != green[1] && pixel != green[2]) {
            fprintf(stderr, "Cannon side %u, weapon %u, offset %d at %d,%d, color %06x\n",
                    left, get(&port, 0xd04d, 1), offset, x, y, (unsigned)pixel);
            fail("Gap or wrong material between the arm and cannon muzzle");
        }
    }
}

static void check_starting_poses(void) {
    check_suit_tiles();
    check_standing_pixels(124, 38, 0xc3e54005);
    step(&port, 64);
    for (unsigned side = 0; side < 2; side++) {
        for (unsigned i = 0; i < 12; i++) step(&port, side ? 32 : 16);
        for (unsigned i = 0; i < 20; i++) step(&port, 0);
        check_barrel(side);
        if (side) check_standing_pixels(122, 12, 0x1898fc5b);
        else check_standing_pixels(112, 12, 0x363917b5);
        step(&port, 4);
        for (unsigned i = 0; i < 8; ++i) step(&port, 0);
        if (get(&port, 0xd04d, 1) != 8) fail("Missile cannon was not selected");
        check_barrel(side);
        step(&port, 4);
        for (unsigned i = 0; i < 8; ++i) step(&port, 0);
        if (get(&port, 0xd04d, 1) == 8) fail("Beam cannon was not restored");
    }
    puts("Standing suit, helmet profiles and both equipped cannons passed.");
}

/* Compare RGB555 pixels at the same cursor animation phase on both editions. */
static void check_title(void) {
#ifdef CHECK_WIDE
    /* Full starfield and the Advance lettering under the main logo. */
    enum { left = 0, top = 0, right = 240, bottom = 160 };
    const uint32_t expected = 0x266a3f30;
#else
    /* Original Redux GBC title captured in mGBA. */
    enum { left = 40, top = 8, right = 200, bottom = 152 };
    const uint32_t expected = 0xf55cb7b4;
#endif
    port.core->reset(port.core);
    for (unsigned i = 0; i < 600; i++) {
        step(&port, 0);
        if (get(&port, 0xff9b, 1) != 1 || get(&port, 0xff97, 1) != 166) continue;
        uint32_t hash = 2166136261u;
        for (unsigned y = top; y < bottom; y++) {
            for (unsigned x = left; x < right; x++) {
                unsigned pixel = port.pixels[256*y+x];
                hash = (hash ^ M_RGB8_TO_BGR5(pixel))*16777619u;
            }
        }
        if (hash != expected) fail("Title screen differs from its reference");
        return;
    }
    fail("Title screen did not appear");
}

static void play_passage_frame(unsigned keys) {
#ifdef CHECK_WIDE
    /* The displayed camera follows the pose from the start of this update. */
    unsigned displayed_samus_x = get(&port, 0xffc2, 2);
#endif
    both(keys);
    frame++;
#ifdef CHECK_WIDE
    check_wide_frame(displayed_samus_x);
#else
    compare_state();
#endif
    if (frame == 1156) check_colors(cave_highlight);
    if (frame == 2900) check_colors(surface_highlight);
}

int main(int argc, char **argv) {
    if (argc != 4) fail("Expected World ROM, color ROM and passage recording");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
#ifdef CHECK_WIDE
    load_wide_reference(argv[1]);
#endif
    start(&world, argv[1], 0);
    start(&port, argv[2], 1);
    check_title();
#ifdef CHECK_WIDE
    remember_title_stars();
    check_title_departure();
#endif
    boot_to_ship(&world);
    boot_to_ship(&port);
    check_starting_poses();
    boot_to_ship(&port);
    check_colors(surface_highlight);
    frame = 509;
    FILE *route = fopen(argv[3], "r");
    if (!route) fail("Missing recording");
    char line[160];
    while (fgets(line, sizeof line, route)) {
        if (line[0] == '#') continue;
        unsigned duration, keys;
        if (sscanf(line, "%u %x", &duration, &keys) != 2) fail("Invalid input row");
        for (unsigned i = 0; i < duration; i++) play_passage_frame(keys);
    }
    fclose(route);
    if (frame != 3216) fail("Incomplete passage");
    check_colors(surface_highlight);
#ifdef CHECK_WIDE
    finish_wide_check(argv[2]);
#endif
    stop(&port);
    stop(&world);
    mStandardLoggerDeinit(&logger);
    puts("Surface, cave and return palette checks passed.");
    return 0;
}
