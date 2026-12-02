// StreamCompat.h - title-based playback hints (portable C++03 / Xbox 360 XDK).
// Never treat title metadata as proof of the actual codec: the demuxer verifies it.
#ifndef NUVIO_STREAM_COMPAT_H
#define NUVIO_STREAM_COMPAT_H

#include <string>
#include <cctype>

enum StreamSupport {
    STREAM_OK = 0,        // Codec claimed in the title, not yet verified by decoder.
    STREAM_UNKNOWN,       // No reliable codec/resolution hint: attempt normal playback.
    STREAM_UNSUPPORTED    // Explicitly incompatible with native 720p FFmpeg player.
};

struct StreamCompat {
    StreamSupport support;
    const char *reason;
};

namespace StreamCompatImpl {
inline std::string Lower(const std::string &value) {
    std::string out(value);
    for (std::string::size_type i=0; i<out.size(); ++i)
        out[i]=(char)std::tolower((unsigned char)out[i]);
    return out;
}
inline bool HasToken(const std::string &haystack,const char *needle) {
    const std::string token(needle);
    if(token.empty())return false;
    std::string::size_type at=0;
    while((at=haystack.find(token,at))!=std::string::npos) {
        const bool left=at==0||!std::isalnum((unsigned char)haystack[at-1]);
        const std::string::size_type end=at+token.size();
        const bool right=end>=haystack.size()||!std::isalnum((unsigned char)haystack[end]);
        if(left&&right)return true;
        ++at;
    }
    return false;
}
inline StreamCompat Make(StreamSupport support,const char *reason) {
    StreamCompat r;r.support=support;r.reason=reason;return r;
}
// NUVIO_ALLOW_ALL_STREAMS=1 (default): nothing is blocked by title/metadata hints.
// The FFmpeg demuxer/decoder decides at runtime; the reason is kept only as a warning.
#ifndef NUVIO_ALLOW_ALL_STREAMS
#define NUVIO_ALLOW_ALL_STREAMS 1
#endif
inline StreamCompat Block(const char *reason) {
#if NUVIO_ALLOW_ALL_STREAMS
    return Make(STREAM_UNKNOWN,reason);
#else
    return Make(STREAM_UNSUPPORTED,reason);
#endif
}
}

// Call on the stream title/name/description; unknown formats remain selectable.
// The native player's max video size is 1280x720, even for H.264.
inline StreamCompat ClassifyStream(const std::string &title) {
    using namespace StreamCompatImpl;
    const std::string t=Lower(title);
    if(HasToken(t,"drm")||HasToken(t,"widevine")||HasToken(t,"playready"))
        return Block("Protecao DRM");
    if(HasToken(t,"hevc")||HasToken(t,"h265")||HasToken(t,"h.265")||
       HasToken(t,"h 265")||HasToken(t,"x265"))
        return Block("HEVC/H.265");
    if(HasToken(t,"av1")||HasToken(t,"av01"))
        return Block("AV1");
    if(HasToken(t,"vp9"))
        return Block("VP9");
    if(HasToken(t,"10bit")||HasToken(t,"10-bit")||HasToken(t,"10 bit")||
       HasToken(t,"10bits")||HasToken(t,"hi10p")||HasToken(t,"hi10")||
       HasToken(t,"main10"))
        return Block("Video 10-bit");
    if(HasToken(t,"2160p")||HasToken(t,"2160")||HasToken(t,"4k")||
       HasToken(t,"uhd")||HasToken(t,"3840x2160")||HasToken(t,"4320p")||HasToken(t,"8k")||
       HasToken(t,"1440p")||HasToken(t,"1080p")||HasToken(t,"1080i")||
       HasToken(t,"1080")||HasToken(t,"fhd")||HasToken(t,"1920x1080")||
       HasToken(t,"2560x1440"))
        return Block("Resolucao acima de 720p");
    if(HasToken(t,"hdr")||HasToken(t,"hdr10")||HasToken(t,"hdr10+")||
       HasToken(t,"dolby vision")||HasToken(t,"dolbyvision")||HasToken(t,"dovi"))
        return Block("HDR/Dolby Vision");
    if(HasToken(t,"h264")||HasToken(t,"h.264")||HasToken(t,"x264")||
       HasToken(t,"avc")||HasToken(t,"xvid")||HasToken(t,"divx")||
       HasToken(t,"mpeg-2")||HasToken(t,"wmv"))
        return Make(STREAM_OK,"");
    return Make(STREAM_UNKNOWN,"");
}
// Resolution tier used by the source list:
//   TIER_PLAY     720p or below / unknown resolution: opens and plays now.
//   TIER_HIDDEN   incompatible codecs or resolutions above 720p.
enum StreamTier { TIER_PLAY = 0, TIER_HIDDEN };
inline bool OversizeDimensions(const std::string &t) {
    for(size_t i=0;i<t.size();++i) {
        if(!std::isdigit((unsigned char)t[i])||(i&&std::isalnum((unsigned char)t[i-1])))continue;
        size_t a=i;int w=0,h=0;
        while(a<t.size()&&std::isdigit((unsigned char)t[a])&&a-i<5)w=w*10+t[a++]-'0';
        if(a-i<3||a>=t.size()||t[a]!='x')continue;
        size_t b=++a;while(a<t.size()&&std::isdigit((unsigned char)t[a])&&a-b<5)h=h*10+t[a++]-'0';
        if(a-b>=3&&w>=320&&h>=200&&(w>1280||h>720)&&(a==t.size()||!std::isalnum((unsigned char)t[a])))return true;
    }return false;
}
inline StreamTier ClassifyTier(const std::string &title) {
    using namespace StreamCompatImpl;
    const std::string t=Lower(title);
    if(OversizeDimensions(t))return TIER_HIDDEN;
    // Codecs the Xbox 360 decoder cannot handle (no HEVC; software H.264 is 8-bit only).
    if(HasToken(t,"hevc")||HasToken(t,"h265")||HasToken(t,"h.265")||HasToken(t,"h 265")||
       HasToken(t,"x265")||HasToken(t,"10bit")||HasToken(t,"10-bit")||HasToken(t,"10 bit")||
       HasToken(t,"10bits")||HasToken(t,"hi10p")||HasToken(t,"hi10")||HasToken(t,"main10")||
       HasToken(t,"av1")||HasToken(t,"av01")||HasToken(t,"vp9")||HasToken(t,"hdr")||
       HasToken(t,"hdr10")||HasToken(t,"dolby vision")||HasToken(t,"dovi")||HasToken(t,"drm")||
       HasToken(t,"widevine")||HasToken(t,"playready"))
        return TIER_HIDDEN;
    if(HasToken(t,"2160p")||HasToken(t,"2160")||HasToken(t,"4k")||HasToken(t,"uhd")||HasToken(t,"3840x2160"))
        return TIER_HIDDEN;
    if(HasToken(t,"4320p")||HasToken(t,"4320")||HasToken(t,"8k")||HasToken(t,"1440p")||
       HasToken(t,"1440")||HasToken(t,"2k")||HasToken(t,"2560x1440"))
        return TIER_HIDDEN;
    if(HasToken(t,"1080p")||HasToken(t,"1080i")||HasToken(t,"1080")||HasToken(t,"fhd")||
       HasToken(t,"1920x1080"))
        return TIER_HIDDEN;
    return TIER_PLAY;
}
inline const char *UnsupportedMessage() {
    return "Formato nao suportado no Xbox 360; escolha video 720p compativel.";
}
#endif // NUVIO_STREAM_COMPAT_H
