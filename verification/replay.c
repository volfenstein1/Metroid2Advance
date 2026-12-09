/* Run the local World cartridge and the native port under separate mGBA cores. */
#include "replay.h"
#include <stdlib.h>
#include <string.h>
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gb/core.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>

struct game world, port;
unsigned frame;

void fail(const char *what) {
    fprintf(stderr, "Frame %u: %s\n", frame, what);
    exit(1);
}

unsigned get(struct game *g, unsigned address, unsigned width) {
    unsigned addr = g->base + address;
    unsigned value = g->core->busRead8(g->core, addr);
    /* Several cartridge fields start at odd addresses. An ARM halfword bus
       read there rotates the result instead of reading consecutive bytes. */
    if (width == 2) value |= g->core->busRead8(g->core,addr+1) << 8;
    return value;
}

void step(struct game *g, unsigned keys) {
    g->core->setKeys(g->core, keys);
    g->core->runFrame(g->core);
}

void start(struct game *g, const char *path, int gba) {
    g->core = gba ? GBACoreCreate() : GBCoreCreate();
    if (!g->core || !g->core->init(g->core)) fail("Could not initialize mGBA");
    g->base = gba ? 0x02000000 - 0x8000 : 0;
    mCoreInitConfig(g->core, "m2-replay");
    mCoreConfigSetValue(&g->core->config, "gb.model", "DMG");
    /* Direct libmgba cores start with zero mixer gain. */
    g->core->opts.volume = 0x100;
    g->core->loadConfig(g->core, &g->core->config);
    struct VFile *rom = VFileOpen(path, O_RDONLY);
    if (!rom || !g->core->loadROM(g->core, rom)) fail(path);
    if (!gba) {
        uint32_t crc;
        g->core->checksum(g->core, &crc, mCHECKSUM_CRC32);
        if (g->core->romSize(g->core) != 262144 || crc != 0xdee05370) fail("Expected the World cartridge");
    }
    g->core->setVideoBuffer(g->core, g->pixels, 256);
}

void boot_to_game(struct game *g, bool select_file) {
    g->core->reset(g->core);
    for (unsigned i = 0; i < 600; i++) {
        step(g, 0);
        if (get(g, 0xff9b, 1) == 1 && get(g, 0xff97, 1) == 166) break;
        if (i == 599) fail("Timed out at title");
    }
    if (select_file) {
        step(g, 16);
        if (get(g, 0xd0a3, 1) != 1) fail("File 2 was not selected");
        step(g, 0);
        step(g, 32);
        if (get(g, 0xd0a3, 1) != 0) fail("Could not reselect the saved file");
        step(g, 0);
    }
    step(g, 8);
    for (unsigned i = 0; i < 600; i++) {
        step(g, 0);
        if (get(g, 0xff9b, 1) == 4 && get(g, 0xd066, 2) == 1) break;
        if (i == 599) fail("Timed out before ship");
    }
}

void boot_to_ship(struct game *g) {
    boot_to_game(g, false);
    if (get(g, 0xff97, 1) != 231 || get(g, 0xffc2, 2) != 1608 ||
        get(g, 0xffc0, 2) != 2004 || get(g, 0xd020, 1) != 19) fail("Incorrect ship state");
}

void both(unsigned keys) {
    step(&world, keys);
    step(&port, keys);
}

void equal_field(unsigned addr, unsigned width) {
    unsigned a = get(&world, addr, width), b = get(&port, addr, width);
    if (a != b) {
        fprintf(stderr, "Frame %u at $%04X: World %u, GBA %u\n", frame, addr, a, b);
        exit(1);
    }
}

void compare_state(void) {
    static const unsigned words[] = {0xffc2,0xffc0,0xffca,0xffc8,0xd08e,0xd066};
    static const unsigned bytes[] = {0xd020,0xd058,0xd00e,0xff97,0xff80,0xd03c,0xd03b,0xd02b,0xff9b};
    for (unsigned i = 0; i < sizeof(words)/sizeof(*words); i++) equal_field(words[i], 2);
    for (unsigned i = 0; i < sizeof(bytes)/sizeof(*bytes); i++) equal_field(bytes[i], 1);
    for (unsigned slot = 0xdd00; slot < 0xdd30; slot += 0x10) {
        equal_field(slot, 1);
        if (get(&world, slot, 1) == 0xff) continue;
        for (unsigned i = 1; i <= 5; i++) equal_field(slot+i, 1);
    }
}

