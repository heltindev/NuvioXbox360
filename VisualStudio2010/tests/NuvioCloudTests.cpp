// Actual production backend, isolated HTTP transport; no real account credentials.
#define NUVIO_BACKEND_TEST
#include "../src/NuvioNativeBackend.cpp"
#include <cassert>
#include <deque>

struct ExpectedCloud {
    std::string endpoint, body;
    int status;
    ExpectedCloud(const char *e, int s, const char *b) : endpoint(e), body(b), status(s) {}
};
static std::deque<ExpectedCloud> pending;
static std::string lastPayload;
static void Reply(const char *e, int s, const char *b) {
    pending.push_back(ExpectedCloud(e,s,b));
}
bool Http::Startup(std::string &, std::string &) { return true; }
Http::Response Http::Request(const char *, const std::string &url,
    const std::string &headers, const std::string &body, unsigned long) {
    assert(!pending.empty());
    const ExpectedCloud e = pending.front(); pending.pop_front();
    if (url.find(e.endpoint) == std::string::npos) {
        std::fprintf(stderr, "Unexpected endpoint; expected %s\n", e.endpoint.c_str());
        assert(false);
    }
    assert(url.find("https://images.test/")==0||headers.find("Accept: application/json") != std::string::npos);
    // Credentials must never be forwarded to third-party addon hosts.
    if (url.find("https://api.nuvio.tv") != 0) {
        assert(headers.find("Authorization") == std::string::npos);
        assert(headers.find("apikey") == std::string::npos);
    }
    lastPayload = body;
    Http::Response r; r.status=e.status; r.body=e.body; return r;
}
static const char *manifest =
    "{\"id\":\"test.catalog\",\"name\":\"Test Catalog\",\"resources\":[{\"name\":\"stream\",\"types\":[\"movie\"]}],\"catalogs\":["
    "{\"type\":\"movie\",\"id\":\"trending\",\"name\":\"Real Rail\"},"
    "{\"type\":\"movie\",\"id\":\"search\",\"name\":\"Search\",\"extra\":[{\"name\":\"search\",\"isRequired\":true}]}]}";
static const char *rows =
    "[{\"url\":\"https://addon.test/Key%7CCase/manifest.json?config=a%2Fb\",\"name\":\"Mine\",\"enabled\":true},"
    "{\"url\":\"http://legacy.test\",\"enabled\":false}]";
