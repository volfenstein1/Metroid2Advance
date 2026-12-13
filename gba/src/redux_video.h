/* Included only by the Redux renderer. All color data is generated from the
   local mod sources. The World cartridge owns gameplay RAM and save data. */
#include "redux_colors.h"


static const uint8_t *bg_ids;
static unsigned active_colors = set_Title;
static uint16_t obj_banks[256] __attribute__((section(".ewram")));

static unsigned world_word(unsigned addr) {
    return rd(addr) | (rd(addr + 1) << 8);
}

/* Keep original bitplanes available to cartridge logic. Compare the live
   tile before substituting art: boots, rolling upgrades, explosions and
   credits all reuse the same VRAM slots. */
static const uint32_t *pose_display[0x7b] __attribute__((section(".ewram")));
static uint16_t pose_bank[0x7b] __attribute__((section(".ewram")));

static __attribute__((noinline)) uint32_t sprite_masked_row(unsigned tile, unsigned row, unsigned mask) {
    tile += row >> 3;
    row &= 7;
#ifdef WIDE_HUD
    if (active_colors==set_Credits && tile<sizeof ending_banks)
        return ending_rows[8*tile+row] & ~(15u*expand_planes(mask, 0));
#endif
    if (tile < 0x7b && pose_display[tile])
        return pose_display[tile][row] & ~(15u*expand_planes(mask, 0));
    const uint8_t *src = ram + 16*tile + 2*row;
    return expand_planes(src[0] & ~mask, src[1] & ~mask);
}

static int tile_matches(const uint8_t *live, const uint8_t *expected) {
    for (unsigned i = 0; i < 16; i += 4) {
        uint32_t a, b;
        __builtin_memcpy(&a, __builtin_assume_aligned(live+i,4), 4);
        __builtin_memcpy(&b, __builtin_assume_aligned(expected+i,4), 4);
        if (a != b) return 0;
    }
    return 1;
}

static const uint8_t *recolored_tile(unsigned slot, const uint8_t *live) {
    unsigned mode = rd(0xff9b);
    if (mode <= 1 && slot >= 0xed && slot <= 0xfd)
        return title_object_tiles + 16*(slot-0xed);
    if (slot < 0x7b) {
        pose_display[slot] = 0;
        if (!pose_used[slot] || mode < 2 || mode == 7 || mode >= 0x13) return live;
        unsigned varia = rd(0xd045) & 0x40;
        const struct suit_patch *patch = varia ? patches_samusVariaSuit : patches_samusPowerSuit;
        unsigned items = rd(0xd045);
        unsigned upgrade = (slot == 0x59 || slot == 0x5a || slot == 0x69 || slot == 0x6a)
            ? (items & 16) >> 2 : (items & 12) >> 2;
        if (upgrade) {
            /* Each equipment variant has a top and a bottom tile strip. */
            patch += 2*(upgrade-1);
            for (unsigned i = 0; i < 2; ++i) {
                unsigned index = slot - patch[i].first;
                if (index >= patch[i].count) continue;
                const uint8_t *expected = cartridge + patch[i].address + 16*index;
                if (tile_matches(live, expected)) {
                    pose_display[slot] = patch[i].rows + 8*index;
                    pose_bank[slot] = patch[i].banks[index] << 12;
                    return live;
                }
            }
        }
        const uint8_t *expected = cartridge + 16*slot +
            (varia ? addr_samusVariaSuit : addr_samusPowerSuit);
        if (tile_matches(live, expected)) {
            pose_display[slot] = (varia ? pose_samusVariaSuit : pose_samusPowerSuit) + 8*slot;
            pose_bank[slot] = (varia ? obj_samusVariaSuit : obj_samusPowerSuit)[slot] << 12;
        }
        return live;
    }
    if (slot < 256 || mode < 2 || mode == 7 || mode >= 0x13) return live;
    static uint32_t last_key;
    static const uint8_t *sheet;
    unsigned src = world_word(0xd80b);
    uint32_t key = (world_word(0xd80d) << 16) | src;
    if (key != last_key) {
        sheet = terrain_art(key);
        last_key = key;
    }
    if (!sheet) return live;
    unsigned tile = slot-256;
    if (src >= 0x6800 && rd(0xd80a) == 7 && tile >= 83) return live;
    const uint8_t *expected = cartridge + rd(0xd80a)*0x4000 + (src & 0x3fff);
    return tile_matches(live, expected+16*tile) ? sheet+16*tile : live;
}

static unsigned restored_colors(unsigned family) {
    int x = rd(0xffc3), y = rd(0xffc1);
    unsigned best = 32, result = __builtin_ctz(family);
    for (unsigned i = 0; i < sizeof entrances / sizeof entrances[0]; i++) {
        const uint8_t *entry = entrances[i];
        if (entry[0] != rd(0xd058) || !(family & (1u << entry[2]))) continue;
        int dx = x - (entry[1] & 15), dy = y - (entry[1] >> 4);
        unsigned distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        if (distance < best) { best = distance; result = entry[2]; }
    }
    return result;
}

