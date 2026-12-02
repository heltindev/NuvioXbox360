#ifndef NUVIO_ADDON_PROBE_H
#define NUVIO_ADDON_PROBE_H
#include <string>
#include <vector>
#include <cstdio>
#if defined(_MSC_VER) && _MSC_VER < 1900
#define noexcept
#endif
#include "picojson.h"
#if defined(_MSC_VER) && _MSC_VER < 1900
#undef noexcept
#endif
#include "StreamCompat.h"
#include "NuvioPerformance.h"
// Isolated public probe: never installs an add-on or reads account/provider secrets.
namespace NuvioAddonProbe {
inline const picojson::value &Field(const picojson::value &v,const char *key){
    static picojson::value empty;return v.is<picojson::object>()&&v.contains(key)?v.get(key):empty;
}
inline std::string Text(const picojson::value &v){return v.is<std::string>()?v.get<std::string>():std::string();}
inline bool Manifest(const std::string &json) {
    picojson::value v;if(!picojson::parse(v,json).empty())return false;
    return Text(Field(v,"id"))=="com.stremio.torrentio.addon"&&Text(Field(v,"name"))=="Torrentio";
}
inline std::string Escape(const std::string &s) {
    const char *hex="0123456789ABCDEF";std::string out;
    for(size_t i=0;i<s.size();++i){unsigned char c=(unsigned char)s[i];
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')out+=(char)c;
        else {out+='%';out+=hex[c>>4];out+=hex[c&15];}}
    return out;
}
struct Candidate {std::string url;int score,fileIndex;Candidate():score(0),fileIndex(-1){}};
inline bool Select(const std::string &json,const NuvioPerformance::Options &options,
                   std::vector<std::string> &urls,int &returned,int &compatible) {
    urls.clear();returned=compatible=0;picojson::value v;
    if(json.size()>2*1024*1024||!picojson::parse(v,json).empty())return false;
    const picojson::value &streams=Field(v,"streams");if(!streams.is<picojson::array>())return false;
    const picojson::array &a=streams.get<picojson::array>();returned=(int)a.size();
    std::vector<Candidate> accepted;
    for(size_t i=0;i<a.size()&&i<256;++i) {
        const picojson::value &s=a[i],&h=Field(s,"behaviorHints");
        std::string hint=StreamCompatImpl::Lower(Text(Field(s,"name"))+" "+Text(Field(s,"title"))+" "+Text(Field(h,"filename")));
        if(hint.find("sintel")==std::string::npos||ClassifyTier(hint)!=TIER_PLAY||
            !NuvioPerformance::ResolutionHints(hint,options))continue;
        bool codec=StreamCompatImpl::HasToken(hint,"h264")||StreamCompatImpl::HasToken(hint,"h.264")||
            StreamCompatImpl::HasToken(hint,"x264")||StreamCompatImpl::HasToken(hint,"avc");
        bool size=hint.find("720p")!=std::string::npos||hint.find("480p")!=std::string::npos||
            hint.find("360p")!=std::string::npos||hint.find("1280x720")!=std::string::npos||hint.find("854x480")!=std::string::npos;
        const std::string hash=Text(Field(s,"infoHash"));
        if(!codec||!size||hash.size()!=40||hash.find_first_not_of("0123456789abcdefABCDEF")!=std::string::npos)continue;
        Candidate c;c.url="magnet:?xt=urn:btih:"+hash+"&dn=Sintel";
        const picojson::value &idx=Field(s,"fileIdx");
        if(idx.is<double>()){
            double n=idx.get<double>();if(n<0||n>2047||n!=(int)n)continue;c.fileIndex=(int)n;
            char number[16];std::sprintf(number,"%d",c.fileIndex);c.url+="&so="+std::string(number);
        }
        const picojson::value &sources=Field(s,"sources");
        if(sources.is<picojson::array>()) {
            const picojson::array &trackers=sources.get<picojson::array>();
            for(size_t t=0;t<trackers.size()&&t<12;++t) {
                std::string tr=Text(trackers[t]);if(tr.find("tracker:")==0)tr=tr.substr(8);
                if(tr.size()<=2048&&tr.find_first_of("\r\n")==std::string::npos&&
                    (tr.find("udp://")==0||tr.find("https://")==0||tr.find("http://")==0))c.url+="&tr="+Escape(tr);
            }
        }
        c.score=(hint.find("aac")!=std::string::npos?8:0)+(hint.find(".mp4")!=std::string::npos?4:0);
        bool duplicate=false;for(size_t j=0;j<accepted.size();++j)if(accepted[j].url==c.url)duplicate=true;
        if(!duplicate){++compatible;size_t at=0;while(at<accepted.size()&&accepted[at].score>=c.score)++at;accepted.insert(accepted.begin()+at,c);}
    }
    // At most two choices; first prefers an explicit H.264/AAC MP4.
    for(size_t i=0;i<accepted.size()&&i<2;++i)urls.push_back(accepted[i].url);
    return true;
}
}
#endif