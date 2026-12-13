#include "logic.h"
#include "wide_map.h"

#define IO(off) (*(volatile uint16_t *)(0x04000000u+(off)))
#define DMA(off) (*(volatile uint32_t *)(0x04000000u+(off)))
#define WORK __attribute__((section(".ewram")))
enum { TANK, MISSILE, tank_groups, ITEM, HUNT, SITE_ICE, SITE_WAVE, SITE_SPAZER, SITE_PLASMA };
struct Point { uint8_t sector, cell, flag, kind, x, y; const char *name; };
static const struct Point points[] = {
#include "map_points.h"
};

/* File headers and the seven banks of permanent actor flags are separate.
   An older file can own every tank while still recording a capacity of five. */
unsigned wide_saved_tanks(unsigned slot) {
    if (slot>=3) return 0;
    unsigned file=0xa000+64*slot;
    if (rd(file)!=1) return 0;
    unsigned count=rd(file+0x1f);
    if (count!=5) return count<=6 ? count : 0;
    for (unsigned i=0;i<sizeof points/sizeof *points;i++) {
        const struct Point *p=points+i;
        if (p->kind==TANK && rd(0xb000+512*slot+64*p->sector+p->flag-64)!=2)
            return 5;
    }
    return 6;
}

/* One bit per 256x256 World screen. Recollectable beams have independent
   history because cartridge spawn 0x0f is shared by all beam rooms. */
struct Survey { uint8_t visited[7][32], beams[2], queen_sector, queen_cell; };
static struct Survey survey WORK;
/* Each explored screen remembers the World metatile set and solidity at entry. */
struct Terrain { uint8_t set, threshold; };
static struct Terrain terrain[7][256] WORK;
static unsigned world_set_address(unsigned set) {
    const uint8_t *entry=cartridge+8*0x4000+0x3f1a+2*set;
    return entry[0] | entry[1]<<8;
}
static volatile uint8_t *terrain_record(void) {
    return (volatile uint8_t *)0x0e002300 + sizeof terrain*rd(0xd0a3);
}
/* Two World screen ids plus the direction Samus actually crossed. */
struct Passage { uint16_t source, dest; };
enum { passage_capacity=895 };
static struct Passage passages[passage_capacity] WORK;
static unsigned passage_count, pending_door;
static int direction_index(unsigned mask) {
    switch (mask) { case 1:return 0; case 2:return 1; case 4:return 2; default:return 3; }
}
static const int8_t dx[]={1,-1,0,0}, dy[]={0,0,-1,1};
static unsigned overview;
static int pan_x[2], pan_y[2];
static unsigned drawing_map;
static unsigned mini_room;
static unsigned suit_open WORK, beam_cursor WORK, owned_beams WORK;
static const char *const beam_names[] = {"POWER", "ICE", "WAVE", "SPAZER", "PLASMA"};

static void remember_beam(unsigned beam) {
    if (beam < 5) owned_beams |= 1u << beam;
}
static unsigned recover_history, r_owned;
static unsigned map_open WORK, sector WORK, map_anchor WORK, last_keys WORK;
static unsigned player_sector(void) { return (unsigned)rd(0xd058)-9; }
static unsigned player_cell(void) {
    return (((rd(0xffc1)+(rd(0xffc0)>245)) & 15)<<4) |
           ((rd(0xffc3)+(rd(0xffc2)>247)) & 15);
}

static volatile uint8_t *record(void) {
    /* Native battery extension, beyond the original 8 KiB. */
    return (volatile uint8_t *)0x0e002000 + 256*rd(0xd0a3);
}
/* Last two bytes of each 256-byte survey record, introduced in version 5. */
enum { clock_phase_offset=254, clock_blocks_offset=255 };
_Static_assert(4+sizeof survey<=clock_phase_offset,"survey overlaps play clock");
static uint8_t play_clock_phase WORK;

unsigned wide_tick_play_clock(void) {
    /* Only a gameplay frame advances the clock. Zero signals a 256-frame
       carry to World's existing minute and hour counters. */
    if (rd(0xff9b)!=4) return 1;
    return ++play_clock_phase;
}

