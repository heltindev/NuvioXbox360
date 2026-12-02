#include "../src/NuvioBufferPolicy.h"
#include <cstdio>
#include <cmath>
int main() {
    using namespace NuvioBufferPolicy;
    if(Percent(0,10,false,false)!=-1)return 1; // metadata/peers have no measurable total
    if(Percent(2.5,10,true,false)!=25)return 2;
    if(Percent(10,10,true,false)!=99)return 3; // still awaiting a playable frame
    if(Percent(0,10,true,true)!=100)return 4;
    if(TargetSeconds(false,100)!=10||TargetSeconds(true,100)!=15)return 5;
    if(TargetSeconds(false,3)!=3)return 6; // short clip/end of movie
    if(Span(-1,12,0)!=0)return 7;
    if(std::fabs(Span(2,7,0.04)-5.04)>0.00001)return 8;
    if(VIDEO_BYTES+AUDIO_BYTES+TORRENT_CACHE_BYTES>96*1024*1024)return 9;
    std::puts("PASS: measured buffer percentage, startup/rebuffer targets, short clips and compressed-memory budget");
    return 0;
}
