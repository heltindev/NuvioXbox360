#ifndef NUVIO_LOG_TEXT_H
#define NUVIO_LOG_TEXT_H
#include <string>
#include <cctype>
namespace NuvioLogText {
inline std::string Lower(std::string s){for(size_t i=0;i<s.size();++i)s[i]=(char)std::tolower((unsigned char)s[i]);return s;}
inline std::string Clean(const std::string &input) {
    std::string out;out.reserve(input.size());
    for(size_t i=0;i<input.size();) {
        std::string tail=Lower(input.substr(i,16));
        const bool url=tail.find("https://")==0||tail.find("http://")==0||
            tail.find("udp://")==0||tail.find("magnet:?")==0||tail.find("torrent://")==0;
        if(url) {
            out+="[private URL omitted]";
            while(i<input.size()&&!std::isspace((unsigned char)input[i])&&input[i]!='"'&&input[i]!='\'')++i;
        } else {char c=input[i++];out+=(c=='\r'||c=='\n'||(unsigned char)c<32)?' ':c;}
    }
    const std::string lower=Lower(out);
    const char *keys[]={"authorization","bearer ","access_token","refresh_token","password","api_key","apikey","cookie","secret=","accesstoken","refreshtoken","token"};
    size_t first=std::string::npos;
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i) {
        size_t p=lower.find(keys[i]);if(p<first)first=p;
    }
    if(first!=std::string::npos)out=out.substr(0,first)+"[credential details omitted]";
    return out;
}
}
#endif