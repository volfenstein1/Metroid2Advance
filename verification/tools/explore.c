/* World-only route exploration. Native proof belongs to replay.c + compare.c. */
#include "../replay.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>
struct run { unsigned n, keys; };
static struct run *runs;
static size_t nr, cap;
static unsigned origin;
static const char *rom="roms/Metroid II - Return of Samus (World).gb";
static unsigned val(unsigned a) { return get(&world,a,1); }
static unsigned word(unsigned a) { return get(&world,a,2); }
/* Map screens wrap at 4096; keep the original RAM words untouched. */
static unsigned map_position(unsigned a) { return word(a)&4095; }
static void record_frame(unsigned keys) {
    if (nr && runs[nr-1].keys==keys && runs[nr-1].n<65535) runs[nr-1].n++;
    else { if(nr==cap) {cap=cap?cap*2:1024;runs=realloc(runs,cap*sizeof(*runs));if(!runs)fail("journal allocation");} runs[nr++]=(struct run){1,keys}; }
    step(&world,keys);frame++;
}
static void recording(const char *path) {
    FILE*f=fopen(path,"w");if(!f)fail(path);
    fprintf(f,"# World inputs since frame %u; end frame %u.\n",origin,frame);
    for(size_t i=0;i<nr;i++)fprintf(f,"1 %u/%02x\n",runs[i].n,runs[i].keys);
    fclose(f);
}
static void replay(const char *path) {
    FILE*f=fopen(path,"r");if(!f)fail(path);char line[256];
    while(fgets(line,sizeof(line),f)) {
        char*t=strtok(line," \t\r\n");if(!t||*t=='#')continue;
        unsigned repeat=strtoul(t,NULL,10),n[20],k[20],count=0;
        if(!repeat||repeat>1000)fail("invalid replay repetition");
        while((t=strtok(NULL," \t\r\n"))) {if(count==20||sscanf(t,"%u/%x",n+count,k+count)!=2||!n[count]||n[count]>65535||k[count]>255)fail("invalid replay pair");count++;}
        for(unsigned r=0;r<repeat;r++)for(unsigned j=0;j<count;j++)for(unsigned i=0;i<n[j];i++)record_frame(k[j]);
    }fclose(f);
}
static void battery(const char *path) {void*b=NULL;size_t n=world.core->savedataClone(world.core,&b);FILE*f=fopen(path,"wb");if(!f)fail(path);fwrite(b,1,n,f);fclose(f);free(b);}
static void mount(const char *path) {FILE*f=fopen(path,"rb");if(!f)fail(path);unsigned char b[8192];if(fread(b,1,sizeof(b),f)!=sizeof(b))fail("invalid World battery");fclose(f);struct VFile*v=VFileMemChunk(b,sizeof(b));if(!world.core->loadSave(world.core,v))fail("mount battery");}
static void snapshot(const char *path,bool load,bool legacy) {
    FILE*f=fopen(path,load?"rb":"wb");if(!f)fail(path);size_t n=world.core->stateSize(world.core);void*s=malloc(n);
    if(load) {if(fread(&frame,sizeof(frame),1,f)!=1||fread(s,1,n,f)!=n||!world.core->loadState(world.core,s))fail("load snapshot");}
    else {world.core->saveState(world.core,s);fwrite(&frame,sizeof(frame),1,f);fwrite(s,1,n,f);}fclose(f);free(s);
    if(legacy){origin=frame;nr=0;return;}
    char side[512];snprintf(side,sizeof(side),"%s.journal",path);f=fopen(side,load?"rb":"wb");if(!f)fail(side);
    if(load) {if(fread(&origin,sizeof(origin),1,f)!=1||fread(&nr,sizeof(nr),1,f)!=1)fail("journal header");if(nr>cap){cap=nr;runs=realloc(runs,cap*sizeof(*runs));}if(fread(runs,sizeof(*runs),nr,f)!=nr)fail("journal body");}
    else {fwrite(&origin,sizeof(origin),1,f);fwrite(&nr,sizeof(nr),1,f);fwrite(runs,sizeof(*runs),nr,f);}fclose(f);
    snprintf(side,sizeof(side),"%s.sram",path);if(load)mount(side);else battery(side);
}
static void info(void) {
    printf("f=%u xy=%u,%u bank=%x pose=%x arc=%x hp=%x ammo=%x/%x count=%x mode=%x door=%x quake=%u shake=%u acid=%x weapon=%x tanks=%u items=%x cam=%u,%u map_xy=%u,%u\n",frame,word(0xffc2),word(0xffc0),val(0xd058),val(0xd020),val(0xd026),word(0xd051),word(0xd053),word(0xd081),val(0xd09a),val(0xff9b),word(0xd08e),val(0xd091),val(0xd083),val(0xd062),val(0xd04d),val(0xd050),val(0xd045),word(0xffca),word(0xffc8),map_position(0xffc2),map_position(0xffc0));
    for(unsigned a=0xc600;a<0xc800;a+=32)if(val(a)!=255)printf(" slot%x status%x spawn%x xy=%d,%d hp=%u phase=%x\n",a,val(a),val(a+29),(int)val(a+2)+(signed char)val(a+16)*256,(int)val(a+1)+(signed char)val(a+15)*256,val(a+12),val(a+3));
    if(val(0xd08b)&0x10)printf(" queen health=%u state=%x eating=%x head=%u,%u neck=%x stun=%u\n",val(0xc3d3),val(0xc3c3),val(0xd090),val(0xc3a8),val(0xc3a9),val(0xc3c1),val(0xc3d0));
    fflush(stdout);
}
static unsigned jump(unsigned keys,unsigned *off,unsigned minimum) {
    unsigned p=val(0xd020),arc=val(0xd026);
    if(((p==0||p==3)&&*off>=3)||p==9||p==10||((p==1||p==2)&&arc<64)||(p==2&&arc>=minimum&&arc<128&&*off>=3))keys|=1;
    if(keys&1)*off=0;else (*off)++;return keys;
}
static void move(unsigned target,unsigned low,unsigned high,int direction) {
    unsigned best=UINT_MAX,stale=0,off=8,dir=16,begin=frame,bank=val(0xd058),best_step=0,keys[600];
    size_t initial_nr=nr;unsigned initial_tail=nr?runs[nr-1].n:0;
    void *initial=malloc(world.core->stateSize(world.core));world.core->saveState(world.core,initial);
    for(unsigned i=0;i<600;i++) {
        unsigned x=map_position(0xffc2),y=map_position(0xffc0),distance;
        if(direction<0) {if(x<=target)break;dir=32;distance=x-target;}
        else if(direction>0) {if(x>=target)break;dir=16;distance=target-x;}
        else {if(y<=target)break;if(x<low)dir=16;if(x>high)dir=32;distance=y-target;}
        if(distance<best){best=distance;stale=0;best_step=i;}else stale++;
        if(stale>=120){
            puts("STOP: 120 frames without objective progress; restoring last progress point");
            world.core->loadState(world.core,initial);frame=begin;nr=initial_nr;if(nr)runs[nr-1].n=initial_tail;
            for(unsigned j=0;j<best_step;j++)record_frame(keys[j]);
            break;
        }
        keys[i]=jump(dir,&off,abs(direction)==2?124:108);record_frame(keys[i]);if(val(0xff9b)!=4||val(0xd058)!=bank)break;
    }
    free(initial);printf("movement frames=%u best_distance=%u\n",frame-begin,best);
}
static void fight(unsigned spawn,bool beam) {
    unsigned count=val(0xd09a),off=8,begin=frame,health=UINT_MAX,gun_phase=0;
    for(unsigned i=0;i<600&&val(0xd09a)==count&&val(0xff9b)==4;i++) {
        unsigned a;for(a=0xc600;a<0xc800;a+=32)if(val(a)!=255&&val(a+29)==spawn)break;
        if(a==0xc800){puts("STOP: target enemy absent");break;}
        bool zeta=!beam&&word(a+30)==0x7276; /* World enAI_zetaMetroid */
        if(beam && val(a+3)>=0xe0){puts("Target defeated; drop available");break;}
        /* The entrance freezes Samus, but firing still consumes missiles. */
        if(!beam && val(0xc463)) {record_frame(0);continue;}
        int ex=(int)val(a+2)+(signed char)val(a+16)*256,ey=(int)val(a+1)+(signed char)val(a+15)*256;
        /* Inactive Metroid coordinates can wrap on the 8-bit screen axis
           without updating their extended byte. Use the nearest screen delta. */
        int dx=(signed char)(ex-(int)val(0xd03c)),dy=(signed char)((int)val(0xd03b)-ey);unsigned dir=dx>0?16:32,keys=abs(dx)>8?dir:0;bool fire=false;
        if(val(a)==0) {
            /* 02:737x explicitly rejects upward missiles against a Zeta. */
            if(!zeta&&abs(dx)<18&&dy>22&&dy<105){keys|=0x42;fire=true;}
            else if(abs(dx)<18&&dy< -20&&dy> -100&&val(0xd020)!=0&&val(0xd020)!=3){keys|=0x82;fire=true;}
            else if(abs(dy)<18&&abs(dx)>20){keys=dir|2;fire=true;}
        }
        if(dy< -18 && !fire)off++;
        else if(!fire)keys=jump(zeta&&!keys?dir:keys,&off,108);
        else {unsigned p=val(0xd020);if(p==9||p==10||((p==1||p==2)&&val(0xd026)<64))keys|=1;off++;}
        if(beam){if(!fire)gun_phase=0;else if(gun_phase++%8>=3)keys&=~2u;}
        record_frame(keys);unsigned h=val(a+12);if(h!=health){health=h;printf("fight f=%u health=%u ammo=%x hp=%x\n",frame,h,word(0xd053),word(0xd051));fflush(stdout);}
        if(!word(0xd053)){puts("STOP: out of missiles");break;}
    }printf("fight frames=%u\n",frame-begin);
}
static void collect(unsigned spawn) {
    unsigned begin=frame,off=8;
    for(unsigned i=0;i<600&&val(0xff9b)==4;i++) {
        unsigned a;for(a=0xc600;a<0xc800;a+=32)if(val(a)!=255&&val(a+29)==spawn)break;
        if(a==0xc800){puts("Drop collected or absent");break;}
        if(val(a+3)<0xe0){puts("STOP: target is still alive");break;}
        int dx=(int)val(a+2)+(signed char)val(a+16)*256-(int)val(0xd03c);
        int dy=(int)val(0xd03b)-(int)val(a+1)-(signed char)val(a+15)*256;
        unsigned keys=dx>2?16:dx< -2?32:0;
        if(dy>14)keys=jump(keys,&off,108);else off++;
        record_frame(keys);
    }printf("collection frames=%u\n",frame-begin);
}
/* Stay inside a narrow arena: turn to track the target without chasing it
   through a door. Every accepted frame still uses ordinary hardware buttons. */
