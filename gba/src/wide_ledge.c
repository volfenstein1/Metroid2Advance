#include "wide_gameplay.h"

/* World keeps the collision pose as falling while the free hand is on the
   ledge. Enemy hits and bombs can therefore take over through their usual
   pose tables. The grip itself belongs only to the current play session. */
static struct {
    int edge, top, direction;
    unsigned holding_away;
    int phase;  /* 0 free, 1 hanging, then one step per pull-up update */
} grip __attribute__((section(".ewram")));

enum { jump_key = 1, right_key = 16, left_key = 32, up_key = 64, down_key = 128,
       solid = 256, fall_through = 4, hazard = 8 | 16,
       lift_steps = 11, cross_steps = 5, hand_offset = 5, foot_offset = 28 };

static int position(unsigned address) {
    return rd(address) | rd(address + 1) << 8;
}

static int within_reach(int coordinate, int center, int radius) {
    return ((coordinate - center + radius) & 4095) <= 2 * radius;
}

/* samus_getTileIndex uses the live 32x32 tilemap, including destroyed and
   reformed blocks. The OAM biases have already canceled in world space. */
static unsigned terrain(int x, int y) {
    unsigned base = (rd(0xc219) & 8) ? 0x9c00 : 0x9800;
    unsigned tile = rd(base + ((y & 248) << 2) + ((x & 255) >> 3));
    return rd(0xdc00 + tile) | (tile < rd(0xd056) ? solid : 0);
}

static int clear_box(int left, int top, int right, int bottom) {
    for (int y = top & ~7; y <= bottom; y += 8)
        for (int x = left & ~7; x <= right; x += 8)
            if (terrain(x, y) & (solid | hazard)) return 0;
    return 1;
}

static int camera_screen_pixel(int point, int camera) {
    return (camera & 255) + ((point - camera + 2048) & 4095) - 2048;
}

static int inside_room(int left, int top, int right, int bottom) {
    unsigned bank = rd(0xd058);
    if (bank < 9 || bank > 15) return 0;
    int cx = position(0xffca), cy = position(0xffc8);
    unsigned screen = ((cy >> 4) & 240) | ((cx >> 8) & 15);
    unsigned walls = cartridge[bank * 0x4000 + 0x200 + screen];
    return !(((walls & 1) && camera_screen_pixel(right, cx) > 255) ||
             ((walls & 2) && camera_screen_pixel(left, cx) < 0) ||
             ((walls & 4) && camera_screen_pixel(top, cy) < 0) ||
             ((walls & 8) && camera_screen_pixel(bottom, cy) > 255));
}

static int hang_x(int edge, int direction) {
    return edge - (direction > 0 ? 15 : 1);
}

static int can_hang(int edge, int top, int direction) {
    int lip = edge - (direction < 0);
    if ((terrain(lip, top) & (solid | hazard | fall_through)) != solid ||
        (terrain(lip, top - 1) & (solid | hazard))) return 0;
    int x = hang_x(edge, direction);
    return clear_box(x + 3, top - 1, x + 12, top + hand_offset + foot_offset);
}

static int can_climb(void) {
    int x = hang_x(grip.edge, grip.direction);
    int travel = cross_steps * 2 * grip.direction;
    int left = x + (travel < 0 ? travel : 0) + 3;
    int right = x + (travel > 0 ? travel : 0) + 12;
    /* Standing spans Y-8 to the floor probe at Y+28. Sweep the entire
       strip above the lip, including the space Samus rises through. */
    return inside_room(left, grip.top - foot_offset - 8, right, grip.top) &&
           clear_box(left, grip.top - foot_offset - 8, right, grip.top - 1);
}

static void move_to(int x, int y) {
    int dx = (int8_t)(x - rd(0xffc2)), dy = (int8_t)(y - rd(0xffc0));
    store16(0xffc2, x & 4095);
    store16(0xffc0, y & 4095);
    if (dx) wr(dx > 0 ? 0xd035 : 0xd036, dx > 0 ? dx : -dx);
    if (dy) wr(dy > 0 ? 0xd038 : 0xd037, dy > 0 ? dy : -dy);
}

void wide_reset_ledge(void) {
    grip.phase = 0;
}

int wide_ledge_frame(void) {
    if (grip.phase <= 0 || rd(0xd020) != 7) return -1;
    /* Phase 1 is the idle grip. Each pull-up drawing spans four updates. */
    return (grip.phase + 2) / 4;
}

