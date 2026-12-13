#include "wide_gameplay.h"
#include "diagonal_art.h"

enum { player_tile = 512, shot_tile = 576 };
_Static_assert(sizeof ledge_samusPowerSuit == 4 * LEDGE_FRAMES * 256 * sizeof(uint32_t),
               "ledge frames must be 32x64 objects");

/* Keep corner sensing at World's one-pixel resolution. The second pass
   needs its own rollback origin, while the camera needs the total movement. */
unsigned wide_spider_return(void) {
    static uint8_t pending __attribute__((section(".ewram")));
    static uint8_t previous[4] __attribute__((section(".ewram")));
    static uint8_t speed[4] __attribute__((section(".ewram")));
    if (pending) {
        for (unsigned i=0;i<4;i++) {
            wr(0xd027+i,previous[i]);
            wr(0xd035+i,rd(0xd035+i)+speed[i]);
        }
        pending=0;
    } else if (wide_playfield() && rd(0xd020)==11 && rd(0xd043) && (rd(0xff97)&3)) {
        for (unsigned i=0;i<4;i++) {
            previous[i]=rd(0xd027+i);
            speed[i]=rd(0xd035+i);
            wr(0xd035+i,0);
        }
        wr(0xd027,rd(0xffc2)); wr(0xd028,rd(0xffc3));
        wr(0xd029,rd(0xffc0)); wr(0xd02a,rd(0xffc1));
        pending=1;
        return 0x1083; /* World poseFunc_spiderRoll, with the caller still stacked. */
    }
    return pop();
}

unsigned aim_enabled(void) {
    unsigned pose = rd(0xd020);
    return (buttons_held & 512) && wide_ledge_frame() < 0 && rd(0xff9b) == 4 && !rd(0xd00e) &&
           (pose <= 4 || pose == 7 || pose == 9 || pose == 10);
}

static unsigned frame_index(void) {
    unsigned pose = rd(0xd020), frame = 0;
    if (pose == 3) frame = 1 + ((rd(0xd022) < 48) ? rd(0xd022) >> 4 : 0);
    else if (pose == 4) frame = 5;
    else if (pose != 0) frame = 4;
    unsigned left = !rd(0xd02b), down = !!(buttons_held & AIM_DOWN);
    return frame + 6*(left + 2*(down + 2*(rd(0xd04d) == 8)));
}

/* Half-open bounds within the projected 64x64 diagonal OBJ. */
const uint8_t *wide_aim_bounds(unsigned tile) {
    return tile < 48 ? bounds_samusPowerSuit + 4*tile : bounds_samusVariaSuit + 4*(tile-48);
}

unsigned emit_wide_pose(void) {
    int grip = wide_ledge_frame();
    if (grip < 0 && !aim_enabled()) return 0;
    unsigned varia = !!(rd(0xd045) & 64);
    unsigned tile = grip >= 0 ? varia * LEDGE_FRAMES + grip : frame_index() + varia * 48;
    if (grip >= 0 && rd(0xd04d) == 8) tile += 2 * LEDGE_FRAMES;
    unsigned style = grip >= 0 ? LEDGE_BODY_FLAG | (!rd(0xd02b) ? 32 : 0) : 0;
    unsigned i = rd(0xff8d);
    if (i < 160) {
        wr(0xc000+i, rd(0xffc4));
        wr(0xc001+i, rd(0xffc5));
        wr(0xc002+i, tile);
        wr(0xc003+i, WIDE_BODY | style | (rd(0xffc7) ? 16 : 0) | (rd(0xd057) ? 0 : 128));
        wr(0xff8d, i+4);
    }
    return 1;
}

void init_aim_shot(unsigned slot) {
    /* The original uses bytes 0..5 of each 16-byte projectile slot. */
    unsigned aim = aim_enabled();
    wr(slot+6, aim ? ((buttons_held & AIM_DOWN) ? 2 : 1) : 0);
    if (!aim) return;
    unsigned frame = frame_index();
    int x = aim_muzzles[2*frame], y = aim_muzzles[2*frame+1];
    if (rd(0xd04d) == 4) {
        int spacing = ((int)(slot & 0x30)/16-1)*6;
        x += rd(0xd02b) ? spacing : -spacing;
        y += (buttons_held & AIM_DOWN) ? spacing : -spacing;
    }
    /* World origin to body center, plus OAM bias, minus half a shot. */
    wr(0xff98, 12+x);
    wr(0xff9a, 22+y);
    wr(0xff99, rd(0xd02b) ? 1 : 2);
    wr(slot+7, 128);
    wr(slot+8, 128);
}

