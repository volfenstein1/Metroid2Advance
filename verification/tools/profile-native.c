/* Diagnose one native update without patching cartridge or snapshot code.
 * Supply symbols from: llvm-nm -n -S matching-build.elf > symbols.txt
 * Snapshot format is the replay checkpoint's uint32 frame followed by core state.
 * This is a profiler, not a World/native correctness comparison.
 */
#include "../replay.h"
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>
#include <stdlib.h>
#include <string.h>

struct symbol { unsigned pc, size; char name[96]; unsigned long cycles; };
static struct symbol symbols[4096];

static int event(const char *name) {
    const char *names[] = {"scene_vblank", "begin_raster", "run_queen",
        "update_raster_line", "prepare_queen_hud", "update_queen_masks", "queen_lcd_handler",
        "copy_queen_oam", "adjust_queen_wall", "adjust_queen_neck",
        "prepare_queen_room", "prepare_queen_raster", "transfer_sprites", "write_lcd_control"};
    for (unsigned i = 0; i < sizeof(names)/sizeof(*names); i++)
        if (!strcmp(name, names[i])) return 1;
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fprintf(stderr, "Usage: profile-native ROM CHECKPOINT SYMBOLS KEY_HEX\n");
        return 2;
    }
    FILE *f = fopen(argv[3], "r");
    if (!f) fail("Open matching symbols");
    unsigned count = 0, frames_address = 0, ticks_address = 0;
    char line[256], type;
    struct symbol symbol;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%x %x %c %95s", &symbol.pc, &symbol.size,
                   &type, symbol.name) != 4) continue;
        if (!strcmp(symbol.name, "scene_frames")) frames_address = symbol.pc;
        if (!strcmp(symbol.name, "dmg_ticks")) ticks_address = symbol.pc;
        if (type != 't' && type != 'T') continue;
        if (count == sizeof(symbols)/sizeof(*symbols)) fail("Too many symbols");
        symbol.pc &= ~1u;
        symbol.cycles = 0;
        symbols[count++] = symbol;
    }
    fclose(f);
    if (!count || !frames_address || !ticks_address) fail("Missing profiler symbols");
    struct mStandardLogger logger = {0};
    mStandardLoggerInit(&logger);
    mLogSetDefaultLogger(&logger.d);
    start(&port, argv[1], 1);
    boot_to_game(&port, true);
    f = fopen(argv[2], "rb");
    size_t size = port.core->stateSize(port.core);
    void *state = malloc(size);
    unsigned recorded_frame;
    if (!f || !state || fread(&recorded_frame, 4, 1, f) != 1 ||
        fread(state, 1, size, f) != size || !port.core->loadState(port.core, state))
        fail("Load matching checkpoint");
    free(state);
    fclose(f);
    port.core->setKeys(port.core, strtoul(argv[4], NULL, 16));
    struct ARMCore *cpu = port.core->cpu;
    struct GBA *gba = port.core->board;
    unsigned initial = port.core->rawRead32(port.core, frames_address, -1);
    int start_time = mTimingCurrentTime(&gba->timing);
    printf("Checkpoint frame %u; key %s\n", recorded_frame, argv[4]);
    for (;;) {
        unsigned pc = cpu->gprs[15] - ((cpu->cpsr.packed & 32) ? 4 : 8);
        unsigned lo = 0, hi = count;
        while (lo+1 < hi) {
            unsigned mid = (lo+hi)/2;
            if (symbols[mid].pc <= pc) lo = mid;
            else hi = mid;
        }
        int now = mTimingCurrentTime(&gba->timing);
        if (pc == symbols[lo].pc && event(symbols[lo].name))
            printf("event cycles=%u ticks=%u LY=%u r0=%u %s\n",
                now-start_time, port.core->rawRead32(port.core, ticks_address, -1),
                gba->video.vcount, cpu->gprs[0], symbols[lo].name);
        port.core->step(port.core);
        symbols[lo].cycles += mTimingCurrentTime(&gba->timing)-now;
        unsigned elapsed = mTimingCurrentTime(&gba->timing)-start_time;
        if (port.core->rawRead32(port.core, frames_address, -1) != initial) {
            printf("Update completed after %u native cycles\n", elapsed);
            break;
        }
        if (elapsed > 3*280896) fail("Update did not finish in three GBA frames");
    }
    for (unsigned i = 0; i < count; i++)
        if (symbols[i].cycles)
            printf("cost %lu %s\n", symbols[i].cycles, symbols[i].name);
    stop(&port);
    mLogSetDefaultLogger(NULL);
    mStandardLoggerDeinit(&logger);
    return 0;
}
