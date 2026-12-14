#include "wide_gameplay.h"

/* A camera turn can move an actor across both halves of the twelve-pixel
   inactive interval between enemy updates. Retain its unwrapped world X
   instead of deciding which edge it left from the final byte alone.
   Positions include the cartridge's eight-pixel OAM bias. */
static uint16_t enemy_world_x[16] __attribute__((section(".ewram")));
static uint8_t enemy_known[16] __attribute__((section(".ewram")));
int wide_enemy_draw_x __attribute__((section(".ewram")));

void wide_reset_enemy(unsigned actor) {
    enemy_known[(actor - 0xc600) >> 5] = 0;
}

int wide_enemy_x(unsigned actor, uint8_t raw) {
    unsigned slot = (actor - 0xc600) >> 5;
    unsigned camera = rd(0xffca) | rd(0xffcb) << 8;
    /* Shadow OAM follows the published scroll, which can lag the camera. */
    camera += (int8_t)(rd(0xc206) - (camera - 80));
    if (!enemy_known[slot]) {
        enemy_world_x[slot] = camera + wide_sprite_x(raw) - 112 - view_x_offset;
        enemy_known[slot] = 1;
    } else {
        enemy_world_x[slot] += (int8_t)(raw + rd(0xc206) - enemy_world_x[slot]);
    }
    return (int16_t)(enemy_world_x[slot] - camera) + 112 + view_x_offset;
}

uint8_t wide_enemy_deactivation_x(void) {
    unsigned actor = rd(0xfffc) | rd(0xfffd) << 8;
    int x = wide_enemy_x(actor, rd(0xffe2));
    /* Select the corresponding half of the gap for the original comparisons.
       Only A changes: the stored position stays intact, and World retains
       every instruction, cycle and bookkeeping step on the selected path. */
    if (x >= 242) return 210 - view_x_offset;
    if (x < -2) return 221 - view_x_offset;
    return rd(0xffe2);
}
