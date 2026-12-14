/* Fresh-file regression for the first cave Hornoad with Heavy Physics.
   No RAM edits or exploration snapshots: the passage prefix plus four turns. */
#include "../replay.h"

static unsigned frog_tiles(unsigned left, unsigned right) {
    unsigned seen = 0;
    for (unsigned i = 0; i < 40; i++) {
        unsigned tile = get(&port, 0xfe02 + 4*i, 1);
        unsigned obj = 0x07000000 + 8*i;
        if (tile < 0xe2 || tile > 0xea ||
            (port.core->busRead16(port.core, obj) & 512)) continue;
        int x = port.core->busRead16(port.core, obj+2) & 511;
        if (x >= 256) x -= 512;
        if (x+8 > (int)left && x < (int)right) seen++;
    }
    return seen;
}

int main(int argc, char **argv) {
    if (argc != 3) fail("Expected Heavy Physics ROM and passage recording");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&port, argv[1], 1);
    boot_to_ship(&port);
    FILE *route = fopen(argv[2], "r");
    if (!route) fail("Missing passage recording");
    frame = 509;
    char line[256];
    while (frame < 1230 && fgets(line, sizeof line, route)) {
        if (line[0] == '#') continue;
        unsigned duration, keys;
        if (sscanf(line, "%u %x", &duration, &keys) != 2) fail("Invalid passage row");
        for (unsigned i = 0; i < duration && frame < 1230; i++) {
            step(&port, keys);
            frame++;
        }
    }
    fclose(route);
    if (frame != 1230 || get(&port, 0xd058, 1) != 10 ||
        get(&port, 0xffc2, 2) != 1378 || get(&port, 0xffc0, 2) != 1236 ||
        get(&port, 0xc660, 1) || get(&port, 0xc662, 1) != 117 ||
        (get(&port, 0xc663, 1) & ~1u) != 0x14 || get(&port, 0xc67d, 1) != 0x0c)
        fail("Incorrect first-cave Hornoad starting state");

    unsigned edge = 0, reentered = 0;
    for (unsigned i = 0; i < 128; i++) {
        step(&port, (i/32) & 1 ? 16 : 32);
        frame++;
        if (i >= 84 && i <= 88) edge += frog_tiles(224, 240);
        if (i == 90 || i == 94) {
            if (get(&port, 0xc660, 1) != 1 || get(&port, 0xc670, 1) != 1)
                fail("Hornoad leaving right edge was assigned to the left screen");
        }
        if (i >= 89 && i <= 105 && frog_tiles(0, 32))
            fail("Hornoad pixels wrapped from the right edge to the left");
        /* In the previous build the frog's eye and body replace these
           black cave pixels at frame 1326. Check the actual framebuffer
           independently of the OAM-coordinate assertions above. */
        if (i == 95) {
            const unsigned sample[][2] = {{3, 110}, {2, 111}, {2, 112}};
            for (unsigned j = 0; j < sizeof sample / sizeof *sample; j++)
                if (port.pixels[256*sample[j][1]+sample[j][0]] & M_COLOR_WHITE)
                    fail("Hornoad appeared in the opposite-edge framebuffer");
        }
        if (i >= 112) reentered += frog_tiles(176, 240);
    }
    if (!edge || !reentered || get(&port, 0xc660, 1) || get(&port, 0xc670, 1))
        fail("Hornoad did not leave and reenter through the right edge");
    stop(&port);
    mStandardLoggerDeinit(&logger);
    puts("First-cave Hornoad exits and reenters the right edge across four turns.");
    return 0;
}
