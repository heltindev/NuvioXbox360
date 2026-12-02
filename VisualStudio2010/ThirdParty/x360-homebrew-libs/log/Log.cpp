#ifdef _XBOX
#include <xtl.h>
#include <winsockx.h>
#else
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#endif
#include <stdio.h>
#include <stdarg.h>
#include <string>
#include "Log.h"
#include "NuvioLogText.h"
namespace {
    char g_path[MAX_PATH]="";
    CRITICAL_SECTION g_lock;
    bool g_initialized=false;
    volatile LONG g_healthy=0,g_full=0;
    long g_written=0;
    const long LIMIT=16*1024*1024;
    SOCKET g_udp=INVALID_SOCKET;
    sockaddr_in g_remote;
}
void Log::Open(const char *path) {
    if(!g_initialized){InitializeCriticalSection(&g_lock);g_initialized=true;}
    EnterCriticalSection(&g_lock);
    strcpy_s(g_path,path?path:"");g_healthy=0;g_full=0;g_written=0;
    FILE *f=g_path[0]?fopen(g_path,"ab"):NULL;
    if(f){if(!fseek(f,0,SEEK_END)){long n=ftell(f);if(n>=0){g_written=n;g_healthy=1;}}
        if(fclose(f))g_healthy=0;}
    if(g_written>=LIMIT){g_full=1;g_healthy=0;}
    LeaveCriticalSection(&g_lock);
}
const char *Log::Path(){return g_path;}
bool Log::Healthy(){return g_healthy!=0&&g_full==0;}
bool Log::Full(){return g_full!=0;}
bool Log::AddMirror(const char *){return false;}
void Log::Write(const char *fmt,...) {
    if(!g_initialized)return;
    char msg[1024];va_list args;va_start(args,fmt);
    vsnprintf_s(msg,sizeof(msg),_TRUNCATE,fmt,args);va_end(args);
    const std::string safe=NuvioLogText::Clean(msg);
    char line[1200];sprintf_s(line,"[%8.3f] %s\r\n",GetTickCount()/1000.0,safe.c_str());
    EnterCriticalSection(&g_lock);
    OutputDebugStringA(line);
    if(g_udp!=INVALID_SOCKET)sendto(g_udp,line,(int)strlen(line),0,(sockaddr*)&g_remote,sizeof(g_remote));
    if(g_path[0]&&!g_full) {
        const char *data=line;
        if(g_written+(long)strlen(line)>LIMIT-160) {
            data="[LOG LIMIT] 16 MiB reached. Copy log.txt, then remove it before starting a new session.\r\n";
            g_full=1;
        }
        FILE *f=fopen(g_path,"ab");g_healthy=0;
        if(f){size_t length=strlen(data);const long room=LIMIT-g_written;
            if(length>(size_t)room)length=(size_t)room;
            const size_t n=fwrite(data,1,length,f);
            g_written+=(long)n;const bool ok=n==length&&!ferror(f);
            const int closed=fclose(f);g_healthy=ok&&!closed&&!g_full?1:0;}
    }
    LeaveCriticalSection(&g_lock);
}
void Log::SetRemote(const char *ip,int port) {
    SOCKET s=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);if(s==INVALID_SOCKET)return;
#ifdef _XBOX
    BOOL yes=TRUE;setsockopt(s,SOL_SOCKET,0x5801,(const char*)&yes,sizeof(yes));
#endif
    EnterCriticalSection(&g_lock);
    if(g_udp!=INVALID_SOCKET)closesocket(g_udp);
    ZeroMemory(&g_remote,sizeof(g_remote));g_remote.sin_family=AF_INET;
    g_remote.sin_port=htons((u_short)port);g_remote.sin_addr.s_addr=inet_addr(ip);g_udp=s;
    LeaveCriticalSection(&g_lock);
}