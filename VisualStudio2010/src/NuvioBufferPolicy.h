#ifndef NUVIO_BUFFER_POLICY_H
#define NUVIO_BUFFER_POLICY_H
// Compressed data budgets, independent of frame size and decoded PCM allocation.
namespace NuvioBufferPolicy {
enum { VIDEO_BYTES=24*1024*1024, AUDIO_BYTES=4*1024*1024,
       TORRENT_CACHE_BYTES=64*1024*1024, MAX_PIECE_BYTES=16*1024*1024,
       VIDEO_PACKETS=1440, AUDIO_PACKETS=3200 };
inline double TargetSeconds(bool restarting,double remaining) {
    const double target=restarting?15.0:10.0;
    return remaining>0&&remaining<target?remaining:target;
}
inline int Percent(double buffered,double target,bool measured,bool ready) {
    if(ready)return 100;
    if(!measured||target<=0)return -1;
    if(!(buffered>0))return 0;
    if(buffered>=target)return 99; // 100 is published only when playback is ready.
    return (int)(buffered*100.0/target);
}
inline double Span(double first,double last,double frameSeconds) {
    return first>=0&&last>=first?last-first+frameSeconds:0;
}
}
#endif
