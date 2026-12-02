#ifndef NUVIO_DIAGNOSTIC_CHECKS_H
#define NUVIO_DIAGNOSTIC_CHECKS_H
#include "NuvioPerformance.h"
#include "NuvioBufferPolicy.h"
namespace NuvioDiagnosticChecks {
inline bool Policies() {
    using namespace NuvioPerformance;Options o;
    for(int p=0;p<4;++p){Preset(o,p);if(o.connections!=(2<<p)||o.cacheMiB!=32*(p+1)||o.maxHeight>720)return false;}
    o=Options();o.maxHeight=480;
    if(ResolutionHints("H264 1280x720",o)||!ResolutionHints("H264 854x480",o))return false;
    o=Options();o.connections=8;o.bufferSeconds=30;
    Estimate e=Calculate(o);
    return e.aggregateMbps==8&&e.bufferMB==15&&e.idealSeconds==15&&e.currentSeconds==120&&
        NuvioBufferPolicy::Percent(5,10,true,false)==50&&
        NuvioBufferPolicy::Percent(0,10,false,false)==-1&&
        Target(o,false,3,0)==3&&CacheBudgetMiB(o,120)==24;
}
}
#endif