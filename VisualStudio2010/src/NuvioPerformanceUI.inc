// Included by XboxMain.cpp after the common drawing helpers.
static const char *kPerformanceFile="game:\\nuvio_performance.cfg";
struct PerformanceReport {
    DWORD tick;long decoded,shown,dropped,kib;double readBytes;
    double fps,decodeFps,wireMbps,readMbps;
    unsigned long freeMiB,usedMiB;bool valid,buffering,torrent;
    PerformanceReport():tick(0),decoded(0),shown(0),dropped(0),kib(0),readBytes(0),
        fps(0),decodeFps(0),wireMbps(0),readMbps(0),freeMiB(0),usedMiB(0),valid(false),buffering(false),torrent(false){}
};
static PerformanceReport g_benchmark;
static DWORD g_playbackBegan=0,g_sampleTick=0,g_bufferMs=0;
static long g_bufferEvents=0;static bool g_previousBuffer=false,g_playbackReported=true;
static long g_firstFrameMs=-1;
static void ResetBenchmark(){
    g_benchmark=PerformanceReport();g_playbackBegan=g_sampleTick=GetTickCount();
    g_bufferMs=0;g_bufferEvents=0;g_previousBuffer=false;g_playbackReported=false;g_firstFrameMs=-1;
    const NuvioPerformance::Options &o=NuvioPerformance::Current();
    Log::Write("[PLAYBACK BEGIN] title=%s",g_playerTitle.c_str());
    Log::Write("[PLAYBACK CONFIG] auto=%d profile=%d max_height=%d parallel_attempts=%d cache_mib=%d buffer_target_s=%d trackers=%d dht=%d pex=%d",
        o.automatic,o.profile,o.maxHeight,o.connections,o.cacheMiB,o.bufferSeconds,o.trackers,o.dht,o.pex);
}
static void UpdatePerformanceReport() {
    if(!g_player||!g_player->IsActive())return;
    FFPlayer::Stats s;g_player->GetStats(s); // also updates the bounded auto-buffer policy
    const DWORD now=GetTickCount(),elapsed=now-g_benchmark.tick;
    const bool buffering=g_player->IsBuffering();
    if(g_previousBuffer)g_bufferMs+=now-g_sampleTick;
    g_sampleTick=now;
    if(buffering!=g_previousBuffer){
        if(buffering)++g_bufferEvents;
        Log::Write("[BUFFER TRANSITION] buffering=%d position=%.3f buffered=%.3f target=%.3f percentage=%d",
            buffering?1:0,g_player->Position(),g_player->BufferedSeconds(),g_player->BufferTargetSeconds(),g_player->StartupPercent());
        g_previousBuffer=buffering;
    }
    if(!buffering&&s.width>0&&g_firstFrameMs<0) {
        g_firstFrameMs=(long)(now-g_playbackBegan);
        Log::Write("[FIRST FRAME] elapsed_ms=%ld resolution=%dx%d",g_firstFrameMs,s.width,s.height);
    }
    if(!g_benchmark.tick||s.decoded<g_benchmark.decoded||s.torrentKiB<g_benchmark.kib) {
        g_benchmark.tick=now;g_benchmark.decoded=s.decoded;g_benchmark.shown=s.shown;
        g_benchmark.kib=s.torrentKiB;g_benchmark.readBytes=(double)s.bytesRead;return;
    }
    if(elapsed<1000)return;
    g_benchmark.fps=(s.shown-g_benchmark.shown)*1000.0/elapsed;
    g_benchmark.decodeFps=(s.decoded-g_benchmark.decoded)*1000.0/elapsed;
    g_benchmark.wireMbps=(s.torrentKiB-g_benchmark.kib)*1024.0*8/elapsed/1000;
    g_benchmark.readMbps=((double)s.bytesRead-g_benchmark.readBytes)*8/elapsed/1000;
    g_benchmark.tick=now;g_benchmark.decoded=s.decoded;g_benchmark.shown=s.shown;
    g_benchmark.dropped=s.dropped;g_benchmark.kib=s.torrentKiB;g_benchmark.readBytes=(double)s.bytesRead;
    MEMORYSTATUS mem;GlobalMemoryStatus(&mem);g_benchmark.freeMiB=mem.dwAvailPhys/(1024*1024);
    g_benchmark.usedMiB=(mem.dwTotalPhys-mem.dwAvailPhys)/(1024*1024);
    g_benchmark.valid=true;g_benchmark.buffering=g_player->IsBuffering();g_benchmark.torrent=g_playingTorrent;
    Log::Write("[BENCH SAMPLE] elapsed_ms=%lu position=%.3f duration=%.3f paused=%d buffering=%d fps=%.3f decode_fps=%.3f decoded=%ld shown=%ld dropped=%ld catchups=%ld resolution=%dx%d",
        now-g_playbackBegan,g_player->Position(),g_player->Duration(),g_player->IsPaused()?1:0,buffering?1:0,
        g_benchmark.fps,g_benchmark.decodeFps,s.decoded,s.shown,s.dropped,s.catchups,s.width,s.height);
    Log::Write("[BUFFER SAMPLE] queued_s=%.3f target_s=%.3f percentage=%d v_packets=%d a_packets=%d pcm_ms=%d free_mib=%lu system_used_mib=%lu actual_torrent_cache_mib=%d",
        g_player->BufferedSeconds(),g_player->BufferTargetSeconds(),g_player->StartupPercent(),s.videoPackets,s.audioPackets,s.audioBufferedMs,
        g_benchmark.freeMiB,g_benchmark.usedMiB,s.cacheLimitMiB);
    Log::Write("[INPUT SAMPLE] kind=%s received_piece_kib=%ld torrent_payload_mbps=%.4f source_read_mbps=%.4f read_bytes=%.0f",
        g_playingTorrent?"torrent":g_localPlaying?"local":"http",s.torrentKiB,g_benchmark.wireMbps,g_benchmark.readMbps,(double)s.bytesRead);

}
static void EndPlaybackReport(const char *reason) {
    if(g_playbackReported||!g_player)return;g_playbackReported=true;
    const DWORD now=GetTickCount();
    if(g_previousBuffer){g_bufferMs+=now-g_sampleTick;g_sampleTick=now;g_previousBuffer=false;}
    FFPlayer::Stats t;g_player->GetStats(t);
    Log::Write("[PLAYBACK END] reason=%s elapsed_ms=%lu first_frame_ms=%ld buffer_events=%ld buffering_ms=%lu position=%.3f duration=%.3f",
        reason,now-g_playbackBegan,g_firstFrameMs,g_bufferEvents,g_bufferMs,g_player->Position(),g_player->Duration());
    Log::Write("[PLAYBACK TOTAL] decoded=%ld shown=%ld dropped=%ld catchups=%ld read_bytes=%.0f received_piece_kib=%ld error=%s",
        t.decoded,t.shown,t.dropped,t.catchups,(double)t.bytesRead,t.torrentKiB,g_player->Error().c_str());
}
static void ExportCompleteReport() {
    NuvioDiagnostics::ExportSummary();
    Log::Write("[EXPORT BENCH] measured=%d fps=%.3f decode_fps=%.3f dropped=%ld free_mib=%lu system_used_mib=%lu torrent_mbps=%.4f source_read_mbps=%.4f",
        g_benchmark.valid?1:0,g_benchmark.fps,g_benchmark.decodeFps,g_benchmark.dropped,g_benchmark.freeMiB,g_benchmark.usedMiB,g_benchmark.wireMbps,g_benchmark.readMbps);
    SetStatus(NuvioTranslate(Log::Full()?"log.txt is full. Copy it before starting a new log.":
        Log::Healthy()?"Complete report saved in log.txt beside NUVIO.xex.":"Could not write log.txt. Check free space and folder permissions."));
}
#include "NuvioAddonPlaybackUI.inc"

