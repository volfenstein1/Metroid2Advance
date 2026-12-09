/* Diagnostic correction for mGBA 0.10.5's documented _endMode3 SCX TODO.
 * Retain the low bits sampled by mode 2, then correct only the scheduled
 * HBlank duration after the original mode-3 callback has rendered its pixels.
 * No cartridge bytes, game RAM, rendering callbacks or assertions are changed.
 * This is experimental reference-core work, not an accepted verification setup.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <mgba/core/version.h>
#include <mgba/core/core.h>
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/sm83/sm83.h>
struct adapter {
 struct mCore *core;
 void (*runFrame)(struct mCore*);
 void (*step)(struct mCore*);
 void (*deinit)(struct mCore*);
 void (*reset)(struct mCore*);
 bool (*loadState)(struct mCore*,const void*);
 void (*store8)(struct SM83Core*,uint16_t,int8_t);
 void (*mode)(struct mTiming*,void*,uint32_t);
 unsigned scx;
 bool scx_valid;
 struct adapter *next;
};
static struct adapter *adapters;
static void arm(struct adapter*);
static struct adapter *by_core(struct mCore*c){for(struct adapter*a=adapters;a;a=a->next)if(a->core==c)return a;abort();}
static struct adapter *by_video(void*v){for(struct adapter*a=adapters;a;a=a->next)if(a->core->board && &((struct GB*)a->core->board)->video==v)return a;abort();}
static void mode_event(struct mTiming*t,void*context,uint32_t late){
 struct adapter*a=by_video(context);struct GBVideo*v=context;
 int mode=v->mode;
 if(mode==2){a->scx=v->p->memory.io[0x43]&7;a->scx_valid=true;}
 int delta=(int)(v->p->memory.io[0x43]&7)-(int)a->scx;
 a->mode(t,context,late);
 if(mode==3&&a->scx_valid&&v->mode==0&&delta&&mTimingIsScheduled(t,&v->modeEvent)){
  int32_t until=mTimingUntil(t,&v->modeEvent)+2*delta;
  mTimingDeschedule(t,&v->modeEvent);mTimingSchedule(t,&v->modeEvent,until);
 }
 if(mode==3)a->scx_valid=false;
 arm(a);
}
static void store8(struct SM83Core*c,uint16_t address,int8_t value){
 struct adapter*a=adapters;while(a&&((struct GB*)a->core->board)->cpu!=c)a=a->next;if(!a)abort();
 a->store8(c,address,value);
 if(address==0xff40){if(!(value&0x80))a->scx_valid=false;arm(a);}
}
static void arm(struct adapter*a){
 struct GB*g=a->core->board;
 if(g->video.modeEvent.callback!=mode_event){a->mode=g->video.modeEvent.callback;g->video.modeEvent.callback=mode_event;}
 if(g->cpu->memory.store8!=store8){a->store8=g->cpu->memory.store8;g->cpu->memory.store8=store8;}
}
static void run_frame(struct mCore*c){struct adapter*a=by_core(c);arm(a);a->runFrame(c);}
static void step_core(struct mCore*c){struct adapter*a=by_core(c);arm(a);a->step(c);}
static void reset_core(struct mCore*c){struct adapter*a=by_core(c);a->reset(c);a->scx_valid=false;arm(a);}
static bool load_state(struct mCore*c,const void*s){
 struct adapter*a=by_core(c);bool ok=a->loadState(c,s);a->scx_valid=false;if(!ok)return false;
 /* The stock state format has no latched-SCX field. Refuse an incomplete
    mode-3 scanline rather than guessing it. Project checkpoints are VBlank. */
 if(((struct GB*)c->board)->video.mode==3){fprintf(stderr,"SCX adapter cannot restore a mode-3 snapshot\n");return false;}
 arm(a);return true;
}
static void deinit_core(struct mCore*c){struct adapter*a=by_core(c);struct adapter**p=&adapters;while(*p!=a)p=&(*p)->next;*p=a->next;a->deinit(c);free(a);}
struct mCore *GBCoreCreate(void){
 if(strcmp(projectVersion,"0.10.5")){fprintf(stderr,"SCX adapter requires mGBA 0.10.5, found %s\n",projectVersion);abort();}
 struct mCore*(*create)(void)=dlsym(RTLD_NEXT,"GBCoreCreate");if(!create)abort();
 struct mCore*c=create();if(!c)return NULL;
 struct adapter*a=calloc(1,sizeof(*a));if(!a)abort();
 a->core=c;a->runFrame=c->runFrame;a->step=c->step;a->deinit=c->deinit;a->reset=c->reset;a->loadState=c->loadState;a->next=adapters;adapters=a;
 c->runFrame=run_frame;c->step=step_core;c->deinit=deinit_core;c->reset=reset_core;c->loadState=load_state;return c;
}
