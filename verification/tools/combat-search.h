/* World-only bounded search. Included after the exploration state helpers.
 * Simulation never changes the accepted journal; only the chosen normal-button
 * sequence is replayed into it. Independent native verification is required. */
#ifndef M2_COMBAT_SEARCH_H
#define M2_COMBAT_SEARCH_H
#define DUEL_BEAM 12
#define DUEL_DEPTH 40
static int duel_ammo(void) { unsigned a=word(0xd053);return (a>>8)*100+((a>>4)&15)*10+(a&15); }
static unsigned duel_slot(unsigned spawn) {
 for(unsigned a=0xc600;a<0xc800;a+=32)if(val(a)!=255&&val(a+29)==spawn)return a;
 return 0;
}
struct duel_node { void *state; unsigned char keys[DUEL_DEPTH]; unsigned depth,x,y,pose,arc,last,eh,ex,ey;int score; };
static void duel(unsigned spawn) {
 static const unsigned actions[]={0,16,32,1,17,33,2,18,34,66,130,19,35,131,67,64,128};
 unsigned slot=duel_slot(spawn);if(!slot){puts("DUEL target absent");return;}
 unsigned initial_eh=val(slot+12),initial_count=val(0xd09a),bank=val(0xd058),begin=frame;
 if(!initial_eh){puts("DUEL target already defeated");return;}
 bool freezing=word(slot+30)==0x7a4f && val(0xd04d)==1 && !val(slot+11);
 bool omega=word(slot+30)==0x7631; /* World Omega AI rejects both vertical directions. */
 int ammo_cost=omega?(initial_eh<=6?5000:12000):50;
 int initial_hp=bcd_health(),initial_ammo=duel_ammo();size_t size=world.core->stateSize(world.core);
 void *initial=malloc(size);world.core->saveState(world.core,initial);
 struct duel_node beam[DUEL_BEAM]={0},next[DUEL_BEAM]={0},c={0},best={0};
 for(unsigned i=0;i<DUEL_BEAM;i++){beam[i].state=malloc(size);next[i].state=malloc(size);}
 c.state=malloc(size);best.state=malloc(size);best.score=INT_MAX;
 memcpy(beam[0].state,initial,size);unsigned count=1,simulated=0;clock_t started=clock();bool killed=false, frozen=false;
 for(unsigned depth=0;depth<DUEL_DEPTH&&!killed&&!frozen;depth++) {
  unsigned kept=0;
  for(unsigned n=0;n<count&&!killed&&!frozen;n++)for(unsigned a=0;a<sizeof(actions)/sizeof(*actions);a++) {
   if(omega && (actions[a]&2) && (actions[a]&0xc0))continue;
   world.core->loadState(world.core,beam[n].state);
   for(unsigned k=0;k<6;k++){step(&world,actions[a]);simulated++;}
   if(val(0xff9b)!=4||val(0xd058)!=bank||!bcd_health())continue;
   unsigned enemy=duel_slot(spawn);bool dead=val(0xd09a)!=initial_count;
   if(!enemy&&!dead)continue;
   int dx=enemy?(signed char)(val(enemy+2)-val(0xd03c)):0,dy=enemy?(signed char)(val(0xd03b)-val(enemy+1)):0;
   c.depth=depth+1;c.x=word(0xffc2);c.y=word(0xffc0);c.pose=val(0xd020);c.arc=val(0xd026);c.last=actions[a];c.eh=dead?0:val(enemy+12);c.ex=enemy?val(enemy+2):0;c.ey=enemy?val(enemy+1):0;
   int horizontal=abs(abs(dx)-36)+2*abs(dy),downward=2*abs(dx)+abs(dy+40),aim=horizontal<downward?horizontal:downward;
   /* Omega front hits cost a missile for one HP; back hits deal three.
    * Favor its back and preserve ammunition for the remaining hunts. */
   if(omega)aim=abs(dx-((enemy&&(val(enemy+5)&0x20))?36:-36))+2*abs(dy);
   c.score=(int)c.eh*10000+(initial_hp-bcd_health())*300+(initial_ammo-duel_ammo())*ammo_cost+aim*10+(int)c.depth*8;
   /* A larva that reaches Samus cannot be frozen until bombed off.
    * Keep firing branches in the beam while Ice is still in flight. */
   if(freezing) {
    if(val(enemy+7))c.score+=20000;
    for(unsigned p=0xdd00;p<0xdd30;p+=16)if(val(p)==1)c.score-=400;
   }
   memcpy(c.keys,beam[n].keys,depth);c.keys[depth]=actions[a];world.core->saveState(world.core,c.state);
   bool freeze_goal=freezing && enemy && val(enemy+11)>0;
   if(dead||freeze_goal||c.score<best.score){void *dest=best.state;best=c;best.state=dest;memcpy(dest,c.state,size);}
   if(dead||freeze_goal){killed=dead;frozen=freeze_goal;break;}
   bool duplicate=false;for(unsigned i=0;i<kept;i++)if(c.x/4==next[i].x/4&&c.y/4==next[i].y/4&&c.pose==next[i].pose&&c.arc/8==next[i].arc/8&&c.last==next[i].last&&c.eh==next[i].eh&&c.ex/8==next[i].ex/8&&c.ey/8==next[i].ey/8){duplicate=true;break;}
   if(duplicate)continue;
   unsigned at=0;while(at<kept&&next[at].score<=c.score)at++;if(at>=DUEL_BEAM)continue;
   unsigned end=kept<DUEL_BEAM?kept:DUEL_BEAM-1;void*dest=next[end].state;for(unsigned i=end;i>at;i--)next[i]=next[i-1];next[at]=c;next[at].state=dest;memcpy(dest,c.state,size);if(kept<DUEL_BEAM)kept++;
  }
  if(!kept&&!killed&&!frozen)break;
  for(unsigned i=0;i<kept;i++){void *dest=beam[i].state;beam[i]=next[i];beam[i].state=dest;memcpy(dest,next[i].state,size);}count=kept;
  if((double)(clock()-started)/CLOCKS_PER_SEC>12)break;
 }
 world.core->loadState(world.core,initial);
 if(best.depth)for(unsigned j=0;j<best.depth;j++)for(unsigned k=0;k<6;k++)record_frame(best.keys[j]);
 if(frozen)puts("DUEL target frozen with Ice Beam");
 printf("DUEL accepted=%u simulated=%u enemy=%u->%u seconds=%.3f\n",frame-begin,simulated,initial_eh,duel_slot(spawn)?val(duel_slot(spawn)+12):0,(double)(clock()-started)/CLOCKS_PER_SEC);
 for(unsigned i=0;i<DUEL_BEAM;i++){free(beam[i].state);free(next[i].state);}free(c.state);free(best.state);free(initial);
}

#endif
