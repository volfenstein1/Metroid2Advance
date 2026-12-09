/* Artificial PPU timing fixture; HRAM runs NOP/JP with interrupts disabled. */
#include "../replay.h"
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/sm83/sm83.h>
#include <stdlib.h>
static void put(unsigned a,unsigned v){world.core->busWrite8(world.core,a,v);}
int main(int argc,char**argv){
 if(argc!=3){fprintf(stderr,"Usage: mgba-scx-check WORLD_ROM EXPECT_CORRECTED\n");return 2;}unsigned fixed=atoi(argv[2]);
 struct mStandardLogger logger={0};mStandardLoggerInit(&logger);mLogSetDefaultLogger(&logger.d);
 start(&world,argv[1],0);boot_to_game(&world,1);
 size_t bytes=world.core->stateSize(world.core);void*s=malloc(bytes);world.core->saveState(world.core,s);
 for(unsigned old=0;old<8;old++)for(unsigned next=0;next<8;next++){
  world.core->loadState(world.core,s);struct GB*g=world.core->board;struct SM83Core*c=g->cpu;
  put(0xffff,0);put(0xff41,0);g->memory.ime=0;c->irqPending=0;c->halted=0;
  put(0xff80,0);put(0xff81,0xc3);put(0xff82,0x80);put(0xff83,0xff);
  c->pc=0xff80;c->executionState=SM83_CORE_FETCH;c->memory.setActiveRegion(c,c->pc);
  put(0xff43,0x60|old);
  unsigned steps=0;while(g->video.mode!=2){world.core->step(world.core);if(++steps>100000)return 3;}
  int line=g->video.ly;int32_t began=g->video.modeEvent.when-160;
  while(g->video.mode!=3){world.core->step(world.core);if(++steps>100000)return 4;}
  put(0xff43,0x60|next);
  while(g->video.ly==line){world.core->step(world.core);if(++steps>100000)return 5;}
  int32_t elapsed=(g->video.modeEvent.when-160-began)/2;
  int want=fixed?456:456+(int)old-(int)next;
  if(elapsed!=want){printf("SCX%u->%u line%d clocks%d expected%d\n",old,next,line,elapsed,want);return 6;}
 }
 printf("64 SCX transition cases match %s line timing.\n",fixed?"456-clock":"the uncorrected 456+old-new");stop(&world);free(s);
}
