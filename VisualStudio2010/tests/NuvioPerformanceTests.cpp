#include "../src/NuvioPerformance.h"
#include "../src/NuvioApp.h"
#include <cassert>
#include <cstdio>
#include <cmath>
int main() {
    using namespace NuvioPerformance;
    Options o;assert(o.maxHeight==720&&o.cacheMiB==64&&o.bufferSeconds==20);
    for(int i=0;i<4;++i){Preset(o,i);assert(o.connections==(2<<i));assert(o.cacheMiB==32*(i+1));assert(o.maxHeight<=720);}
    Preset(o,1);assert(CacheBudgetMiB(o,120)==24);assert(CacheBudgetMiB(o,80)==16);assert(CacheBudgetMiB(o,400)==64);
    assert(Target(o,false,-1,1.1)==30);assert(Target(o,false,5,2.0)==5);
    assert(Target(o,false,-1,2.0)==15);o.automatic=0;assert(Target(o,true,-1,0.1)==20);
    o=Options();assert(ResolutionHints("h264 720p",o));
    o.maxHeight=480;
    assert(!ResolutionHints("h264 720p",o));assert(!ResolutionHints("h264 1280x536",o));
    assert(ResolutionHints("h264 854x480",o));assert(!ResolutionHints("h264 1920x1080",o));
    o=Options();o.bufferSeconds=30;o.connections=8;
    Estimate e=Calculate(o);assert(e.aggregateMbps==8&&e.bufferMB==15&&e.idealSeconds==15&&e.currentSeconds==120&&e.compressedMiB==92&&!e.sufficient);
    o.peerTenths=50;assert(Calculate(o).sufficient);
    assert(!Adjust(o,1,1,1)); // no fake decoder control
    assert(!Adjust(o,3,0,1)); // no fake multi-peer toggle
    assert(Adjust(o,3,5,1));assert(o.pex==0);
    assert(Save("performance-test.cfg",o));Options loaded;assert(Load("performance-test.cfg",loaded));
    assert(loaded.cacheMiB==o.cacheMiB&&loaded.bufferSeconds==30&&loaded.pex==0&&loaded.peerTenths==50);
    FILE *f=std::fopen("performance-test.cfg","wb");std::fputs("version=1\ncacheMiB=999\nmaxHeight=1080\nconnections=200\nbufferSeconds=0\n",f);std::fclose(f);
    assert(Load("performance-test.cfg",loaded));assert(loaded.cacheMiB==64&&loaded.maxHeight==720&&loaded.connections==4&&loaded.bufferSeconds==20);
    f=std::fopen("performance-test.cfg","wb");std::fputs("version=99\ncacheMiB=128\n",f);std::fclose(f);
    assert(!Load("performance-test.cfg",loaded));assert(loaded.cacheMiB==64);
    assert(!Save("missing-performance-folder/settings.cfg",o));
    std::remove("performance-test.cfg");
    NuvioState s;NuvioInitialize(&s);s.screen=NUVIO_SCREEN_SETTINGS;s.settingsCategoriesFocused=false;s.settingsCategory=2;s.selectedRow=2;
    assert(NuvioSettingsItemCount(2)==3);NuvioSelect(&s,-1);
    assert(s.screen==NUVIO_SCREEN_PERFORMANCE);NuvioBack(&s);
    assert(s.screen==NUVIO_SCREEN_SETTINGS&&s.settingsCategory==2&&s.selectedRow==2);
    std::puts("PASS: performance policies, estimates, persistence, unavailable controls and navigation");
}