static int select_redux_colors(void) {
    static unsigned area, table_old, last_sprite_key;
    unsigned table = world_word(0xd80d), mode = rd(0xff9b);
    unsigned door = world_word(0xd08e);
    const uint8_t *ids = area_tiles(table);
    unsigned next;
    if (mode <= 1 || mode == 7) {
        next = set_Title;
        ids = 0;
        area = set_surface;
        table_old = 0;
    } else if (mode == 0x13) {
        next = set_Credits;
        ids = credits_tiles;
    } else {
        unsigned family = area_family(table);
        if (door < sizeof door_colors && door_colors[door] != 255) {
#ifdef WIDE_HUD
            /* The door index describes the destination while its source
               is still on screen. Switch lighting under the black frame. */
            if (!rd(0xd00e) || rd(0xd07e)==0xff || table!=table_old)
#endif
                area = door_colors[door];
        }
        else if (table != table_old && !(family & (1u << area)))
            area = restored_colors(family);
        if (table == 0x5280 && !rd(0xd821)) area = set_surfaceNight;
        table_old = table;
        next = area;
    }
    int changed = ids != bg_ids;
#ifdef WIDE_HUD
    /* World loads one fixed ending sheet. Publish its recolored copy after
       the LCD-off transfer, once per entry into credits. */
    if (next==set_Credits && active_colors!=set_Credits) {
        REG32(0xd4)=(unsigned)ending_rows;
        REG32(0xd8)=0x06010000;
        REG32(0xdc)=0x84000000 | (sizeof ending_rows/4);
        (void)REG32(0xdc);
    }
#endif
    active_colors = next;
    bg_ids = ids;
    unsigned enemy = world_word(0xd808);
    unsigned varia = rd(0xd045) & 0x40;
    unsigned suitless = rd(0xd099) < 3 && rd(0xd097) >= 5;
    unsigned key = enemy | (varia << 10) | (suitless << 17) | (next << 18);
    unsigned beam = rd(0xd055), missiles = rd(0xd04d) == 8;
    key |= (beam << 24) | (missiles << 28) | 0x80000000u; /* zero means uninitialized */
    if (key == last_sprite_key) return changed;
    last_sprite_key = key;
    const uint8_t *foes = enemy_tiles(enemy);
    const uint8_t *samus = varia ? obj_samusVariaSuit : obj_samusPowerSuit;
    for (unsigned i = 0; i < 256; i++) {
        unsigned id;
        if (next == set_Title) id = i >= 0xed && i <= 0xfd ? title_object_banks[i-0xed] : 0;
        else if (next == set_Credits) {
#ifdef WIDE_HUD
            id=i<sizeof ending_banks ? ending_banks[i] : 7; /* ending timer */
#else
            if (suitless && i < sizeof obj_creditsSprTilesSuitless) id = obj_creditsSprTilesSuitless[i];
            else id = i < sizeof obj_creditsSprTilesVaria ? obj_creditsSprTilesVaria[i] : 0;
#endif
        } else if (i >= 0xf0) {
            id = obj_commonItems[i-0xf0];
#ifdef WIDE_HUD
            /* The Queen's 80-tile sheet also occupies the usual item slots. */
            if (next == set_queen && foes == obj_queenSPR) id = foes[i-0xb0];
#endif
        } else if (i >= 0xb0) id = foes[i-0xb0];
        else if (i < 0x7b) id = samus[i];
        else id = obj_hud[i-0x7b+0xb];
        obj_banks[i] = id << 12;
    }
    if (next != set_Title && next != set_Credits) {
        const uint8_t *cannon = missiles ? obj_cannonMissile : obj_cannonBeam;
        obj_banks[8] = cannon[0] << 12;
        obj_banks[9] = cannon[1] << 12;
        static const uint8_t *const shots[] = {obj_beamIce, obj_beamWave, obj_beamSpazer, obj_beamPlasma};
        if (beam >= 1 && beam <= 4) {
            obj_banks[0x7e] = shots[beam-1][0] << 12;
            obj_banks[0x7f] = shots[beam-1][1] << 12;
        }
    }
    return changed;
}

/* The static title uses its own tiles and map. The original sprite layer
   continues to animate the menu, file selector and shooting star. */
static unsigned title_loaded;
static void present_title(void) {
    if (rd(0xff9b) != 1) { title_loaded = 0; return; }
    if (!title_loaded) {
        REG32(0xd4) = (unsigned)title_background;
        REG32(0xd8) = 0x06008000;
        REG32(0xdc) = 0x84000000 | (sizeof title_background / 4);
        (void)REG32(0xdc);
        volatile uint16_t *map = (volatile uint16_t *)0x0600d000;
#ifdef WIDE_HUD
        enum { columns = 30, rows = 20 };
#else
        enum { columns = 20, rows = 18 };
#endif
        for (unsigned y = 0; y < rows; y++)
            for (unsigned x = 0; x < columns; x++) map[32*y+x] = title_entries[columns*y+x];
        title_loaded = 1;
    }
    REG16(0x08) = 3 | (2<<2) | (1<<7) | (26<<8);
    REG16(0x48) = 0x111a;
#ifdef WIDE_HUD
    REG16(0x42) = 240;
    REG16(0x46) = 160;
    REG16(0x10) = REG16(0x12) = 0;
#endif
}