void map_load(unsigned existing) {
    volatile uint8_t *p = record();
    unsigned valid = existing && rd(0xd0a3)<3 && p[0]=='M' && p[1]=='2' && (p[2]>=1 && p[2]<=5);
    unsigned has_clock = valid && p[2]>=5 && p[clock_blocks_offset]<14;
    play_clock_phase = has_clock ? p[clock_phase_offset] : 0;
    wr(0xd0a2,has_clock ? p[clock_blocks_offset] : 0);
    uint8_t *dst = (uint8_t *)&survey;
    for (unsigned i=0;i<sizeof survey;i++) dst[i] = valid ? p[4+i] : 0;
    volatile uint8_t *detail=terrain_record();
    for (unsigned i=0;i<sizeof terrain;i++)
        ((uint8_t *)terrain)[i]=valid && p[2]>=4 ? detail[i] : 0;
    mini_room=0xffff;
    owned_beams = 1;
    if (existing && rd(0xd0a3)<3) remember_beam(rd(0xa01e + 64*rd(0xd0a3)));
    if (valid && p[2]>=3) owned_beams |= p[3] & 31;
    if (valid && p[2]<3) {
        unsigned site=0;
        for (unsigned i=0;i<sizeof points/sizeof *points;i++) {
            const struct Point *point=points+i;
            if (point->kind<SITE_ICE) continue;
            if (survey.beams[site/8] & (1u<<(site%8)))
                remember_beam(1 + point->kind - SITE_ICE);
            site++;
        }
    }
    volatile uint8_t *links=(volatile uint8_t *)0x0e005400+3584*rd(0xd0a3);
    passage_count=valid && p[2]>=2 ? links[0] | links[1]<<8 : 0;
    if (passage_count>passage_capacity) passage_count=0;
    for (unsigned i=0;i<passage_count;i++) {
        passages[i].source=links[2+4*i] | links[3+4*i]<<8;
        passages[i].dest=links[4+4*i] | links[5+4*i]<<8;
    }
    pending_door=0;
    recover_history = existing && !valid;
    map_open = r_owned = 0;
}
void wide_save_platform(void) {
    if (rd(0xd0a3) >= 3) return;
    /* The World save routine next copies the live inventory into this slot.
       Health is 99 plus one hundred per tank; missile capacity is packed BCD. */
    unsigned tanks=rd(0xd050), ammo_lo=rd(0xd081), ammo_hi=rd(0xd082);
    wr(0xd051,0x99); wr(0xd052,tanks);
    wr(0xd053,ammo_lo); wr(0xd054,ammo_hi);
    wr(0xd084,0x99); wr(0xd085,tanks);
    wr(0xd086,ammo_lo); wr(0xd087,ammo_hi);
    volatile uint8_t *p = record();
    p[0]=0;
    volatile uint8_t *detail=terrain_record();
    for (unsigned i=0;i<sizeof terrain;i++) detail[i]=((const uint8_t *)terrain)[i];
    for (unsigned i=0;i<sizeof survey;i++) p[4+i]=((const uint8_t *)&survey)[i];
    volatile uint8_t *links=(volatile uint8_t *)0x0e005400+3584*rd(0xd0a3);
    for (unsigned i=0;i<passage_count;i++) {
        links[2+4*i]=passages[i].source; links[3+4*i]=passages[i].source>>8;
        links[4+4*i]=passages[i].dest; links[5+4*i]=passages[i].dest>>8;
    }
    links[0]=passage_count; links[1]=passage_count>>8;
    remember_beam(rd(0xd055));
    p[clock_phase_offset]=play_clock_phase;
    p[clock_blocks_offset]=rd(0xd0a2);
    p[3]=owned_beams; p[1]='2'; p[2]=5; p[0]='M';
}
static int completed(const struct Point *p,unsigned beam);
void map_visit(void) {
    unsigned area=player_sector(), cell=player_cell();
    if (area>=7 || rd(0xff9b)!=4) return;
    unsigned door=rd(0xd00e);
    if (door) {
        if (!pending_door) {
            unsigned camera=((rd(0xffc9)&15)<<4)|(rd(0xffcb)&15);
            pending_door=1+((direction_index(door)<<11)|(area<<8)|camera);
        }
        return;
    }
    if (pending_door) {
        mini_room=0xffff;
        unsigned source=pending_door-1, dest=(area<<8)|cell;
        pending_door=0;
        if ((source&2047)!=dest) {
            unsigned i=0;
            while (i<passage_count && passages[i].source!=source) i++;
            if (i<passage_capacity) {
                passages[i]=(struct Passage){source,dest};
                if (i==passage_count) passage_count++;
            }
        }
    }
    struct Terrain *room=&terrain[area][cell];
    unsigned address=rd(0xd80d) | rd(0xd80e)<<8;
    if (!room->set || room->set>10 || world_set_address(room->set-1)!=address) {
        room->set=0;
        for (unsigned i=0;i<10;i++)
            if (world_set_address(i)==address) { room->set=i+1; break; }
    }
    room->threshold=rd(0xd056);
    survey.visited[area][cell>>3] |= 1u<<(cell&7);
    if (recover_history) {
        /* Old saves identify these rooms through the persistent encounters. */
        for (unsigned i=0;i<sizeof points/sizeof *points;i++) {
            const struct Point *p=points+i;
            unsigned shared=0;
            for (unsigned j=0;j<sizeof points/sizeof *points;j++)
                if (i!=j && points[j].sector==p->sector && points[j].flag==p->flag)
                    shared=1;
            if (!shared && p->flag>=64 && completed(p,0))
                survey.visited[p->sector][p->cell>>3] |= 1u<<(p->cell&7);
        }
        recover_history=0;
    }
}
void map_pickup(unsigned item) {
    if (item>4 || !item) return;
    static const uint8_t pickup_beams[] = {0, 4, 1, 2, 3};
    remember_beam(pickup_beams[item]);
    unsigned n=0;
    for (unsigned i=0;i<sizeof points/sizeof *points;i++) {
        const struct Point *p=points+i;
        if (p->flag>=0x40) continue;
        if (p->sector==player_sector() && p->cell==player_cell())
            survey.beams[n>>3] |= 1u<<(n&7);
        n++;
    }
}
void map_queen(void) {
    survey.queen_sector=player_sector()+1;
    survey.queen_cell=player_cell();
}

void wide_missile_key(unsigned keys) {
    if (rd(0xff9b)!=4) return;
    unsigned hold = keys & 256;
    unsigned active = rd(0xd04d);
    if (hold && active!=8) {
        wr(0xd055,active);
        wr(0xd04d,8);
        r_owned=1;
    } else if (!hold && r_owned) {
        r_owned=0;
        if (active!=8) return;
        wr(0xd04d,rd(0xd055));
    } else return;
    const uint8_t *tiles=cartridge+6*0x4000+(hold ? 32 : 0x3a0);
    for (unsigned i=0;i<32;i++) wr(0x8080+i,tiles[i]);
}

/* The survey uses its own character block, screen block and palette bank.
   The original pause state continues to handle the music and Start edges. */
static uint32_t canvas[600][8] WORK;
enum { DARK=1, ARMOR_GOLD, RULE, FILL, ARMOR_RED, GREEN, WHITE, GOLD, RED,
       CANNON_GREEN, VISOR, SOFT, ARMOR_SHADOW, CANNON_SHADOW, HELMET_RED };
