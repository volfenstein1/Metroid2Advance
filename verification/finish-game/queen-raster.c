/* Artificial display-list fixtures; compare staged rows with the original
 * ROM handler, including source writes after earlier tokens were consumed. */
#include "../replay.h"
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/sm83/sm83.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include "../../gba/src/video.c"
uint8_t ram[0x8000];
const uint8_t cartridge[16384]={0};
const uint8_t *level_bank=cartridge;
static void put(unsigned a,unsigned v){world.core->busWrite8(world.core,a,v);}
int main(int argc, char **argv){
 if(argc!=2){fprintf(stderr,"Usage: queen-raster WORLD_ROM\n");return 2;}
 struct mStandardLogger logger={0};mStandardLoggerInit(&logger);mLogSetDefaultLogger(&logger.d);
 start(&world,argv[1],0);boot_to_game(&world,1);
 size_t size=world.core->stateSize(world.core);void*save=malloc(size);world.core->saveState(world.core,save);
 const uint8_t lists[][16]={{1,29,2,76,3,84,4,255},{0x81,0,2,84,4,255},{2,50,1,80,2,135,4,255},{1,50,0x82,0,3,135,4,255}};
 unsigned cases=0;
 for(unsigned k=0;k<4;k++)for(unsigned change=0;change<2;change++){
  world.core->loadState(world.core,save);struct GB*g=world.core->board;struct SM83Core*c=g->cpu;
  put(0x2000,3);put(0xffff,0);g->memory.ime=0;c->irqPending=0;c->halted=0;
  unsigned scrolls[]={0,39,40,255},ys[]={0,112,255,64};
  put(0xc3aa,0xae);put(0xc3ab,0xc3);put(0xc206,scrolls[k]);put(0xc3a1,32);put(0xc3d2,0x1b);
  put(0xff40,0xe3);put(0xff42,ys[k]);put(0xff43,scrolls[k]);put(0xff45,14);put(0xff47,0x93);
  for(unsigned i=0;i<16;i++)put(0xc3ae + i,lists[k][i]);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  ram[0x7fff]=2;ram[0x7f41]=0x40;raster_active=1;
  for(unsigned y=0;y<161;y++)raster_scroll[y]=0xdeadbeef;
  prepare_queen_raster();unsigned line=15;uint32_t expected_rows[144],expected_palette[144][2];memset(expected_rows,0,sizeof(expected_rows));
  for(unsigned n=0;n<8;n++){
   unsigned p=get(&world,0xc3aa,1)|(get(&world,0xc3ab,1)<<8),done=get(&world,p,1)==4;
   if(get(&world,p,1)==255)break;
   c->pc=0x7c7f;c->sp=0xdfe0;c->af=0x65b0;c->bc=0x1234;c->de=0x5678;c->hl=0x9abc;
   c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);put(0xdfe0,0);put(0xdfe1,1);
   unsigned steps=0;do{world.core->step(world.core);if(++steps>1000)return 2;}while(c->pc!=0x100);
   unsigned end=done?144:get(&world,0xff45,1)+1;
   uint32_t bg=(uint16_t)(get(&world,0xff43,1)-40)|(uint32_t)(uint16_t)(get(&world,0xff42,1)-8)<<16;
   unsigned pal=get(&world,0xff47,1);const unsigned shades[]={0x7fff,0x56b5,0x294a,0};
   uint32_t first=shades[pal&3]|shades[(pal>>2)&3]<<16,second=shades[(pal>>4)&3]|shades[(pal>>6)&3]<<16;
   for(unsigned y=line;y<end;y++){expected_rows[y]=bg;expected_palette[y][0]=first;expected_palette[y][1]=second;}
   for(unsigned y=15;y<end;y++)if(raster_scroll[y+8]!=0xdeadbeef&&(raster_scroll[y+8]!=expected_rows[y]||raster_palette[y+8][0]!=expected_palette[y][0]||raster_palette[y+8][1]!=expected_palette[y][1])){printf("List%u mutation%u row%u scroll%x/%x\n",k,change,y,raster_scroll[y+8],expected_rows[y]);return 3;}
   if(done)break;
   unsigned fields[]={0xc3aa,0xc3ab,0xff42,0xff43,0xff45,0xff47};
   for(unsigned j=0;j<6;j++)ram[fields[j]-0x8000]=get(&world,fields[j],1);
   if(change){
    unsigned sources[]={0xc206,0xc3a1,0xc3d2};
    for(unsigned j=0;j<3;j++){put(sources[j],get(&world,sources[j],1)+3);ram[sources[j]-0x8000]=get(&world,sources[j],1);}
    prepare_queen_raster();
   }
   line=end;
  }
  cases++;
 }
 /* Host-only VRAM fixture: compare early rows with the existing STAT renderer,
    and verify preparation leaves pending flags available for later refreshes. */
 void *vram=mmap((void*)0x06010000,0x8000,PROT_READ|PROT_WRITE,
                MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
 if(vram==MAP_FAILED)return 4;
 for(unsigned i=0;i<0x2000;i++)ram[i]=(i*73+19)^(i>>3);
 queen_raster_masks=1;background_count=4;
 ram[0x7f4b]=40;ram[0x7f4a]=30;ram[0x7f42]=19;
 unsigned mask_cases=0;
 for(unsigned height=0;height<2;height++)for(unsigned window=0;window<2;window++)
 for(unsigned flip=0;flip<4;flip++)for(unsigned scroll=0;scroll<256;scroll+=85){
  unsigned lcd=0xc3|(height?4:0)|(window?32:0);
  for(unsigned j=0;j<4;j++){
   unsigned a=0x7e00+4*j;ram[a]=58+7*j;ram[a+1]=30+41*j;ram[a+2]=4*j;ram[a+3]=flip<<5;
   background_sprites[j]=(struct masked_sprite){j,0xffff,0xffff};
  }
  memset(vram,0xa5,0x8000);ram[0x4206]=scroll;ram[0x7f43]=scroll^0xff;
  prepare_queen_segment_masks(43,75,lcd,scroll);
  uint32_t early[64];memcpy(early,(char*)vram+8192,sizeof(early));
  for(unsigned j=0;j<4;j++)if(background_sprites[j].raster_rows!=0xffff)return 5;
  memset(vram,0xa5,0x8000);ram[0x7f43]=scroll;ram[0x7f40]=lcd;
  update_queen_masks(43,75);
  if(memcmp(early,(char*)vram+8192,sizeof(early))){printf("Early segment mask mismatch height%u window%u flip%u scroll%u\n",height,window,flip,scroll);return 6;}
  mask_cases++;
 }
 munmap(vram,0x8000);
 printf("%u early-mask fixtures match the STAT renderer and retain pending flags.\n",mask_cases);
 printf("%u original-handler staging fixtures match consumed and future body/room scroll/palette rows, including coordinate wrap.\n",cases);stop(&world);free(save);
}
