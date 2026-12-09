/* Continue a pair of emulator snapshots produced by an independent native replay.
 * Development only: the final suite reconstructs the route from normal play.
 */
#include "../replay.h"
#include "../finish-game/compare.h"
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv) {
    if(argc!=9){fprintf(stderr,"Usage: focused WORLD GBA WORLD_BATTERY STATE_PREFIX ROUTE END_FRAME COUNT_HEX OUTPUT_PREFIX\n");return 2;}
    struct game *games[]={&world,&port};unsigned initial_frame=0;
    struct mStandardLogger logger = {0};mStandardLoggerInit(&logger);mLogSetDefaultLogger(&logger.d);
    for(unsigned i=0;i<2;i++) {
        start(games[i],argv[1+i],i);
        unsigned char bytes[32768];memset(bytes,255,sizeof(bytes));FILE*f=fopen(argv[3],"rb");
        if(!f||fread(bytes,1,8192,f)!=8192)fail("focused battery");
        fclose(f);
        struct VFile*v=VFileMemChunk(bytes,i?32768:8192);
        if(!games[i]->core->loadSave(games[i]->core,v))fail("focused mount");
        boot_to_game(games[i],true);
        char path[512];snprintf(path,sizeof(path),"%s-%u",argv[4],i);f=fopen(path,"rb");
        size_t size=games[i]->core->stateSize(games[i]->core);void *s=malloc(size);unsigned at;
        if(!f||fread(&at,sizeof(at),1,f)!=1||fread(s,1,size,f)!=size||!games[i]->core->loadState(games[i]->core,s))fail("focused snapshot");
        fclose(f);free(s);if(i&&at!=initial_frame)fail("focused snapshots have different frames");initial_frame=at;
    }
    frame=initial_frame;
    verify_finish_segment(argv[5],strtoul(argv[6],NULL,10),strtoul(argv[7],NULL,16));
    for(unsigned i=0;i<2;i++) {
        char path[512];snprintf(path,sizeof(path),"%s-%u",argv[8],i);FILE*f=fopen(path,"wb");
        size_t n=games[i]->core->stateSize(games[i]->core);void*s=malloc(n);
        if(!f||!games[i]->core->saveState(games[i]->core,s))fail("focused export");
        fwrite(&frame,sizeof(frame),1,f);fwrite(s,1,n,f);fclose(f);free(s);
    }
}