enum { header_rule=19, footer_rule=146, view_left=1, view_right=131,
       view_top=header_rule+1, view_bottom=footer_rule };
static void map_colors(const uint16_t *surface) {
    volatile uint16_t *pal=(volatile uint16_t *)0x050001e0;
    /* CGA RGBI levels 00, 55, AA, FF rounded to GBA RGB555. */
    pal[DARK]=survey_black; pal[RULE]=survey_blue; pal[FILL]=survey_light_blue;
    pal[GREEN]=survey_green; pal[WHITE]=survey_white;
    pal[GOLD]=(10<<10)|(31<<5)|31; pal[RED]=(10<<10)|(10<<5)|31;
    pal[SOFT]=(21<<10)|(21<<5)|21;
    pal[ARMOR_GOLD]=surface[53]; pal[ARMOR_RED]=surface[54];
    pal[CANNON_GREEN]=surface[58]; pal[VISOR]=surface[61];
    pal[ARMOR_SHADOW]=surface[55]; pal[CANNON_SHADOW]=surface[59]; pal[HELMET_RED]=surface[62];
}
static void dot(int x,int y,unsigned ink) {
    if (drawing_map) {
        x+=pan_x[overview]; y+=pan_y[overview];
        if (x<view_left || x>=view_right || y<view_top || y>=view_bottom) return;
    }
    uint32_t *r=&canvas[(y>>3)*30+(x>>3)][y&7];
    unsigned shift=4*(x&7);
    *r=(*r & ~(15u<<shift)) | (ink<<shift);
}
static void box(int x,int y,int w,int h,unsigned ink) {
    if (drawing_map) {
        x+=pan_x[overview]; y+=pan_y[overview];
        if (x<view_left) {w-=view_left-x;x=view_left;}
        if (y<view_top) {h-=view_top-y;y=view_top;}
        if (x+w>view_right) w=view_right-x;
        if (y+h>view_bottom) h=view_bottom-y;
        if (w<=0 || h<=0) return;
    }
    /* Each tile row is one word. Fill its contiguous pixels together. */
    unsigned fill=ink*0x11111111u;
    while (w>0) {
        unsigned offset=x&7, count=8-offset;
        if (count>(unsigned)w) count=w;
        unsigned mask=(0xffffffffu >> (4*(8-count))) << (4*offset);
        for (int row=y;row<y+h;row++) {
            uint32_t *dst=&canvas[(row>>3)*30+(x>>3)][row&7];
            *dst=(*dst&~mask)|(fill&mask);
        }
        x+=count;
        w-=count;
    }
}
static void linebox(int x,int y,int w,int h,unsigned ink) {
    box(x,y,w,1,ink); box(x,y+h-1,w,1,ink); box(x,y,1,h,ink); box(x+w-1,y,1,h,ink);
}
static const uint8_t letters[][5]={
 {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},
 {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{34,65,73,73,54},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30}
};
static void label(int x,int y,const char *s,unsigned ink) {
    for(;*s;s++,x+=6) {
        unsigned c=*s;
        if(c==' ') continue;
        if(c==':'){dot(x+2,y+2,ink);dot(x+2,y+5,ink);continue;}
        if(c=='/'){for(int j=0;j<7;j++) dot(x+3-j/2,y+j,ink);continue;}
        unsigned n=c>='A' ? c-'A' : c-'0'+26;
        for(int col=0;col<5;col++) for(int row=0;row<7;row++)
            if(letters[n][col] & (1u<<row)) dot(x+col,y+row,ink);
    }
}
static void number(int x,int y,unsigned n,unsigned ink) {
    char text[3]={'0',(char)('0'+n),0};
    label(x,y,text,ink);
}
/* Counts fit two digits. The freestanding cartridge has no division runtime. */
static void decimal_pair(char *out, unsigned value) {
    unsigned tens=(value*205u)>>11; /* Exact for values 0..99. */
    out[0]='0'+tens;
    out[1]='0'+value-10*tens;
}
static void symbol(int x,int y,unsigned kind) {
    if (kind<=1) {
        unsigned ink=kind ? GREEN : GOLD;
        box(x+1,y,3,1,ink); box(x+1,y+4,3,1,ink);
        box(x,y+1,1,3,ink); box(x+4,y+1,1,3,ink);
        if (kind) box(x+1,y+1,3,3,ink);
        return;
    }
    if(kind==2) for(int i=0;i<5;i++){dot(x+i,y+i,RED);dot(x+4-i,y+i,RED);}
    if(kind==3) { /* Five-pixel S for a save platform. */
        box(x,y,5,5,DARK);
        box(x+1,y,4,1,GREEN); dot(x,y+1,GREEN);
        box(x+1,y+2,3,1,GREEN); dot(x+4,y+3,GREEN); box(x,y+4,4,1,GREEN);
    }
}
static int completed(const struct Point *p,unsigned beam) {
    if(p->flag<64) return !!(survey.beams[beam>>3] & (1u<<(beam&7)));
    unsigned addr=p->sector==player_sector() ? 0xc500+p->flag : 0xc900+64*p->sector+p->flag-64;
    return rd(addr)==2;
}
/* The two placements of the shared missile expansion have one MISSILE entry. */
static void draw_map_tank_counts(void) {
    static const char *const names[]={"ENERGY TANKS","MISSILE TANKS"};
    unsigned collected[tank_groups]={0}, total[tank_groups]={0};
    for (unsigned i=0;i<sizeof points/sizeof *points;i++) {
        const struct Point *p=points+i;
        if (p->kind>=tank_groups) continue;
        total[p->kind]++;
        collected[p->kind]+=completed(p,0);
    }
    for (unsigned i=0;i<tank_groups;i++) {
        unsigned n=collected[i], max=total[i];
        char count[]="00/00";
        decimal_pair(count,n);
        decimal_pair(count+3,max);
        if(n<10) count[0]=' ';
        if(max<10){count[3]=count[4];count[4]=0;}
        int y=25+10*i;
        label(135,y,names[i],SOFT);
        label(210,y,count,WHITE);
    }
}
static int visited(unsigned area,unsigned c) {
    return survey.visited[area][c>>3] & (1u<<(c&7));
}
static const uint8_t *screen_blocks(unsigned area,unsigned c) {
    const uint8_t *bank=cartridge+(area+9)*0x4000;
    unsigned ptr=bank[2*c] | bank[2*c+1]<<8;
    return ptr>=0x4500 && ptr<=0x7f00 ? bank+(ptr-0x4000) : 0;
}

