/* Native presentation only. Original camera coordinates, actor slots and
   the 32x32 scrolling World tilemap stay under cartridge control. */
enum { hud_tile = 400, hud_oam = 80, hud_slots = 18 };
enum { glyph_e = 10, glyph_n, missile_outline, missile_filled, tank_full, tank_empty };
static const uint8_t hud_shapes[][7] = {
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {6,8,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
    {14,17,17,15,1,2,12}, {31,16,16,30,16,16,31}, {17,25,25,21,19,19,17},
    {4,10,10,10,17,31,10}, {4,14,14,14,31,31,10},
    {0,0,31,31,31,0,0}, {0,0,31,17,31,0,0}
};

/* The room stays visible while saving, during the suit dissolve, and
   while World waits for the death sound before loading Game Over. */
static unsigned shows_room(unsigned mode) {
    return (mode >= 4 && mode <= 6) || mode == 9;
}

static __attribute__((noinline)) unsigned shows_wide_objects(void) {
    return shows_room(rd(0xff9b)) && rd(0xd08b)!=0x11 && !rd(0xd00e);
}

static unsigned hud_playing(void) {
    unsigned mode = rd(0xff9b);
    return mode == 8 || shows_room(mode);
}

/* Tile IDs here are existing non-solid background details in each World
   tileset. BG3 points into the same character block and palette as BG0. */
enum scenery { NONE, SURFACE, ROCK, OUTER_RUINS, INNER_RUINS, LAVA, ROOTS, LAB };
static enum scenery room_scenery(void) {
    if (!shows_room(rd(0xff9b)) || rd(0xd08b)==0x11) return NONE;
    switch (world_word(0xd80d)) {
    case 0x5280: return SURFACE;
    case 0x5080: return ROCK;
    case 0x57bc: return OUTER_RUINS;
    case 0x4a80: return INNER_RUINS;
    case 0x5480: case 0x5594: case 0x56a8: return LAVA;
    case 0x4880: return ROOTS;
    case 0x4c80: return LAB;
    default: return NONE;
    }
}

static const uint8_t detail_tiles[][256] = {
    [SURFACE]     = {[0xe4 ... 0xe5]=1},
    [ROCK]        = {[0x78 ... 0x7b]=1, [0x7c ... 0x7f]=2},
    [OUTER_RUINS] = {[0x74 ... 0x77]=1, [0x78 ... 0x7b]=2},
    [INNER_RUINS] = {[0x67]=2, [0x78 ... 0x79]=1},
    [ROOTS]       = {[0x69]=2, [0x78 ... 0x7b]=1},
    [LAB]         = {[0x75]=2, [0x76 ... 0x77]=1},
    [LAVA]        = {[0x46]=2}
};

/* BG0 draws solid terrain, BG1 the cartridge window, BG2 middle scenery
   and BG3 the far scenery. Equal BG priorities break in BG number order. */
enum { MIDDLE, FAR };
struct scenery_plane {
    uint16_t map[1024];
    unsigned left, top, dirty, scroll;
};
static struct {
    struct scenery_plane plane[2];
    uint16_t entry[256];
    uint8_t hidden[512];
    unsigned key, anchor, seed, edge_key, edge_counts, edge_walls;
} distant __attribute__((section(".ewram"), aligned(4)));

/* A World warp rebases the camera before scrolling. The terrain behind
   the doorway still belongs to the outgoing bank until it leaves view. */
static struct {
    unsigned direction, source_bank, source_x, source_y, origin_x, origin_y, progress;
} crossing __attribute__((section(".ewram")));

static void track_crossing(unsigned bank,unsigned cx,unsigned cy) {
    unsigned d=rd(0xd00e);
    if (!d || rd(0xff9b)!=4) { crossing.direction=0; return; }
    unsigned t=d==1 ? cx-176 : d==2 ? 80-cx : d==4 ? 72-cy : cy-192;
    t&=255;
    unsigned x=(cx+(d==1 ? -t+80 : d==2 ? t-80 : 0))&4095;
    unsigned y=(cy+(d==8 ? -t+64 : d==4 ? t-72 : 0))&4095;
    if (crossing.direction!=d) {
        crossing.source_bank=bank;
        crossing.source_x=x;
        crossing.source_y=y;
    } else if (crossing.origin_x!=x || crossing.origin_y!=y || (distant.key>>16)!=bank) {
        /* WRAM's live tilemap survives a warp. A whole-screen coordinate
           change also leaves both 256px parallax rings aligned in VRAM. */
        unsigned table=world_word(0xd80d);
        if (distant.key && (distant.key&65535)==table && rd(0xd07e)==0x93) {
            unsigned sx=x-crossing.origin_x, sy=y-crossing.origin_y;
            distant.key=(bank<<16)|table;
            distant.anchor+=sx;
            for (unsigned depth=MIDDLE;depth<=FAR;depth++) {
                distant.plane[depth].left=(distant.plane[depth].left+(sx>>4))&255;
                distant.plane[depth].top=(distant.plane[depth].top+(sy>>4))&255;
            }
            distant.edge_key=0;
        }
    }
    crossing.direction=d;
    crossing.origin_x=x;
    crossing.origin_y=y;
    crossing.progress=t;
}

/* Keep the 160-line presentation camera inside the authored room. The
   gameplay camera still uses its original limits and drives collision. */
int view_x_offset __attribute__((section(".ewram")));
int view_y_offset __attribute__((section(".ewram")));
static int room_y_offset(unsigned bank,unsigned cy) {
    unsigned screen=(rd(0xffc9)<<4)|(rd(0xffcb)&15);
    unsigned flags=cartridge[bank*0x4000+0x200+(screen&255)];
    int y=rd(0xffc8)+(int8_t)(cy-rd(0xffc8));
    unsigned t=crossing.progress;
    if (crossing.direction==4 && t<=144)
        return t<8 ? (int)t-8 : t>136 ? (int)t-136 : 0;
    if (crossing.direction==8 && t<=136)
        return t<16 ? 16-(int)t : t>128 ? 128-(int)t : 0;
    if ((flags&8) && y>176) return y-176;
    if ((flags&4) && y<80) return y-80;
    return 0;
}

/* Keep the display inside the room until moving it any farther would crop
   Samus's 64-pixel aiming sprite. Extend the wall across that last margin. */
static int room_x_offset(unsigned bank, unsigned cx) {
    unsigned d=crossing.direction, t=crossing.progress;
    int offset=0;
    if ((d==1 || d==2) && t<=160) {
        offset=t<40 ? 40-(int)t : t>120 ? 120-(int)t : 0;
        if (d==2) offset=-offset;
    } else {
        unsigned screen=(rd(0xffc9)<<4)|(rd(0xffcb)&15);
        unsigned flags=cartridge[bank*0x4000+0x200+(screen&255)];
        int x=rd(0xffca)+(int8_t)(cx-rd(0xffca));
        if ((flags&2) && x<120) offset=x-120;
        if ((flags&1) && x>136) offset=x-136;
    }
    if (!offset) return 0;
    int samus=120+(int8_t)(world_word(0xffc2)+8-cx);
    if (offset<0 && samus+offset<32) return samus>32 ? 32-samus : 0;
    if (offset>0 && samus+offset>208) return samus<208 ? 208-samus : 0;
    return offset;
}

/* Return the ROM screen for one streamed metatile. The tilemap itself
   stays on the cartridge's 256-pixel ring on both sides of the seam. */
static const uint8_t *screen_pointer(unsigned bank,unsigned x,unsigned y) {
    unsigned d=crossing.direction;
    if (d) {
        int dx=(int8_t)(x-(crossing.origin_x>>4));
        int dy=(int8_t)(y-(crossing.origin_y>>4));
        if ((d==1 && dx<0) || (d==2 && dx>=0) ||
            (d==8 && dy<0) || (d==4 && dy>=0)) {
            bank=crossing.source_bank;
            x+=(crossing.source_x>>4)-(crossing.origin_x>>4);
            y+=(crossing.source_y>>4)-(crossing.origin_y>>4);
        }
    }
    const uint8_t *layout=cartridge+bank*0x4000;
    unsigned screen=(y&240)|((x>>4)&15);
    unsigned ptr=layout[2*screen]|layout[2*screen+1]<<8;
    return ptr>=0x4000 && ptr<=0x7f00 ? layout+ptr-0x4000 : 0;
}

/* The bank F surface screens around the ship open onto the night sky.
   The 256px map ring repeats underground, so also check the world row. */
static inline __attribute__((target("arm"), always_inline)) unsigned open_surface_sky(unsigned x, unsigned y) {
    return x>=0x500 && x<0x800 && (y>>8)==7;
}

/* Seed the visible sky in screen-block order. Each DMA covers a whole
   row or the part of it on one side of a 256px world-screen boundary. */
static __attribute__((target("arm"))) void seed_surface_sky(unsigned left, unsigned top) {
    for (unsigned dy=0; dy<32; dy++) {
        unsigned y=(top*2+dy)&511;
        for (unsigned dx=0; dx<32;) {
            unsigned x=(left*2+dx)&511;
            unsigned n=32-(x&31);
            if (n>32-dx) n=32-dx;
            unsigned i=(y&31)*32+(x&31);
            volatile uint16_t empty=400;
            unsigned sky=open_surface_sky(x*8,y*8);
            REG32(0xd4)=(unsigned)(sky ? &landing_sky[i] : &empty);
            REG32(0xd8)=(unsigned)&distant.plane[FAR].map[i];
            REG32(0xdc)=0x80000000 | (sky ? 0 : 2<<23) | n;
            (void)REG32(0xdc);
            dx+=n;
        }
    }
}

static __attribute__((target("arm"), noinline)) void prepare_details(enum scenery style, unsigned bank, unsigned cx, unsigned cy) {
    unsigned table = world_word(0xd80d);
    unsigned key = bank<<16 | table;
    int reset = distant.key != key;
    if (reset) {
        distant.key = key;
        distant.anchor = cx;
        distant.seed = 1;
        const uint8_t *banks = area_tiles(table);
        for (unsigned t=0; t<256; t++) {
            unsigned id=t<128 ? t+256 : t;
            unsigned depth=detail_tiles[style][t];
            unsigned entry=id | (banks[t]<<12);
            distant.hidden[id]=depth;
            distant.entry[t]=entry;
        }
    }
    for (unsigned depth=MIDDLE; depth<=FAR; depth++) {
        struct scenery_plane *plane=&distant.plane[depth];
        int delta=(int)cx-(int)distant.anchor;
        unsigned px=distant.anchor+(delta >> (depth+1));
        plane->scroll=px-120;
        unsigned left=((px-120)&4095)>>4, top=((cy-80)&4095)>>4;
        if (reset) {
            plane->left=left;
            plane->top=top;
            plane->dirty=1;
            if (depth==FAR && style==SURFACE && bank==15) {
                seed_surface_sky(left,top);
            } else {
                uint16_t fill=style==LAVA ? (distant.entry[0x46]&0xf000) | (406+depth) : 400;
                volatile uint32_t pair=fill | ((unsigned)fill<<16);
                REG32(0xd4)=(unsigned)&pair;
                REG32(0xd8)=(unsigned)plane->map;
                REG32(0xdc)=0x85000000 | 512;
                (void)REG32(0xdc);
            }
            continue;
        }
        if (style==LAVA || (left==plane->left && top==plane->top)) continue;

        unsigned sky_plane = depth==FAR && style==SURFACE && bank==15;
        unsigned changed = 0;
        for (unsigned dy=0; dy<11; dy++) {
            unsigned y=(top+dy)&255;
            unsigned first=0, end=16;
            if (((y-plane->top)&255)<11) {
                int move=(int8_t)(left-plane->left);
                if (move >= 0 && move < 16) first=16-move;
                if (move < 0 && move > -16) end=-move;
            }
            const uint8_t *blocks=0;
            for (unsigned dx=first; dx<end; dx++) {
                unsigned x=(left+dx)&255;
                unsigned index=(y&15)*64+2*(x&15);
                /* The far surface layer contains only the repeating title
                   stars. Camera motion often exposes the very same map cells. */
                if (sky_plane) {
                    unsigned sky = open_surface_sky(x*16, y*16);
                    for (unsigned j=0; j<4; j++) {
                        unsigned i=index+(j&1)+(j>>1)*32;
                        unsigned entry=sky ? landing_sky[i] : 400;
                        if (plane->map[i] != entry) {
                            plane->map[i] = entry;
                            changed = 1;
                        }
                    }
                    continue;
                }
                if (dx==first || !(x&15)) blocks=screen_pointer(bank,x,y);
                const uint8_t *tiles=0;
                if (blocks) {
                    unsigned block=blocks[(y&15)*16+(x&15)];
                    tiles=ram+0x5a00+4*block;
                }
                for (unsigned j=0; j<4; j++) {
                    unsigned i=index+(j&1)+(j>>1)*32;
                    unsigned t=tiles ? tiles[j] : 0;
                    plane->map[i] = detail_tiles[style][t]==depth+1 ? distant.entry[t] : 400;
                }
            }
        }
        plane->left=left;
        plane->top=top;
        if (!sky_plane || changed) plane->dirty=1;
    }
}

/* Three 32x8 rings in the unused OBJ tiles after the HUD numerals.
   The near rim catches white light; the far rim is recessed teal. */
enum { recharge_frames = 36, recharge_tile = hud_tile + 16, recharge_obj = hud_oam + hud_slots };
static void init_recharge_art(void) {
    static const char *const ring[] = {
        "         ..............         ",
        "     ....              ....     ",
        "  ...                      ...  ",
        "..                            ..",
        "++                            ++",
        "  +++                      +++  ",
        "     ++++              ++++     ",
        "         ++++******++++         "
    };
    volatile uint32_t *tiles=(volatile uint32_t *)0x06010000 + recharge_tile*8;
    OBJ_PALETTE[11]=0x4e00;
    OBJ_PALETTE[12]=0x5be7;
    OBJ_PALETTE[13]=0x77fc;
    static const unsigned sample_step[]={512,342,256}; /* 32 source pixels into 16, 24 or 32. */
    for (unsigned phase=0;phase<3;phase++) {
        unsigned width=16+8*phase;
        for (unsigned y=0;y<8;y++) for (unsigned tile=0;tile<4;tile++) {
            uint32_t pixels=0;
            for (unsigned col=0;col<8;col++) {
                int x=(int)(8*tile+col)-(int)(32-width)/2;
                if ((unsigned)x>=width) continue;
                unsigned src=(x*sample_step[phase])>>8;
                char light=ring[y][src];
                unsigned ink=light=='.' ? 11 : light=='+' ? 12 : light=='*' ? 13 : 0;
                pixels |= ink<<(4*col);
            }
            tiles[phase*32+tile*8+y]=pixels;
        }
    }
}

static void draw_recharge(unsigned show) {
    volatile uint16_t *obj=OAM+4*recharge_obj;
    unsigned age=255-rd(0xd088); /* World save-confirmation timer */
    if (!show || age>=recharge_frames || rd(0xff9b)!=4 || rd(0xd00e)) {
        obj[0]=0x200;
        return;
    }
    unsigned slot=rd(0xd0a3);
    if (slot>=3) { obj[0]=0x200; return; }
    unsigned file=0xa000+64*slot;
    /* Follow the saved spot as the camera moves, even if Samus walks off. */
    int x=(int)world_word(file+10)-(int)world_word(0xffca)+120+8-16+view_x_offset;
    int y=(int)world_word(file+8)-(int)world_word(0xffc8)+80+view_y_offset+24-(int)age;
    if (x<=-32 || x>=240 || y<=-8 || y>=160) { obj[0]=0x200; return; }
    unsigned phase=age<4 || age>=32 ? 0 : age<8 || age>=28 ? 1 : 2;
    obj[0]=(y&255)|(1u<<14);
    obj[1]=(x&511)|(1u<<14);
    obj[2]=recharge_tile+4*phase;
}

#include "wide_ambient.h"

enum { mini_tile=440, mini_marker_tile=456, mini_marker_obj=104, mini_bank=4,
       mini_background=8, mini_grid, mini_fill, mini_outline, mini_passage, mini_marker };

static void init_minimap(void) {
    static const uint16_t swatches[]={survey_black,survey_blue,survey_light_blue,survey_blue,survey_green,survey_white};
    for (unsigned i=0;i<sizeof swatches/sizeof swatches[0];i++)
        OBJ_PALETTE[16*mini_bank+mini_background+i]=swatches[i];
    volatile uint32_t *tiles=(volatile uint32_t *)0x06010000+mini_tile*8;
    for (unsigned i=0;i<16*8;i++) tiles[i]=0;
    for (unsigned i=0;i<8;i++) tiles[(mini_marker_tile-mini_tile)*8+i]=mini_marker*0x11111111u;
}

/* Five 32x16 objects surround the cartridge's 160x8 message row. Their
   transparent centers leave the window lettering and blinking objects live. */
enum { save_border_tile = 464, save_border_obj = 106, save_border_parts = 5 };
static void init_save_border(void) {
    volatile uint32_t *tiles = (volatile uint32_t *)0x06010000 + save_border_tile*8;
    for (unsigned cap = 0; cap < 2; cap++) {
        for (unsigned y = 0; y < 16; y++) {
            for (unsigned tile = 0; tile < 4; tile++) {
                uint32_t row = 0;
                for (unsigned col = 0; col < 8; col++) {
                    unsigned x = cap ? 8*tile+col : 32;
                    unsigned edge = y < 8 ? y : 15-y;
                    if (x < edge) edge = x;
                    /* The pedestal ring's teal rim, with dark padding. */
                    unsigned ink = edge < 4 ? 8 : 0;
                    if (edge == 1) ink = 12;
                    row |= ink << (4*col);
                }
                tiles[cap*64 + (y/8*4+tile)*8 + y%8] = row;
            }
        }
    }
    for (unsigned i = 0; i < save_border_parts; i++) {
        volatile uint16_t *obj = OAM + 4*(save_border_obj+i);
        unsigned end = i == save_border_parts-1;
        obj[1] = (VIEW_X + 32*i) | (end << 12) | (2u << 14);
        obj[2] = save_border_tile + (i == 0 || end ? 8 : 0);
    }
}

static void show_save_border(unsigned show) {
    unsigned attr = show ? (1u << 14) | (VIEW_Y+128+8-4) : 0x200;
    volatile uint16_t *obj = OAM + 4*save_border_obj;
    if (*obj != attr)
        for (unsigned i = 0; i < save_border_parts; i++) obj[4*i] = attr;
}

static void init_wide_hud(void) {
    init_minimap();
    init_ambient();
    init_recharge_art();
    init_save_border();
    volatile uint32_t *stars = (volatile uint32_t *)0x06000000 + 401*8;
    for (unsigned i=0; i<sizeof landing_star_rows / sizeof *landing_star_rows; i++)
        stars[i] = landing_star_rows[i];
    volatile uint32_t *tiles = (volatile uint32_t *)0x06010000 + hud_tile*8;
    volatile uint16_t *edge_map = (volatile uint16_t *)0x0600f000;
    for (unsigned i = 0; i < 1024; i++) edge_map[i] = 400;
    OBJ_PALETTE[8] = 0x0421;
    OBJ_PALETTE[9] = 0x77df;
    OBJ_PALETTE[10] = 0x2ebf;
    for (unsigned g = 0; g < sizeof hud_shapes / sizeof hud_shapes[0]; g++) {
        unsigned ink = g >= missile_outline ? 10 : 9;
        for (unsigned y = 0; y < 8; y++) {
            unsigned bits = y < 7 ? hud_shapes[g][y] << 1 : 0;
            unsigned outline = bits | (bits << 1) | (bits >> 1);
            if (y) outline |= hud_shapes[g][y-1] << 1;
            if (y < 6) outline |= hud_shapes[g][y+1] << 1;
            uint32_t pixels = 0;
            for (unsigned x = 0; x < 7; x++) {
                unsigned bit = 64 >> x;
                unsigned color = (bits & bit) ? ink : (outline & bit) ? 8 : 0;
                pixels |= color << (4*x);
            }
            *tiles++ = pixels;
        }
    }
}

static void hud_char(unsigned slot, unsigned x, unsigned y, unsigned glyph) {
    volatile uint16_t *obj = OAM + 4*(hud_oam + slot);
    obj[0] = y;
    obj[1] = x;
    obj[2] = hud_tile + glyph;
}

/* Each room is an 8x8 Zero Mission HUD tile. The low four bits open
   continuous corridors. The next four cut a two-pixel door into a wall. */
static void minimap_tile(unsigned i,unsigned edges) {
    unsigned fill=edges&mini_visited ? mini_fill : mini_background;
    unsigned wall=edges&mini_visited ? mini_outline : mini_grid;
    unsigned doors=edges>>4;
    volatile uint32_t *tile=(volatile uint32_t *)0x06010000+8*(mini_tile+i);
    for (unsigned y=0;y<8;y++) {
        unsigned end=y==0 ? mini_north : y==7 ? mini_south : 0;
        uint32_t row;
        if (end && !(edges&end)) {
            row=wall*0x11111111u;
        } else {
            row=fill*0x11111111u;
            if (!(edges&mini_west)) row=(row&~15u)|wall;
            if (!(edges&mini_east)) row=(row&0x0fffffffu)|((uint32_t)wall<<28);
        }
        /* Each half of a door is two pixels deep, with a wall shoulder
           on either side of its two-pixel opening. */
        if (y>=2 && y<=5) {
            unsigned ink=(y==3 || y==4) ? mini_passage : wall;
            if (doors&mini_west) row=(row&0xffffff00u)|ink*0x11u;
            if (doors&mini_east) row=(row&0x00ffffffu)|ink*0x11000000u;
        }
        if ((y<2 && (doors&mini_north)) || (y>=6 && (doors&mini_south)))
            row=(row&0xff0000ffu)|wall*0x00100100u|mini_passage*0x00011000u;
        tile[y]=row;
    }
}

static void draw_minimap(unsigned show) {
    volatile uint16_t *marker=OAM+4*mini_marker_obj, *map=marker+4;
    uint16_t cells[mini_count];
    /* Publish the new survey once the destination has finished fading in. */
    enum mini_update update=show && rd(0xff9b)==4 && !rd(0xd00e) && rd(0xd07e)==0x93
        ? wide_minimap_cells(cells) : mini_hidden;
    if (update==mini_hidden) { marker[0]=map[0]=0x200; return; }
    if (update==mini_changed) {
        static uint16_t rendered[mini_count] __attribute__((section(".ewram")));
        for (unsigned i=0;i<mini_count;i++) {
            if (cells[i]+1==rendered[i]) continue;
            minimap_tile(i,cells[i]);
            rendered[i]=cells[i]+1;
        }
    }
    enum { map_x=240-2-8*mini_columns, map_y=2 };
    map[0]=map_y; map[1]=map_x|(2u<<14); map[2]=mini_tile|(mini_bank<<12);
    marker[0]=(rd(0xff97)&8) ? map_y+8*mini_player_row : 0x200;
    marker[1]=map_x+8*mini_player_col; marker[2]=mini_marker_tile|(mini_bank<<12);
}

static void draw_wide_hud(unsigned show) {
    static unsigned old_stats, old_counts;
    unsigned energy = rd(0xd084), ammo = world_word(0xd086);
    unsigned selected = rd(0xd04d) == 8;
    unsigned tanks = rd(0xd050), filled = rd(0xd085), count = rd(0xd09a);
    unsigned icon = 0x9a + ((rd(0xff97) >> 4) & 1);
    unsigned stats = energy | (ammo << 8) | (selected << 24) | (show << 25) | ((icon & 1) << 26);
    unsigned counts = tanks | (filled << 8) | (count << 16);
    unsigned title=rd(0xff9b)==1;
    if (title) {
        unsigned slot=rd(0xd0a3);
        tanks=wide_saved_tanks(slot);
        filled=slot<3 ? rd(0xa021+64*slot) : 0;
        stats=1u<<30;
        counts=tanks | (filled<<8);
    }
    if (stats == old_stats && counts == old_counts) return;
    old_stats = stats;
    old_counts = counts;
    for (unsigned i = 0; i < hud_slots; i++) OAM[4*(hud_oam+i)] = 0x200;
    if (title) {
        for (unsigned i=0;i<tanks;i++)
            hud_char(11+i,153+6*i,110,i<filled ? tank_full : tank_empty);
        return;
    }
    if (!show) return;
    hud_char(0,4,9,glyph_e);
    hud_char(1,10,9,glyph_n);
    hud_char(2,20,9,(energy >> 4));
    hud_char(3,26,9,(energy & 15));
    hud_char(4,4,19,selected ? missile_filled : missile_outline);
    if (ammo >> 8) hud_char(5,14,19,(ammo >> 8));
    hud_char(6,20,19,((ammo >> 4) & 15));
    hud_char(7,26,19,(ammo & 15));
    enum { counter_y=28 };
    /* World draws two copies of the live 8x8 tile and flips the right half. */
    for (unsigned half = 0; half < 2; ++half) {
        volatile uint16_t *obj = OAM + 4*(hud_oam + (half ? 17 : 8));
        obj[0] = counter_y;
        obj[1] = (220 + 8*half) | (half << 12);
        obj[2] = icon | obj_banks[icon];
    }
    hud_char(9,205,counter_y,(count >> 4));
    hud_char(10,211,counter_y,(count & 15));
    for (unsigned i = 0; i < tanks && i < 6; i++)
        hud_char(11+i,4+6*i,2,i < filled ? tank_full : tank_empty);
}

static uint16_t room_front[1024] __attribute__((section(".ewram"), aligned(4)));
static unsigned transfer_front;
static enum scenery prepared_scenery, displayed_scenery;
/* Keep the ship layer and its sprite policy together until the next VBlank.
   Gameplay can finish the arrival while the current frame is still visible. */
static unsigned displayed_arrival __attribute__((section(".ewram")));

static unsigned front_page, front_hole, front_valid;
static inline __attribute__((target("arm"), always_inline)) uint16_t front_entry(unsigned entry) {
    return distant.hidden[entry & 511] ? 400 : entry;
}

/* Keep ordinary tile writes and breakable blocks in the prepared map.
   Only the columns owned by the widescreen edge streamer take precedence. */
static __attribute__((target("arm"), noinline)) void room_tile_changed(unsigned index, unsigned entry) {
    if (!front_valid || (index>>10)!=front_page) return;
    index &= 1023;
    if (((volatile uint16_t *)0x0600f000)[index] != 400) return;
    room_front[index] = front_entry(entry);
    transfer_front = 1;
}

static inline __attribute__((target("arm"), always_inline)) void edge_tile_changed(volatile uint16_t *edges, unsigned i, unsigned entry) {
    edges[i] = entry;
    if (!front_valid) return;
    if (entry == 400) entry = ((volatile uint16_t *)0x0600e000)[1024*front_page+i];
    room_front[i] = front_entry(entry);
    transfer_front = 1;
}

/* The original rightward streamer can be one metatile behind the GBA edge.
   Fill the outer columns on both sides in native VRAM from the current room and live
   metatile definitions. Breakable blocks in the original view stay under
   the cartridge's renderer. */
static __attribute__((target("arm"), noinline)) void fill_view_edges(unsigned bank, unsigned cx, unsigned cy, int offset) {
    unsigned old_key = distant.edge_key;
    static unsigned old_table;
    static uint16_t old_columns;
    unsigned left = ((cx - 120) & 4095) >> 4;
    unsigned right = ((cx + 119) & 4095) >> 4;
    unsigned top = ((cy - 80) & 4095) >> 4;
    /* During a door scroll, the same coordinates can name the source room. */
    unsigned layout = bank | (crossing.direction << 4);
    unsigned world_cx = cx + offset;
    int left_count = 2 + (int8_t)(((world_cx-120)>>4)-left);
    int right_count = 2 + (int8_t)(right-((world_cx+119)>>4));
    unsigned screen = (rd(0xffc9)<<4)|(rd(0xffcb)&15);
    unsigned walls = cartridge[bank*0x4000+0x200+(screen&255)] & 3;
    unsigned border = (screen & 15)*16;
    if (crossing.direction==1 || crossing.direction==2) {
        /* World installs the warp destination over several stationary frames.
           Keep extending the outgoing wall until the scroll actually starts. */
        walls=0;
        if (!crossing.progress) {
            unsigned eastbound=crossing.direction==1;
            unsigned source_screen=((crossing.source_y>>4)&240) |
                (((crossing.source_x>>8)-eastbound)&15);
            walls=cartridge[crossing.source_bank*0x4000+0x200+source_screen] & (eastbound ? 1 : 2);
            border=((crossing.origin_x>>4)-16*eastbound)&255;
        }
    }
    if (!prepared_scenery) walls=0;
    int outside_left = (int8_t)(border-left);
    int outside_right = (int8_t)(right-border-15);
    if ((walls&2) && outside_left > left_count) left_count = outside_left;
    if ((walls&1) && outside_right > right_count) right_count = outside_right;
    unsigned west = left_count > 0 ? left_count : 0;
    unsigned east = right_count > 0 ? right_count : 0;
    unsigned counts = west | (east << 8);
    unsigned wall_key = (screen & 15) | (walls << 4);
    unsigned key = (layout << 24) | (left << 16) | (right << 8) | top;
    unsigned table = world_word(0xd80d);
    if (key == old_key && table == old_table && counts == distant.edge_counts && wall_key == distant.edge_walls) return;
    unsigned previous_left = (old_key>>16)&255, previous_right = (old_key>>8)&255;
    unsigned same_room = (old_key >> 24) == layout && table == old_table && distant.edge_walls == wall_key;
    unsigned old_west=distant.edge_counts & 255, old_east=distant.edge_counts >> 8;
    distant.edge_counts=counts;
    distant.edge_walls=wall_key;
    unsigned old_top = old_key & 255;
    old_table = table;
    distant.edge_key = key;
    volatile uint16_t *dst = (volatile uint16_t *)0x0600f000;
    unsigned columns = 0;
    for (unsigned col = 0; col < east+west; col++) {
        unsigned x = col < east ? right-col : left+col-east;
        columns |= 1u << (x & 15);
    }
    const uint8_t *banks = area_tiles(table);
    unsigned retired = old_columns & ~columns;
    old_columns = columns;
    for (unsigned x = 0; retired; retired >>= 1, x++) {
        if (retired & 1)
            for (unsigned y = 0; y < 1024; y += 32) {
                edge_tile_changed(dst,y+2*x,400);
                edge_tile_changed(dst,y+2*x+1,400);
            }
    }
    for (unsigned col = 0; col < east+west; col++) {
        unsigned x = (col < east ? right-col : left+col-east) & 255;
        /* A horizontal step usually exposes just one new column. Keep
           columns covering the same world coordinates in the same tileset. */
        unsigned start = 0, end = 11;
        if (same_room && (((x-previous_left)&255)<old_west || ((previous_right-x)&255)<old_east)) {
            int dy = (int8_t)(top - old_top);
            if (!dy) continue;
            /* In the same room the overlapping rows already describe these
               world blocks. A door can remap them to a different screen. */
            if (!crossing.direction && dy > 0 && dy < 11) start = 11-dy;
            if (!crossing.direction && dy < 0 && dy > -11) end = -dy;
        }
        /* Extend the nearest authored wall column, including its openings,
           when the sprite framing leaves a strip outside a closed edge. */
        int local = (int8_t)(x-border);
        unsigned source_x = (walls&2) && local<0 ? border :
                            (walls&1) && local>=16 ? border+15 : x;
        const uint8_t *blocks=0;
        for (unsigned row = start; row < end; row++) {
            unsigned y = (top+row) & 255;
            if (row==start || !(y&15)) blocks=screen_pointer(bank,source_x,y);
            unsigned index = (y&15)*64 + (x&15)*2;
            if (!blocks && !prepared_scenery) {
                for (unsigned j=0; j<4; j++)
                    edge_tile_changed(dst,index+(j&1)+(j>>1)*32,400);
                continue;
            }
            /* A missing ROM screen has no geometry to extend. These full
               wall blocks belong to the currently loaded World tileset. */
            unsigned block = blocks ? blocks[(y&15)*16+(source_x&15)] :
                prepared_scenery==SURFACE ? 0x25 : prepared_scenery==LAVA ? 0x0e : 7;
            const uint8_t *tiles = ram+0x5a00+4*block;
            for (unsigned j = 0; j < 4; j++) {
                unsigned t = tiles[j];
                unsigned id = t < 128 ? t+256 : t;
                edge_tile_changed(dst,index+(j&1)+(j>>1)*32,id | (banks[t]<<12));
            }
        }
    }
}

/* Resolve the terrain before enabling transparency. Drawing a transparent
   edge on top of the original 256-pixel ring exposed the retired column
   below it. Screen block 31 now contains one authoritative foreground for
   terrain and behind-sprite masks. Blocks 7 and 27 hold the two depth maps. */
static __attribute__((target("arm"), noinline)) void compose_room(unsigned seed_details, enum scenery style) {
    unsigned scene = 28 + ((rd(0xff40)>>3)&1);
    const volatile uint16_t *center = (const volatile uint16_t *)0x06000000 + 1024*scene;
    const volatile uint16_t *edges = (const volatile uint16_t *)0x0600f000;
    for (unsigned i=0; i<1024; i++) {
        unsigned entry = edges[i];
        if (entry == 400) entry = center[i];
        unsigned id=entry&511, depth=distant.hidden[id];
        room_front[i] = depth ? 400 : entry;
        if (seed_details && depth && id!=255 && style!=LAVA)
            distant.plane[depth-1].map[i]=distant.entry[id&255];
    }

}

/* Construct the next terrain map in work RAM while the current frame
   remains visible. Only completed maps are published at vertical blank. */
static void prepare_scenery(unsigned prewarm) {
    unsigned lcd = rd(0xff40), bank = rd(0xd058);
    prepared_scenery = (lcd & 0x90)==0x80 && !lcd_load_active && bank>=9 && bank<=15
                       ? room_scenery() : NONE;
    unsigned cx = world_word(0xffca), cy = world_word(0xffc8);
    cx += (int8_t)(rd(0xc206) - (cx-80));
    cy += (int8_t)(rd(0xc205) - (cy-72));
    track_crossing(bank,cx,cy);
    /* During a black load the World tile table is only partially copied. */
    unsigned fade=rd(0xd07e);
    if ((fade!=0x93 && fade!=0xe7 && fade!=0xfb && fade!=0xff) ||
        (crossing.direction && fade==255)) prepared_scenery=NONE;
    int offset=0, horizontal=0;
    if ((lcd&0x90)==0x80 && !lcd_load_active && bank>=9 && bank<=15 &&
        shows_room(rd(0xff9b)) && rd(0xd08b)!=0x11 &&
        !(crossing.direction && fade==255)) {
        offset=room_y_offset(bank,cy);
        if (prepared_scenery) horizontal=room_x_offset(bank,cx);
    }
    if (!prewarm) {
        view_x_offset=horizontal;
        view_y_offset=offset;
    }
    if (!prepared_scenery) {
        /* A palette flash or pause only suspends display. Keep the two
           tilemaps and their scrolling origin for the next gameplay frame. */
        if (!wide_playfield() && rd(0xff9b)!=8) {
            front_valid = 0;
            distant.key = 0;
            distant.edge_key = 0;
        }
        if (lcd_load_active) {
            front_valid = 0;
            distant.key = 0;
            distant.edge_key = 0;
        }
        return;
    }
    cx-=horizontal;
    cy-=offset;
    prepare_details(prepared_scenery,bank,cx,cy);
    fill_view_edges(bank, cx, cy, horizontal);
    if (prewarm) return;
    unsigned page = (lcd>>3)&1;
    unsigned bits = 0;
    for (unsigned i=0; i<16; i++) bits |= ram[0xff0+i];
    unsigned hole = prepared_scenery == LAVA ? 0x146 : bits == 0 ? 255 : 1024;
    if (!front_valid || distant.seed || page!=front_page || hole!=front_hole) {
        front_page = page;
        front_hole = hole;
        distant.hidden[255] = hole == 255;
        compose_room(distant.seed,prepared_scenery);
        distant.seed = 0;
        front_valid = 1;
        transfer_front = 1;
    }
}

/* The cartridge rail is recessed below the surrounding roof. Draw the
   lift deck in that recess as its collision surface reaches roof height. */
enum { lift_deck_tile = 410, hatch_index = ((1936/8)&31)*32 + ((1536/8)&31) };

static void draw_lift_deck(volatile uint16_t *map, unsigned height) {
    static const uint32_t rows[] = {
        /* The soles meet row two of this map tile in the standing pose. */
        0, 0, 0x22222222, 0x33333333,
        0x43344334, 0x44344344, 0x44344344, 0x43344334,
    };
    volatile uint32_t *tile=(volatile uint32_t *)0x06000000 + lift_deck_tile*8;
    for (unsigned row=0; row<8; row++)
        tile[row]=row+height<8 ? 0 : rows[row+height-8];
    const uint8_t *banks=area_tiles(world_word(0xd80d));
    unsigned entry=lift_deck_tile | (banks[0xe0]<<12);
    map[hatch_index]=entry;
    map[hatch_index+1]=entry;
}

static void present_scenery(unsigned cx, unsigned cy) {
    for (unsigned depth=MIDDLE; depth<=FAR; depth++) {
        struct scenery_plane *plane=&distant.plane[depth];
        if (!plane->dirty) continue;
        REG32(0xd4)=(unsigned)plane->map;
        REG32(0xd8)=depth==MIDDLE ? 0x06003800 : 0x0600d800;
        REG32(0xdc)=0x84000000 | 512;
        (void)REG32(0xdc);
        plane->dirty=0;
    }
    if (transfer_front) {
        REG32(0xd4) = (unsigned)room_front;
        REG32(0xd8) = 0x0600f800;
        REG32(0xdc) = 0x84000000 | 512;
        (void)REG32(0xdc);
        transfer_front = 0;
    }
    if (wide_arrival_enabled) {
        volatile uint16_t *map=(volatile uint16_t *)0x0600f800;
        if (wide_on_arrival_platform()) draw_lift_deck(map,8);
        else if ((map[hatch_index]&1023)==lift_deck_tile) {
            map[hatch_index]=room_front[hatch_index];
            map[hatch_index+1]=room_front[hatch_index+1];
        }
    }
    REG16(0x08) = 3 | (31<<8);
    REG16(0x0c) = 3 | (prepared_scenery==LAVA ? 0 : 4) | (7<<8);
    REG16(0x0e) = 3 | (27<<8);
    REG16(0x10) = cx-120;
    /* A slow one-pixel drift moves the bright flecks inside the shoreline. */
    unsigned drift=prepared_scenery==LAVA && (rd(0xff97)&96)==64;
    REG16(0x18) = distant.plane[MIDDLE].scroll+drift;
    REG16(0x12) = REG16(0x1a) = cy-80;
    REG16(0x1c) = distant.plane[FAR].scroll;
    REG16(0x1e) = cy-80;
}

/* Bank F screens 75 and 76 share the hull. Only these five spans
   belong to it. Keep the hillside and floor on their stationary layer. */
static void prepare_arrival_maps(void) {
    volatile uint16_t *ground = (volatile uint16_t *)0x0600c800;
    volatile uint16_t *ship = (volatile uint16_t *)0x0600d000;
    static const uint8_t left[] = {92,91,90,90,93};
    static const uint8_t right[] = {100,101,102,102,99};
    const uint8_t *banks = area_tiles(world_word(0xd80d));
    REG32(0xd4) = (unsigned)room_front;
    REG32(0xd8) = (unsigned)ground;
    REG32(0xdc) = 0x84000000 | 512;
    (void)REG32(0xdc);
    volatile unsigned empty = 400 | (400u << 16);
    REG32(0xd4) = (unsigned)&empty;
    REG32(0xd8) = (unsigned)ship;
    REG32(0xdc) = 0x85000000 | 512;
    (void)REG32(0xdc);
    for (unsigned row=0; row<5; row++) {
        unsigned y=121+row;
        for (unsigned x=left[row]; x<=right[row]; x++) {
            const uint8_t *screen=screen_pointer(15,x,y);
            unsigned block=screen[(y&15)*16+(x&15)];
            for (unsigned j=0; j<4; j++) {
                unsigned i=((2*y+(j>>1))&31)*32+((2*x+(j&1))&31);
                unsigned tile=ram[0x5a00+4*block+j];
                ground[i]=400;
                if (tile!=255) ship[i]=(tile<128 ? tile+256 : tile) | (banks[tile]<<12);
            }
        }
    }
    /* Extend the engine pods to the landing surface at world Y=2032. */
    static const uint32_t gear[] = {
        0x00132100,0x00132100,0x00132100,0x00132100,
        0x00132100,0x00132100,0x00122100,0x00111100,
        0x00132100,0x00132100,0x00132100,0x00132100,
        0x01222210,0x12333321,0x12222221,0x11111111,
    };
    volatile uint32_t *tiles=(volatile uint32_t *)0x06000000 + 408*8;
    for (unsigned i=0; i<16; i++) tiles[i]=gear[i];
    for (unsigned y=248; y<254; y++) {
        unsigned entry=(banks[0xde]<<12) | (y==253 ? 409 : 408);
        unsigned row=(y&31)*32;
        if (ship[row+28]==400) ship[row+28]=entry;
        if (ship[row+5]==400) ship[row+5]=entry;
    }
}

static void present_arrival(void) {
    unsigned y=world_word(0xffc0);
    if (y>=1908 && y<1916) draw_lift_deck((volatile uint16_t *)0x0600d000,1916-y);
    unsigned remaining=arrival_frame<arrival_touchdown ? arrival_touchdown-arrival_frame : 0;
    REG16(0x08)=3 | (25<<8);
    REG16(0x0a)=26<<8;
    REG16(0x14)=rd(0xc206)-40-view_x_offset;
    REG16(0x16)=rd(0xc205)-8-view_y_offset+(remaining*(remaining+96))/144;
    REG16(0x48)=0x1f1f;
}

/* Clip the view at each blocked side of the current authored map screen.
   During a scrolling door the two rooms share the crossed edge. */
static void wide_window(enum scenery style) {
    unsigned left = 0, right = 240, top = 0, bottom = 160;
    if (rd(0xd08b) == 0x11 || (crossing.direction && rd(0xd07e)==255 && !style)) {
        left = VIEW_X; right = VIEW_X+160;
        top = VIEW_Y; bottom = VIEW_Y+136;
    } else {
        unsigned bank = rd(0xd058);
        unsigned screen = (rd(0xffc9) << 4) | (rd(0xffcb) & 15);
        if (bank >= 9 && bank <= 15 && !(rd(0xff40) & 16)) {
            unsigned cx = world_word(0xffca), cy = world_word(0xffc8);
            cx += (int8_t)(rd(style ? 0xc206 : 0xff43) - (cx-80));
            cy += (int8_t)(rd(style ? 0xc205 : 0xff42) - (cy-72));
            cy-=view_y_offset;
            if (style == NONE) {
                REG16(0x12) = REG16(0x1a) = cy-80;
                fill_view_edges(bank, cx, cy, 0);
                REG16(0x0e) = 30 << 8;
                REG16(0x1c) = rd(0xff43) - VIEW_X;
                REG16(0x1e) = cy-80;
            }
            REG16(0x48) = 0x1d12; /* edges on BG3, message on BG1 */
            if (style != NONE) present_scenery(cx-view_x_offset, cy);
        }
        if (style == NONE) {
            unsigned flags = cartridge[bank*0x4000 + 0x200 + (screen & 255)];
            unsigned x = rd(0xffca);
            if ((flags & 2) && x < 120) left = 120-x;
            if ((flags & 1) && x > 136) right = 376-x;
            unsigned d=crossing.direction, t=crossing.progress;
            /* Open the seam as the camera travels and meet the normal room clip
               at the far endpoint. Perpendicular walls keep their own bounds. */
            if ((d==1 || d==2) && t<=160) {
                unsigned ahead=t<40 ? 40-t : 0, behind=t>120 ? t-120 : 0;
                left=d==1 ? behind : ahead;
                right=240-(d==1 ? ahead : behind);
            }
        }
    }
    REG16(0x42) = (left << 8) | right;
    REG16(0x46) = (top << 8) | bottom;
    REG16(0x4a) = 0x10; /* HUD objects are visible against the backdrop. */
}

/* The World VBlank handler latches C205/C206 into SCY/SCX. Use those
   same coordinates for every layer as soon as the GBA enters VBlank. */
static void scenery_vblank(void) {
    for (unsigned n=0;n<5;n++) OAM[4*(ambient_obj+n)]=0x200;
    if (prepared_scenery && (rd(0xff9b)==4 || rd(0xff9b)==9) && !rd(0xd00e) && rd(0xd07e)==0x93) {
        unsigned tick=rd(0xff97);
        ambient_tiles(prepared_scenery,tick);
        int cx=world_word(0xffca),cy=world_word(0xffc8);
        cx+=(int8_t)(rd(0xc206)-(cx-80));
        cy+=(int8_t)(rd(0xc205)-(cy-72));
        ambient_room(prepared_scenery,cx-120-view_x_offset,cy-80-view_y_offset,tick);
    }
    if (prepared_scenery) {
        wide_window(prepared_scenery);
        if (arrival_frame && prepared_scenery==SURFACE) {
            /* The camera can scroll as the lift rises, but the ship and
               hillside share the same world-space map throughout. */
            if (!displayed_arrival) prepare_arrival_maps();
            present_arrival();
        }
    }
    displayed_scenery = prepared_scenery;
    displayed_arrival = prepared_scenery==SURFACE ? arrival_frame : 0;
}