static unsigned bg_bank(unsigned tile) {
    if (!bg_ids) return 0;
    unsigned bank = bg_ids[tile];
    if (active_colors == set_Title && bank >= 6) bank = 0;
    return bank << 12;
}

static void redux_palette(volatile uint16_t *dest, unsigned packed, unsigned bank) {
    const uint16_t *colors = color_sets[active_colors] + 4*bank;
#ifdef WIDE_HUD
    static const uint16_t ice[] = {0, 0x7fb7, 0x726a, 0x3d24};
    if (bank==9 && active_colors>set_Credits) colors=ice;
#endif
    /* World uses $93 in normal play: black, highlight, midtone, shadow. */
    for (unsigned i = 0; i < 4; i++, packed >>= 2)
        dest[i] = colors[((packed & 3) + 1) & 3];
}

#ifdef WIDE_HUD
/* Enemy metasprites carry their own hit/freeze state in unused DMG bits. */
static __attribute__((noinline)) unsigned alternate_obj_bank(unsigned tile,unsigned attr,unsigned bank) {
    if (active_colors<=set_Credits) return bank | 0x8000;
    if (attr&2) return 0x1000; /* Redux ice material */
    if ((attr&1) || (active_colors==set_queen && tile>=0xb0)) return bank|0x8000;
    if (tile<0x7b) return bank<0x5000 ? bank : bank | 0x8000;
    return bank==0x3000 ? 0x1000 : 0xa000;
}

static inline unsigned wide_obj_bank(unsigned tile, unsigned attr) {
    unsigned bank=tile<0x7b && pose_display[tile] ? pose_bank[tile] : obj_banks[tile];
    /* The base palette can cancel the stun bit; retain the freeze marker. */
    if (!(attr&18)) return bank;
    return alternate_obj_bank(tile,attr,bank);
}

static void damage_ramp(volatile uint16_t *dest, unsigned material, unsigned packed) {
    const uint16_t *ramp=color_sets[active_colors]+4*material;
    for (unsigned i=0; i<4; i++,packed>>=2) {
        unsigned c=ramp[((packed&3)+1)&3];
        /* Lift each material toward amber, retaining its original shading.
           Black also carries the cartridge's door blackout. */
        if (c) {
            unsigned r=(c&31), g=(c>>5)&31, b=c>>10;
            c=((3*r+31)/4) | (((3*g+25)/4)<<5) | (((3*b+9)/4)<<10);
        }
        dest[i]=c;
    }
}
#endif

#ifdef WIDE_HUD
static uint16_t queen_body_flash[4] __attribute__((section(".ewram")));
#endif

static void upload_redux_colors(void) {
    static unsigned previous;
    unsigned bg = rd(0xff47), obj = rd(0xff48), flash = rd(0xff49);
    unsigned key = bg | (obj << 8) | (flash << 16) | (active_colors << 24);
    if (key == previous && active_colors != set_queen) return;
#ifdef WIDE_HUD
    unsigned changed=previous!=key;
#endif
    previous = key;
    /* One World tile may contain both armor and visor after retiling.
       Store Redux's cannon and visor ramps in spare entries of armor bank 5. */
    for (unsigned i = 1; i <= 2; i++) {
        redux_palette(OBJ_PALETTE + 16*5 + 4*i, obj, 13+i);
#ifdef WIDE_HUD
        if (active_colors<=set_Credits)
#endif
            redux_palette(OBJ_PALETTE + 16*13 + 4*i, flash, 11);
    }
    for (unsigned i = 0; i < 8; i++) {
        redux_palette(BG_PALETTE + 16*i + 1, bg, i);
        redux_palette(OBJ_PALETTE + 16*i, obj, 8+i);
#ifdef WIDE_HUD
        if (active_colors<=set_Credits)
#endif
            redux_palette(OBJ_PALETTE + 16*(8+i), flash, i == 3 ? 9 : 11);
    }
#ifdef WIDE_HUD
    if (active_colors==set_Credits) {
        for (unsigned material=0;material<6;material++) {
            unsigned offset=16*(1+material/4)+4*(material%4);
            redux_palette(OBJ_PALETTE+offset,obj,8+material);
            redux_palette(OBJ_PALETTE+128+offset,flash,8+material);
        }
    }
    if (changed && active_colors>set_Credits) {
        for (unsigned i=0;i<8;i++) {
            /* Only the Queen uses enemy material 2. Elsewhere this bank
               remains available for the original alternate-palette effects. */
            if (i==2 && active_colors!=set_queen) redux_palette(OBJ_PALETTE+16*10,flash,11);
            else damage_ramp(OBJ_PALETTE+16*(8+i),8+i,obj);
        }
        if (active_colors==set_queen) damage_ramp(queen_body_flash,0,0x93);
        for (unsigned i=1;i<=2;i++) damage_ramp(OBJ_PALETTE+16*13+4*i,13+i,obj);
    }
#endif
}