static const uint8_t cap_by_set[]={0,0,0x28,0x60,0,0x45,0,0x3c,0x3c,0x3c,0};

/* Check both feet against the authored cap. World can retain the contact
   flag during the save message even after Samus has left the platform. */
static int standing_pillar(void) {
    unsigned area=player_sector();
    if (area>=7 || rd(0xd00e)) return -1;
    unsigned x=rd(0xffc2) | rd(0xffc3)<<8;
    unsigned y=(rd(0xffc0) | rd(0xffc1)<<8)+28;
    if (y&7) return -1;
    unsigned table=rd(0xd80d) | rd(0xd80e)<<8;
    for (unsigned foot=x+4;foot<=x+12;foot+=8) {
        unsigned cell=((y>>4)&240)|((foot>>8)&15);
        const uint8_t *blocks=screen_blocks(area,cell);
        if (!blocks) continue;
        unsigned block=blocks[(y&240)|((foot>>4)&15)];
        unsigned tile=rd(0xda00+4*block+((y>>2)&2)+((foot>>3)&1));
        if (!(rd(0xdc00+tile)&128)) continue;
        for (unsigned set=1;set<sizeof cap_by_set;set++)
            if (cap_by_set[set]==block && world_set_address(set-1)==table)
                return foot&~15;
    }
    return -1;
}

void wide_settle_on_pillar(void) {
    if (!rd(0xd07d) || rd(0xc463) || (buttons_held & ~8u)) return;
    int target=standing_pillar();
    if (target<0) return;
    int x=rd(0xffc2) | rd(0xffc3)<<8;
    if (x==target) return;
    x+=x<target ? 1 : -1;
    wr(0xffc2,x); wr(0xffc3,x>>8);
}

unsigned wide_pillar_front(void) {
    int x=rd(0xffc2) | rd(0xffc3)<<8;
    return !(x&15) && !rd(0xc463) && !(buttons_held & ~8u) && standing_pillar()==x;
}

/* Start can be pressed before the settling movement has finished. Store
   the cap center for the recharge ring and the next load without warping Samus. */
void wide_save_pillar_position(unsigned address) {
    int target=standing_pillar();
    if (target>=0) { wr(address,target); wr(address+1,target>>8); }
}

enum { sector_x=3, sector_y=16, sector_size=8, map_x=10, map_y=25, map_size=112, local_size=16, local_side=32,
       local_inset=48-(local_side/2)*local_size,
       local_count=local_side*local_side };
static uint16_t nearby[local_count] WORK;
static int adjacent_screen(unsigned id,unsigned d) {
    const uint8_t *walls=cartridge+((id>>8)+9)*0x4000+512;
    unsigned c=id&255, x=(c&15)+dx[d], y=(c>>4)+dy[d];
    if (!(walls[c]&(1u<<d))) {
        unsigned n=((y&15)<<4)|(x&15);
        if (!(walls[n]&(1u<<(d^1))) && screen_blocks(id>>8,n)) return (id&~255)|n;
    }
    return -1;
}
static int passage_screen(unsigned id,unsigned d) {
    int reverse=-1;
    for (unsigned i=0;i<passage_count;i++) {
        unsigned source=passages[i].source, dest=passages[i].dest;
        if (dest>=7*256 || (source&2047)>=7*256) continue;
        if (source==(id|(d<<11))) return dest;
        if (dest==id && (source>>11)==(d^1)) reverse=source&2047;
    }
    return reverse;
}
static int next_screen(unsigned id,unsigned d) {
    int n=adjacent_screen(id,d);
    return n>=0 ? n : passage_screen(id,d);
}
static inline __attribute__((always_inline)) void project_rooms(uint16_t *rooms,unsigned width,unsigned height,
                                                                unsigned area,unsigned cell) {
    unsigned count=width*height, center=(height/2)*width+(width==local_side ? width/2 : (width-1)/2);
    for (unsigned i=0;i<count;i++) rooms[i]=0xffff;
    if (!visited(area,cell)) return;
    static uint16_t work[local_count] WORK;
    work[0]=center;
    rooms[center]=(area<<8)|cell;
    unsigned tail=1;
    for (unsigned head=0;head<tail;head++) {
        unsigned at=work[head], id=rooms[at];
        for (unsigned d=0;d<4;d++) {
            int nx=(int)(at%width)+dx[d], ny=(int)(at/width)+dy[d];
            if ((unsigned)nx>=width || (unsigned)ny>=height) continue;
            unsigned to=width*ny+nx;
            if (rooms[to]!=0xffff) continue;
            int n=next_screen(id,d);
            if (n<0 || !visited(n>>8,n&255)) continue;
            rooms[to]=n;
            work[tail++]=to;
        }
    }
}

