/* Compare the optimized STAT handler with instructions executed by the original
 * ROM, including residual stack bytes, preserved registers and exact clocks.
 * Artificial CPU fixtures are isolated unit tests, not playthrough evidence. */
#include "../replay.h"
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/sm83/sm83.h>
#include <stdlib.h>
#include <string.h>
#include "../../gba/src/logic.h"
Registers regs;
const uint8_t cartridge[16384]={0};
const uint8_t *level_bank=cartridge;
uint8_t ram[0x8000];
uint32_t dirty_tiles[16];
unsigned save_enabled;
static uint8_t fixture_save[8192];
unsigned copy_credits_bytes(unsigned address, const uint8_t *src, unsigned count) {
 if(address<0xa000||address+count>0xc000)exit(26);
    for (unsigned i = 0; i < count; i++) {
        uint8_t value = src[i];
        fixture_save[address-0xa000+i] = ram[address-0x8000+i] = value;
        if (value == 0xf0) return i+1;
    }
    return count;
}
void fill_boot_map(unsigned index, unsigned count, unsigned tile) {
    (void)index; (void)count; (void)tile;
    fail("Unexpected reboot map fill in credits fixture");
}
static unsigned fixture_map_writes;
void write_map_tile(unsigned index, uint8_t value) {
 if(index>=2048||value!=255)exit(22);
 fixture_map_writes++;
}
static void put(unsigned a,unsigned v){world.core->busWrite8(world.core,a,v);}
int main(int argc, char **argv){
 if(argc!=2){fprintf(stderr,"Usage: queen-handler WORLD_ROM\n");return 2;}
 struct mStandardLogger logger = {0};mStandardLoggerInit(&logger);mLogSetDefaultLogger(&logger.d);
 start(&world,argv[1],0);boot_to_game(&world,1);
 struct GB*g=world.core->board;struct SM83Core*c=g->cpu;
 size_t size=world.core->stateSize(world.core);void*s=malloc(size);world.core->saveState(world.core,s);
 unsigned cases[]={0xff,1,2,3,4,0x81,0x82,0x83};
 for(unsigned n=0;n<8;n++)for(unsigned col=0;col<2;col++){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=0x7c7f;c->sp=0xdfe0;c->af=0x65b0;c->bc=0x1234;c->de=0x5678;c->hl=0x9abc;c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  put(0xdfe0,0x00);put(0xdfe1,0x01);put(0xc3aa,0xae);put(0xc3ab,0xc3);
  put(0xc3ae,cases[n]);put(0xc3af,42);put(0xc3b0,4);put(0xc3b1,0xff);
  put(0xc3a1,0x31);put(0xc3d2,col?0x1b:0);put(0xc206,0x19);
  put(0xff40,0xe3);put(0xff42,0x55);put(0xff43,0x18);
  put(0xff45,23);put(0xff47,0xe4);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;Z=1;N=0;HC=1;CY=1;dmg_ticks=16;
  queen_lcd_handler();unsigned ret=pop();if(ret!=0x100)return 4;
  int t=mTimingCurrentTime(&g->timing);unsigned steps=0;
  do{world.core->step(world.core);if(++steps>1000)return 5;}while(c->pc!=0x100);
  unsigned ticks=(mTimingCurrentTime(&g->timing)-t)/2;
  unsigned bad=0;for(unsigned a=0xc000;a<0xe000;a++)if(ram[a-0x8000]!=get(&world,a,1)){printf("RAM %04x %02x/%02x\n",a,get(&world,a,1),ram[a-0x8000]);bad++;}
  unsigned fields[]={0xff40,0xff42,0xff43,0xff45,0xff47};for(unsigned k=0;k<5;k++)if(ram[fields[k]-0x8000]!=get(&world,fields[k],1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  printf("token%02x pal%u clocks%u/%u differences%u\n",cases[n],col,ticks,dmg_ticks,bad);
  if(ticks!=dmg_ticks||bad)return 1;
 }
 puts("All original-ROM handler cases match memory, registers and clocks.");
 unsigned counts[]={1,8,48,256};
 for(unsigned n=0;n<4;n++)for(unsigned carry=0;carry<2;carry++){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  unsigned pc=counts[n]==48?0x7163:0x7155;
  c->pc=pc;c->sp=0xdfe0;c->af=0x65a0|(carry<<4);
  c->bc=((counts[n]&255)<<8)|6;c->de=0xc040;c->hl=0xc308;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned i=0;i<256;i++)put(0xc308+i,(i*73+19)&255);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;
  Z=1;N=0;HC=1;CY=carry;dmg_ticks=8;frame_limit=0;
  if(!copy_queen_oam())return 6;
  int t=mTimingCurrentTime(&g->timing);unsigned steps=0;
  do{world.core->step(world.core);if(++steps>10000)return 7;}while(c->pc!=pc+6);
  unsigned ticks=(mTimingCurrentTime(&g->timing)-t)/2,bad=0;
  for(unsigned a=0xc000;a<0xe000;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  printf("OAM count%u carry%u clocks%u/%u differences%u\n",counts[n],carry,ticks,dmg_ticks,bad);
  if(ticks!=dmg_ticks||bad)return 1;
 }
 for(unsigned count=1;count<=12;count+=11)for(unsigned delta=0;delta<256;delta+=85){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=0x721a;c->sp=0xdfe0;c->af=0x65a0;
  c->bc=(delta<<8)|(255-delta);c->de=(count<<8)|0x73;c->hl=0xc338;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned i=0;i<48;i++)put(0xc338+i,(i*73+19)&255);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;
  Z=1;N=0;HC=1;CY=0;dmg_ticks=8;frame_limit=0;
  if(!adjust_queen_wall())return 9;
  int t=mTimingCurrentTime(&g->timing);unsigned steps=0;
  do{world.core->step(world.core);if(++steps>10000)return 10;}while(c->pc!=0x7225);
  unsigned ticks=(mTimingCurrentTime(&g->timing)-t)/2,bad=0;
  for(unsigned a=0xc000;a<0xe000;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  printf("Wall count%u delta%u clocks%u/%u differences%u\n",count,delta,ticks,dmg_ticks,bad);
  if(ticks!=dmg_ticks||bad)return 1;
 }
 for(unsigned count=1;count<=62;count+= (count==1?11:25))for(unsigned delta=0;delta<256;delta+=85){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=0x71ee;c->sp=0xdfe0;c->af=0x65b0;
  c->bc=(delta<<8)|(255-delta);c->de=0x0573;c->hl=0xc300+5+4*count;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned i=0;i<256;i++)put(0xc300+i,(i*73+19)&255);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;
  Z=1;N=0;HC=1;CY=1;dmg_ticks=8;frame_limit=queen_event_limit=0;
  if(adjust_queen_neck()!=0x71fb)return 12;
  int t=mTimingCurrentTime(&g->timing);unsigned steps=0;
  do{world.core->step(world.core);if(++steps>10000)return 13;}while(c->pc!=0x71fb);
  unsigned ticks=(mTimingCurrentTime(&g->timing)-t)/2,bad=0;
  for(unsigned a=0xc000;a<0xe000;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  printf("Neck count%u delta%u clocks%u/%u differences%u\n",count,delta,ticks,dmg_ticks,bad);
  if(ticks!=dmg_ticks||bad)return 1;
 }
 for(unsigned stride=2;stride<=32;stride+=30)for(unsigned count=1;count<=3;count+=2)
 for(unsigned delta=0;delta<256;delta+=85)for(unsigned edge=0;edge<2;edge++){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  unsigned pc=stride==32?0x7200:0x720f, end=pc+(stride==32?10:6);
  c->pc=pc;c->sp=0xdfe0;c->af=0x65b0;
  c->bc=(delta<<8)|(255-delta);c->de=(count<<8)|0x73;
  c->hl=stride==32?0xc741:(edge?0xc3ff:0xc3e6);
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned i=0;i<0x800;i++)put(0xc000+i,(i*73+19)&255);
  for(unsigned a=0xc000;a<0x10000;a++)ram[a-0x8000]=get(&world,a,1);
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;
  Z=1;N=0;HC=1;CY=1;dmg_ticks=24;frame_limit=queen_event_limit=0;
  if(!adjust_queen_actors(stride))return 18;
  int t=mTimingCurrentTime(&g->timing);unsigned steps=0;
  do{world.core->step(world.core);if(++steps>1000)return 19;}while(c->pc!=end);
  unsigned ticks=(mTimingCurrentTime(&g->timing)-t)/2,bad=0;
  for(unsigned a=0xc000;a<0xe000;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  if(ticks!=dmg_ticks||bad){printf("Actors stride%u count%u delta%u clocks%u/%u differences%u AF%x/%x\n",stride,count,delta,ticks,dmg_ticks,bad,c->af,A<<8|flags());return 20;}
 }
 puts("64 camera actor fixtures match original memory, stack, registers and clocks.");
 for(unsigned kind=0;kind<2;kind++)for(unsigned stride=2;stride<=32;stride+=30){
  D=3;HL=0xc741;SP=0xdfe0;dmg_ticks=70000;
  frame_limit=kind?0:70224;queen_event_limit=kind?70224:0;
  Registers before=regs;
  if(adjust_queen_actors(stride)||memcmp(&before,&regs,sizeof(regs))||dmg_ticks!=70000)return 21;
 }
 frame_limit=queen_event_limit=0;
 for(unsigned site=0;site<2;site++)for(unsigned deadline=0;deadline<=84;deadline++){
  world.core->loadState(world.core,s);put(0xffff,0);put(0xff82,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  unsigned pc=site?0x2c64:0x031d;
  c->pc=pc;c->af=0x65b0;c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  A=0x65;Z=1;N=0;HC=1;CY=1;dmg_ticks=0;
  unsigned next=advance_queen_poll(pc,deadline);
  int t=mTimingCurrentTime(&g->timing);unsigned ticks=0;
  while(ticks<deadline){world.core->step(world.core);ticks=(mTimingCurrentTime(&g->timing)-t)/2;}
  if(c->pc!=next||c->af!=(A<<8|flags())||ticks!=dmg_ticks){
   printf("Poll %x deadline%u PC%x/%x AF%x/%x clocks%u/%u\n",pc,deadline,c->pc,next,c->af,A<<8|flags(),ticks,dmg_ticks);return 16;
  }
 }
 puts("170 original-ROM poll-boundary fixtures match PC, flags and clocks.");
 for(unsigned kind=0;kind<2;kind++)for(unsigned deadline=1;deadline<=864;deadline++){
  world.core->loadState(world.core,s);put(0x2000,3);put(0xffff,0);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=0x71ee;c->af=0x65b0;c->bc=0x53f1;c->de=0x0573;c->hl=0xc335;c->sp=0xdfe0;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned i=0;i<256;i++){unsigned v=(i*73+19)&255;put(0xc300+i,v);ram[0x4300+i]=v;}
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;Z=1;N=0;HC=1;CY=1;
  dmg_ticks=8;frame_limit=kind?deadline:70224;queen_event_limit=kind?0:deadline;
  frame_irq_delay=frame_irq_extend=0;
  unsigned next=adjust_queen_neck();
  int t=mTimingCurrentTime(&g->timing);unsigned ticks=0;
  while(ticks<deadline&&c->pc!=0x71fb){world.core->step(world.core);ticks=(mTimingCurrentTime(&g->timing)-t)/2;}
  unsigned bad=0;for(unsigned a=0xc300;a<0xc400;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  if(c->pc!=next||ticks!=dmg_ticks||bad||(kind&&ticks>=deadline&&frame_irq_delay!=ticks-deadline)){
   printf("Neck boundary%u kind%u PC%x/%x clocks%u/%u differences%u\n",deadline,kind,c->pc,next,ticks,dmg_ticks,bad);return 17;
  }
 }
 puts("1728 neck STAT/VBlank instruction-boundary fixtures match the original ROM.");
 uint8_t source_bank[16384];FILE*rom_file=fopen(argv[1],"rb");
 if(!rom_file||fseek(rom_file,5*16384,SEEK_SET)||fread(source_bank,1,16384,rom_file)!=16384)return 23;
 fclose(rom_file);level_bank=source_bank;
 unsigned lengths[]={1,16,256,2048},limits[]={1,44,52,1000,70224,200000};
 for(unsigned clear=0;clear<2;clear++)for(unsigned n=0;n<4;n++)for(unsigned j=0;j<6;j++){
  world.core->loadState(world.core,s);put(0x2000,5);put(0xffff,0);put(0xff40,3);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=clear?0x381:0x38a;c->sp=0xdfe0;c->af=0x65b0;
  c->bc=lengths[n];c->de=0x8000;c->hl=clear?0x9fff:0x5000;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned a=0x8000;a<0xa000;a++){put(a,0x55);ram[a-0x8000]=0x55;}
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;Z=1;N=0;HC=1;CY=1;
  ram[0x7f40]=3;ram[0x7f9b]=0x12;dmg_ticks=8;frame_limit=queen_event_limit=0;
  lcd_load_active=1;lcd_load_boundary=limits[j];fixture_map_writes=0;
  memset(dirty_tiles,0,sizeof(dirty_tiles));
  unsigned next=load_screen_vram(clear, c->pc);if(!next)return 24;
  int t=mTimingCurrentTime(&g->timing);unsigned ticks=0;
  while(ticks<dmg_ticks){world.core->step(world.core);ticks=(mTimingCurrentTime(&g->timing)-t)/2;}
  unsigned bad=0;for(unsigned a=0x8000;a<0xa000;a++)if(ram[a-0x8000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  if(clear&&fixture_map_writes!=lengths[n]-BC)bad++;
  if(!clear)for(unsigned tile=0;tile<384;tile++){
   unsigned expected=tile<(lengths[n]-BC+15)/16;
   if(((dirty_tiles[tile>>5]>>(tile&31))&1)!=expected)bad++;
  }
  if(ticks!=dmg_ticks||c->pc!=next||bad){printf("LCD load clear%u count%u limit%u PC%x/%x clocks%u/%u differences%u\n",clear,lengths[n],limits[j],c->pc,next,ticks,dmg_ticks,bad);return 25;}
 }
 rom_file=fopen(argv[1],"rb");
 if(!rom_file||fseek(rom_file,6*16384,SEEK_SET)||fread(source_bank,1,16384,rom_file)!=16384)return 27;
 fclose(rom_file);level_bank=source_bank;
 for(unsigned j=0;j<6;j++){
  world.core->loadState(world.core,s);put(0x2000,6);put(0xffff,0);put(0xff40,3);put(0x0000,10);
  g->memory.ime=0;c->irqPending=0;c->halted=0;
  c->pc=0x3c7d;c->sp=0xdfe0;c->af=0x65b0;c->bc=0x7351;c->de=0xa800;c->hl=0x7920;
  c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  for(unsigned a=0xa000;a<0xc000;a++){put(a,0x55);ram[a-0x8000]=fixture_save[a-0xa000]=0x55;}
  A=c->a;BC=c->bc;DE=c->de;HL=c->hl;SP=c->sp;Z=1;N=0;HC=1;CY=1;
  ram[0x7f40]=3;ram[0x7f9b]=0x12;dmg_ticks=8;save_enabled=1;
  lcd_load_active=1;lcd_load_boundary=limits[j];
  unsigned next=load_credits_text();if(!next)return 28;
  int t=mTimingCurrentTime(&g->timing);unsigned ticks=0;
  while(ticks<dmg_ticks){world.core->step(world.core);ticks=(mTimingCurrentTime(&g->timing)-t)/2;}
  unsigned bad=0;for(unsigned a=0xa000;a<0xc000;a++)if(ram[a-0x8000]!=get(&world,a,1)||fixture_save[a-0xa000]!=get(&world,a,1))bad++;
  if(c->af!=(A<<8|flags())||c->bc!=BC||c->de!=DE||c->hl!=HL||c->sp!=SP)bad++;
  if(ticks!=dmg_ticks||c->pc!=next||bad){printf("Credits SRAM limit%u PC%x/%x clocks%u/%u differences%u\n",limits[j],c->pc,next,ticks,dmg_ticks,bad);return 29;}
 }
 puts("6 bounded credits-text fixtures match original SRAM, registers and clocks.");
 lcd_load_active=0;level_bank=cartridge;
 puts("48 bounded LCD-off transfer fixtures match original memory, registers and clocks.");
 /* At interrupt boundaries the translator must retain its instruction path. */
 B=48;HL=0xc308;DE=0xc040;dmg_ticks=70000;frame_limit=70224;
 Registers before=regs;
 if(copy_queen_oam()||memcmp(&before,&regs,sizeof(regs))||dmg_ticks!=70000)return 8;
 D=12;HL=0xc338;before=regs;
 if(adjust_queen_wall()||memcmp(&before,&regs,sizeof(regs))||dmg_ticks!=70000)return 11;
 HL=0xc300;before=regs;
 if(adjust_queen_neck()||memcmp(&before,&regs,sizeof(regs))||dmg_ticks!=70000)return 14;
 free(s);stop(&world);mLogSetDefaultLogger(NULL);mStandardLoggerDeinit(&logger);
 puts("Queen OAM loops also match; the VBlank fallback leaves registers and clocks untouched.");
}