static void sentry(unsigned spawn) {
    unsigned begin=frame,count=val(0xd09a),bank=val(0xd058),health=UINT_MAX;
    for(unsigned i=0;i<600&&val(0xff9b)==4&&val(0xd09a)==count&&val(0xd058)==bank;i++) {
        unsigned a;for(a=0xc600;a<0xc800;a+=32)if(val(a)!=255&&val(a+29)==spawn)break;
        if(a==0xc800){puts("STOP: target enemy absent");break;}
        unsigned keys=0;
        if(!val(0xc463)) {
            int dx=(signed char)(val(a+2)-val(0xd03c));
            int dy=(signed char)(val(0xd03b)-val(a+1));
            if(abs(dx)<18&&dy>22&&dy<105)keys=0x42;
            else if((dx>0)!=(val(0xd02b)!=0))keys=dx>0?16:32;
            else if(abs(dy)<20)keys=2;
        }
        record_frame(keys);
        unsigned h=val(a+12);if(h!=health){health=h;printf("sentry f=%u health=%u ammo=%x hp=%x\n",frame,h,word(0xd053),word(0xd051));fflush(stdout);}
        if(!word(0xd053)){puts("STOP: out of missiles");break;}
    }
    printf("sentry frames=%u\n",frame-begin);
}
static void land(unsigned target) {
    unsigned begin=frame,bank=val(0xd058),best=map_position(0xffc0),stale=0;
    for(unsigned i=0;i<600&&val(0xff9b)==4&&val(0xd058)==bank;i++) {
        unsigned x=map_position(0xffc2),y=map_position(0xffc0),p=val(0xd020);
        if(i&&(p==0||p==3||p==5))break;
        if(y>best){best=y;stale=0;}else stale++;
        if(stale>=120){puts("STOP: landing has no downward progress");break;}
        record_frame(x+2<target?16:x>target+2?32:0);
    }
    printf("landing frames=%u\n",frame-begin);
}
/* Physics lookahead: only normal buttons cross back into the accepted journal. */
#define SEEK_BEAM 10
#define SEEK_DEPTH 60
struct seek_node { void *state; unsigned char keys[SEEK_DEPTH]; unsigned depth,x,y,pose,arc,last; int score,dist,hp; };
static unsigned char seek_rom[262144],seek_tiles[1024],seek_props[256],seek_limit;
static int seek_distance[512*512],seek_queue[512*512];
static int bcd_health(void) { unsigned h=word(0xd051);return (h>>8)*100+((h>>4)&15)*10+(h&15); }
static unsigned map_glyph(unsigned bank,unsigned x,unsigned y) {
    unsigned scr=((y>>8)<<4)|(x>>8),base=bank*16384;
    unsigned p=(seek_rom[base+2*scr]|seek_rom[base+2*scr+1]<<8)&16383;
    unsigned m=seek_rom[base+p+((y>>4)&15)*16+((x>>4)&15)];
    return seek_tiles[4*m+((y>>3)&1)*2+((x>>3)&1)];
}
static bool seek_open(unsigned bank,int x,int y) {
    if(x<6||y<6||x>4089||y>4089)return false;
    for(int sy=-5;sy<=5;sy+=10)for(int sx=-5;sx<=5;sx+=10) {
        unsigned g=map_glyph(bank,x+sx,y+sy);
        if(g<seek_limit)return false;
    }return true;
}
static int seek_metric(unsigned x,unsigned y,unsigned pose) {
    /* All poses keep the same feet. A foot-based anchor avoids planning a
       short jump whose center clears a ledge while its feet still hit it. */
    (void)pose;
    int cx=x+8,cy=y+22,best=1000000;
    int gx=(cx+4)/8,gy=(cy+4)/8;
    for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++) {
        int xx=gx+dx,yy=gy+dy;if(xx<0||xx>=512||yy<0||yy>=512)continue;
        int d=seek_distance[yy*512+xx];if(d<0)continue;
        int v=d*8+abs(xx*8-cx)+abs(yy*8-cy);if(v<best)best=v;
    }return best;
}
static bool seek_duplicate(const struct seek_node *a,const struct seek_node *b) {
    return a->x/4==b->x/4&&a->y/4==b->y/4&&a->pose==b->pose&&a->arc/8==b->arc/8&&a->last==b->last;
}
static void seek(unsigned tx,unsigned ty,bool fire) {
    static const unsigned actions[]={0,16,32,1,17,33,64,128,80,96,2,18,34,66,130};
    unsigned action_count=fire?sizeof(actions)/sizeof(*actions):10;
    unsigned bank=val(0xd058),begin=frame;int initial_hp=bcd_health();
    FILE*f=fopen(rom,"rb");if(!f||fread(seek_rom,1,sizeof(seek_rom),f)!=sizeof(seek_rom))fail("seek ROM");fclose(f);
    for(unsigned i=0;i<1024;i++)seek_tiles[i]=val(0xda00+i);
    for(unsigned i=0;i<256;i++)seek_props[i]=val(0xdc00+i);
    seek_limit=val(0xd056);
    for(unsigned i=0;i<512*512;i++)seek_distance[i]=-1;
    int gx=(tx+8+4)/8,gy=(ty+22+4)/8,start=-1,near=INT_MAX;
    for(int dy=-4;dy<=4;dy++)for(int dx=-4;dx<=4;dx++) {
        int xx=gx+dx,yy=gy+dy,d=dx*dx+dy*dy;
        if(xx<0||xx>=512||yy<0||yy>=512||d>=near||!seek_open(bank,xx*8,yy*8))continue;
        near=d;start=yy*512+xx;
    }
    if(start<0){puts("SEEK: target is blocked in the map");return;}
    unsigned head=0,tail=0;seek_queue[tail++]=start;seek_distance[start]=0;
    while(head<tail) {
        int i=seek_queue[head++],x=i%512,y=i/512;
        const int dirs[]={-1,1,-512,512};
        for(unsigned j=0;j<4;j++) {
            int k=i+dirs[j],xx=k%512,yy=k/512;
            if(k<0||k>=512*512||abs(xx-x)+abs(yy-y)!=1||seek_distance[k]>=0||!seek_open(bank,xx*8,yy*8))continue;
            seek_distance[k]=seek_distance[i]+1;seek_queue[tail++]=k;
        }
    }
    size_t size=world.core->stateSize(world.core);void *initial=malloc(size);world.core->saveState(world.core,initial);
    struct seek_node beam[SEEK_BEAM]={0},next[SEEK_BEAM]={0},candidate={0},best={0};
    for(unsigned i=0;i<SEEK_BEAM;i++){beam[i].state=malloc(size);next[i].state=malloc(size);}
    candidate.state=malloc(size);
    memcpy(beam[0].state,initial,size);beam[0].x=map_position(0xffc2);beam[0].y=map_position(0xffc0);beam[0].pose=val(0xd020);
    beam[0].dist=seek_metric(beam[0].x,beam[0].y,beam[0].pose);beam[0].score=beam[0].dist;beam[0].hp=initial_hp;
    best=beam[0];best.state=malloc(size);memcpy(best.state,initial,size);
    int initial_distance=best.dist;
    unsigned count=1,simulated=0,best_depth=0;bool reached=false;clock_t started=clock();
    for(unsigned depth=0;depth<SEEK_DEPTH&&!reached;depth++) {
        unsigned kept=0;
        for(unsigned n=0;n<count&&!reached;n++)for(unsigned a=0;a<action_count;a++) {
            /* Aiming ends a spin jump. Reserve pose changes for the ground or
               Morph/Spider navigation instead of stranding an airborne plan. */
            unsigned pose=beam[n].pose;
            if((actions[a]&0xc0)&&(pose==1||pose==2||pose==7||pose==9||pose==10||pose==15))continue;
            world.core->loadState(world.core,beam[n].state);
            for(unsigned k=0;k<8;k++){step(&world,actions[a]);simulated++;}
            if(val(0xff9b)!=4||val(0xd058)!=bank)continue;
            candidate.x=map_position(0xffc2);candidate.y=map_position(0xffc0);candidate.pose=val(0xd020);candidate.arc=val(0xd026);
            /* A jump against a low ceiling can advance Samus by a screen in
               the World game without moving the camera. Do not select that
               glitch, or a warping door, as progress toward a local waypoint. */
            if(abs((int)candidate.x-(int)beam[n].x)>32 ||
               abs((int)candidate.y-(int)beam[n].y)>32)continue;
            candidate.hp=bcd_health();candidate.depth=depth+1;candidate.last=actions[a];
            candidate.dist=seek_metric(candidate.x,candidate.y,candidate.pose);
            candidate.score=candidate.dist+8*(initial_hp-candidate.hp)+(val(0xd062)?30:0);
            memcpy(candidate.keys,beam[n].keys,depth);candidate.keys[depth]=actions[a];
            world.core->saveState(world.core,candidate.state);
            bool goal=abs((int)candidate.x-(int)tx)<=8&&abs((int)candidate.y-(int)ty)<=12;
            if(goal||candidate.score<best.score){void *dest=best.state;best=candidate;best.state=dest;memcpy(dest,candidate.state,size);best_depth=depth;}
            if(goal){reached=true;break;}
            bool duplicate=false;for(unsigned i=0;i<kept;i++)if(seek_duplicate(&candidate,&next[i])){duplicate=true;break;}
            if(duplicate)continue;
            unsigned at=0;while(at<kept&&next[at].score<=candidate.score)at++;
            if(at>=SEEK_BEAM)continue;
            unsigned end=kept<SEEK_BEAM?kept:SEEK_BEAM-1;void *dest=next[end].state;
            for(unsigned i=end;i>at;i--)next[i]=next[i-1];
            next[at]=candidate;next[at].state=dest;memcpy(dest,candidate.state,size);
            if(kept<SEEK_BEAM)kept++;
        }
        if(!kept&&!reached)break;
        for(unsigned i=0;i<kept;i++){void *dest=beam[i].state;beam[i]=next[i];beam[i].state=dest;memcpy(dest,next[i].state,size);}
        count=kept;
        if((depth>best_depth+15)||((double)(clock()-started)/CLOCKS_PER_SEC>20))break;
    }
    world.core->loadState(world.core,initial);
    if(best.depth)for(unsigned j=0;j<best.depth;j++)for(unsigned k=0;k<8;k++)record_frame(best.keys[j]);
    printf("SEEK: %s accepted=%u simulated=%u distance=%d->%d seconds=%.3f\n",reached?"reached":"partial",frame-begin,simulated,initial_distance,best.dist,(double)(clock()-started)/CLOCKS_PER_SEC);
    for(unsigned i=0;i<SEEK_BEAM;i++){free(beam[i].state);free(next[i].state);}free(candidate.state);free(best.state);free(initial);
}