static int catch_ledge(unsigned keys, unsigned pose) {
    unsigned side = keys & (left_key | right_key);
    if ((side != right_key && side != left_key) || (keys & down_key) ||
        (buttons_held & 512)) return 0;
    /* Jump and spin share the World arc. $55 is the start of its level
       apex. A higher jump that clears the edge can continue over it. */
    if (pose != 7 && !((pose == 1 || pose == 2) && rd(0xd026) >= 0x55)) return 0;
    if ((rd(0xff81) & 1) && ((pose == 2 && (rd(0xd045) & 8)) ||
                             (pose == 7 && rd(0xd049)))) return 0;

    int direction = side == right_key ? 1 : -1;
    int x = position(0xffc2), y = position(0xffc0);
    int front = x + (direction > 0 ? 12 : 3);
    int edge = ((front + 4 * direction) & ~7) + (direction < 0 ? 8 : 0);
    if (direction > 0 ? front >= edge : front < edge) return 0;
    int hanging_x = hang_x(edge, direction);
    int hand_y = y - hand_offset;
    for (int top = (hand_y - 4 + 7) & ~7; top <= hand_y + 4; top += 8) {
        if (!can_hang(edge, top, direction)) continue;
        int lip = edge - (direction < 0);
        if (!inside_room(direction > 0 ? hanging_x + 3 : lip, top - 1,
                         direction > 0 ? lip : hanging_x + 12, top + hand_offset + foot_offset))
            continue;
        grip.edge = edge;
        grip.top = top;
        grip.direction = direction;
        grip.phase = 1;
        grip.holding_away = 0;
        wr(0xd020, 7);
        wr(0xd02b, direction > 0);
        wr(0xd00f, 0);  /* spin momentum */
        wr(0xd024, 0);  /* start a subsequent drop at the top of the fall arc */
        wr(0xd049, 0);  /* unmorph jump window */
        move_to(hanging_x, top + hand_offset);
        return 1;
    }
    return 0;
}

/* Enter the World airborne pose directly. Its handler moves Samus on this
   update and owns the ceiling collision, steering and remainder of the arc. */
static void jump_from_ledge(int spin) {
    unsigned high = rd(0xd045) & 2;
    unsigned arc = spin ? (high ? 0x21 : 0x31) : 0x40;
    if (rd(0xd048)) arc += 0x10;
    wr(0xd026, arc);
    wr(0xd020, spin ? 2 : 1);
    if (spin) {
        wr(0xd02b, grip.direction < 0);
        wr(0xd00f, -grip.direction);
    }
    wr(0xcec0, spin && high ? 2 : 1);
    wide_reset_ledge();
}

unsigned wide_update_ledge(void) {
    if (!wide_ledge_enabled) return 0;
    unsigned keys = rd(0xff80), pose = rd(0xd020);
    if (!wide_playfield() || rd(0xd063) || rd(0xc463)) return 0;
    if (grip.phase < 0) {
        /* Water can slow the fall. Rearm when the hand clears this lip. */
        if (pose == 7 && within_reach(position(0xffc2), hang_x(grip.edge, grip.direction), 3) &&
            within_reach(position(0xffc0), grip.top + hand_offset, 4)) return 0;
        wide_reset_ledge();
    }
    if (!grip.phase) return catch_ledge(keys, pose);
    if (pose != 7) {
        wide_reset_ledge();
        return 0;
    }
    unsigned toward = grip.direction > 0 ? right_key : left_key;
    unsigned away = grip.direction > 0 ? left_key : right_key;
    if (!can_hang(grip.edge, grip.top, grip.direction)) {
        grip.phase = -1;
        return 0;
    }
    if (grip.phase == 1) {
        unsigned pressed = rd(0xff81);
        if ((pressed & jump_key) && !(keys & (toward | down_key))) {
            jump_from_ledge(keys & away);
            return 0;
        }
        /* Hold Away to line up a spin jump. Tapping and releasing it
           still drops Samus, and Down releases the grip immediately. */
        if ((keys & down_key) || (grip.holding_away && !(keys & away))) {
            grip.phase = -1;
            return 0;
        }
        grip.holding_away = keys & away;
        if (!(pressed & (jump_key | up_key | toward))) return 1;
    }
    if (!can_climb()) {
        if (grip.phase == 1) return 1;
        grip.phase = -1;
        return 0;
    }
    int step = grip.phase++;
    int rise = (step < lift_steps ? step : lift_steps) * 3;
    int inset = step > lift_steps ? (step - lift_steps) * 2 : 0;
    move_to(hang_x(grip.edge, grip.direction) + inset * grip.direction,
            grip.top + hand_offset - rise);
    if (step == lift_steps + cross_steps) {
        wide_reset_ledge();
        wr(0xd020, 0);
        wr(0xd022, 0);
    }
    return 1;
}
