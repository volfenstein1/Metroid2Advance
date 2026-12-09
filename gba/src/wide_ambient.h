/* Scenery sprites follow the recharge ring in OBJ tile memory. */
enum { ambient_tile=428, ambient_obj=99 };
enum { bud, dome, burst, bead, ripple, drop, splash, vine_a, vine_b };
static void init_ambient(void) {
    static const uint8_t shapes[][8]={
        [bud]={0,0,0,0,0,0,0x18,0x24}, [dome]={0,0,0,0,0x18,0x24,0x42,0x42},
        [burst]={0,0,0x20,0x02,0,0x08,0,0x42}, [bead]={0,0,0,0x18,0x24,0x18},
        [ripple]={0,0,0,0,0,0,0x42,0x3c}, [drop]={0,0,0x08,0x08,0x18,0x18},
        [splash]={0,0,0,0,0x42,0x24,0,0x3c},
        [vine_a]={0x18,0x10,0x30,0x18,0x08,0x0c,0x08,0x10},
        [vine_b]={0x18,0x10,0x30,0x18,0x08,0x0c,0x04,0x08}
    };
    volatile uint32_t *dst=(volatile uint32_t *)0x06010000+ambient_tile*8;
    OBJ_PALETTE[4]=0x163c; /* orange */
    OBJ_PALETTE[5]=0x49ef; /* cool stone */
    OBJ_PALETTE[6]=0x21cc; /* vine */
    for (unsigned i=0;i<sizeof shapes/sizeof *shapes;i++)
        for (unsigned y=0;y<8;y++) {
            unsigned ink=i<=ripple ? 4 : i<=splash ? 5 : 6;
            uint32_t row=0;
            for (unsigned x=0;x<8;x++)
                if (shapes[i][y]&(128>>x)) row|=ink<<(4*x);
            *dst++=row;
        }
}

static void ambient_sprite(unsigned slot,int x,int y,unsigned tile) {
    if (x<0 || x>232 || y<0 || y>152) return;
    volatile uint16_t *obj=OAM+4*(ambient_obj+slot);
    obj[0]=y;
    obj[1]=x;
    obj[2]=(ambient_tile+tile) | (2<<10);
}

static void ambient_room(enum scenery style,int left,int top,unsigned tick) {
    /* These accents attach to authored geometry. The cave drip lands on
       the ledge and the vines hang under roots. */
    unsigned bank=rd(0xd058);
    if (style==ROCK) {
        /* Coordinates are the top-left of the drop sprite. Fall time
           and distance meet the ledge under each individual overhang. */
        static const struct { unsigned short bank,x,y,fall_ticks,distance,delay; } drips[]={
            {10,2400,2371,42,103,0},
            {10,3688,3190,24,34,41},
            {13,322,979,24,34,83},
            {14,956,3379,51,151,23},
            {10,3780,3179,29,48,100},
            {13,312,854,34,67,13},
            {10,2492,2371,43,105,66}
        };
        unsigned slot=0;
        for (unsigned i=0;i<sizeof drips/sizeof *drips;i++) {
            if (bank!=drips[i].bank) continue;
            unsigned age=(tick+drips[i].delay)&127;
            if (age>=drips[i].fall_ticks+6u) continue;
            unsigned falling=age<drips[i].fall_ticks;
            /* Exact division by 17 for the bounded fall arc on ARM7. */
            int dy=falling ? (int)((age*age*61681u)>>20) : drips[i].distance;
            int x=drips[i].x-left,y=drips[i].y+dy-top;
            if ((unsigned)x<=232 && (unsigned)y<=152)
                ambient_sprite(slot++,x,y,falling ? drop : splash);
        }
    }
    if (style==ROOTS) {
        /* Strands within a cluster have slightly different sway timings. */
        static const struct { unsigned short bank,x,y,delay; } vines[]={
            {11,3793,3184,0}, {11,3799,3184,32}, {12,2078,1388,32},
            {12,2325,1901,96}, {12,3276,3181,16}, {12,2216,2352,48},
            {12,2211,2352,80}, {12,3188,1200,8}, {12,2468,285,56},
            {11,3024,960,88}, {11,3030,960,4}, {12,2420,1976,40}
        };
        unsigned slot=0;
        for (unsigned i=0;i<sizeof vines/sizeof *vines;i++) {
            int x=vines[i].x-left,y=vines[i].y-top;
            if (bank==vines[i].bank && (unsigned)x<=232 && (unsigned)y<=152)
                ambient_sprite(slot++,x,y,((tick+vines[i].delay)&96)==64 ? vine_b : vine_a);
        }
    }
    if (style==LAVA) {
        /* Sample widely spaced columns of the current liquid shoreline.
           Resolve the level data so drained chambers lose their bubbles. */
        for (unsigned n=0;n<5;n++) {
            int wx=(left&~63)+64*(int)n;
            wx+=((wx>>6)&1) ? 3 : 39;
            unsigned age=(tick+(wx>>6)*37)&127;
            if (age>=40 || wx<left || wx-left>232) continue;
            for (int wy=(top+7)&~7;wy<top+160;wy+=8) {
                unsigned mx=(wx>>4)&255,my=(wy>>4)&255;
                const uint8_t *blocks=screen_pointer(bank,mx,my);
                if (!blocks) continue;
                unsigned block=blocks[16*(my&15)+(mx&15)];
                unsigned t=rd(0xda00+4*block+((wx>>3)&1)+2*((wy>>3)&1));
                if (t!=0x46) continue;
                if (wy<top+8) break;
                /* The tile directly above must be exposed air. */
                unsigned above_y=((wy-8)>>4)&255;
                blocks=screen_pointer(bank,mx,above_y);
                if (!blocks) break;
                block=blocks[16*(above_y&15)+(mx&15)];
                unsigned above=rd(0xda00+4*block+((wx>>3)&1)+2*(((wy-8)>>3)&1));
                if (above==0xff || above==0x7f) {
                    int y=wy-top-7;
                    unsigned shape;
                    /* Each map bank uses one style across its shorelines. */
                    if (bank==10) {
                        shape=age<25 ? bead : ripple;
                        if (age<25) y+=13-(int)age/2;
                    } else shape=age<12 ? bud : age<30 ? dome : burst;
                    ambient_sprite(n,wx-left,y,shape);
                }
                break;
            }
        }
    }
}

