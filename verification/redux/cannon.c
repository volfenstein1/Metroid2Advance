/* Issue #2: beam mode must restore the starting suit's cannon. */
#include "../replay.h"

static unsigned char suit[32], replacement[32];
static void hold(unsigned keys,unsigned n) {
    while (n--) step(&port,keys);
}
static void cannon(unsigned missile) {
    for (unsigned i=0;i<32;i++)
        if (get(&port,0x8080+i,1)!=suit[i]) {
              if (!missile) fail("Beam mode changed the starting cannon tiles");
            return;
        }
    if (missile) fail("Missiles did not change the cannon tiles");
}
static unsigned image(void) {
    /* Hash the two uploaded 4bpp cannon tiles independently of animation. */
    unsigned hash=2166136261u;
    for (unsigned i=0;i<64;i++)
        hash=(hash^port.core->busRead8(port.core,0x06010100+i))*16777619u;
    return hash;
}
int main(int argc,char **argv) {
    if (argc!=3) return 2;
    FILE *f=fopen(argv[1],"rb");
    if (!f || fseek(f,6*0x4000+0x3a0,SEEK_SET) || fread(suit,1,32,f)!=32)
        fail("Missing World suit graphics");
    if (fseek(f,6*0x4000,SEEK_SET) || fread(replacement,1,32,f)!=32)
        fail("Missing World replacement graphics");
    fclose(f);
    if (!memcmp(suit,replacement,32)) fail("World no longer demonstrates the cannon mismatch");
    for (unsigned varia=0;varia<2;varia++) {
        start(&port,argv[2],1);
        boot_to_ship(&port);
        hold(64,1); hold(16,10); hold(0,8);
        port.core->busWrite8(port.core,port.base+0xd045,varia?64:0);
        hold(0,4);
        cannon(0);
        unsigned original=image();
        for (unsigned beam=0;beam<5;beam++) {
            port.core->busWrite8(port.core,port.base+0xd04d,beam);
            port.core->busWrite8(port.core,port.base+0xd055,beam);
            for (unsigned r=0;r<2;r++) {
                hold(r?256:4,1); hold(r?256:0,8);
                if (get(&port,0xd04d,1)!=8) fail("Missile selection failed");
                cannon(1);
                if (image()==original) fail("Missile cannon was not uploaded");
                hold(r?0:4,1); hold(0,8);
                if (get(&port,0xd04d,1)!=beam) fail("Beam selection failed");
                cannon(0);
                if (image()!=original) fail("Uploaded beam cannon changed after toggling");
            }
            /* Re-equip the current beam through the suit page. */
            hold(8,1); hold(0,20);
            if (get(&port,0xff9b,1)!=8) fail("Pause failed");
            hold(2,1); hold(0,8);
            hold(1,1); hold(0,8);
            cannon(0);
            hold(8,1); hold(0,20);
            if (image()!=original) fail("Pause equipment changed the cannon");
        }
        stop(&port);
    }
    puts("All five beams in Power and Varia passed Select, R and pause equipment restoration.");
    return 0;
}
