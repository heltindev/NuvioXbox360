// Runs an isolated public add-on sample without changing add-ons or watch history.
static bool g_addonBenchmark=false;
static DWORD g_addonStart=0,g_addonTick=0,g_addonPlayed=0;
static void FinishAddonBenchmark(NuvioState &app,bool success,bool cancelled,const char *reason) {
    if(g_player){EndPlaybackReport(reason);delete g_player;g_player=NULL;}
    g_playingTorrent=false;g_playerReadyAt=0;g_localPlaying=false;
    NuvioDiagnostics::FinishAddonPlayback(success,cancelled,reason);
    g_addonBenchmark=false;
    if(NuvioDiagnostics::TakeAutoExport())ExportCompleteReport();
    app.screen=NUVIO_SCREEN_PERFORMANCE;app.selectedColumn=5;app.selectedRow=1;
    app.sidebarFocused=false;
}
static void StartAddonBenchmark(NuvioState &app,NuvioGraphics &gui,IDirect3DDevice9 *device,const std::vector<std::string> &urls,bool cancel) {
    if(cancel){NuvioDiagnostics::FinishAddonPlayback(false,true,"cancelled before video open");if(NuvioDiagnostics::TakeAutoExport())ExportCompleteReport();return;}
    if(g_player&&g_player->IsActive()){NuvioDiagnostics::FinishAddonPlayback(false,false,"player busy");if(NuvioDiagnostics::TakeAutoExport())ExportCompleteReport();return;}
    if(!g_player){g_player=new FFPlayer;if(!g_player->Startup(device)){delete g_player;g_player=NULL;}}
    if(!g_player){NuvioDiagnostics::FinishAddonPlayback(false,false,"decoder/audio startup failed");if(NuvioDiagnostics::TakeAutoExport())ExportCompleteReport();return;}
    gui.ClearPosters();gui.ClearBackdrop();
    g_addonBenchmark=true;g_localPlaying=false;g_playingTorrent=true;
    g_playerTitle="Sintel (2010) - Torrentio benchmark";
    g_addonStart=g_addonTick=GetTickCount();g_addonPlayed=0;
    std::vector<std::wstring> labels(urls.size(),L"Torrentio diagnostic / Sintel");
    ResetBenchmark();
    Log::Write("[ADDON PLAYER] Blender Foundation / durian.blender.org | CC BY 3.0; isolated sample, no history writes; opening %u candidates",(unsigned)urls.size());
    g_player->Open(urls,labels,"",0,0,0,"");
    app.screen=NUVIO_SCREEN_PLAYER;g_playerInputAt=GetTickCount();g_playerReadyAt=0;
}
static void TickAddonBenchmark(NuvioState &app,bool cancel) {
    if(!g_addonBenchmark)return;
    const DWORD now=GetTickCount(),elapsed=now-g_addonTick;g_addonTick=now;
    if(g_player&&g_player->IsActive()&&!g_player->IsBuffering()&&!g_player->IsPaused())g_addonPlayed+=elapsed;
    if(cancel){FinishAddonBenchmark(app,false,true,"user cancelled movie test");return;}
    if(!g_player||g_player->Failed()){FinishAddonBenchmark(app,false,false,"movie source/decoder failed");return;}
    if(now-g_addonStart>=180000){FinishAddonBenchmark(app,false,false,"180-second movie test deadline");return;}
    if(g_addonPlayed>=60000){
        FFPlayer::Stats s;g_player->GetStats(s);
        const bool ok=s.shown>=100&&g_firstFrameMs>=0&&g_player->Position()>=55.0;
        Log::Write("[ADDON SAMPLE] played_ms=%lu shown=%ld dropped=%ld buffering_ms=%lu first_frame_ms=%ld",g_addonPlayed,s.shown,s.dropped,g_bufferMs,g_firstFrameMs);
        FinishAddonBenchmark(app,ok,false,ok?"60-second real playback sample completed":"insufficient presented frames or media time");return;
    }
    if(!g_player->IsActive())FinishAddonBenchmark(app,false,false,"movie ended before the 60-second sample");
}