static void Rows() { Reply("/rest/v1/addons?",200,rows); }
static void SignedIn() {
    ClearProfileData();
    s_started=true; s_accountState=2; s_access="mock-access"; s_refresh="mock-refresh";
    TokenDeadline(3600);
    s_profileAllowed[1]=s_profileAllowed[2]=true;
    s_primaryAddons[2]=true;
    assert(SelectProfile(1));
    Reply("get_sync_owner",200,"\"00000000-0000-0000-0000-000000000001\"");
}
int main() {
    std::FILE *existingConfig=std::fopen("nuvio.cfg","rb");
    if(existingConfig){std::fclose(existingConfig);std::fputs("Run isolated cloud tests without a local nuvio.cfg in VisualStudio2010. Existing configuration was preserved.\n",stderr);return 1;}

    assert(Canonical("https://addon.test/AbC%7C/manifest.json?token=A%2FB") ==
        "https://addon.test/AbC%7C?token=A%2FB");
    assert(AddonUrl("https://addon.test/AbC?token=A%2FB", "/meta/movie/tmdb%3A42.json") ==
        "https://addon.test/AbC/meta/movie/tmdb%3A42.json?token=A%2FB");
    assert(Canonical("https://addon.test/\r\nInjected: x").empty());
    assert(Canonical("https://user:password@addon.test").empty());
    assert(Decode(Encode("tmdb:42&x=A%2FB")) == "tmdb:42&x=A%2FB");
    SignedIn();
    Rows(); Reply("/manifest.json?config=a%2Fb",200,manifest);
    const std::string addons=Addons();
    assert(addons.find("#cloud\n")==0 && addons.find("Mine")!=std::string::npos);
    assert(s_addons.size()==2 && !s_addons[1].enabled);
    Reply("/catalog/movie/trending.json?config=a%2Fb",200,
        "{\"metas\":[{\"id\":\"tmdb:42\",\"name\":\"Upcoming\",\"poster\":\"https://images.test/p.jpg\"}]}");
    std::string catalog=Catalog(0,"");
    assert(catalog.find("#row\tReal Rail")!=std::string::npos);
    assert(catalog.find("tmdb:42\tmovie\t0\tUpcoming")!=std::string::npos);
    assert(s_art.size()==1 && s_art[0].base=="https://addon.test/Key%7CCase?config=a%2Fb");
    // Restore a cached page with its artwork/source IDs, without issuing HTTP again.
    s_art.clear();
    assert(Catalog(0,"")==catalog&&s_art.size()==1&&s_art[0].id=="tmdb:42");
    assert(s_catalogCache.size()==1);
    Rows();
    assert(PullAddons()&&s_catalogCache.size()==1);
    assert(Catalog(0,"")==catalog);
    assert(PublicCacheUrl("https://catalog.nuvio.tv/catalog/movie/trending.json",false));
    assert(!PublicCacheUrl("https://catalog.nuvio.tv/catalog/movie/trending.json?token=private",false));
    assert(!PublicCacheUrl("https://images.test/poster.jpg",true));
    assert(PublicCacheUrl("https://image.tmdb.org/t/p/w342/abc.jpg",true));
    s_catalogCache[0].stamp-=1800001;
    Reply("/catalog/movie/trending.json?config=a%2Fb",200,
        "{\"metas\":[{\"id\":\"tmdb:42\",\"name\":\"Upcoming\",\"poster\":\"https://images.test/p.jpg\"}]}");
    assert(Catalog(0,"")==catalog); // Expired entries must really fetch again.
    Reply("https://images.test/cache.pgm",200,"P5\n1 1\n255\n\177");
    const std::string cachedImage=Image("https://images.test/cache.pgm",32,32,false);
    assert(cachedImage.size()==8+32*32*4);
    assert(Image("https://images.test/cache.pgm",32,32,false)==cachedImage);
    s_imageCache[0].stamp-=1800001;
    Reply("https://images.test/cache.pgm",200,"P5\n1 1\n255\n\037");
    assert(Image("https://images.test/cache.pgm",32,32,false)!=cachedImage);
    Reply("/stream/movie/tmdb%3A42.json?config=a%2Fb",200,
        "{\"streams\":[{\"name\":\"Provider\",\"title\":\"720p\",\"url\":\"https://video.test/private-key.mp4\"},{\"name\":\"Hidden1080\",\"title\":\"1080p H264\",\"infoHash\":\"0123456789012345678901234567890123456789\"},{\"name\":\"Hidden4K\",\"title\":\"4K AVC\",\"url\":\"https://video.test/4k.mp4\"},{\"name\":\"HiddenHEVC\",\"title\":\"720p x265\",\"url\":\"https://video.test/hevc.mp4\"}]}");
    const std::string sources=Sources("tmdb:42",-1);
    assert(sources.find("Provider")!=std::string::npos && sources.find("private-key")==std::string::npos);
    assert(s_sources.size()==1&&sources.find("Hidden1080")==std::string::npos&&sources.find("Hidden4K")==std::string::npos&&sources.find("HiddenHEVC")==std::string::npos);
    NuvioPlaybackSource playable;
    assert(NuvioNativePlaybackSource(0,&playable));
    assert(playable.url=="https://video.test/private-key.mp4" && playable.headers.empty());
    // Honor provider headers without allowing a second HTTP request to be injected.
    picojson::value hdr;
    assert(Parse("{\"url\":\"https://video.test/a.mp4\",\"behaviorHints\":{\"proxyHeaders\":{\"request\":"
        "{\"Referer\":\"https://provider.test/\",\"Host\":\"wrong.test\",\"Range\":\"bytes=9-\","
        "\"X-Unsafe\":\"value\\r\\nInjected: true\"}}}}",hdr));
    s_sources.clear();s_sources.push_back(hdr);
    assert(NuvioNativePlaybackSource(0,&playable));
    assert(playable.headers=="Referer: https://provider.test/\r\n");
    // Empty, out-of-range and external-player-only entries never reach the decoder.
    assert(!NuvioNativePlaybackSource(99,&playable));
    assert(Parse("{\"clientResolve\":{\"infoHash\":\"0123456789012345678901234567890123456789\",\"fileIdx\":2,\"sources\":[\"tracker:udp://tracker.test:80/announce\"]}}",hdr));
    s_sources.clear();s_sources.push_back(hdr);
    assert(NuvioNativePlaybackSource(0,&playable));
    assert(playable.url.find("magnet:?xt=urn:btih:")==0&&playable.url.find("&so=2")!=std::string::npos&&
           playable.url.find("&tr=udp%3A%2F%2Ftracker.test%3A80%2Fannounce")!=std::string::npos);
    assert(Parse("{\"url\":\"https://video.test/huge.mp4\",\"name\":\"4K HEVC HDR\"}",hdr));
    s_sources.clear();s_sources.push_back(hdr);assert(!NuvioNativePlaybackSource(0,&playable));
    assert(std::strcmp(NuvioNativeLastError(),UnsupportedMessage())==0);
    picojson::value av1;
    assert(Parse("{\"url\":\"https://video.test/av1.mkv\",\"name\":\"AV1 720p\"}",av1));
    s_sources.clear();s_sources.push_back(av1);
    assert(!NuvioNativePlaybackSource(0,&playable));
    assert(std::strcmp(NuvioNativeLastError(),UnsupportedMessage())==0);
    // Desktop schemas: important details may exist only in nested metadata.
    picojson::value desktop;
    assert(Parse("{\"name\":\"Provider\",\"url\":\"https://video.test/a.mkv\","
        "\"behaviorHints\":{\"filename\":\"Movie.2160p.HEVC.mkv\"}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(Parse("{\"url\":\"https://video.test/a.mkv\",\"clientResolve\":{\"stream\":{\"raw\":{"
        "\"parsed\":{\"codec\":\"AV1\",\"resolution\":\"720p\",\"languages\":[\"pt-BR\"]}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(SourceLanguageCountry(desktop)=="BR");
    s_sources.clear();s_sources.push_back(desktop);
    assert(!NuvioNativePlaybackSource(0,&playable));
    assert(Parse("{\"url\":\"https://video.test/a.mkv\",\"clientResolve\":{\"stream\":{\"raw\":{"
        "\"parsed\":{\"codec\":\"H264\",\"resolution\":\"1080\"}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(Parse("{\"clientResolve\":{\"stream\":{\"raw\":{\"parsed\":{\"resolution\":1440}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(Parse("{\"clientResolve\":{\"stream\":{\"raw\":{\"parsed\":{\"bit_depth\":10}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(Parse("{\"clientResolve\":{\"stream\":{\"raw\":{\"parsed\":{\"bit_depth\":\"12\"}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNSUPPORTED);
    assert(Parse("{\"url\":\"  https://video.test/ok.mp4 \\r\\n\","
        "\"behaviorHints\":{\"notWebReady\":true,\"proxyHeaders\":{\"request\":{\"Referer\":\"https://provider.test/\"},"
        "\"response\":{\"X-Response-Only\":\"never-forward\"}}},"
        "\"clientResolve\":{\"stream\":{\"raw\":{\"parsed\":{\"codec\":\"H264\",\"resolution\":\"720p\","
        "\"bit_depth\":8}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_OK);
    s_sources.clear();s_sources.push_back(desktop);
    assert(NuvioNativePlaybackSource(0,&playable));
    assert(playable.url=="https://video.test/ok.mp4");
    assert(playable.headers=="Referer: https://provider.test/\r\n");
    assert(Parse("{\"url\":\"https://video.test/a.mp4\\r\\nInjected: true\"}",desktop));
    s_sources.clear();s_sources.push_back(desktop);
    assert(!NuvioNativePlaybackSource(0,&playable));
    // Trackers are trimmed and deduplicated across lists and an existing magnet.
    assert(Parse("{\"url\":\"  magnet:?xt=urn:btih:0123456789012345678901234567890123456789"
        "&tr=udp%3A%2F%2Ftracker.test%3A80%2Fannounce  \","
        "\"sources\":[\"tracker:udp://tracker.test:80/announce\",\"  tracker:udp://other.test:80/announce  \"],"
        "\"clientResolve\":{\"sources\":[\"tracker:udp://other.test:80/announce\"]}}",desktop));
    s_sources.clear();s_sources.push_back(desktop);
    assert(NuvioNativePlaybackSource(0,&playable));
    const std::string other="&tr=udp%3A%2F%2Fother.test%3A80%2Fannounce";
    assert(playable.url.find(other)!=std::string::npos);
    assert(playable.url.find(other,playable.url.find(other)+1)==std::string::npos);
    const std::string first="&tr=udp%3A%2F%2Ftracker.test%3A80%2Fannounce";
    assert(playable.url.find(first)==playable.url.rfind(first));
    assert(Parse("{\"clientResolve\":{\"stream\":{\"raw\":{\"parsed\":{\"codec\":[],\"languages\":null}}}}}",desktop));
    assert(StreamSupportHint(desktop).support==STREAM_UNKNOWN);

    // High-resolution torrents cannot be opened without an explicit converter.
    picojson::value high;
    assert(Parse("{\"infoHash\":\"0123456789012345678901234567890123456789\",\"name\":\"1080p H264\"}",high));
    s_sources.clear();s_sources.push_back(high);
    assert(!NuvioNativePlaybackSource(0,&playable));
    // Restore HEVC explicitly (hdr was reused in earlier tests).
    assert(Parse("{\"url\":\"https://video.test/huge.mp4\",\"name\":\"4K HEVC HDR\"}",hdr));
    s_sources.clear();s_sources.push_back(hdr);

    // The conversion job is prepared on the player worker, without HTTP on the UI thread.
    std::FILE *cfg=std::fopen("nuvio.cfg","wb");assert(cfg);
    std::fputs("transcode_server=http://converter.test:8787\ntranscode_token=AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\ntranscode_mode=auto\n",cfg);std::fclose(cfg);
    assert(NuvioNativePlaybackSource(0,&playable));
    assert(playable.url=="http://converter.test:8787/v1/jobs");
    picojson::value prepared;assert(Parse(playable.prepareBody,prepared));
    assert(AsString(Field(prepared,"url"))=="https://video.test/huge.mp4");
    assert(playable.headers.find("Authorization: Bearer AAAAA") == 0);
    std::remove("nuvio.cfg");
    assert(Parse("{\"externalUrl\":\"https://provider.test/web-player\"}",hdr));
    s_sources.clear();s_sources.push_back(hdr);
    assert(!NuvioNativePlaybackSource(0,&playable));
    Reply("/catalog/movie/search/search=hello%20world.json?config=a%2Fb",200,
        "{\"metas\":[{\"id\":\"tt42\",\"name\":\"Found\",\"releaseInfo\":\"2025\"}]}");
    assert(Catalog(0,"hello world").find("Found")!=std::string::npos);
    NuvioHttpData searchResult;
    assert(NuvioNativeGet("/search.tsv?q=hello%20world",250000,&searchResult));
    assert(std::strstr((char*)searchResult.bytes,"Found")!=NULL);
    assert(s_art.size()==1&&s_art[0].id=="tt42");
    delete[] searchResult.bytes;
    assert(Catalog(0,"")==catalog&&s_art[0].id=="tmdb:42");
    picojson::value legacySearch;
    assert(Parse("{\"extraRequired\":[\"search\"]}",legacySearch));
    assert(HasExtra(legacySearch,"search")&&!RequiresFilter(legacySearch,true));
    const picojson::value savedManifest=s_addons[0].manifest;
    assert(Parse("{\"catalogs\":[{\"type\":\"movie\",\"id\":\"trending\"}]}",s_addons[0].manifest));
    Reply("https://catalog.nuvio.tv/manifest.json",200,manifest);
    Reply("https://catalog.nuvio.tv/catalog/movie/search/search=fallback.json",200,
        "{\"metas\":[{\"id\":\"tt99\",\"name\":\"Fallback result\"}]}");
    assert(Catalog(0,"fallback").find("Fallback result")!=std::string::npos);
    s_addons[0].manifest=savedManifest;
    // Failed cloud writes never turn the displayed addon off.
    Rows(); Reply("sync_push_addons",503,"{}");
    assert(ChangeAddon("toggle",1,"").empty() && s_addons[0].enabled);
    Rows(); Reply("sync_push_addons",200,"{}");
    assert(ChangeAddon("toggle",1,"")=="OK\n" && !s_addons[0].enabled);
    assert(s_catalogCache.empty()&&s_imageCache.empty());
    picojson::value payload;
    assert(Parse(lastPayload,payload));
    const picojson::array &pushed=Field(payload,"p_addons").get<picojson::array>();
    assert(pushed.size()==2);
    assert(AsString(Field(pushed[0],"url"))=="https://addon.test/Key%7CCase/manifest.json?config=a%2Fb");
    assert(AsString(Field(pushed[1],"url"))=="http://legacy.test");
    // Inheritance cannot accidentally mutate primary addons from a child profile.
    assert(SelectProfile(2) && s_addonProfile==1);
    Rows(); Reply("/manifest.json?config=a%2Fb",200,manifest);
    assert(!Addons().empty());
    Rows();
    assert(ChangeAddon("remove",1,"").empty() && s_addons.size()==2);
    assert(!SelectProfile(3)); // locked/unknown
    assert(SelectProfile(1));
    Reply("/rest/v1/addons?",200,"[]");
    assert(Addons()=="#cloud\n" && s_addons.empty());
    // Empty accounts use the official catalog, without a cloud write.
    Reply("https://catalog.nuvio.tv/manifest.json",200,manifest);
    Reply("/catalog/movie/trending.json",200,"{\"metas\":[]}");
    assert(Catalog(0,"")=="#catalog\n");
    Art localTest;localTest.id="tt00";localTest.kind="movie";s_art.push_back(localTest);
    assert(Sources("tt00",-1).find("#sources")==0||s_sources.empty());
    assert(s_sources.empty());
    // Library uses its original addon and IDs, with a valid empty response.
    Reply("sync_pull_library",200,
        "[{\"content_id\":\"tmdb:42\",\"content_type\":\"movie\",\"name\":\"Saved\","
        "\"addon_base_url\":\"https://addon.test\",\"poster\":\"https://images.test/p.jpg\"}]");
    assert(LibraryCatalog().find("tmdb:42\tmovie\t0\tSaved")!=std::string::npos);
    Reply("sync_pull_library",200,"[]");
    assert(LibraryCatalog()=="#catalog\n" && s_art.empty());
    // Native routes decode configured URLs and preserve authenticated session.
    Reply("/rest/v1/addons?",200,"[]");
    Reply("https://new.test/manifest.json",200,manifest);
    Reply("sync_push_addons",200,"{}");
    NuvioHttpData result;
    const std::string route="/addons/add?url="+Encode("https://new.test/manifest.json");
    assert(NuvioNativeGet(route.c_str(),4096,&result));
    delete[] result.bytes;
    assert(s_addons.size()==1);
    Reply("/rest/v1/addons?",200,"[{\"url\":\"https://new.test\",\"enabled\":true}]");
    Reply("sync_push_addons",200,"{}");
    assert(NuvioNativeGet("/addons/remove?id=1",4096,&result));
    delete[] result.bytes;
    assert(s_addons.empty());
    assert(pending.empty());
    // Startup restores saved credentials without starting device pairing.
    s_accountState=2;s_access.clear();s_refresh="mock-refresh";s_tokenExpires=0;
    Reply("/auth/v1/token?grant_type=refresh_token",503,"{}");
    assert(NuvioNativeGet("/account/restore",4096,&result));
    assert(std::strstr((char*)result.bytes,"restore_pending")!=NULL);
    delete[] result.bytes;assert(s_accountState==2&&!s_refresh.empty());
    Reply("/auth/v1/token?grant_type=refresh_token",200,"{\"access_token\":\"mock-access\",\"expires_in\":3600}");
    assert(NuvioNativeGet("/account/restore",4096,&result));
    assert(std::strstr((char*)result.bytes,"signed_in")!=NULL);
    delete[] result.bytes;
    // No valid session: return explicit no_session, no device-login HTTP call.
    s_accountState=0;s_access.clear();s_refresh.clear();s_error.clear();
    assert(NuvioNativeGet("/account/restore",4096,&result));
    assert(std::strstr((char*)result.bytes,"no_session")!=NULL);
    delete[] result.bytes;assert(pending.empty());
    ClearProfileData();
    assert(s_catalogCache.empty()&&s_imageCache.empty());
    assert(s_addons.empty() && s_art.empty() && !s_profileAllowed[1]);
    std::puts("PASS: cloud owner, profiles, inheritance, configured URLs, TMDB, rails, search, write rollback, library, default catalog, credentials isolation");
    return 0;
}
