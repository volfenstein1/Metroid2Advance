#include "../replay.h"

static void verify_jump(FILE *file) {
    char line[160];
    if (!fgets(line, sizeof(line), file)) fail("Missing jump CSV header");
    for (frame = 509; frame <= 530; frame++) {
        unsigned row[8];
        if (!fgets(line, sizeof(line), file) ||
            sscanf(line, "%u,%u,%u,%u,%u,%u,%u,%u", &row[0], &row[1], &row[2],
                   &row[3], &row[4], &row[5], &row[6], &row[7]) != 8 || row[0] != frame)
            fail("Invalid standing-jump row");
        if (frame > 509) both(row[1]);
        compare_state();
        if (get(&port, 0xff80, 1) != row[2] || get(&port, 0xffc2, 2) != row[3] ||
            get(&port, 0xffc0, 2) != row[4] || get(&port, 0xd020, 1) != row[5] ||
            get(&port, 0xff9b, 1) != row[6] || get(&port, 0xd066, 2) != row[7]) fail("Standing-jump CSV differs");
        if (pixel_differences()) fail("Standing-jump playfield differs");
    }
    puts("Standing jump: all 22 CSV rows and playfields match.");
}

/* Release every button on a branch of the replay. On the last locked
   frame the game retains its old input. One update later it reads zero. */
static void probe_control(struct game *g, unsigned expected) {
    void *state = malloc(g->core->stateSize(g->core));
    if (!state || !g->core->saveState(g->core, state)) fail("Could not save door probe");
    step(g, 0);
    if (get(g, 0xff80, 1) != expected) fail("Incorrect first responsive door frame");
    if (!g->core->loadState(g->core, state)) fail("Could not restore door probe");
    free(state);
}

static void verify_route(FILE *file) {
    /* Independent gates from the World recording. Door direction clears at
       the end of 1044 and 2803, immediately before normal control resumes. */
    static const unsigned gates[][7] = {
        /* frame, X, Y, pose, level bank, door direction, door script */
        {905,2035,1924,3,15,1,0x1df}, {1000,1011,1156,3,10,1,0x1df},
        {1044,1051,1156,3,10,0,0}, {1045,1053,1156,3,10,0,0},
        {1825,2143,1171,1,10,0,0}, {2664,1024,1141,2,10,2,0xd6},
        {2759,2048,1909,2,15,2,0xd6}, {2803,2008,1909,2,15,0,0},
        {2804,2007,1907,2,15,0,0}, {3216,1608,2004,0,15,0,0}
    };
    unsigned gate = 0, shots = 0;
    char line[160];
    frame = 509;
    compare_state();
    if (pixel_differences()) fail("Ship playfield differs");
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        unsigned duration, keys;
        if (sscanf(line, "%u %x", &duration, &keys) != 2 || !duration || keys > 255) fail("Invalid route input");
        for (unsigned i = 0; i < duration; i++) {
            frame++;
            if (frame == 1044 || frame == 1045 || frame == 2803 || frame == 2804) {
                unsigned expected = frame == 1044 || frame == 2803 ? keys : 0;
                probe_control(&world, expected);
                probe_control(&port, expected);
            }
            both(keys);
            compare_state();
            if (pixel_differences()) fail("Passage playfield differs");
            if ((frame == 1156 || frame == 1753) && get(&port, 0xdd00, 1) == 0) shots++;
            if (gate < sizeof(gates)/sizeof(*gates) && frame == gates[gate][0]) {
                const unsigned *g = gates[gate++];
                if (get(&port, 0xffc2, 2) != g[1] || get(&port, 0xffc0, 2) != g[2] ||
                    get(&port, 0xd020, 1) != g[3] || get(&port, 0xd058, 1) != g[4] ||
                    get(&port, 0xd00e, 1) != g[5] || get(&port, 0xd08e, 2) != g[6]) fail("Route checkpoint differs");
            }
        }
    }
    if (gate != sizeof(gates)/sizeof(*gates) || frame != 3216 || shots != 2) fail("Route, shots or return incomplete");
    puts("Passage: all 2708 states and playfields match, including both shots and the return to the ship.");
    puts("Doors: input resumes on reference frames 1045 and 2804 in both games.");
}

int main(int argc, char **argv) {
    if (argc != 5) fail("Expected World.gb, port.gba, jump.csv, route.txt");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world, argv[1], 0);
    start(&port, argv[2], 1);
    FILE *jump = fopen(argv[3], "r"), *route = fopen(argv[4], "r");
    if (!jump || !route) fail("Could not open the replay inputs");
    boot_to_ship(&world);
    boot_to_ship(&port);
    verify_jump(jump);
    boot_to_ship(&world);
    boot_to_ship(&port);
    verify_route(route);
    fclose(jump);
    fclose(route);
    stop(&world);
    stop(&port);
    mLogSetDefaultLogger(NULL);
    mStandardLoggerDeinit(&logger);
    return 0;
}