void rotate_aim_motion(unsigned position) {
    unsigned slot = position-2, aim = rd(slot+6);
    if (aim != 1 && aim != 2) return;
    int dx = (int8_t)(rd(0xff9a)-rd(position+1));
    int dy = (int8_t)(rd(0xff99)-rd(position));
    unsigned right = rd(slot+1) == 1;
    int carry_x = right ? (int)rd(0xd035) : -(int)rd(0xd036);
    int carry_y = aim == 2 ? (int)rd(0xd038) : -(int)rd(0xd037);
    dx -= carry_x;
    int slope = right == (aim == 2) ? 1 : -1;
    /* Rotate the weapon's own displacement, including Wave and Spazer
       offsets. Keep its fractional movement between simulation ticks. */
    int fx = (dx-slope*dy)*181 + rd(slot+7);
    int fy = (dy+slope*dx)*181 + rd(slot+8);
    wr(0xff9a, rd(position+1) + carry_x + (fx >> 8));
    wr(0xff99, rd(position) + carry_y + (fy >> 8));
    wr(slot+7, fx);
    wr(slot+8, fy);
}

void mark_aim_shot(unsigned position) {
    unsigned aim = rd(position+3); /* HL points to slot X, at offset 3. */
    if (aim == 1 || aim == 2) wr(0xffc7, AIM_SHOT | (rd(position-2) == 2 ? 32 : 0) | (aim == 2 ? 64 : 0));
}

void show_wide_sprite(volatile uint16_t *entry, const uint8_t *obj, unsigned bank, int y_offset) {
    unsigned attr = obj[3], tile = obj[2];
    int x = wide_sprite_x(obj[1]), y = (int)obj[0]-8+y_offset;
    if ((attr & 15) == WIDE_BODY) {
        static unsigned cached;
        unsigned ledge = (attr & LEDGE_BODY_FLAG) && tile < 4 * LEDGE_FRAMES;
        unsigned facing_offset = ledge && (attr & 32) ? LEDGE_FRAMES : 0;
        unsigned key = tile + 1 + (ledge ? 96 + 4*facing_offset : 0);
        if (cached != key) {
            unsigned weapon_offset = ledge && tile >= 2 * LEDGE_FRAMES ? 2 * LEDGE_FRAMES : 0;
            tile -= weapon_offset;
            unsigned count = ledge ? LEDGE_FRAMES : 48;
            unsigned words = ledge ? 256 : 512;
            const uint32_t *sheet = ledge
                ? (tile < count ? ledge_samusPowerSuit : ledge_samusVariaSuit)
                : (tile < count ? aim_samusPowerSuit : aim_samusVariaSuit);
            unsigned index = (tile < count ? tile : tile - count) + facing_offset + weapon_offset;
            const uint32_t *frame = sheet + words * index;
            volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + player_tile*8;
            for (unsigned i = 0; i < words; i++) dst[i] = frame[i];
            cached = key;
        }
        entry[0] = ((y-32) & 255) | (ledge ? 2u << 14 : 0);
        entry[1] = ((x - (ledge ? 16 : 32)) & 511) | (3u << 14);
        entry[2] = player_tile | (5u << 12) | ((attr & 16) << 11) | ((attr & 128) << 4);
    } else {
        /* Rotate the equipped beam or missile artwork into an 8x8 diagonal. */
        const volatile uint32_t *src = (const volatile uint32_t *)0x06010000 + 8*tile;
        unsigned dest = shot_tile + (tile == 0x98);
        volatile uint32_t *dst = (volatile uint32_t *)0x06010000 + 8*dest;
        for (int row = 0; row < 8; ++row) {
            unsigned bits = 0;
            for (int col = 0; col < 8; ++col) {
                int sx = (181*(col-row) + 1024) >> 8;
                int sy = (181*(col+row-7) + 1024) >> 8;
                if ((unsigned)sx < 8 && (unsigned)sy < 8)
                    bits |= ((src[sy] >> (4*sx)) & 15) << (4*col);
            }
            dst[row] = bits;
        }
        entry[0] = y & 255;
        entry[1] = (x & 511) | ((attr & 96) << 7);
        entry[2] = dest | bank;
    }
}
