/* Capture real Advance frames with fixture-equipped weapons. See beams.md. */
#include "../replay.h"

static void hold(unsigned keys, unsigned frames) {
    for (unsigned i=0;i<frames;i++) step(&port,keys);
}

int main(int argc, char **argv) {
    if (argc!=3) {
        fprintf(stderr,"Usage: %s ROM OUTPUT_DIRECTORY\n",argv[0]);
        return 2;
    }
    const char *names[]={"power","ice","wave","spazer","plasma"};
    for (unsigned weapon=0;weapon<5;weapon++) {
        start(&port,argv[1],1);
        boot_to_ship(&port);
        hold(64,1);
        hold(16,10);
        hold(0,10);
        hold(128,1);
        hold(512,5);
        port.core->busWrite8(port.core,port.base+0xd04d,weapon);
        port.core->busWrite8(port.core,port.base+0xd055,weapon);
        port.core->busWrite8(port.core,port.base+0xd08a,0);
        hold(514,1);
        hold(512,16);
        if (get(&port,0xdd00,1)!=weapon)
            fail("Missing beam in capture");
        char path[1024];
        snprintf(path,sizeof path,"%s/beam-%s.ppm",argv[2],names[weapon]);
        FILE *f=fopen(path,"wb");
        if (!f) fail(path);
        fprintf(f,"P6\n240 160\n255\n");
        for (unsigned y=0;y<160;y++)
            for (unsigned x=0;x<240;x++) {
                color_t c=port.pixels[256*y+x];
                unsigned char rgb[]={c&255,(c>>8)&255,(c>>16)&255};
                fwrite(rgb,1,3,f);
            }
        if (fclose(f)) fail("Could not finish beam capture");
        stop(&port);
    }
    return 0;
}
