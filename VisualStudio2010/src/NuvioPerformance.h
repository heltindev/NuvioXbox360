#ifndef NUVIO_PERFORMANCE_H
#define NUVIO_PERFORMANCE_H
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
// Portable C++98 policy. Change on the UI thread only, between playback sessions.
// Workers take immutable snapshots; no renderer/worker config races.
namespace NuvioPerformance {
enum { MIB=1024*1024 };
struct Options {
    int automatic,profile,maxHeight,connections,cacheMiB,bufferSeconds;
    int trackers,dht,pex,lightUI,benchmark;
    int peerTenths,mediaMbps; // estimate inputs only, never measured throughput
    Options():automatic(1),profile(1),maxHeight(720),connections(4),cacheMiB(64),
        bufferSeconds(20),trackers(1),dht(1),pex(1),lightUI(1),benchmark(0),
        peerTenths(10),mediaMbps(4) {}
};
inline Options &Current(){static Options value;return value;}
inline void Preset(Options &o,int p) {
    static const int peers[]={2,4,8,16},cache[]={32,64,96,128},buffer[]={10,20,30,60};
    if(p<0||p>3)p=1;
    o.profile=p;o.maxHeight=p==0?480:720;o.connections=peers[p];
    o.cacheMiB=cache[p];o.bufferSeconds=buffer[p];o.lightUI=1;
    // Experimental requests more memory/connections, never an unavailable GPU decoder.
}
inline bool Member(int n,int a,int b,int c,int d){return n==a||n==b||n==c||n==d;}
inline void Sanitize(Options &o) {
    o.automatic=o.automatic?1:0;
    if(o.profile<0||o.profile>3)o.profile=1;
    if(o.maxHeight!=480&&o.maxHeight!=720)o.maxHeight=720;
    if(!Member(o.connections,2,4,8,16))o.connections=4;
    if(!Member(o.cacheMiB,32,64,96,128))o.cacheMiB=64;
    if(!Member(o.bufferSeconds,10,20,30,60))o.bufferSeconds=20;
    o.trackers=o.trackers?1:0;o.dht=o.dht?1:0;o.pex=o.pex?1:0;
    o.lightUI=o.lightUI?1:0;o.benchmark=o.benchmark?1:0;
    if(o.peerTenths<5||o.peerTenths>100)o.peerTenths=10;
    if(o.mediaMbps<1||o.mediaMbps>20)o.mediaMbps=4;
}
inline int MaxWidth(const Options &o){return o.maxHeight==480?854:1280;}
// Free RAM reserve covers decoder, PCM, graphics and transient piece allocations.
// This budget bounds compressed cache only, not total application memory.
inline int CacheBudgetMiB(const Options &o,unsigned long freeMiB) {
    int budget=(int)freeMiB-96;
    if(budget<16)budget=16;
    if(budget>o.cacheMiB)budget=o.cacheMiB;
    return budget;
}
inline double Target(const Options &o,bool recovering,double remaining,double rateRatio) {
    double target=o.bufferSeconds;
    if(o.automatic) {
        if(recovering|| (rateRatio>0&&rateRatio<1.3))target*=1.5;
        else if(rateRatio>=2.0)target*=0.75;
    }
    if(target<10)target=10;if(target>60)target=60;
    return remaining>0&&remaining<target?remaining:target;
}
inline bool ResolutionHints(const std::string &s,const Options &o) {
    for(size_t i=0;i<s.size();++i) {
        if(s[i]<'0'||s[i]>'9'||(i&&s[i-1]>='0'&&s[i-1]<='9'))continue;
        size_t j=i;int a=0,b=0;
        while(j<s.size()&&s[j]>='0'&&s[j]<='9'&&j-i<5)a=a*10+s[j++]-'0';
        if(j<s.size()&&(s[j]=='p'||s[j]=='i')&&a>=144&&a>o.maxHeight)return false;
        if(j<s.size()&&s[j]=='x') {
            size_t start=++j;
            while(j<s.size()&&s[j]>='0'&&s[j]<='9'&&j-start<5)b=b*10+s[j++]-'0';
            if(a>=320&&b>=144&&(a>MaxWidth(o)||b>o.maxHeight))return false;
        }
    }return true;
}
struct Estimate {double aggregateMbps,bufferMB,idealSeconds,currentSeconds,compressedMiB;bool sufficient;};
inline Estimate Calculate(const Options &o) {
    Estimate e;const double single=o.peerTenths/10.0;
    e.aggregateMbps=single*o.connections;e.bufferMB=o.mediaMbps*o.bufferSeconds/8.0;
    e.idealSeconds=e.bufferMB*8/e.aggregateMbps;
    e.currentSeconds=e.bufferMB*8/single; // current engine: ONE data peer
    e.compressedMiB=o.cacheMiB+28;e.sufficient=single>=o.mediaMbps;
    return e;
}
inline int RowCount(int page){static const int n[]={4,2,5,14,2,1};return page>=0&&page<6?n[page]:0;}
inline int Cycle(int v,const int *a,int n,int direction){
    int i=0;while(i<n&&a[i]!=v)++i;if(i==n)i=0;
    return a[(i+n+(direction<0?-1:1))%n];
}
inline bool Adjust(Options &o,int page,int row,int dir) {
    static const int peer[]={2,4,8,16},cache[]={32,64,96,128},buffer[]={10,20,30,60},speeds[]={5,10,20,50,100};
    if(page==0&&row==0)o.automatic=!o.automatic;
    else if(page==0&&row==1)Preset(o,(o.profile+4+(dir<0?-1:1))%4);
    else if(page==0&&row==2)o.lightUI=!o.lightUI;
    else if(page==0&&row==3)o=Options();
    else if(page==1&&row==0)o.maxHeight=o.maxHeight==480?720:480;
    else if(page==2&&row==0)o.connections=Cycle(o.connections,peer,4,dir);
    else if(page==2&&row==1)o.bufferSeconds=Cycle(o.bufferSeconds,buffer,4,dir);
    else if(page==2&&row==2)o.cacheMiB=Cycle(o.cacheMiB,cache,4,dir);
    else if(page==2&&row==3)o.trackers=!o.trackers;
    else if(page==2&&row==4)o.dht=!o.dht;
    else if(page==3&&row==2)o.automatic=!o.automatic;
    else if(page==3&&row==4)o.trackers=!o.trackers;
    else if(page==3&&row==5)o.pex=!o.pex;
    else if(page==3&&row==6)o.dht=!o.dht;
    else if(page==3&&row==10)o.lightUI=!o.lightUI;
    else if(page==4&&row==0)o.peerTenths=Cycle(o.peerTenths,speeds,5,dir);
    else if(page==4&&row==1){o.mediaMbps+=dir<0?-1:1;if(o.mediaMbps<1)o.mediaMbps=20;if(o.mediaMbps>20)o.mediaMbps=1;}
    else if(page==5&&row==0)o.benchmark=!o.benchmark;
    else return false;
    Sanitize(o);return true;
}
inline bool Save(const char *path,const Options &o) {
    FILE *f=std::fopen(path,"wb");if(!f)return false;
    bool ok=std::fprintf(f,"version=1\nautomatic=%d\nprofile=%d\nmaxHeight=%d\nconnections=%d\ncacheMiB=%d\nbufferSeconds=%d\ntrackers=%d\ndht=%d\npex=%d\nlightUI=%d\nbenchmark=%d\npeerTenths=%d\nmediaMbps=%d\n",
        o.automatic,o.profile,o.maxHeight,o.connections,o.cacheMiB,o.bufferSeconds,o.trackers,o.dht,o.pex,o.lightUI,o.benchmark,o.peerTenths,o.mediaMbps)>0;
    if(std::fclose(f))ok=false;return ok;
}
inline bool Load(const char *path,Options &o) {
    o=Options();FILE *f=std::fopen(path,"rb");if(!f)return false;
    Options loaded;char line[96];bool version=false;
    while(std::fgets(line,sizeof(line),f)) {
        char key[40],value[40],extra;
        if(std::sscanf(line,"%39[^=]=%39s %c",key,value,&extra)!=2)continue;
        char *end=0;long n=std::strtol(value,&end,10);
        if(!end||*end||n<0||n>10000)continue;
        if(!std::strcmp(key,"version")){version=n==1;continue;}
#define NUVIO_PERF_FIELD(field) if(!std::strcmp(key,#field))loaded.field=(int)n;
        NUVIO_PERF_FIELD(automatic) NUVIO_PERF_FIELD(profile) NUVIO_PERF_FIELD(maxHeight)
        NUVIO_PERF_FIELD(connections) NUVIO_PERF_FIELD(cacheMiB) NUVIO_PERF_FIELD(bufferSeconds)
        NUVIO_PERF_FIELD(trackers) NUVIO_PERF_FIELD(dht) NUVIO_PERF_FIELD(pex)
        NUVIO_PERF_FIELD(lightUI) NUVIO_PERF_FIELD(benchmark)
        NUVIO_PERF_FIELD(peerTenths) NUVIO_PERF_FIELD(mediaMbps)
#undef NUVIO_PERF_FIELD
    }
    bool ok=!std::ferror(f)&&version;std::fclose(f);
    if(ok){Sanitize(loaded);o=loaded;}return ok;
}
}
#endif