enum mini_update wide_minimap_cells(uint16_t cells[mini_count]) {
    unsigned area=player_sector(), cell=player_cell();
    if (area>=7 || !visited(area,cell)) return mini_hidden;
    unsigned id=(area<<8)|cell;
    if (id==mini_room) return mini_cached;
    uint16_t rooms[mini_count];
    project_rooms(rooms,mini_columns,mini_rows,area,cell);
    for (unsigned row=0;row<mini_rows;row++) for (unsigned col=0;col<mini_columns;col++) {
        unsigned i=mini_columns*row+col;
        unsigned edges=0;
        if (rooms[i]!=0xffff) {
            edges=mini_visited;
            for (unsigned d=0;d<4;d++) {
                int n=adjacent_screen(rooms[i],d);
                unsigned door=n<0;
                if (door) n=passage_screen(rooms[i],d);
                if (n<0 || !visited(n>>8,n&255)) continue;
                unsigned x=col+dx[d], y=row+dy[d];
                if (x<mini_columns && y<mini_rows && rooms[mini_columns*y+x]!=n) continue;
                edges|=1u<<(d+4*door);
            }
        }
        cells[i]=edges;
    }
    mini_room=id;
    return mini_changed;
}

static int cell_origin(unsigned area,unsigned c, int *x, int *y) {
    for (unsigned at=0;at<local_count;at++) if (nearby[at]==((area<<8)|c)) {
        int col=(int)(at%local_side), row=(int)(at/local_side);
        *x=overview ? sector_x+sector_size*(col-8) : map_x+local_inset+local_size*col;
        *y=overview ? sector_y+sector_size*(row-8) : map_y+local_inset+local_size*row;
        return 1;
    }
    return 0;
}

/* One bit per 8-pixel collision tile along the edge, in screen order. */
static int sector_edge(unsigned id,unsigned d,uint32_t *mask) {
    struct Terrain room=terrain[id>>8][id&255];
    const uint8_t *blocks=screen_blocks(id>>8,id&255);
    if (!blocks || !room.set || room.set>10) return 0;
    const uint8_t *tiles=cartridge+7*0x4000+world_set_address(room.set-1);
    unsigned start=d==0 ? 15 : d==3 ? 240 : 0;
    unsigned stride=dx[d] ? 16 : 1;
    unsigned half=d==0 ? 1 : d==3 ? 2 : 0;
    unsigned step=dx[d] ? 2 : 1;
    uint32_t open=0;
    for (unsigned i=0;i<16;i++) {
        const uint8_t *pair=tiles+4*blocks[start+i*stride]+half;
        if (pair[0]>=room.threshold) open|=1u<<(2*i);
        if (pair[step]>=room.threshold) open|=2u<<(2*i);
    }
    *mask=open;
    return 1;
}

/* Keep the outline corners and project the shared open tiles into the
   six interior pixels. Fold the outer bins into their neighbours. */
static void draw_sector_seam(unsigned cell,unsigned other,unsigned d,int x,int y) {
    unsigned id=cell, dest=other;
    unsigned opening=0x18; /* Center door for survey records without terrain. */
    if (adjacent_screen(id,d)==(int)dest) {
        uint32_t first,second;
        if (sector_edge(cell,d,&first) && sector_edge(other,d^1,&second)) {
            uint32_t open=first&second;
            static const unsigned cuts[]={0,8,12,16,20,24,32};
            opening=0;
            for (unsigned i=0;i<6;i++)
                if ((open>>cuts[i]) & ((1u<<(cuts[i+1]-cuts[i]))-1))
                    opening|=2u<<i;
            if (!opening && passage_screen(id,d)==(int)dest) opening=0x18;
        }
    } else if (passage_screen(id,d)!=(int)dest) return;
    for (unsigned k=1;k<sector_size-1;k++) if (opening&(1u<<k)) {
        if (d==0) box(x+sector_size-1,y+k,2,1,FILL);
        else box(x+k,y+sector_size-1,1,2,FILL);
    }
}