/* Animate the transparent vegetation copy from the original opaque rows.
   Bases stay anchored, and each tuft takes its turn leaning one pixel. */
static void ambient_tiles(enum scenery style,unsigned tick) {
    volatile uint32_t *bg=(volatile uint32_t *)0x06000000;
    if (style==SURFACE) {
        for (unsigned n=0;n<2;n++)
            for (unsigned y=0;y<5;y++) {
                unsigned i=(0xe4+n)*8+y;
                uint32_t row=bg[i]-0x11111111u;
                row+=((row | row>>1)&0x11111111);
                unsigned phase=(tick+48*n)&127;
                bg[0x1000+i]=phase>=64 && phase<96 ? row<<4 : row;
            }
    }
    if (style==LAB) {
        /* Four tiles form the mirrored red endcaps. Sweep a short gleam
           through their midtones using the original art as the mask. */
        for (unsigned half=0;half<4;half++) {
            unsigned phase=(tick+48*(half&1))&127;
            for (unsigned y=0;y<8;y++) {
                unsigned i=(0x170+half)*8+y;
                uint32_t src=bg[0x1000+i];
                uint32_t row=src | (0x11111111u & ~(src | src>>1 | src>>2));
                int x=(int)(phase/4)-(int)((y+8*(half/2))/3);
                if ((unsigned)x<7) {
                    if (half&1) x=7-x;
                    unsigned shift=4*(unsigned)x;
                    if (((src>>shift)&15)==3) row-=1u<<shift;
                }
                bg[i]=row;
            }
        }
    }
    /* Restore the opaque base from its transparent counterpart before
       applying light to the two small front windows of a save pillar. */
    unsigned tile=(style==ROCK ? 0x110 : 0x10c);
    if (rd(0xdc00+(tile&255))&128) {
        unsigned since_save=255-rd(0xd088);
        unsigned age=tick&127;
        if (since_save<recharge_frames) age=(tick&15)*4;
        /* Hold both windows at full brightness for half a second. */
        /* Let the next idle pulse start at its leading edge. */
        unsigned resume=recharge_frames+30;
        unsigned settled=since_save>=recharge_frames &&
            (since_save<resume || (age<36 && since_save-resume<age));
        unsigned ink=settled ? 2 : age<8 || age>=28 ? 3 : 4;
        for (unsigned half=0;half<2;half++) {
            unsigned i=(tile+half)*8+4;
            unsigned clean=bg[0x1000+i];
            uint32_t opaque=clean | (0x11111111u & ~(clean | clean>>1 | clean>>2));
            unsigned shift=half ? 4 : 24;
            bg[i]=(settled || age<36) ? (opaque&~(15u<<shift)) | (ink<<shift) : opaque;
        }
    }
}
