#include "../replay.h"
#include <string.h>

enum { health = 0xd051, playing = 0xcfe6, wave_timer = 0xcfe8, wave_length = 0xcfe9 };

static void tick(void) {
    both(0);
    ++frame;
}

static void set_health(unsigned bcd) {
    world.core->busWrite8(world.core, health, bcd);
    port.core->busWrite8(port.core, port.base + health, bcd);
    tick();
}

static unsigned volume(struct game *g) {
    return g->core->busRead8(g->core, g == &world ? 0xff1c : 0x04000073) & 0x60;
}

static void check_band(unsigned band, unsigned length, int slow) {
    unsigned energy = 0x10 * (band - 1) + 5;
    set_health(energy);
    unsigned period = length * (slow ? 4 : 1);
    /* Compare each audible phase directly to the volume of the World wave
       channel. Its original cycle divides the optional repeat interval. */
    for (unsigned i = 0; i <= 2 * period + length; ++i) {
        unsigned phase = i % period;
        if (get(&world, playing, 1) != band || get(&port, playing, 1) != band ||
            get(&world, wave_length, 1) != length || get(&port, wave_length, 1) != length)
            fail("Health band did not select its cartridge warning");
        unsigned expected_volume = phase < length ? volume(&world) : 0;
        if (volume(&port) != expected_volume || (!phase && expected_volume != 0x20))
            fail("Wave channel started late, changed tone volume or missed its silent gap");
        if (get(&world, wave_timer, 1) != length - i % length)
            fail("Unexpected reference beep timing");
        if (i < 2 * period + length) tick();
    }
}

int main(int argc, char **argv) {
    if (argc != 4 || (strcmp(argv[3], "slow") && strcmp(argv[3], "original")))
        fail("Expected World ROM, Advance ROM and slow or original");
    int slow = !strcmp(argv[3], "slow");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&world, argv[1], 0);
    start(&port, argv[2], 1);
    boot_to_ship(&world);
    boot_to_ship(&port);
    both(64);
    tick();
    static const unsigned lengths[] = {14, 14, 19, 22, 24};
    for (unsigned band = 5; band; --band) check_band(band, lengths[band-1], slow);
    set_health(0x50);
    if (get(&world, playing, 1) || get(&port, playing, 1))
        fail("Warning continued at 50 energy");
    set_health(0x05);
    if (get(&port, playing, 1) != (slow ? 1 : get(&world, playing, 1)) ||
        (slow && volume(&port) != 0x20))
        fail("Unexpected warning after returning to the same low energy");
    stop(&port);
    stop(&world);
    mStandardLoggerDeinit(&logger);
    puts("First warning, repeated wave volume, five energy bands and recovery passed.");
    return 0;
}
