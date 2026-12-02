#include "../src/NuvioAddonProbe.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace NuvioAddonProbe;
    assert(Manifest("{\"id\":\"com.stremio.torrentio.addon\",\"name\":\"Torrentio\"}"));
    assert(!Manifest("<html>error</html>"));assert(!Manifest("{\"id\":\"other\",\"name\":\"Torrentio\"}"));
    const char *ok="{\"streams\":[{\"name\":\"Torrentio 720p\",\"title\":\"Sintel H264\",\"infoHash\":\"0123456789012345678901234567890123456789\",\"fileIdx\":0,\"behaviorHints\":{\"filename\":\"Sintel.720p.x264.AAC.mp4\"},\"sources\":[\"tracker:udp://tracker.test:80/announce\"]}]}";
    std::vector<std::string> urls;int count=0,compatible=0;NuvioPerformance::Options o;
    assert(Select(ok,o,urls,count,compatible)&&count==1&&compatible==1&&urls.size()==1);
    assert(urls[0].find("&so=0")!=std::string::npos&&urls[0].find("&tr=udp%3A")!=std::string::npos);
    o.maxHeight=480;assert(Select(ok,o,urls,count,compatible)&&urls.empty());
    o.maxHeight=720;
    const char *bad[]={"{\"streams\":[{\"title\":\"Sintel 1080p x264\",\"infoHash\":\"0123456789012345678901234567890123456789\"}]}",
      "{\"streams\":[{\"title\":\"Sintel 720p HEVC\",\"infoHash\":\"0123456789012345678901234567890123456789\"}]}",
      "{\"streams\":[{\"title\":\"Other 720p x264\",\"infoHash\":\"0123456789012345678901234567890123456789\"}]}",
      "{\"streams\":[{\"title\":\"Sintel 720p x264\",\"infoHash\":\"not-a-hash\"}]}",
      "{\"streams\":[{\"title\":\"Sintel 720p x264\",\"infoHash\":\"0123456789012345678901234567890123456789\",\"fileIdx\":0.5}]}"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);++i)assert(Select(bad[i],o,urls,count,compatible)&&urls.empty());
    assert(!Select("{}",o,urls,count,compatible));assert(!Select("HTML",o,urls,count,compatible));
    assert(Select("{\"streams\":[]}",o,urls,count,compatible)&&urls.empty());
    std::puts("PASS: isolated Torrentio manifest, Sintel selection, compatibility, zero index, tracker encoding and malformed responses");
}