/* Read one pixel of the equipped suit's front-facing World metasprite. */
static unsigned suit_ink(const uint32_t *pose,const uint8_t *banks,unsigned x,unsigned y) {
    static const uint8_t inks[][4]={
        {0,ARMOR_GOLD,ARMOR_RED,ARMOR_SHADOW}, {0,ARMOR_GOLD,CANNON_GREEN,CANNON_SHADOW}, {0,VISOR,HELMET_RED,ARMOR_SHADOW}
    };
    unsigned tile=16*(y/8)+x/8;
    unsigned pixel=(pose[tile*8+y%8]>>(4*(x%8)))&15;
    unsigned material=banks[tile]+pixel/4;
    return inks[material==6 ? 1 : material==7 ? 2 : 0][pixel%4];
}
static void sector_helmet(int x,int y,const uint32_t *pose,const uint8_t *banks) {
    /* Trace the cheek and chin edges to leave out the adjacent pauldrons.
       The Power Suit's front pose starts one row lower than Varia's. */
    static const uint8_t inset[]={2,1,0,0,1,1,0,1,3};
    unsigned top=(rd(0xd045)&64) ? 0 : 1;
    for (unsigned row=0;row<9;row++) {
        for (unsigned col=inset[row];col<9-inset[row];col++) {
            unsigned ink=suit_ink(pose,banks,8+col,top+row);
            if (ink) dot(x+col,y+row,ink);
        }
    }
}
static int sector_corner_open(unsigned id,unsigned other,unsigned d,unsigned end) {
    if (id==0xffff || other==0xffff || adjacent_screen(id,d)!=(int)other) return 0;
    uint32_t first,second;
    if (!sector_edge(id,d,&first) || !sector_edge(other,d^1,&second)) return 0;
    return !!(first&second&(1u<<end));
}
static void draw_sector_blocks(void) {
    for (unsigned at=0;at<local_count;at++) {
        unsigned id=nearby[at];
        if (id==0xffff) continue;
        int x=sector_x+sector_size*((int)(at%local_side)-8);
        int y=sector_y+sector_size*((int)(at/local_side)-8);
        box(x,y,sector_size,sector_size,FILL);
        linebox(x,y,sector_size,sector_size,RULE);
    }
    for (unsigned row=0;row<local_side;row++) for (unsigned col=0;col<local_side;col++) {
        unsigned at=local_side*row+col, id=nearby[at];
        if (id==0xffff) continue;
        int x=sector_x+sector_size*((int)col-8), y=sector_y+sector_size*((int)row-8);
        if (col+1<local_side && nearby[at+1]!=0xffff)
            draw_sector_seam(id,nearby[at+1],0,x,y);
        if (row+1<local_side && nearby[at+local_side]!=0xffff)
            draw_sector_seam(id,nearby[at+local_side],3,x,y);
        if (col+1>=local_side || row+1>=local_side) continue;
        unsigned east=nearby[at+1], south=nearby[at+local_side], diagonal=nearby[at+local_side+1];
        if (sector_corner_open(id,east,0,31) && sector_corner_open(id,south,3,31) &&
            sector_corner_open(east,diagonal,3,0) && sector_corner_open(south,diagonal,0,0))
            box(x+sector_size-1,y+sector_size-1,2,2,FILL);
    }
}
static void draw_rooms(void) {
    for (unsigned at=0;at<local_count;at++) {
        unsigned id=nearby[at];
        if (id==0xffff) continue;
        int x=map_x+local_inset+local_size*(at%local_side);
        int y=map_y+local_inset+local_size*(at/local_side);
        if (x+pan_x[0]+local_size<=view_left || x+pan_x[0]>=view_right ||
            y+pan_y[0]+local_size<=view_top || y+pan_y[0]>=view_bottom) continue;
        struct Terrain room=terrain[id>>8][id&255];
        const uint8_t *blocks=screen_blocks(id>>8,id&255);
        if (!blocks || !room.set || room.set>10) {
            linebox(x,y,local_size,local_size,RULE);
            continue;
        }
        const uint8_t *tiles=cartridge+7*0x4000+world_set_address(room.set-1);
        for (unsigned row=0;row<local_size;row++) for (unsigned col=0;col<local_size;col++) {
            const uint8_t *quad=tiles+4*blocks[16*row+col];
            unsigned solid=0;
            for (unsigned i=0;i<4;i++) solid+=quad[i]<room.threshold;
            dot(x+col,y+row,solid==4 ? DARK : solid ? SOFT : FILL);
        }
    }
}
static unsigned marker_offset_in_room(unsigned coord) {
    unsigned pos=coord/16;
    return pos<2 ? 0 : pos>local_size-3 ? local_size-5 : pos-2;
}

/* Each World tileset has a distinct metatile for the top of a pillar.
   Its contact tiles carry bit 7 in the corresponding collision table. */
static void draw_save_platforms(void) {
    for (unsigned at=0;at<local_count;at++) {
        unsigned id=nearby[at];
        if (id==0xffff || !visited(id>>8,id&255)) continue;
        unsigned set=terrain[id>>8][id&255].set;
        unsigned cap=set<sizeof cap_by_set ? cap_by_set[set] : 0;
        if (!cap) continue;
        const uint8_t *blocks=screen_blocks(id>>8,id&255);
        if (!blocks) continue;
        int x,y;
        x=overview ? sector_x+sector_size*((int)(at%local_side)-8) : map_x+local_inset+local_size*(at%local_side);
        y=overview ? sector_y+sector_size*((int)(at/local_side)-8) : map_y+local_inset+local_size*(at/local_side);
        int size=overview ? sector_size : local_size;
        if (x+pan_x[overview]+size<=view_left || x+pan_x[overview]>=view_right ||
            y+pan_y[overview]+size<=view_top || y+pan_y[overview]>=view_bottom) continue;
        for (unsigned pos=0;pos<256;pos++) {
            if (blocks[pos]!=cap) continue;
            if (overview) { symbol(x+1,y+1,3); break; }
            symbol(x+marker_offset_in_room((pos&15)*16+8),
                   y+marker_offset_in_room((pos>>4)*16+8),3);
        }
    }
}

/* A recorded crossing describes both ends. Draw the marker on the edge
   Samus crossed, on both map styles. */
static void draw_passage_ends(unsigned size) {
    for (unsigned i=0;i<passage_count;i++) {
        unsigned source=passages[i].source, ends[]={source&2047,passages[i].dest};
        unsigned dir=source>>11;
        if (dir>=4 || ends[0]>=7*256 || ends[1]>=7*256 || (ends[0]>>8)==(ends[1]>>8)) continue;
        if (!visited(ends[0]>>8,ends[0]&255) || !visited(ends[1]>>8,ends[1]&255)) continue;
        for (unsigned end=0;end<2;end++) {
            unsigned id=ends[end], d=dir^end;
            int x,y;
            if (!cell_origin(id>>8,id&255,&x,&y)) continue;
            x+=dx[d]<0 ? 0 : dx[d]>0 ? size-1 : size/2;
            y+=dy[d]<0 ? 0 : dy[d]>0 ? size-1 : size/2;
            dot(x,y,GREEN);
            dot(x-dx[d]+dy[d],y-dy[d]+dx[d],GREEN);
            dot(x-dx[d]-dy[d],y-dy[d]-dx[d],GREEN);
        }
    }
}

static unsigned play_clock_seconds(void) {
    /* One minute is fourteen blocks of 256 gameplay frames. */
    unsigned frames=rd(0xd0a2)*256u+play_clock_phase;
    unsigned sevenths=(frames*60u)>>9;
    /* Divide by seven exactly for 0..419 without a division runtime. */
    return (sevenths*9363u)>>16;
}

