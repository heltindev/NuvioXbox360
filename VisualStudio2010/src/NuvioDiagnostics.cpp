#ifdef _XBOX
#include <xtl.h>
#include <winsockx.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "NuvioDiagnostics.h"
#include "NuvioDiagnosticChecks.h"
#include "NuvioDiagnosticClips.h"
#include "NuvioTorrent.h"
#include "NuvioPerformance.h"
#include "NuvioAddonProbe.h"
#include "Log.h"
#include "Http.h"
#include "ffglue.h"
namespace {
    HANDLE thread=NULL;
    volatile LONG running=0,cancelled=0,stage=0,passed=0,failed=0,skipped=0,hasResults=0;
    bool network=false,graphics=false;
    volatile LONG playbackPending=0,playbackActive=0,autoExport=0;
    std::vector<std::string> addonUrls;
    DWORD suiteBegan=0;
    NuvioPerformance::Options options;
    void Result(const char *name,int result) {
        if(result>0)InterlockedIncrement(&passed);else if(result==0)InterlockedIncrement(&failed);else InterlockedIncrement(&skipped);
        Log::Write("[TEST] %s: %s",result>0?"PASS":result==0?"FAIL":"SKIP",name);
    }
    struct Clip {
        const unsigned char *bytes;int length,pos;
        Clip(const unsigned char *b,int n):bytes(b),length(n),pos(0){}
        static int Read(void *p,unsigned char *dst,int n) {
            Clip *c=(Clip*)p;if(cancelled)return -1;
            if(n>c->length-c->pos)n=c->length-c->pos;
            if(n<=0)return 0;std::memcpy(dst,c->bytes+c->pos,n);c->pos+=n;return n;
        }
        static int Seek(void *p,__int64 pos) {
            Clip *c=(Clip*)p;if(pos<0||pos>c->length||cancelled)return -1;c->pos=(int)pos;return 0;
        }
    };
    void DecoderLog(const char *line){Log::Write("[SELFTEST FFmpeg] %s",line);}
    bool Decode(const unsigned char *bytes,int size,int w,int h) {
        Clip clip(bytes,size);FgSource src;src.opaque=&clip;src.read=Clip::Read;src.seek=Clip::Seek;src.size=size;
        char error[256]={0};DWORD start=GetTickCount();
        FgMedia *m=fg_open(&src,"nuvio-synthetic.mp4",error,sizeof(error));
        if(!m){Log::Write("[DECODER TEST] open failed: %s",error);return false;}
        FgInfo info;fg_get_info(m,&info);
        Log::Write("[DECODER TEST] %dx%d codec=%s audio=%s rate=%d channels=%d threads=%d",info.width,info.height,info.videoCodec,info.audioCodec,info.sampleRate,info.channels,info.threads);
        int frames=0,audio=0,packets=0;bool good=info.hasVideo&&info.hasAudio&&info.width==w&&info.height==h;
        if(!good){fg_close(m);return false;}
        std::vector<short> pcm(192000);DWORD decodeStart=GetTickCount();
        while(!cancelled&&GetTickCount()-start<20000&&packets<512) {
            FgPacket *pkt=NULL;int type=fg_read_packet(m,&pkt);
            if(type<=0){if(type<0)good=false;fg_free_packet(pkt);break;}
            ++packets;
            if(type==FG_PACKET_VIDEO){FgPicture picture;int n=fg_decode_video(m,pkt,&picture);
                if(n<0)good=false;if(n>0){++frames;if(picture.width!=w||picture.height!=h||!picture.plane[0])good=false;}}
            else if(type==FG_PACKET_AUDIO){double pts=0;int n=fg_decode_audio(m,pkt,&pcm[0],(int)(pcm.size()*sizeof(short)),&pts);
                if(n<0)good=false;else audio+=n;}
            fg_free_packet(pkt);
        }
        // Flush delayed frame-thread/B-frame output.
        for(int i=0;i<16&&!cancelled;++i){FgPicture picture;int n=fg_decode_video(m,NULL,&picture);
            if(n<0){good=false;break;}if(!n)break;++frames;}
        const DWORD elapsed=GetTickCount()-decodeStart;
        Log::Write("[DECODER TEST] %dx%d frames=%d expected=24 pcm_bytes=%d packets=%d decode_ms=%lu max_decode_fps=%.2f open_plus_decode_ms=%lu",
            w,h,frames,audio,packets,elapsed,elapsed?frames*1000.0/elapsed:0,GetTickCount()-start);
        Log::Write("[VMX TEST] chroma=%d qpel=%d weight=%d (0 active, >0 fallback/mismatch, -2 untested)",
            fg_vmx_status(),fg_vmx_qpel_status(),fg_vmx_weight_status());
        if(fg_vmx_status()>0||fg_vmx_qpel_status()>0||fg_vmx_weight_status()>0)good=false;
        fg_close(m);
        return good&&frames==24&&audio>0&&!cancelled;
    }
    bool Memory() {
        const size_t n=4*1024*1024;unsigned char *p=(unsigned char*)std::malloc(n);
        if(!p)return false;DWORD t=GetTickCount();
        for(size_t i=0;i<n;++i)p[i]=(unsigned char)(i*31+17);
        bool ok=true;for(size_t i=0;i<n;++i)if(p[i]!=(unsigned char)(i*31+17)){ok=false;break;}
        std::free(p);Log::Write("[RAM TEST] 4 MiB pattern verify %lu ms",GetTickCount()-t);return ok;
    }
    bool Storage() {
        #ifdef _XBOX
        const char *path="game:\\nuvio_diagnostic.tmp";
#else
        const char *path="nuvio_diagnostic.tmp";
#endif
        unsigned char bytes[4096],got[4096];for(int i=0;i<4096;++i)bytes[i]=(unsigned char)(i*17+29);
        DWORD t=GetTickCount();FILE *f=std::fopen(path,"wb");if(!f)return false;bool ok=true;
        for(int i=0;i<256;++i)if(std::fwrite(bytes,1,4096,f)!=4096){ok=false;break;}
        if(std::fclose(f))ok=false;DWORD writeMs=GetTickCount()-t;
        f=std::fopen(path,"rb");if(!f)ok=false;
        if(f){for(int i=0;i<256&&ok;++i)if(std::fread(got,1,4096,f)!=4096||std::memcmp(bytes,got,4096))ok=false;
            if(ok&&std::fgetc(f)!=EOF)ok=false;if(std::fclose(f))ok=false;}
        if(std::remove(path))ok=false;
        Log::Write("[STORAGE TEST] 1 MiB write_ms=%lu total_ms=%lu, temporary file removed",writeMs,GetTickCount()-t);
        #ifdef _XBOX
        const char *cfg="game:\\nuvio_diagnostic_cfg.tmp";
#else
        const char *cfg="nuvio_diagnostic_cfg.tmp";
#endif
        NuvioPerformance::Options restored;
        const bool saved=NuvioPerformance::Save(cfg,options);
        const bool loaded=saved&&NuvioPerformance::Load(cfg,restored);
        std::remove(cfg);
        return ok&&loaded&&restored.cacheMiB==options.cacheMiB&&restored.maxHeight==options.maxHeight&&restored.bufferSeconds==options.bufferSeconds;
    }
    void Complete() {
        Log::Write("[TEST SUITE END] pass=%ld fail=%ld skip=%ld cancelled=%ld elapsed_ms=%lu; report auto-exported to log.txt",
            passed,failed,skipped,cancelled,GetTickCount()-suiteBegan);
        NuvioDiagnostics::ExportSummary();
        InterlockedExchange(&autoExport,1);InterlockedExchange(&hasResults,1);
    }
    void ProbeAddon() {
        const char *headers="User-Agent: Mozilla/5.0 NuvioXbox360/diagnostic\r\nAccept: application/json\r\n";
        DWORD t=GetTickCount();
        Http::Response manifest=Http::Get("https://torrentio.strem.fun/manifest.json",headers,10000);
        const bool valid=manifest.status==200&&NuvioAddonProbe::Manifest(manifest.body);
        Log::Write("[ADDON TEST] Torrentio manifest HTTP=%d bytes=%u valid=%d elapsed_ms=%lu",manifest.status,(unsigned)manifest.body.size(),valid?1:0,GetTickCount()-t);
        Result("Torrentio public manifest",valid?1:0);
        if(!valid||cancelled)return;
        t=GetTickCount();
        Http::Response streams=Http::Get("https://torrentio.strem.fun/stream/movie/tt1727587.json",headers,10000);
        int returned=0,compatible=0;
        bool parsed=streams.status==200&&NuvioAddonProbe::Select(streams.body,options,addonUrls,returned,compatible);
        Log::Write("[ADDON MOVIE] Sintel (2010), IMDb tt1727587; Blender Foundation / durian.blender.org, CC BY 3.0");
        Log::Write("[ADDON SOURCES] HTTP=%d parsed=%d returned=%d compatible=%d selected=%u max_height=%d elapsed_ms=%lu",
            streams.status,parsed?1:0,returned,compatible,(unsigned)addonUrls.size(),options.maxHeight,GetTickCount()-t);
        Result("Torrentio Sintel compatible source lookup",parsed&&!addonUrls.empty()?1:0);
        if(!cancelled&&!addonUrls.empty())InterlockedExchange(&playbackPending,1);
        else addonUrls.clear();
    }
    DWORD WINAPI Run(LPVOID) {
        const DWORD began=GetTickCount();suiteBegan=began;
        Log::Write("[TEST SUITE BEGIN] UI8.9 addon diagnostics; embedded synthetic 480p/720p H.264 + AAC, no personal video required");
        MEMORYSTATUS mem;GlobalMemoryStatus(&mem);
        Log::Write("[SYSTEM] total_ram=%lu free_ram=%lu bytes; GPU render device=%d network_stack=%d",mem.dwTotalPhys,mem.dwAvailPhys,graphics?1:0,network?1:0);
        Log::Write("[CONFIG] profile=%d automatic=%d max_height=%d peer_attempts=%d cache_mib=%d target_s=%d trackers=%d dht=%d pex=%d light=%d",
            options.profile,options.automatic,options.maxHeight,options.connections,options.cacheMiB,options.bufferSeconds,options.trackers,options.dht,options.pex,options.lightUI);
        InterlockedExchange(&stage,1);
        if(!cancelled)Result("buffer/profile/resolution/estimator policies",NuvioDiagnosticChecks::Policies()?1:0);
        InterlockedExchange(&stage,2);
        if(!cancelled)Result("4 MiB RAM allocate/write/verify",Memory()?1:0);
        InterlockedExchange(&stage,3);
        if(!cancelled)Result("temporary storage write/read and settings round-trip",Storage()?1:0);
        InterlockedExchange(&stage,4);
        if(!cancelled){std::string detail;bool ok=NuvioTorrent::SelfTest(detail);Log::Write("[TORRENT SELFTEST] %s",detail.c_str());Result("SHA-1 vectors, bencode and magnet parsing",ok?1:0);}
        InterlockedExchange(&stage,5);
        if(!cancelled){
            if(network){SOCKET tcp=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP),udp=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
                bool ok=tcp!=INVALID_SOCKET&&udp!=INVALID_SOCKET;if(tcp!=INVALID_SOCKET)closesocket(tcp);if(udp!=INVALID_SOCKET)closesocket(udp);
                Result("TCP/UDP socket creation (not swarm connectivity)",ok?1:0);}
            else Result("TCP/UDP socket creation: network stack unavailable",-1);
        }
        InterlockedExchange(&stage,6);
        if(!cancelled){
            fg_init(DecoderLog);fg_set_decode_threads(2);fg_set_stereo(1);
            Result("synthetic 480p H.264 and AAC decode / VMX checks",Decode(kDiagnosticClip480,sizeof(kDiagnosticClip480),854,480)?1:0);
        }
        InterlockedExchange(&stage,7);
        if(!cancelled)Result("synthetic 720p H.264 and AAC decode / VMX checks",Decode(kDiagnosticClip720,sizeof(kDiagnosticClip720),1280,720)?1:0);
        InterlockedExchange(&stage,8);
        if(!cancelled){
            if(network){DWORD t=GetTickCount();Http::Response r=Http::Get("https://v3-cinemeta.strem.io/manifest.json","",5000);
                Log::Write("[HTTPS TEST] public catalog manifest HTTP=%d bytes=%u elapsed_ms=%lu detail=%s",r.status,(unsigned)r.body.size(),GetTickCount()-t,r.error.c_str());
                Result("public catalog HTTPS/TLS request (includes DNS)",r.status==200&&!r.body.empty()?1:0);}
            else Result("public catalog HTTPS/DNS/TLS: offline",-1);
        }
        InterlockedExchange(&stage,9);
        if(!cancelled) {
            if(network)ProbeAddon();else Result("Torrentio Sintel playback: network stack unavailable",-1);
        }
        if(cancelled){addonUrls.clear();InterlockedExchange(&playbackPending,0);}
        Result("GPU render device present (not a GPU decode test)",graphics?1:0);
        Result("full-film A/V sync, subtitles and long playback need observation; automatic movie sample is separate",-1);
        Result("speaker/output validation requires listening during playback",-1);
        Result("GPU decoder, native 1080p, multi-peer transfer and uTP are not implemented",-1);
        if(cancelled)Result("remaining stages cancelled; no complete-suite claim",-1);
        if(playbackPending)Log::Write("[ADDON PLAYBACK QUEUED] waiting for render thread; 60 playback seconds, 180 second wall deadline; B cancels");
        else Complete();
        InterlockedExchange(&running,0);
        return 0;
    }
}
bool NuvioDiagnostics::Start(bool n,bool g) {
    Poll();if(thread||running||playbackPending||playbackActive)return false;
    options=NuvioPerformance::Current();network=n;graphics=g;
    cancelled=stage=passed=failed=skipped=hasResults=0;playbackPending=playbackActive=autoExport=0;addonUrls.clear();running=1;
    thread=CreateThread(NULL,0,Run,NULL,0,NULL);
    if(!thread){running=0;Log::Write("[TEST SUITE] FAIL: worker creation");return false;}return true;
}
void NuvioDiagnostics::Poll(){if(thread&&WaitForSingleObject(thread,0)==WAIT_OBJECT_0){CloseHandle(thread);thread=NULL;}}
bool NuvioDiagnostics::Running(){return running!=0||playbackActive!=0;}
int NuvioDiagnostics::Stage(){return (int)stage;}
int NuvioDiagnostics::Passed(){return (int)passed;}
int NuvioDiagnostics::Failed(){return (int)failed;}
int NuvioDiagnostics::Skipped(){return (int)skipped;}
bool NuvioDiagnostics::HasResults(){return hasResults!=0;}
bool NuvioDiagnostics::WasCancelled(){return hasResults!=0&&cancelled!=0;}
void NuvioDiagnostics::Cancel(){InterlockedExchange(&cancelled,1);}
void NuvioDiagnostics::Shutdown(){
    Cancel();if(thread){WaitForSingleObject(thread,INFINITE);CloseHandle(thread);thread=NULL;}
    if(playbackPending||playbackActive){playbackPending=playbackActive=0;addonUrls.clear();Result("Sintel playback cancelled by app exit",-1);Complete();}
}
void NuvioDiagnostics::ExportSummary() {
    const NuvioPerformance::Options &o=NuvioPerformance::Current();
    Log::Write("[EXPORT] unified report checkpoint; tests_pass=%ld fail=%ld skip=%ld running=%ld stage=%ld",passed,failed,skipped,running,stage);
    Log::Write("[EXPORT CONFIG] profile=%d automatic=%d height=%d cache_mib=%d buffer_s=%d parallel_attempts=%d trackers=%d dht=%d pex=%d",
        o.profile,o.automatic,o.maxHeight,o.cacheMiB,o.bufferSeconds,o.connections,o.trackers,o.dht,o.pex);
}

bool NuvioDiagnostics::TakeAddonPlayback(std::vector<std::string> &urls) {
    Poll();if(thread||running||!playbackPending||playbackActive)return false;
    urls=addonUrls;addonUrls.clear();InterlockedExchange(&playbackPending,0);
    InterlockedExchange(&playbackActive,1);InterlockedExchange(&stage,10);return true;
}
void NuvioDiagnostics::FinishAddonPlayback(bool success,bool wasCancelled,const char *reason) {
    if(!playbackActive)return;
    if(wasCancelled)InterlockedExchange(&cancelled,1);
    Log::Write("[ADDON PLAYBACK END] success=%d cancelled=%d reason=%s",success?1:0,wasCancelled?1:0,reason);
    Result("Torrentio Sintel real player sample",wasCancelled?-1:success?1:0);
    InterlockedExchange(&playbackActive,0);Complete();
}
bool NuvioDiagnostics::TakeAutoExport(){return InterlockedExchange(&autoExport,0)!=0;}