#include "combat-search.h"

static void cold(void) {
    void*b=NULL;size_t n=world.core->savedataClone(world.core,&b);stop(&world);start(&world,rom,0);
    struct VFile*v=VFileMemChunk(b,n);world.core->loadSave(world.core,v);free(b);boot_to_game(&world,true);frame=origin=0;nr=0;
}
int main(int argc,char **argv) {
    if(argc!=2){fprintf(stderr,"Usage: explore WORLD_BATTERY\n");return 2;}
    struct mStandardLogger logger = {0};mStandardLoggerInit(&logger);mLogSetDefaultLogger(&logger.d);
    start(&world,rom,0);mount(argv[1]);boot_to_game(&world,true);info();
    char line[512],path[480];unsigned n,k,lo,hi;
    while(fgets(line,sizeof(line),stdin)) {
        if(sscanf(line,"%u %x",&n,&k)==2) {if(n>600||k>255||(k&0x30)==0x30||(k&0xc0)==0xc0){puts("REJECT: movement step limit/keys");continue;}for(unsigned i=0;i<n;i++)record_frame(k);}
        else if(sscanf(line,"wait %u",&n)==1){for(unsigned i=0;i<n;i++)record_frame(0);}
        else if(sscanf(line,"seekfire %u %u",&n,&lo)==2)seek(n,lo,true);
        else if(sscanf(line,"seek %u %u",&n,&lo)==2)seek(n,lo,false);
        else if(sscanf(line,"climb %u %u %u",&n,&lo,&hi)==3)move(n,lo,hi,0);
        else if(sscanf(line,"westlow %u",&n)==1)move(n,0,0,-2);
        else if(sscanf(line,"west %u",&n)==1)move(n,0,0,-1);
        else if(sscanf(line,"eastlow %u",&n)==1)move(n,0,0,2);
        else if(sscanf(line,"east %u",&n)==1)move(n,0,0,1);
        else if(sscanf(line,"collect %x",&n)==1)collect(n);
        else if(sscanf(line,"hunt %x",&n)==1)fight(n,true);
        else if(sscanf(line,"duel %x",&n)==1)duel(n);
        else if(sscanf(line,"fight %x",&n)==1)fight(n,false);
        else if(sscanf(line,"sentry %x",&n)==1)sentry(n);
        else if(sscanf(line,"land %u",&n)==1)land(n);
        else if(sscanf(line,"replay %479s",path)==1)replay(path);
        else if(sscanf(line,"legacy %479s",path)==1)snapshot(path,true,true);
        else if(sscanf(line,"save %479s",path)==1)snapshot(path,false,false);
        else if(sscanf(line,"load %479s",path)==1)snapshot(path,true,false);
        else if(sscanf(line,"record %479s",path)==1)recording(path);
        else if(sscanf(line,"battery %479s",path)==1)battery(path);
        else if(sscanf(line,"peek %x",&n)==1){for(unsigned a=n;a<n+32;a++)printf("%02x ",val(a));puts("");}
        else if(sscanf(line,"dump %479s",path)==1){FILE*f=fopen(path,"wb");if(!f)fail(path);for(unsigned a=0x8000;a<0x10000;a++)fputc(world.core->rawRead8(world.core,a,-1),f);fclose(f);}
        else if(sscanf(line,"screen %479s",path)==1){FILE*f=fopen(path,"wb");if(!f)fail(path);fprintf(f,"P6\n160 144\n255\n");for(int y=0;y<144;y++)for(int x=0;x<160;x++){unsigned c=world.pixels[y*256+x];unsigned char rgb[]={c&255,(c>>8)&255,(c>>16)&255};fwrite(rgb,1,3,f);}fclose(f);}
        else if(!strncmp(line,"cold",4))cold();
        else if(!strncmp(line,"mark",4)){origin=frame;nr=0;}
        else if(!strncmp(line,"quit",4))break;
        info();
    }stop(&world);free(runs);return 0;
}