static const char *PerformanceProfile(int p) {
    const char *names[]={"Economy","Balanced","Performance","Experimental"};
    return NuvioTranslate(names[p>=0&&p<4?p:1]);
}
static const char *PerformanceOn(bool enabled){return NuvioTranslate(enabled?"On":"Off");}
static void PerformanceRow(int page,int row,const char *&label,std::string &value) {
    using namespace NuvioPerformance;const Options &o=Current();char b[100];label="";value="";
    if(page==0) {
        const char *labels[]={"Control mode","Playback profile","Light interface","Restore defaults"};label=labels[row];
        if(row==0)value=NuvioTranslate(o.automatic?"Automatic":"Advanced");
        if(row==1)value=PerformanceProfile(o.profile);
        if(row==2)value=PerformanceOn(o.lightUI!=0);
        if(row==3)value=NuvioTranslate("Press A");
    } else if(page==1) {
        label=row==0?"Maximum resolution":"Decoding engine";
        if(row==0){std::sprintf(b,"%dp",o.maxHeight);value=b;}
        else value=NuvioTranslate("FFmpeg Xenon / CPU");
    } else if(page==2) {
        const char *labels[]={"Parallel connection attempts","Buffer target","Torrent cache limit","Trackers","DHT"};label=labels[row];
        if(row==0){std::sprintf(b,"%d",o.connections);value=b;}
        if(row==1){std::sprintf(b,"%d s",o.bufferSeconds);value=b;}
        if(row==2){std::sprintf(b,"%d MiB",o.cacheMiB);value=b;}
        if(row==3)value=PerformanceOn(o.trackers!=0);if(row==4)value=PerformanceOn(o.dht!=0);
    } else if(page==3) {
        const char *labels[]={"Multi-peer transfer","Packet prefetch","Adaptive buffer","Partial block reuse","Trackers","PEX reception","DHT","Optimized SHA-1","VMX128","Memory copy reduction","Light interface","Temporary HDD cache","uTP","GPU upscaling"};
        label=labels[row];value=NuvioTranslate("Pending");
        if(row==1||row==13)value=NuvioTranslate("Active");
        if(row==2)value=NuvioTranslate(o.automatic?"Partial / automatic":"Manual target");
        if(row==4)value=PerformanceOn(o.trackers!=0);if(row==5)value=PerformanceOn(o.pex!=0);
        if(row==6)value=PerformanceOn(o.dht!=0);if(row==8)value=NuvioTranslate("Partial");
        if(row==10)value=PerformanceOn(o.lightUI!=0);
    } else if(page==4) {
        label=row==0?"Useful speed per peer":"Total media bitrate";
        std::sprintf(b,"%.1f Mbps",row==0?o.peerTenths/10.0:(double)o.mediaMbps);value=b;
    } else {
        const char *labels[]={"Live benchmark overlay","Run all available tests","Export complete report"};label=labels[row];
        value=row==0?PerformanceOn(o.benchmark!=0):NuvioTranslate(row==1&&NuvioDiagnostics::Running()?"Running...":"Press A");
    }
    label=NuvioTranslate(label);
}
static void PerformanceWrap(NuvioGraphics &g,float x,float y,float font,const char *text,D3DCOLOR color,float width,int lines=4) {
    std::string word,line;const char *p=text;
    while(*p&&lines>0) {
        word.clear();while(*p==' ')++p;while(*p&&*p!=' ')word+=*p++;
        if(word.empty())break;
        std::string next=line.empty()?word:line+" "+word;
        if(!line.empty()&&g.MeasureText(font,next.c_str())>width) {
            g.Text(x,y,font,line.c_str(),color,width);y+=font+5;--lines;line=word;
        } else line=next;
    }
    if(lines>0&&!line.empty())g.Text(x,y,font,line.c_str(),color,width);
}
static void DrawPerformanceScreen(NuvioGraphics &g,const NuvioState &state) {
    using namespace NuvioPerformance;const Options &o=Current();const int page=state.selectedColumn;
    DrawGradientBackground(g);
    g.Logo(110,32,32);g.Text(156,33,30,"NUVIO",TEXT_WHITE);
    g.Text(110,80,28,NuvioTranslate("Performance & Streaming"),TEXT_WHITE);
    const char *tabs[]={"Profile","Video","BitTorrent","Optimizations","Estimate","Benchmark"};
    for(int i=0;i<6;++i) {
        const float x=110+i*177.0f;
        g.RoundedRect(x,125,167,38,10,i==page?TEXT_WHITE:BG_CARD);
        g.Text(x+10,135,16,NuvioTranslate(tabs[i]),i==page?BG_DARK:TEXT_MUTED,150);
    }
    const int rows=RowCount(page),visible=8;
    int top=state.selectedRow>=visible?state.selectedRow-visible+1:0;
    for(int i=top;i<rows&&i<top+visible;++i) {
        const float y=181+(i-top)*51.0f;const char *label;std::string value;PerformanceRow(page,i,label,value);
        const bool selected=i==state.selectedRow;
        g.RoundedRect(110,y,646,46,9,selected?BG_HOVER:BG_CARD);
        if(selected)g.Rect(110,y+8,3,30,TEXT_WHITE);
        g.Text(126,y+7,18,label,TEXT_WHITE,400);
        g.Text(126,y+27,13,value.c_str(),TEXT_MUTED,610);
    }
    if(page==5) {
        g.RoundedRect(110,350,646,246,14,BG_CARD);
        g.Text(128,368,20,NuvioTranslate("Unified diagnostic report"),TEXT_WHITE,610);
        char progress[120];
        if(NuvioDiagnostics::Running())std::sprintf(progress,"%s %d/9 | PASS %d | FAIL %d | SKIP %d",
            NuvioTranslate("Stage"),NuvioDiagnostics::Stage()>9?9:NuvioDiagnostics::Stage(),
            NuvioDiagnostics::Passed(),NuvioDiagnostics::Failed(),NuvioDiagnostics::Skipped());
        else std::sprintf(progress,"PASS %d | FAIL %d | SKIP %d",NuvioDiagnostics::Passed(),NuvioDiagnostics::Failed(),NuvioDiagnostics::Skipped());
        g.Text(128,405,17,progress,TEXT_WHITE,610);
        const char *status=NuvioDiagnostics::Running()?"Tests running. B cancels; results are written as they finish.":
            NuvioDiagnostics::WasCancelled()?"Tests cancelled. Partial report is in log.txt.":
            NuvioDiagnostics::HasResults()?"Tests finished. The full report is in log.txt.":"One button runs local checks, then tests Sintel through Torrentio. The complete log exports automatically.";
        PerformanceWrap(g,128,444,16,NuvioTranslate(status),TEXT_MUTED,606,3);
        g.Text(128,521,17,Log::Path(),TEXT_WHITE,610);
        PerformanceWrap(g,128,550,14,NuvioTranslate(Log::Full()?"log.txt is full. Copy it before starting a new log.":
            "Copy log.txt from the Nuvio folder. No upload is performed."),TEXT_DIM,606,2);
    }
    g.RoundedRect(783,181,387,416,14,BG_CARD);
    float y=201;char line[150];
    g.Text(803,y,21,PerformanceProfile(o.profile),TEXT_WHITE,345);y+=34;
    if(page==4) {
        const Estimate e=Calculate(o);
        const char *labels[]={"Ideal aggregate (multi-peer)","Buffer memory","Ideal multi-peer load","Current single-peer load","Cache + compressed queues"};
        const double values[]={e.aggregateMbps,e.bufferMB,e.idealSeconds,e.currentSeconds,e.compressedMiB};
        const char *units[]={"Mbps","MB","s","s","MiB"};
        for(int i=0;i<5;++i){g.Text(803,y,14,NuvioTranslate(labels[i]),TEXT_MUTED,345);y+=19;
            std::sprintf(line,"%.1f %s",values[i],units[i]);g.Text(803,y,23,line,TEXT_WHITE);y+=37;}
        g.Text(803,y,13,NuvioTranslate(e.sufficient?"Single peer meets selected bitrate.":"Single peer is below selected bitrate."),TEXT_MUTED,345);
    } else if(page==5) {
        g.Text(803,y,15,NuvioTranslate("Last live sample on this Xbox"),TEXT_MUTED,345);y+=35;
        if(g_benchmark.valid) {
            std::sprintf(line,"FPS %.1f / decode %.1f",g_benchmark.fps,g_benchmark.decodeFps);g.Text(803,y,20,line,TEXT_WHITE,345);y+=35;
            std::sprintf(line,"%s: %ld",NuvioTranslate("Dropped frames"),g_benchmark.dropped);g.Text(803,y,18,line,TEXT_WHITE,345);y+=35;
            if(g_benchmark.torrent)std::sprintf(line,"BitTorrent %.2f Mbps",g_benchmark.wireMbps);
            else std::sprintf(line,"%s %.2f Mbps",NuvioTranslate("Source read"),g_benchmark.readMbps);
            g.Text(803,y,18,line,TEXT_WHITE,345);y+=35;
            std::sprintf(line,"%s %lu MiB",NuvioTranslate("Free RAM"),g_benchmark.freeMiB);g.Text(803,y,18,line,TEXT_WHITE,345);y+=30;
            std::sprintf(line,"%s %lu MiB",NuvioTranslate("System RAM used"),g_benchmark.usedMiB);g.Text(803,y,16,line,TEXT_MUTED,345);y+=30;
            const char *advice=g_benchmark.buffering?"Buffering sample; measure again during playback.":
                g_benchmark.freeMiB<64?"Low memory: try Economy.":
                g_benchmark.decoded>0&&g_benchmark.dropped*10>g_benchmark.decoded?"High frame loss: try Economy / 480p.":
                "Keep this profile and test a longer session.";
            PerformanceWrap(g,803,y,15,NuvioTranslate(advice),TEXT_MUTED,345);
        } else PerformanceWrap(g,803,y,17,NuvioTranslate("Enable overlay, then play a video to measure."),TEXT_MUTED,345);
    } else {
        const char *help[]={
            "Automatic adjusts buffer target; profiles apply real limits.",
            "CPU decoding up to 720p. 1080p and GPU decoder are unavailable.",
            "One data peer at a time. Connections setting races handshakes.",
            "Pending items are read-only. SHA-1 verification stays active.",
            "", ""};
        PerformanceWrap(g,803,y,17,NuvioTranslate(help[page]),TEXT_MUTED,345);y+=95;
        std::sprintf(line,"%dp | %d MiB | %d s",o.maxHeight,o.cacheMiB,o.bufferSeconds);
        g.Text(803,y,23,line,TEXT_WHITE,345);y+=52;
        MEMORYSTATUS mem;GlobalMemoryStatus(&mem);
        std::sprintf(line,"%s: %d MiB",NuvioTranslate("RAM-limited cache"),CacheBudgetMiB(o,mem.dwAvailPhys/(1024*1024)));
        g.Text(803,y,17,line,TEXT_MUTED,345);y+=48;
        PerformanceWrap(g,803,y,15,NuvioTranslate("Experimental: 128 MiB / 60 s, still CPU / 720p."),TEXT_DIM,345,2);y+=50;
        PerformanceWrap(g,803,y,15,NuvioTranslate("Changes apply to the next video. Refresh sources after changing resolution."),TEXT_DIM,345,3);
    }
    PerformanceWrap(g,110,612,15,NuvioTranslate(page==4?"Theoretical estimates; multi-peer transfer is pending. RAM excludes decoded frames, PCM and graphics.":"Saved on this Xbox. LB/RB changes section. Pending features cannot be enabled."),TEXT_MUTED,1060,2);
    DrawStatusLine(g,651);
    DrawControllerFooter(g,110,687,NuvioTranslate("Up/Down: Choose   Left/Right or A: Change   LB/RB: Section   B: Back"));
}
static void DrawBenchmarkOverlay(NuvioGraphics &g) {
    if((!NuvioPerformance::Current().benchmark&&!g_addonBenchmark)||!g_benchmark.valid)return;
    char line[180];
    if(g_addonBenchmark){g.Text(40,183,16,"Sintel | Blender Foundation / durian.blender.org | CC BY 3.0",TEXT_WHITE,1180);g.Text(40,205,16,NuvioTranslate("Automatic movie test: 60 seconds. B cancels. Log exports automatically."),TEXT_WHITE,1180);}
    g.RoundedRect(30,105,700,65,10,Color(12,12,12,220));
    std::sprintf(line,"FPS %.1f | decode %.1f | %s %ld | RAM %lu MiB",g_benchmark.fps,g_benchmark.decodeFps,NuvioTranslate("Dropped frames"),g_benchmark.dropped,g_benchmark.freeMiB);
    g.Text(45,116,17,line,TEXT_WHITE,670);
    std::sprintf(line,"%s %.2f Mbps | %s",g_benchmark.torrent?"BitTorrent":NuvioTranslate("Source read"),g_benchmark.torrent?g_benchmark.wireMbps:g_benchmark.readMbps,NuvioTranslate(g_benchmark.buffering?"Buffering sample":"Live playback sample"));
    g.Text(45,143,15,line,TEXT_MUTED,670);
}