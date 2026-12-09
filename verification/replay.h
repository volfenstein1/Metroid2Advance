#ifndef M2_REPLAY_H
#define M2_REPLAY_H
#include <stdio.h>
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba-util/vfs.h>

struct game {
    struct mCore *core;
    unsigned base;
    color_t pixels[256 * 224];
};
extern struct game world, port;
extern unsigned frame;
void fail(const char *what);
unsigned get(struct game *g, unsigned address, unsigned width);
void step(struct game *g, unsigned keys);
void both(unsigned keys);
void start(struct game *g, const char *path, int gba);
void stop(struct game *g);
void boot_to_game(struct game *g, bool select_file);
void boot_to_ship(struct game *g);
void equal_field(unsigned addr, unsigned width);
void compare_state(void);
unsigned pixel_differences(void);
void expect_field(unsigned addr, unsigned width, unsigned value);
void expect_position(unsigned x, unsigned y);
void compare_playfield_and_state(void);
void play_recording(const char *path, void (*check)(void));
void play_recording_through(const char *path, unsigned last_frame, void (*check)(void));
void cold_boot_saved_pair(const char *world_path, const char *port_path);
#endif