static void draw_map(const uint32_t *pose,const uint8_t *banks) {
    for(unsigned i=0;i<600;i++) for(unsigned j=0;j<8;j++) canvas[i][j]=0x11111111;
    box(0,header_rule,240,1,RULE);
    label(5,7,overview?"SECTOR MAP":"ROOM MAP",WHITE);
    label(85,7,"SECTOR",SOFT);number(128,7,sector+1,GOLD);
    project_rooms(nearby,local_side,local_side,sector,map_anchor);
    drawing_map=1;
    unsigned size=overview ? sector_size : local_size;
    int marker_offset=(size-5)/2;
    if (overview) {
        draw_sector_blocks();
        int x,y;
        if (cell_origin(player_sector(),player_cell(),&x,&y)) sector_helmet(x-1,y-1,pose,banks);
    } else draw_rooms();
    draw_passage_ends(size);
    unsigned beam=0;
    unsigned last_cell=0xffff, last_kind=0;
    for(unsigned i=0;i<sizeof points/sizeof *points;i++){
        const struct Point *p=points+i;
        unsigned b=beam;
        if(p->flag<64) beam++;
        unsigned done=completed(p,b),c=p->cell;
        if(!visited(p->sector,c) || (!done && p->kind==HUNT)) continue;
        unsigned kind=p->kind==HUNT ? 2 : done;
        int px,py;
        if (!cell_origin(p->sector,c,&px,&py)) continue;
        px+=overview ? marker_offset : marker_offset_in_room(p->x);
        py+=overview ? marker_offset : marker_offset_in_room(p->y);
        if(overview && ((p->sector<<8)|c)==last_cell && kind!=last_kind) {
            symbol(px,py,0);
            dot(px+2,py+2,GREEN);
        } else symbol(px,py,kind);
        last_cell=(p->sector<<8)|c; last_kind=kind;
    }
    if(survey.queen_sector && survey.queen_sector<=7 && visited(survey.queen_sector-1,survey.queen_cell)) {
        unsigned c=survey.queen_cell;
        int x,y;
        if (cell_origin(survey.queen_sector-1,c,&x,&y)) {
            x+=marker_offset; y+=marker_offset;
            symbol(x,y,2);
        }
    }
    draw_save_platforms();
    int x,y;
    if(cell_origin(player_sector(),player_cell(),&x,&y)) {
        if (!overview) {
            unsigned sx=((rd(0xffc2)+8)&255)/16, sy=((rd(0xffc0)+10)&255)/16;
            int mx=x+(sx<4 ? 0 : sx>11 ? 7 : sx-4);
            int my=y+(sy<4 ? 0 : sy>11 ? 7 : sy-4);
            sector_helmet(mx,my,pose,banks);
        }
    }
    drawing_map=0;
    box(0,view_top,1,view_bottom-view_top,RULE);
    box(view_right,view_top,1,view_bottom-view_top,RULE);
    unsigned h=rd(0xd099), m=rd(0xd098); /* Packed decimal, as on the ending screen. */
    char time[]={'0'+(h>>4),'0'+(h&15),':','0'+(m>>4),'0'+(m&15),':','0','0',0};
    decimal_pair(time+6,play_clock_seconds());
    label(157,7,"TIME",SOFT);
    label(187,7,time,GOLD);
    draw_map_tank_counts();
    box(132,47,102,1,RULE);
    sector_helmet(153,53,pose,banks);
    label(166,54,"SAMUS",WHITE);
    symbol(155,65,0);label(166,65,"ITEM",GOLD);
    symbol(155,76,1);label(166,76,"COLLECTED",GREEN);
    symbol(155,87,2);label(166,87,"DEFEATED",RED);
    symbol(155,98,3);label(166,98,"SAVE",GREEN);
    box(0,footer_rule,240,1,RULE);
    label(5,150,"B SUIT",GOLD);label(49,150,"SELECT STYLE",GREEN);
    label(136,150,"L/R CHANGE SECTOR",SOFT);
}

static void equip_beam(unsigned beam) {
    if (!(owned_beams & (1u<<beam))) return;
    /* World bank 6 stores the Power shot in the base suit sheet and uses
       the same two replacement tiles for Spazer and Plasma. */
    static const uint16_t shot_offsets[] = {0x320+0x7e0, 0x40, 0x60, 0x80, 0x80};
    const uint8_t *graphics = cartridge + 6*0x4000;
    for (unsigned i=0;i<32;i++) {
        wr(0x87e0+i,graphics[shot_offsets[beam]+i]);
        wr(0x8080+i,graphics[0x3a0+i]);
    }
    wr(0xd055,beam);
    wr(0xd04d,beam);
    r_owned=0;
}

static void status_amount(int x, unsigned addr) {
    unsigned lo=rd(addr);
    char digits[] = {'0'+(rd(addr+1)&15), '0'+(lo>>4), '0'+(lo&15), 0};
    label(x,7,digits,GOLD);
}

/* A two-pixel gold tick stays on the equipped row while the cursor moves. */
static void equipped_mark(int x,int y) {
    for (int i=0;i<3;i++) box(x+i,y+2+i,1,2,GOLD);
    for (int i=0;i<5;i++) box(x+3+i,y+4-i,1,2,GOLD);
}

static void draw_beam_row(unsigned i) {
    int y=43+16*i;
    unsigned available=owned_beams&(1u<<i);
    box(5,y,72,14,DARK);
    if (beam_cursor==i) {
        linebox(5,y,72,14,GREEN);
    }
    label(12,y+4,beam_names[i],available ? WHITE : SOFT);
    if (rd(0xd055)==i) equipped_mark(65,y+4);
    if (!available) {
        linebox(67,y+4,4,5,SOFT);
        box(66,y+7,6,4,SOFT);
    }
}

