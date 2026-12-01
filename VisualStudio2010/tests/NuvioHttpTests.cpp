// Production HTTP byte stream, with Windows sockets and no fake HTTP replies.
#include "../ThirdParty/x360-homebrew-libs/https/Http.cpp"
#include <cassert>
#include <vector>
namespace Log {void Write(const char*,...) {}}
namespace Tls {
bool Startup(std::string&){return true;}
// Host-only plaintext TLS stand-in to test redirect policy on loopback.
// This does not test real TLS, certificates or the production TLS library.
struct Connection::Impl { SOCKET socket; };
Connection::Connection():m_impl(NULL){} Connection::~Connection(){Close();}
bool Connection::Handshake(unsigned int socket,const std::string& host,std::string&) {
    if(host!="127.0.0.1")return false;
    Close();m_impl=new Impl;m_impl->socket=(SOCKET)socket;return true;
}
int Connection::Send(const char* p,int n){return m_impl?send(m_impl->socket,p,n,0):-1;}
int Connection::Recv(char* p,int n){return m_impl?recv(m_impl->socket,p,n,0):-1;}
void Connection::Close(){delete m_impl;m_impl=NULL;}
}
int main(int argc,char **argv) {
    assert(argc==3);std::string error,ip;assert(Http::Startup(error,ip));
    std::FILE *file=std::fopen(argv[2],"rb");assert(file);std::fseek(file,0,SEEK_END);
    long size=std::ftell(file);std::rewind(file);std::vector<char> expected(size);
    assert(std::fread(&expected[0],1,size,file)==(size_t)size);std::fclose(file);
    const std::string base=argv[1];
    const char *paths[]={"/sample.mp4","/redirect","/chunked"};
    for(int i=0;i<3;++i) {
        Http::Stream stream;assert(stream.Open(base+paths[i],"",0,error));
        std::vector<char> actual;char block[32768];int n;
        while((n=stream.Read(block,sizeof(block)))>0)actual.insert(actual.end(),block,block+n);
        assert(n==0&&actual==expected);
    }
    const std::string credentials="Authorization: Bearer fixture-only\r\nCookie: fixture=1\r\nX-Api-Key: fixture-key\r\n";
    Http::Stream sameOrigin;
    assert(sameOrigin.Open(base+"/redirect-with-secrets",credentials,0,error));
    char firstByte;assert(sameOrigin.Read(&firstByte,1)==1&&firstByte==expected[0]);
    // Same hostname AND port, but an HTTPS-to-HTTP redirect must strip credentials.
    Http::Stream downgrade;
    assert(downgrade.Open("https"+base.substr(4)+"/redirect-http",credentials,0,error));
    assert(downgrade.Read(&firstByte,1)==1&&firstByte==expected[0]);
    Http::Stream seek;assert(seek.Open(base+"/sample.mp4","",123456,error));
    assert(seek.Status()==206&&seek.TotalSize()==size);char block[7000];int got=seek.Read(block,sizeof(block));
    assert(got>0&&!std::memcmp(block,&expected[123456],got));
    // A bounded fallback already supports static servers that ignore Range.
    // Verify the returned bytes, rather than expecting the obsolete rejection.
    Http::Stream noRange;assert(noRange.Open(base+"/no-range","",99,error));
    assert(noRange.Status()==200&&noRange.TotalSize()==size);
    got=noRange.Read(block,sizeof(block));
    assert(got>0&&!std::memcmp(block,&expected[99],got));
    Http::Stream pastEnd;assert(!pastEnd.Open(base+"/no-range","",size+1,error));
    Http::Stream malformed;assert(!malformed.Open(base+"/wrong-range","",99,error));
    Http::Stream shortFile;assert(shortFile.Open(base+"/truncated","",0,error));
    while((got=shortFile.Read(block,sizeof(block)))>0){}
    assert(got<0);
    Http::Stream badChunk;assert(badChunk.Open(base+"/bad-chunk","",0,error));assert(badChunk.Read(block,sizeof(block))<0);
    std::puts("PASS: production HTTP MP4 bytes, redirect, chunked, Range seek, invalid ranges, truncated download");
    return 0;
}
