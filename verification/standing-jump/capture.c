/* Capture the World ROM's landing-site jump with libmgba. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <mgba/gb/core.h>
#include <mgba/internal/gb/input.h>
#include <mgba-util/vfs.h>

enum {
    start_button_frame = 180,
    initial_frame = 509,
    face_forward_exit = 510,
    jump_press = 511,
    jump_release = 523,
    end_frame = 530,
    row_size = 100
};

static unsigned buttons(int frame) {
    if (frame == start_button_frame) return 1u << GB_KEY_START;
    if (frame == face_forward_exit) return 1u << GB_KEY_UP;
    if (frame >= jump_press && frame < jump_release) return 1u << GB_KEY_A;
    return 0;
}

/* The starting snapshot is the boundary after frame 509. */
static void record(struct mCore *core, char rows[][row_size]) {
    for (int frame = initial_frame; frame <= end_frame; ++frame) {
        unsigned keys = buttons(frame);
        if (frame != initial_frame) {
            core->setKeys(core, keys);
            core->runFrame(core);
        }
        snprintf(rows[frame - initial_frame], row_size, "%d,%u,%u,%u,%u,%u,%u,%u",
                 frame, keys, core->busRead8(core, 0xFF80),
                 core->busRead16(core, 0xFFC2), core->busRead16(core, 0xFFC0),
                 core->busRead8(core, 0xD020), core->busRead8(core, 0xFF9B),
                 core->busRead16(core, 0xD066));
    }
}

static int capture(struct mCore *core) {
    uint32_t crc;
    core->checksum(core, &crc, mCHECKSUM_CRC32);
    if (core->romSize(core) != 262144 || crc != 0xDEE05370) {
        fprintf(stderr, "Expected the Metroid II World cartridge.\n");
        return 1;
    }

    core->reset(core);
    for (int frame = 1; frame <= initial_frame; ++frame) {
        core->setKeys(core, buttons(frame));
        core->runFrame(core);
    }
    void *state = malloc(core->stateSize(core));
    if (!state || !core->saveState(core, state)) {
        fprintf(stderr, "Could not capture the starting state.\n");
        free(state);
        return 1;
    }

    char original[end_frame - initial_frame + 1][row_size];
    char replay[end_frame - initial_frame + 1][row_size];
    record(core, original);
    if (!core->loadState(core, state)) {
        fprintf(stderr, "Could not restore the starting state.\n");
        free(state);
        return 1;
    }
    free(state);
    record(core, replay);
    for (int i = 0; i <= end_frame - initial_frame; ++i) {
        if (strcmp(original[i], replay[i]) != 0) {
            fprintf(stderr, "Replay first differs on frame %d.\n", initial_frame + i);
            return 1;
        }
    }

    puts("frame,keys,joypad,x,y,pose,game_mode,appearance_timer");
    for (int i = 0; i <= end_frame - initial_frame; ++i) puts(original[i]);
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s 'path/to/World.gb'\n", argv[0]);
        return 1;
    }
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);

    struct mCore *core = GBCoreCreate();
    if (!core || !core->init(core)) return 1;
    mCoreInitConfig(core, "m2-reference");
    mCoreConfigSetValue(&core->config, "gb.model", "DMG");
    core->loadConfig(core, &core->config);
    /* Open only the cartridge. The run starts without a BIOS or battery file. */
    struct VFile *rom = VFileOpen(argv[1], O_RDONLY);
    int status = 1;
    if (rom && core->loadROM(core, rom)) {
        status = capture(core);
    } else {
        fprintf(stderr, "Could not load %s.\n", argv[1]);
        if (rom) rom->close(rom);
    }
    mCoreConfigDeinit(&core->config);
    core->deinit(core);
    mLogSetDefaultLogger(NULL);
    mStandardLoggerDeinit(&logger);
    return status;
}
