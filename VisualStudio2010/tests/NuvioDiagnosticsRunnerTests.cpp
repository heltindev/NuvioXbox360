// Runner lifecycle tests with decoder/HTTP mocks; not a hardware decoder validation.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include "../src/NuvioDiagnostics.h"
#include "../src/NuvioTorrent.h"
#include "../ThirdParty/x360-homebrew-libs/log/Log.h"
#include "ffglue.h"
#include "Http.h"
static bool decoderFail=false,manifestFail=false,emptySources=false;
struct FgMedia {int packet,width,height;};
struct FgPacket {int type;};
namespace Http {
Response Request(const char*,const std::string &url,const std::string&,const std::string&,unsigned long){
    Response r;r.status=200;r.body="{}";
    if(url.find("torrentio.strem.fun/manifest")!=std::string::npos)r.body="{\"id\":\"com.stremio.torrentio.addon\",\"name\":\"Torrentio\"}";
    if(url.find("torrentio.strem.fun/stream")!=std::string::npos)r.body="{\"streams\":[{\"name\":\"Torrentio 720p\",\"title\":\"Sintel 720p x264 AAC\",\"infoHash\":\"0123456789012345678901234567890123456789\",\"fileIdx\":0}]}";
    if(manifestFail&&url.find("torrentio.strem.fun/manifest")!=std::string::npos){r.status=503;r.body="{}";}
    if(emptySources&&url.find("torrentio.strem.fun/stream")!=std::string::npos)r.body="{\"streams\":[]}";
    return r;
}
}
bool NuvioTorrent::SelfTest(std::string &detail){detail="runner mock only; real self-test covered by torrent tests";return true;}
extern "C" {
void fg_init(FgLogFn){}
void fg_set_decode_threads(int){}
void fg_set_stereo(int){}
FgMedia *fg_open(FgSource *s,const char*,char *error,int) {
    if(decoderFail){std::strcpy(error,"mock decoder failure");return NULL;}
    unsigned char header[8];assert(s->read(s->opaque,header,8)==8);assert(!s->seek(s->opaque,0));
    FgMedia *m=new FgMedia;m->packet=0;m->width=s->size==41372?854:1280;m->height=s->size==41372?480:720;return m;
}
void fg_close(FgMedia *m){delete m;}
void fg_get_info(FgMedia *m,FgInfo *i){std::memset(i,0,sizeof(*i));i->hasVideo=i->hasAudio=1;i->width=m->width;i->height=m->height;std::strcpy(i->videoCodec,"mock-h264");std::strcpy(i->audioCodec,"mock-aac");}
int fg_read_packet(FgMedia *m,FgPacket **p){if(m->packet==48){*p=NULL;return 0;}*p=new FgPacket;(*p)->type=(m->packet++%2)?FG_PACKET_AUDIO:FG_PACKET_VIDEO;return (*p)->type;}
void fg_free_packet(FgPacket *p){delete p;}
int fg_decode_video(FgMedia *m,FgPacket *p,FgPicture *pic){if(!p)return 0;pic->width=m->width;pic->height=m->height;pic->plane[0]=(const unsigned char*)"pixel";return 1;}
int fg_decode_audio(FgMedia*,FgPacket*,short*,int,double*){return 4096;}
int fg_vmx_status(){return 0;}int fg_vmx_qpel_status(){return 0;}int fg_vmx_weight_status(){return 0;}
}
static void Wait() {
    DWORD start=GetTickCount();
    while(NuvioDiagnostics::Running()){assert(GetTickCount()-start<10000);Sleep(1);}
    NuvioDiagnostics::Poll();assert(NuvioDiagnostics::HasResults());
}
static std::string Read() {
    FILE *f=std::fopen("diagnostic-runner-test.txt","rb");assert(f);char b[2048];std::string s;size_t n;
    while((n=std::fread(b,1,sizeof(b),f)))s.append(b,n);std::fclose(f);return s;
}
int main() {
    std::remove("diagnostic-runner-test.txt");Log::Open("diagnostic-runner-test.txt");
    assert(NuvioDiagnostics::Start(false,true));assert(!NuvioDiagnostics::Start(false,true));Wait();
    assert(NuvioDiagnostics::Passed()==7&&NuvioDiagnostics::Failed()==0&&NuvioDiagnostics::Skipped()==6);
    assert(NuvioDiagnostics::TakeAutoExport());assert(!NuvioDiagnostics::TakeAutoExport());
    WSADATA wsa;assert(WSAStartup(MAKEWORD(2,2),&wsa)==0);
    assert(NuvioDiagnostics::Start(true,true));
    std::vector<std::string> urls;DWORD deadline=GetTickCount()+10000;
    while(!NuvioDiagnostics::TakeAddonPlayback(urls)){assert((LONG)(deadline-GetTickCount())>0);Sleep(1);}
    assert(urls.size()==1&&urls[0].find("&so=0")!=std::string::npos);
    assert(NuvioDiagnostics::Running()&&!NuvioDiagnostics::HasResults()&&!NuvioDiagnostics::TakeAutoExport());
    NuvioDiagnostics::FinishAddonPlayback(true,false,"mocked 60 second player result");
    assert(!NuvioDiagnostics::Running()&&NuvioDiagnostics::HasResults()&&NuvioDiagnostics::Passed()==12&&NuvioDiagnostics::Failed()==0);
    assert(NuvioDiagnostics::TakeAutoExport());
    manifestFail=true;assert(NuvioDiagnostics::Start(true,true));Wait();
    assert(NuvioDiagnostics::Failed()==1&&NuvioDiagnostics::TakeAutoExport());
    assert(!NuvioDiagnostics::TakeAddonPlayback(urls));
    manifestFail=false;emptySources=true;assert(NuvioDiagnostics::Start(true,true));Wait();
    assert(NuvioDiagnostics::Failed()==1&&NuvioDiagnostics::TakeAutoExport());
    assert(!NuvioDiagnostics::TakeAddonPlayback(urls));emptySources=false;
    WSACleanup();
    decoderFail=true;assert(NuvioDiagnostics::Start(false,true));Wait();
    assert(NuvioDiagnostics::Passed()==5&&NuvioDiagnostics::Failed()==2);
    assert(NuvioDiagnostics::Start(false,true));NuvioDiagnostics::Cancel();Wait();assert(NuvioDiagnostics::WasCancelled());
    NuvioDiagnostics::ExportSummary();NuvioDiagnostics::Shutdown();
    const std::string report=Read();
    assert(report.find("[TEST SUITE END]")!=std::string::npos&&report.find("mock decoder failure")!=std::string::npos);
    assert(report.find("cancelled=1")!=std::string::npos&&report.find("[EXPORT]")!=std::string::npos);
    assert(std::fopen("nuvio_diagnostic.tmp","rb")==NULL&&std::fopen("nuvio_diagnostic_cfg.tmp","rb")==NULL);
    std::remove("diagnostic-runner-test.txt");
    std::puts("PASS: async diagnostics, offline skips, decoder failure, cancellation, repeated runs, cleanup and report export (mock decoder)");
}