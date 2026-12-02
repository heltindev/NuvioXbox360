#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../src/NuvioDiagnosticChecks.h"
#include "../ThirdParty/x360-homebrew-libs/log/Log.h"
#include "../ThirdParty/x360-homebrew-libs/log/NuvioLogText.h"
#include <cassert>
#include <cstdio>
#include <string>
static DWORD WINAPI Writer(LPVOID p){for(int i=0;i<50;++i)Log::Write("worker=%d sample=%d",(int)p,i);return 0;}
static std::string Read(const char *path) {
    FILE *f=std::fopen(path,"rb");assert(f);std::string s;char b[1024];size_t n;
    while((n=std::fread(b,1,sizeof(b),f))>0)s.append(b,n);std::fclose(f);return s;
}
int main() {
    assert(NuvioDiagnosticChecks::Policies());
    assert(NuvioPerformance::RowCount(5)==3);
    const char *path="diagnostic-log-test.txt";std::remove(path);
    Log::Open(path);assert(Log::Healthy());
    Log::Write("first session");
    Log::Write("https://user:private@server.test/key?token=secret");
    Log::Write("Authorization: Bearer private-secret");
    Log::Write("URL magnet:?xt=private-hash&dn=private-name");
    Log::Write("line\ninjection\rtest");
    Log::Open(path);Log::Write("second session");
    HANDLE a=CreateThread(NULL,0,Writer,(LPVOID)1,0,NULL),b=CreateThread(NULL,0,Writer,(LPVOID)2,0,NULL);
    assert(a&&b);WaitForSingleObject(a,INFINITE);WaitForSingleObject(b,INFINITE);CloseHandle(a);CloseHandle(b);
    std::string text=Read(path);
    assert(text.find("first session")!=std::string::npos&&text.find("second session")!=std::string::npos);
    assert(text.find("private@")==std::string::npos&&text.find("private-secret")==std::string::npos&&text.find("private-hash")==std::string::npos);
    assert(text.find("line injection test")!=std::string::npos);
    int lines=0;for(size_t i=0;i<text.size();++i)if(text[i]=='\n')++lines;assert(lines==106);
    assert(!Log::AddMirror("diagnostic-mirror.txt"));assert(std::fopen("diagnostic-mirror.txt","rb")==NULL);
    FILE *f=std::fopen("diagnostic-limit-test.txt","wb");assert(f);
    assert(!std::fseek(f,16*1024*1024-1,SEEK_SET));std::fputc(0,f);std::fclose(f);
    Log::Open("diagnostic-limit-test.txt");assert(Log::Full()&&!Log::Healthy());
    Log::Write("must not grow");
    f=std::fopen("diagnostic-limit-test.txt","rb");std::fseek(f,0,SEEK_END);assert(std::ftell(f)==16*1024*1024);std::fclose(f);
    f=std::fopen("diagnostic-limit-test.txt","wb");assert(f);
    std::fseek(f,16*1024*1024-9,SEEK_SET);std::fputc(0,f);std::fclose(f);
    Log::Open("diagnostic-limit-test.txt");Log::Write("near cap");assert(Log::Full());
    f=std::fopen("diagnostic-limit-test.txt","rb");std::fseek(f,0,SEEK_END);assert(std::ftell(f)==16*1024*1024);std::fclose(f);
    Log::Open("missing-diagnostic-directory/log.txt");assert(!Log::Healthy());
    std::remove(path);std::remove("diagnostic-limit-test.txt");
    const std::string json=NuvioLogText::Clean("{\"refresh_token\":\"SECRET\"}");
    assert(json.find("SECRET")==std::string::npos);
    std::puts("PASS: diagnostic policies, append-only logging, redaction, concurrency, single-file behavior, size cap and write failures");
}