static unsigned shade(color_t pixel) {
    unsigned component = pixel & M_COLOR_RED;
    return (3*component + M_COLOR_RED/2) / M_COLOR_RED;
}

unsigned pixel_differences(void) {
    unsigned count = 0;
    for (unsigned y = 0; y < 144; y++) {
        for (unsigned x = 0; x < 160; x++) {
            if (shade(world.pixels[y*256+x]) != shade(port.pixels[(y+8)*256+x+40])) count++;
        }
    }
    return count;
}

void stop(struct game *g) {
    mCoreConfigDeinit(&g->core->config);
    g->core->deinit(g->core);
    g->core = NULL;
}

void expect_field(unsigned addr, unsigned width, unsigned value) {
    equal_field(addr, width);
    if (get(&world, addr, width) != value) {
        fprintf(stderr, "Frame %u: expected $%04X = $%X, observed $%X\n",
                frame, addr, value, get(&world, addr, width));
        exit(1);
    }
}

void expect_position(unsigned x, unsigned y) {
    expect_field(0xffc2, 2, x);
    expect_field(0xffc0, 2, y);
}

void compare_playfield_and_state(void) {
    compare_state();
    if (pixel_differences()) fail("Recorded playfield differs");
}

void play_recording_through(const char *path, unsigned last_frame, void (*check)(void)) {
    FILE *file = fopen(path, "r");
    if (!file) fail(path);
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        char *token = strtok(line, " \t\r\n");
        if (!token || *token == '#') continue;
        char *end;
        unsigned repeat = strtoul(token, &end, 10);
        if (*end || !repeat || repeat > 1000) fail("Invalid repeat count");
        unsigned count = 0, duration[20], keys[20];
        while ((token = strtok(NULL, " \t\r\n"))) {
            char extra;
            if (count == 20 || sscanf(token, "%u/%x%c", &duration[count], &keys[count], &extra) != 2 ||
                !duration[count] || duration[count] > 65535 || keys[count] > 255) fail("Invalid input pair");
            count++;
        }
        if (!count) fail("Missing input sequence");
        for (unsigned r = 0; r < repeat; r++) {
            for (unsigned j = 0; j < count; j++) {
                for (unsigned i = 0; i < duration[j]; i++) {
                    both(keys[j]);
                    frame++;
                    compare_playfield_and_state();
                    check();
                    if (frame == last_frame) {
                        fclose(file);
                        return;
                    }
                }
            }
        }
    }
    if (ferror(file)) fail("Could not finish reading inputs");
    fclose(file);
    if (last_frame) fail("Recording ended before the requested frame");
}

void play_recording(const char *path, void (*check)(void)) {
    play_recording_through(path, 0, check);
}

void cold_boot_saved_pair(const char *world_path, const char *port_path) {
    struct game *games[] = {&world, &port};
    const char *paths[] = {world_path, port_path};
    void *battery[2] = {NULL,NULL};
    size_t sizes[2];
    for (unsigned i = 0; i < 2; i++) {
        sizes[i] = games[i]->core->savedataClone(games[i]->core, &battery[i]);
        stop(games[i]);
    }
    if (sizes[0] != 8192 || sizes[1] != 32768 || memcmp(battery[0],battery[1],8192))
        fail("The World cartridge save area differs");
    /* Reopen both ROMs in new machines. Only cartridge SRAM crosses this boundary. */
    for (unsigned i = 0; i < 2; i++) {
        start(games[i], paths[i], i);
        struct VFile *file = VFileMemChunk(battery[i],sizes[i]);
        if (!file || !games[i]->core->loadSave(games[i]->core,file)) fail("Could not mount battery data");
        free(battery[i]);
        boot_to_game(games[i],true);
    }
}