static void draw_suit(const uint32_t *pose, const uint8_t *banks) {
    static const char *const gear[] = {"BOMBS","HI JUMP BOOTS","SCREW ATTACK","SPACE JUMP","SPRING BALL","SPIDER BALL","VARIA SUIT"};
    unsigned items=rd(0xd045);
    for (unsigned i=0;i<600;i++) for(unsigned j=0;j<8;j++) canvas[i][j]=0x11111111;
    box(0,header_rule,240,1,RULE);
    label(5,7,"SUIT STATUS",WHITE);
    label(94,7,"ENERGY",SOFT);status_amount(134,0xd051);
    label(165,7,"MISSILES",SOFT);status_amount(217,0xd053);
    label(8,28,"BEAMS",GREEN);box(8,39,68,1,RULE);
    for (unsigned i=0;i<5;i++) draw_beam_row(i);
    label(154,28,"UPGRADES",GREEN);
    box(154,39,79,1,RULE);
    unsigned found=0;
    for (unsigned i=0;i<sizeof gear/sizeof *gear;i++) {
        if (!(items & (1u<<i))) continue;
        label(154,45+14*found,gear[i],WHITE);
        found++;
    }
    if (!found) label(154,45,"NONE YET",SOFT);
    /* The front-facing World metasprite is three columns by five rows. */
    for(unsigned y=0;y<40;y++) for(unsigned x=0;x<24;x++) {
        unsigned ink=suit_ink(pose,banks,x,y);
        if (ink) box(91+2*x,33+2*y,2,2,ink);
    }
    label(86,128,items&64 ? "VARIA SUIT" : "POWER SUIT",GOLD);
    box(0,footer_rule,240,1,RULE);
    label(5,150,"B MAP",GOLD);label(49,150,"A EQUIP",GREEN);
}

static void upload_pause_tiles(unsigned tile,unsigned count) {
    DMA(0xd4)=(unsigned)canvas[tile];
    DMA(0xd8)=0x06008000+32*tile;
    DMA(0xdc)=0x84000000+8*count;
    (void)DMA(0xdc);
}
static void upload_pause_screen(unsigned dirty_beams) {
    /* At most three beam rows changed. Their tiles need only the last
       ten VBlank lines. Reserve more time for a complete page transfer. */
    unsigned latest=dirty_beams ? 216 : 190;
    /* Sample VCOUNT once so the 227 -> 0 wrap cannot accept line zero. */
    while ((unsigned)(IO(6)-160)>latest-160) {}
    if (!dirty_beams) {
        upload_pause_tiles(0,600);
        return;
    }
    for (unsigned i=0;i<5;i++) {
        if (!(dirty_beams&(1u<<i))) continue;
        unsigned top=(43+16*i)/8;
        for (unsigned row=top;row<top+3;row++) upload_pause_tiles(30*row,10);
    }
}
int map_display(unsigned keys, const uint16_t *surface,
                const uint32_t *pose, const uint8_t *banks) {
    if(rd(0xff9b)!=8){map_open=0;return 0;}
    unsigned edge=keys & ~last_keys;
    int changed=!map_open;
    unsigned dirty_beams=0;
    if(!map_open){suit_open=0;overview=0;sector=player_sector();if(sector>=7)sector=0;map_anchor=player_cell();edge=0;pan_x[0]=pan_x[1]=pan_y[0]=pan_y[1]=0;}
    else if (edge&2) {
        suit_open=!suit_open;
        beam_cursor=rd(0xd055);
        remember_beam(beam_cursor);
        if (beam_cursor>=5) beam_cursor=0;

        changed=1;
    } else if (suit_open) {
        unsigned old_cursor=beam_cursor, old_beam=rd(0xd055);
        if (edge&64) beam_cursor=beam_cursor ? beam_cursor-1 : 4;
        if (edge&128) beam_cursor=beam_cursor==4 ? 0 : beam_cursor+1;
        if (edge&1) equip_beam(beam_cursor);
        if (old_cursor!=beam_cursor) dirty_beams=(1u<<old_cursor)|(1u<<beam_cursor);
        if (rd(0xd055)!=old_beam) {
            if (old_beam<5) dirty_beams|=1u<<old_beam;
            dirty_beams|=1u<<beam_cursor;
        }
    } else {
        if(edge&4){overview=!overview;changed=1;}
        if(edge&768){overview=1;sector=sector+((edge&256)?1:6);if(sector>=7)sector-=7;map_anchor=sector==player_sector()?player_cell():0x77;
            if (!visited(sector,map_anchor)) for (unsigned c=0;c<256;c++) if (visited(sector,c)) {map_anchor=c;break;}pan_x[1]=pan_y[1]=0;changed=1;}
        unsigned move=keys&240;
        if (move) {
            int x=pan_x[overview], y=pan_y[overview];
            int limit=overview ? 120 : 240;
            if ((move&16) && x>-limit) x-=2;
            if ((move&32) && x<limit) x+=2;
            if ((move&64) && y<limit) y+=2;
            if ((move&128) && y>-limit) y-=2;
            changed|=x!=pan_x[overview] || y!=pan_y[overview];
            pan_x[overview]=x; pan_y[overview]=y;
        }
    }
    if(!map_open){
        volatile uint16_t *map=(volatile uint16_t *)0x0600d000;
        for(unsigned y=0;y<20;y++)for(unsigned x=0;x<30;x++)map[y*32+x]=0xf000+y*30+x;
    }
    if(changed) {
        if (suit_open) draw_suit(pose,banks);
        else draw_map(pose,banks);
    } else if (dirty_beams) {
        for (unsigned i=0;i<5;i++) if (dirty_beams&(1u<<i)) draw_beam_row(i);
    }
    if (changed || dirty_beams) upload_pause_screen(dirty_beams);
    if (!map_open) map_colors(surface);
    IO(0x08)=(2<<2)|(26<<8);IO(0x10)=IO(0x12)=0;IO(0)=0x0100;
    map_open=1;last_keys=keys;
    return 1;
}
