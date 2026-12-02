
// NUVIO - Xbox 360 Streaming Interface
// Native 720p Smart TV UI with HTTPS, catalog and Nuvio cloud account on Xbox.
// Screens: Sign in, Who's watching, Create profile, Home, Discover, Search, Library,
//          Settings, Plugins, Install plugin (virtual keyboard), Details.

#include <xtl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "NuvioApp.h"
#include "NuvioCatalog.h"
#include "NuvioGraphics.h"
#include "NuvioInput.h"
#include "NuvioPlayback.h"
#include "StreamCompat.h"
#include "NuvioTorrent.h"
#include "NuvioPerformance.h"
#include "NuvioDiagnostics.h"
#include "FFPlayer.h"
#include <vector>
#include <string>
#include "NuvioNetwork.h"
#include "NuvioNativeBackend.h"
#include "Log.h"

enum {
    SCREEN_WIDTH = 1280,
    SCREEN_HEIGHT = 720,
    MAX_POSTERS = 240
};

static const char *kProfilesFile = "game:\\nuvio_profiles.cfg";
static const char *kP2PConfigFile = "game:\\nuvio_p2p.cfg";
static const char *kUiConfigFile = "game:\\nuvio_ui.cfg";
static bool g_p2pEnabled = true;
static bool g_hideTorrentStats = false;
static bool g_playingTorrent = false;
static bool g_localPlaying=false;
static std::string g_playerTitle; // source name shown in the player header, like the desktop app
static void LoadP2PSettings() {
    std::FILE *file=std::fopen(kP2PConfigFile,"rb");
    if(!file)return;
    char line[80];
    while(std::fgets(line,sizeof(line),file)) {
        if(!std::strncmp(line,"enabled=",8))g_p2pEnabled=line[8]=='1';
        if(!std::strncmp(line,"hide_stats=",11))g_hideTorrentStats=line[11]=='1';
    }
    std::fclose(file);
}
static bool SaveP2PSettings() {
    std::FILE *file=std::fopen(kP2PConfigFile,"wb");
    if(!file)return false;
    bool saved=std::fprintf(file,"enabled=%d\nhide_stats=%d\n",g_p2pEnabled?1:0,g_hideTorrentStats?1:0)>0;
    if(std::fclose(file)!=0)saved=false;
    return saved;
}

// Color palette - dark streaming theme
static const D3DCOLOR BG_DARK      = D3DCOLOR_ARGB(255, 13, 13, 13);
static const D3DCOLOR BG_CARD      = D3DCOLOR_ARGB(255, 34, 34, 34);
static const D3DCOLOR BG_HOVER     = D3DCOLOR_ARGB(255, 48, 48, 48);
static const D3DCOLOR BG_SIDEBAR   = D3DCOLOR_ARGB(255, 13, 13, 13);
static const D3DCOLOR ACCENT_RED   = D3DCOLOR_ARGB(255, 48, 48, 48);
static const D3DCOLOR ACCENT_BLUE  = D3DCOLOR_ARGB(255, 77, 77, 77);
static const D3DCOLOR ACCENT_GOLD  = D3DCOLOR_ARGB(255, 255, 215, 0);
static const D3DCOLOR ACCENT_GREEN = D3DCOLOR_ARGB(255, 76, 175, 80);
static const D3DCOLOR TEXT_WHITE   = D3DCOLOR_ARGB(255, 255, 255, 255);
static const D3DCOLOR TEXT_MUTED   = D3DCOLOR_ARGB(255, 179, 179, 179);
static const D3DCOLOR TEXT_DIM     = D3DCOLOR_ARGB(255, 128, 128, 128);
static const D3DCOLOR BORDER_SUBTLE= D3DCOLOR_ARGB(255, 51, 51, 51);
static const D3DCOLOR FOCUS_BLUE   = D3DCOLOR_ARGB(255, 255, 255, 255);

static inline D3DCOLOR Color(int r, int g, int b, int a = 255) {
    return D3DCOLOR_ARGB(a, r, g, b);
}

// Xbox face buttons use their standard colors even with the ASCII-only atlas.
static D3DCOLOR PadColor(char b) {
    if(b=='A')return Color(66,178,77);
    if(b=='B')return Color(215,58,64);
    if(b=='X')return Color(46,137,211);
    if(b=='Y')return Color(235,188,44);
    return TEXT_DIM;
}
static bool PadButton(char b) {return b=='A'||b=='B'||b=='X'||b=='Y';}
static void DrawPadHint(NuvioGraphics &g,float x,float y,char button,const char *label) {
    g.Circle(x+12,y+13,13,Color(14,14,14));
    g.Circle(x+12,y+12,11,PadColor(button));
    g.CenteredGlyph(x+12,y+12,15,button,TEXT_WHITE);
    g.Text(x+31,y+4,16,label,TEXT_MUTED,230);
}
static void DrawControllerFooter(NuvioGraphics &g,float x,float y,const char *hints) {
    const char *p=hints;
    while(*p&&x<SCREEN_WIDTH-45) {
        while(*p==' ')++p;
        if(!*p)break;
        const char *next=std::strstr(p,"  ");
        size_t n=next?(size_t)(next-p):std::strlen(p);
        char part[128];if(n>=sizeof(part))n=sizeof(part)-1;
        std::memcpy(part,p,n);part[n]=0;
        if(n>2&&part[1]==':'&&PadButton(part[0])) {
            DrawPadHint(g,x,y,part[0],part+2);
            x+=31+(float)std::strlen(part+2)*8.3f+20;
        } else {
            g.Text(x,y+4,16,part,TEXT_DIM,SCREEN_WIDTH-x-12);
            x+=(float)n*8.3f+20;
        }
        p=next?next+2:p+std::strlen(p);
    }
}
// Language is inferred only from addon metadata; unknown languages stay neutral.
static void DrawLanguageFlag(NuvioGraphics &g,float x,float y,const char *country) {
    g.RoundedRect(x-2,y-2,54,34,6,Color(74,74,74));
    g.Rect(x,y,50,30,Color(51,51,51));
    if(!std::strcmp(country,"BR")) {
        g.Rect(x,y,50,30,Color(24,145,61));
        g.Rect(x+10,y+6,30,18,Color(247,204,48));
        g.Circle(x+25,y+15,8,Color(37,83,181));
    } else if(!std::strcmp(country,"US")) {
        g.Rect(x,y,50,30,Color(250,250,250));
        for(int i=0;i<7;++i)g.Rect(x,y+i*4.3f,50,2.4f,Color(196,47,54));
        g.Rect(x,y,23,16,Color(47,65,140));
    } else if(!std::strcmp(country,"ES")) {
        g.Rect(x,y,50,30,Color(183,32,47));g.Rect(x,y+8,50,14,Color(255,201,43));
    } else if(!std::strcmp(country,"JP")) {
        g.Rect(x,y,50,30,Color(250,250,250));g.Circle(x+25,y+15,9,Color(188,30,63));
    } else if(!std::strcmp(country,"FR")||!std::strcmp(country,"IT")) {
        const bool it=country[0]=='I';
        g.Rect(x,y,17,30,it?Color(11,143,86):Color(38,59,149));
        g.Rect(x+17,y,16,30,Color(250,250,250));
        g.Rect(x+33,y,17,30,it?Color(205,42,52):Color(228,51,62));
    } else if(!std::strcmp(country,"DE")) {
        g.Rect(x,y,50,10,Color(15,15,15));
        g.Rect(x,y+10,50,10,Color(211,36,42));
        g.Rect(x,y+20,50,10,Color(248,202,44));
    } else if(!std::strcmp(country,"PT")) {
        g.Rect(x,y,21,30,Color(22,111,73));g.Rect(x+21,y,29,30,Color(202,43,51));
        g.Circle(x+21,y+15,7,Color(234,198,54));
    } else if(!std::strcmp(country,"KR")) {
        g.Rect(x,y,50,30,Color(250,250,250));g.Circle(x+25,y+13,8,Color(207,46,61));
        g.Rect(x+17,y+15,16,7,Color(38,76,168));
    } else g.Text(x+13,y+5,17,"--",TEXT_MUTED);
}

// Shared data (kept off the stack: the catalog alone is ~150 KB)
static NuvioCatalog g_catalog;
static FFPlayer *g_player=NULL;
static DWORD g_playerInputAt=0;
static DWORD g_playerReadyAt=0;
static DWORD g_watchSaveAt=0;
static bool g_watchDirty=false;
static NuvioAddonList g_addons;
static char g_status[120] = "";
static int g_controllerPort = -1; // -1 means no controller reported by XInput
static WORD g_lastInputButtons = 0;
static DWORD g_lastInputAt = 0;
static DWORD g_statusAt = 0;
static int BRIDGE_PORT = 0;
static bool g_catalogLoading = false;
static HANDLE g_artThread = NULL;
static WORD g_deferredButtons = 0;
static bool g_logoutPending = false;

// The card follows the focused controller item; its artwork is fetched once
// after the selection has rested, keeping D-pad movement responsive.
struct PreviewUi {
    char genres[96];
    char runtime[36];
    char rating[16];
    char description[420];
};
static PreviewUi g_preview = { "", "", "", "" };
static int g_previewIndex = -1;
static int g_previewFocusIndex = -1;
static DWORD g_previewFocusAt = 0;
static DWORD g_heroAdvanceAt=0;
static int g_watchPercent[NUVIO_MAX_CATALOG_ITEMS]={0},g_watchRemaining[NUVIO_MAX_CATALOG_ITEMS]={0};
static bool FeaturedRail(const NuvioCatalog &catalog,int row) {
    return row>=0&&row<catalog.railCount&&!std::strcmp(catalog.rails[row].name,"Featured");
}
static bool WatchRail(const NuvioCatalog &catalog,int row) {
    return row>=0&&row<catalog.railCount&&!std::strcmp(catalog.rails[row].name,"Continue Watching");
}
static void AddFeaturedRail(NuvioCatalog &catalog) {
    if(catalog.railCount>=NUVIO_MAX_RAILS||catalog.count>=NUVIO_MAX_CATALOG_ITEMS)return;
    int movies[NUVIO_MAX_CATALOG_ITEMS],n=0;
    for(int r=0;r<catalog.railCount;++r)if(!WatchRail(catalog,r))
        for(int i=catalog.rails[r].start;i<catalog.rails[r].start+catalog.rails[r].count&&i<catalog.count;++i) {
            if(catalog.items[i].type!='M')continue;
            bool duplicate=false;for(int j=0;j<n;++j)if(!std::strcmp(catalog.items[i].imdbId,catalog.items[movies[j]].imdbId)){duplicate=true;break;}
            if(!duplicate)movies[n++]=i;
        }
    if(!n)return;
    const int start=catalog.count,limit=(std::min)(8,(std::min)(n,NUVIO_MAX_CATALOG_ITEMS-catalog.count));
    unsigned seed=GetTickCount();
    for(int i=0;i<limit;++i) {
        seed=seed*1664525u+1013904223u;int j=i+(int)(seed%(n-i));
        int t=movies[i];movies[i]=movies[j];movies[j]=t;
        catalog.items[catalog.count++]=catalog.items[movies[i]];
    }
    for(int i=catalog.railCount;i>0;--i)catalog.rails[i]=catalog.rails[i-1];
    ++catalog.railCount;NuvioCatalogRail &rail=catalog.rails[0];
    std::strcpy(rail.name,"Featured");rail.start=start;rail.count=limit;
    g_heroAdvanceAt=GetTickCount();
}

// Official Nuvio device-code sign-in; generated and polled natively on Xbox.
// QR code max modules: version 40 = 177 modules, but we cap at 80 for display.
enum { QR_MAX_MODULES = 80 };
struct AccountUi {
    int state;          // ACCOUNT_* (see below)
    char email[64];
    char code[16];      // short code typed on nuvio.tv/link
    char link[64];
    char error[120];
    DWORD lastPoll;
};
static AccountUi g_account = { 0, "", "", "", "", 0 };
static unsigned char g_qrBits[QR_MAX_MODULES * QR_MAX_MODULES];
static void CopyField(char *target, int size, const char *value);
static bool BeginRenderRequest(int kind,int index,const char *path,int limit);
// The cloud profile indexes are authoritative, never the local array position.
static bool SyncRemoteProfiles(NuvioState &app, const char *ip) {
    NuvioHttpData response = { NULL, 0, 0 };
    if (!NuvioHttpGet(ip, BRIDGE_PORT, "/profiles.tsv", 4096, &response)) return false;
    NuvioProfile remote[NUVIO_MAX_PROFILES];
    int count = 0;
    char *text = reinterpret_cast<char *>(response.bytes);
    char *line = std::strtok(text, "\n");
    while (line && count < NUVIO_MAX_PROFILES) {
        int id, color, locked;
        char name[NUVIO_PROFILE_NAME_LEN] = "";
        if (std::sscanf(line, "%d\t%d\t%d\t%23[^\n]", &id, &color, &locked, name) == 4 &&
            id >= 1 && id <= NUVIO_MAX_PROFILES && name[0]) {
            NuvioProfile &profile = remote[count++];
            std::memset(&profile, 0, sizeof(profile));
            CopyField(profile.name, sizeof(profile.name), name);
            profile.remoteId = id;
            profile.locked = locked ? 1 : 0;
            profile.color = color % NUVIO_PROFILE_COLORS;
        }
        line = std::strtok(NULL, "\n");
    }
    NuvioHttpFree(&response);
    if (count <= 0) return false;
    for (int i = 0; i < count; ++i) app.profiles[i] = remote[i];
    app.profileCount = count;
    app.cloudProfiles = true;
    app.profileIndex = app.profileCursor = 0;
    CopyField(app.profileName, sizeof(app.profileName), app.profiles[0].name);
    return true;
}

static bool AddToCloudLibrary(const char *ip, const NuvioState &app, const NuvioCatalog &catalog) {
    if (app.profileIndex < 0 || app.profileIndex >= app.profileCount ||
        app.profiles[app.profileIndex].remoteId < 1 ||
        app.selectedCatalogIndex < 0 || app.selectedCatalogIndex >= catalog.count) return false;
    const int profileId = app.profiles[app.profileIndex].remoteId;
    const char *imdbId = catalog.items[app.selectedCatalogIndex].imdbId;
    char path[512];
    std::sprintf(path, "/library/add?profile=%d&id=%s", profileId, imdbId);
    return BeginRenderRequest(9,0,path,100);
}
static int g_avatarNext = 0;
static void FetchNextAvatar(NuvioGraphics &g, const NuvioState &app, const char *ip) {
    if (g_avatarNext >= app.profileCount) return;
    const int index = g_avatarNext++;
    if (app.profiles[index].remoteId <= 0 || g.HasAvatar(index)) return;
    char path[64]; std::sprintf(path, "/avatar/%d.rgba", app.profiles[index].remoteId);
    NuvioHttpData image = { NULL, 0, 0 };
    if (!NuvioHttpGet(ip, BRIDGE_PORT, path, 75000, &image)) return;
    if (image.length >= 8 && !std::memcmp(image.bytes, "NVPO", 4)) {
        int w = image.bytes[4] | (image.bytes[5] << 8);
        int h = image.bytes[6] | (image.bytes[7] << 8);
        if (w >= 32 && h >= 32 && image.length == 8 + w * h * 4)
            g.UploadAvatar(index, image.bytes + 8, w, h);
    }
    NuvioHttpFree(&image);
}
static int g_qrSize = 0;

static void SetStatus(const char *text) {
    const std::string localized=NuvioLocalizeMessage(text?text:"");text=localized.c_str();
    g_statusAt = GetTickCount();
    std::strncpy(g_status, text, sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = '\0';
}

static D3DCOLOR ProfileColor(int index) {
    switch (index % NUVIO_PROFILE_COLORS) {
        case 0: return Color(229, 9, 20);
        case 1: return Color(0, 122, 255);
        case 2: return Color(0, 174, 160);
        case 3: return Color(255, 186, 8);
        case 4: return Color(150, 80, 220);
        default: return Color(60, 180, 75);
    }
}

static float TextWidth(const char *text, float size) {
    return (float)std::strlen(text) * size * 0.52f;
}

static void DrawCentered(NuvioGraphics &g, float cx, float y, float size,
                         const char *text, D3DCOLOR color) {
    g.Text(cx - g.MeasureText(size,text) / 2, y, size, text, color);
}

static void InitialOf(const char *name, char out[2]) {
    char c = (name && name[0]) ? name[0] : '?';
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    out[0] = c;
    out[1] = '\0';
}

// Draw the app logo
static void DrawNuvioLogo(NuvioGraphics &g, float x, float y, float scale) {
    const float size = 48.0f * scale;
    g.Logo(x, y, size);
}

// Profile avatar: coloured disc with the profile's initial
static void DrawProfileAvatar(NuvioGraphics &g, float cx, float cy, float radius,
                              D3DCOLOR color, const char *name, bool isAdmin) {
    g.Circle(cx, cy, radius, TEXT_WHITE);
    g.Circle(cx, cy, radius - 3, color);
    char init[2];
    InitialOf(name, init);
    const float size = radius * 1.0f;
    g.Text(cx - size * 0.3f, cy - size * 0.68f, size, init, TEXT_WHITE);
    if (isAdmin) {
        const float badgeR = radius * 0.3f;
        g.Circle(cx + radius * 0.7f, cy + radius * 0.7f, badgeR, ACCENT_GOLD);
        g.Text(cx + radius * 0.7f - 5, cy + radius * 0.7f - 11, 20, "*", BG_DARK);
    }
}

static void DrawGradientBackground(NuvioGraphics &g) {
    // NuvioTV: flat neutral950 background, no gradient and no accent line.
    g.Rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BG_DARK);
}

static void DrawButton(NuvioGraphics &g, float x, float y, float w, float h,
                       const char *label, bool focused, bool primary) {
    // NuvioTV White theme: 12 px radius, white focus ring, #303030 focus fill.
    if (focused) g.RoundedRect(x - 3, y - 3, w + 6, h + 6, 15, FOCUS_BLUE);
    const bool light = primary && !focused;
    g.RoundedRect(x, y, w, h, 12, focused ? BG_HOVER : (light ? Color(245, 245, 245) : BG_CARD));
    DrawCentered(g, x + w / 2, y + h / 2 - 15, 26, label, light ? Color(17, 17, 17) : TEXT_WHITE);
}

static void DrawStatusLine(NuvioGraphics &g, float) {
    if (!g_status[0] || GetTickCount()-g_statusAt>4500 ||
        !std::strncmp(g_status,"Synchronized",12)) return;
    g.RoundedRect(84,675,1100,32,5,Color(22,22,22,242));
    g.Text(98,680,15,g_status,TEXT_MUTED,1070);
}

enum { ACCOUNT_NONE = 0, ACCOUNT_PENDING, ACCOUNT_SIGNED_IN, ACCOUNT_ERROR };
static void SetAccountError(const char *text) {
    g_account.state = ACCOUNT_ERROR;
    std::strncpy(g_account.error, text, sizeof(g_account.error) - 1);
    g_account.error[sizeof(g_account.error) - 1] = '\0';
}

static void CopyField(char *target, int size, const char *value) {
    std::strncpy(target, value, size - 1);
    target[size - 1] = '\0';
}

// Reads the bridge's "KEY<TAB>value" lines: STATUS, EMAIL, CODE, LINK, ERROR.
static void ParseAccountStatus(const NuvioHttpData &data) {
    const char *text = reinterpret_cast<const char *>(data.bytes);
    char status[16] = "";
    g_account.error[0] = '\0';
    int pos = 0;
    while (pos < data.length) {
        int end = pos;
        while (end < data.length && text[end] != '\n') ++end;
        char line[256];
        int n = end - pos;
        if (n > (int)sizeof(line) - 1) n = (int)sizeof(line) - 1;
        std::memcpy(line, text + pos, n);
        line[n] = '\0';
        pos = end + 1;
        char *tab = std::strchr(line, '\t');
        if (!tab) continue;
        *tab = '\0';
        const char *value = tab + 1;
        if (!std::strcmp(line, "STATUS")) CopyField(status, sizeof(status), value);
        else if (!std::strcmp(line, "EMAIL")) CopyField(g_account.email, sizeof(g_account.email), value);
        else if (!std::strcmp(line, "CODE")) CopyField(g_account.code, sizeof(g_account.code), value);
        else if (!std::strcmp(line, "LINK")) CopyField(g_account.link, sizeof(g_account.link), value);
        else if (!std::strcmp(line, "ERROR")) CopyField(g_account.error, sizeof(g_account.error), value);
    }
    if (!std::strcmp(status, "signed_in")) g_account.state = ACCOUNT_SIGNED_IN;
    else if (!std::strcmp(status, "no_session")) g_account.state = ACCOUNT_NONE;
    else if (!std::strcmp(status, "restore_pending")) g_account.state = ACCOUNT_ERROR;
    else if (g_account.error[0]) g_account.state = ACCOUNT_ERROR;
    else if (!std::strcmp(status, "pending")) g_account.state = ACCOUNT_PENDING;
    else g_account.state = ACCOUNT_NONE;
}

// GET an account route on the bridge and update g_account from its reply.
static bool AccountRequest(const char *ip, const char *path) {
    NuvioHttpData result = { NULL, 0, 0 };
    if (!NuvioHttpGet(ip, BRIDGE_PORT, path, 4096, &result)) {
        if (result.status == 404)
            SetAccountError("Nuvio account service is unavailable.");
        else if (result.status == 502)
            SetAccountError("Secure connection failed. Check console network.");
        else
            SetAccountError("Xbox cannot reach the Nuvio account service.");
        return false;
    }
    ParseAccountStatus(result);
    NuvioHttpFree(&result);
    return true;
}

// Downloads the QR code as a module matrix (see nuvio_account.make_qr_payload).
static bool FetchQrMatrix(const char *ip) {
    NuvioHttpData result;
    if (!NuvioHttpGet(ip, BRIDGE_PORT, "/account/qr.bin", 8192, &result)) {
        SetAccountError("Could not generate the QR code on the Xbox.");
        return false;
    }
    bool ok = result.status == 200 && result.length >= 5 &&
              !std::memcmp(result.bytes, "NVQM", 4);
    if (ok) {
        const int size = result.bytes[4];
        ok = size > 0 && size <= QR_MAX_MODULES && result.length == 5 + size * size;
        if (ok) {
            g_qrSize = size;
            std::memcpy(g_qrBits, result.bytes + 5, size * size);
        }
    }
    NuvioHttpFree(&result);
    if (!ok) {
        SetAccountError("QR code is not available. Retry sign-in.");
        return false;
    }
    return true;
}

// Called when QR sign-in is selected: requests a new Nuvio device session.
static void BeginQrSignIn(const char *ip, bool networkReady, NuvioState &app) {
    app.screen = NUVIO_SCREEN_QR_LOGIN;
    g_account.lastPoll = GetTickCount();
    g_qrSize = 0;
    g_account.error[0] = '\0';
    g_account.code[0] = g_account.link[0] = '\0';
    if (!networkReady) {
        SetAccountError("Network is not ready on this console. Press A to retry.");
        return;
    }
    if (!AccountRequest(ip, "/account/restart")) return;
    if (g_account.state == ACCOUNT_SIGNED_IN) {
        if(!SyncRemoteProfiles(app,ip)) {
            SetAccountError(NuvioTranslate("Profile sync failed. Press A to retry."));
            app.screen=NUVIO_SCREEN_RESTORE;return;
        }
        if(g_account.error[0])SetStatus(g_account.error);
        app.screen = NUVIO_SCREEN_PROFILE;
        app.profileCursor = app.profileIndex;
        return;
    }
    if (g_account.state == ACCOUNT_PENDING) FetchQrMatrix(ip);
}

static bool RestoreAccount(const char *ip,bool networkReady,NuvioState &app) {
    app.screen=NUVIO_SCREEN_RESTORE;
    if(!networkReady){SetAccountError("Network unavailable. Press A to retry.");return false;}
    if(!AccountRequest(ip,"/account/restore"))return false;
    if(g_account.state==ACCOUNT_SIGNED_IN) {
        if(!SyncRemoteProfiles(app,ip)){SetAccountError(NuvioTranslate("Profile sync failed. Press A to retry."));return false;}
        app.screen=NUVIO_SCREEN_PROFILE;app.previousScreen=NUVIO_SCREEN_HOME;
        return true;
    }
    // A definitive invalid session can carry an error. Query status from the
    // restore route explicitly via the state parsed from the response.
    if(g_account.state==ACCOUNT_NONE){BeginQrSignIn(ip,networkReady,app);return false;}
    return false;
}
static void DrawWrapped(NuvioGraphics &g,float x,float y,float size,const char *text,int columns,int lines);
static void DrawAuthBackground(NuvioGraphics &g) {
    g.Rect(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,Color(10,10,12));
    for(int x=0;x<760;x+=4) {
        const int r=31-x/32,b=61-x/16;
        g.Rect((float)x,0,4,SCREEN_HEIGHT,Color(r>9?r:9,12,b>15?b:15));
    }
    g.Rect(760,0,1,SCREEN_HEIGHT,BORDER_SUBTLE);
    g.RoundedRect(784,22,465,648,24,BG_CARD);
    DrawNuvioLogo(g,72,220,1.65f);
    g.Text(166,226,55,"nuvio",TEXT_WHITE);
    g.Text(72,340,43,NuvioTranslate("Watch everything,"),TEXT_WHITE,650);
    g.Text(72,397,43,NuvioTranslate("anywhere"),TEXT_WHITE,650);
    g.Text(72,492,22,NuvioTranslate("Sign in to sync your data"),TEXT_MUTED,650);
    g.Text(72,528,22,NuvioTranslate("across devices."),TEXT_MUTED,650);
}

static void DrawQrLoginScreen(NuvioGraphics &g, const NuvioState &state) {
    (void)state;
    DrawAuthBackground(g);
    g.Text(805,44,34,NuvioTranslate("Welcome back"),TEXT_WHITE,440);
    g.Text(805,99,20,NuvioTranslate("Scan to access your library"),TEXT_MUTED,440);
    g.Text(805,129,20,NuvioTranslate("and continue watching."),TEXT_MUTED,440);

    const int box=288,boxX=876,boxY=194;
    // The backend includes the four-module quiet zone. Keep it white and use
    // whole pixels, without overlap between modules, for reliable scanning.
    g.RoundedRect(boxX-10,boxY-10,box+20,box+20,12,D3DCOLOR_ARGB(255,255,255,255));
    if(g_qrSize>0) {
        g.Rect(boxX,boxY,box,box,D3DCOLOR_ARGB(255,255,255,255));
        const int cell=box/g_qrSize;
        const int left=boxX+(box-cell*g_qrSize)/2;
        const int top=boxY+(box-cell*g_qrSize)/2;
        for(int r=0;r<g_qrSize;++r)for(int c=0;c<g_qrSize;++c)
            if(g_qrBits[r*g_qrSize+c])g.Rect((float)(left+c*cell),
                (float)(top+r*cell),(float)cell,(float)cell,D3DCOLOR_ARGB(255,0,0,0));
    } else {
        g.Rect(boxX,boxY,box,box,BG_CARD);
        DrawCentered(g,1020,322,19,g_account.state==ACCOUNT_ERROR?
            NuvioTranslate("QR code unavailable"):NuvioTranslate("Loading QR code..."),TEXT_MUTED);
    }
    DrawCentered(g,1020,510,20,"nuvio.tv/link",TEXT_MUTED);
    if(g_account.code[0])DrawCentered(g,1020,543,32,g_account.code,TEXT_WHITE);
    if(g_account.state==ACCOUNT_PENDING)
        DrawCentered(g,1020,600,18,NuvioTranslate("Waiting for approval on your phone..."),ACCENT_GREEN);
    else if(g_account.state==ACCOUNT_ERROR) {
        DrawWrapped(g,805,594,16,g_account.error,43,2);
    }
    DrawControllerFooter(g,805,679,g_account.state==ACCOUNT_ERROR?
        NuvioTranslate("A: Retry    B: Back"):NuvioTranslate("B: Back"));
}

// ============ LOGIN SCREEN ============
static void DrawLoginScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    (void)state;
    DrawAuthBackground(g);
    g.Text(805,90,34,NuvioTranslate("Welcome back"),TEXT_WHITE,440);
    g.Text(805,151,20,NuvioTranslate("Sign in to access your library"),TEXT_MUTED,440);
    g.Text(805,181,20,NuvioTranslate("and watch progress."),TEXT_MUTED,440);
    g.RoundedRect(801,282,428,80,19,FOCUS_BLUE);
    g.RoundedRect(805,286,420,72,16,TEXT_WHITE);
    DrawCentered(g,1015,306,26,NuvioTranslate("Sign in with QR code"),BG_DARK);
    g.Text(805,396,20,NuvioTranslate("Scan and approve on your phone."),TEXT_MUTED,440);
    if (online) {
        g.Circle(813, 572, 6, ACCENT_GREEN);
        g.Text(829,559,17,NuvioTranslate("Internet connected"),ACCENT_GREEN);
    } else {
        const char *networkError = NuvioNativeLastError();
        if (networkError && networkError[0]) {
            g.Text(805,554,17,NuvioTranslate("Network or sign-in failed:"),ACCENT_GOLD);
            DrawWrapped(g,805,582,16,networkError,43,2);
        } else {
            g.Text(805,554,17,NuvioTranslate("Press A to connect your account"),TEXT_MUTED,440);
        }
    }
    g.Text(90, SCREEN_HEIGHT - 36, 13, "NUVIO", TEXT_DIM);
    DrawControllerFooter(g,805,SCREEN_HEIGHT-40,NuvioTranslate("A: Sign in"));
}

// ============ PROFILE SELECTION ============
static void DrawProfileScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    DrawGradientBackground(g);
    DrawNuvioLogo(g, SCREEN_WIDTH / 2 - 36, 40, 1.5f);
    DrawCentered(g, SCREEN_WIDTH / 2, 140, 44, NuvioTranslate("Who's Watching?"), TEXT_WHITE);

    const int tiles = state.profileCount + (!state.cloudProfiles && state.profileCount < NUVIO_MAX_PROFILES ? 1 : 0);
    // NuvioTV-style grid: four cards per row accommodates the six cloud profiles.
    const int columns = tiles <= 4 ? tiles : 4;
    const float tileW = 206, gap = 30;
    const float totalW = columns * tileW + (columns - 1) * gap;
    const float startX = (SCREEN_WIDTH - totalW) / 2;
    const float tileY = tiles <= 4 ? 242 : 207;

    for (int i = 0; i < tiles; ++i) {
        const float x = startX + (i % columns) * (tileW + gap);
        const float y = tileY + (i / columns) * 222;
        const float cx = x + tileW / 2;
        const bool focused = state.profileCursor == i;
        if (focused) g.RoundedRect(x - 3, y - 3, tileW + 6, 204, 20, FOCUS_BLUE);
        g.RoundedRect(x, y, tileW, 198, 16, focused ? BG_HOVER : BG_CARD);

        if (i < state.profileCount) {
            if (g.HasAvatar(i)) {
                g.Circle(cx, y + 74, 53, focused ? FOCUS_BLUE : BORDER_SUBTLE);
                g.Avatar(i, cx - 50, y + 24, 100);
            } else {
                DrawProfileAvatar(g, cx, y + 74, 50, ProfileColor(state.profiles[i].color),
                                  state.profiles[i].name, i == 0);
            }
            DrawCentered(g, cx, y + 140, 23, state.profiles[i].name, TEXT_WHITE);
            if (state.profiles[i].locked) DrawCentered(g, cx, y + 170, 15, NuvioTranslate("PIN protected"), TEXT_MUTED);
            else if (i == 0) DrawCentered(g, cx, y + 170, 15, NuvioTranslate("Primary profile"), TEXT_MUTED);
        } else {
            g.Circle(cx, y + 74, 50, BORDER_SUBTLE);
            g.Circle(cx, y + 74, 46, BG_DARK);
            DrawCentered(g, cx, y + 40, 58, "+", TEXT_MUTED);
            DrawCentered(g, cx, y + 140, 22, NuvioTranslate("Add local profile"), TEXT_MUTED);
        }
    }

    DrawStatusLine(g, 624);
    DrawControllerFooter(g,40,SCREEN_HEIGHT-40,NuvioTranslate("Left/Right: Choose    A: Select    X: Remove profile    B: Back"));
}

// ============ VIRTUAL KEYBOARD ============
static void DrawTextBox(NuvioGraphics &g, float x, float y, float w, float h,
                        const char *text, const char *placeholder) {
    g.RoundedRect(x - 2, y - 2, w + 4, h + 4, 12, FOCUS_BLUE);
    g.RoundedRect(x, y, w, h, 10, BG_HOVER);
    const float size = 24;
    const int len = (int)std::strlen(text);
    if (len == 0) {
        g.Text(x + 20, y + h / 2 - 15, size, placeholder, TEXT_DIM);
        if ((GetTickCount() / 500) % 2 == 0) g.Rect(x + 20, y + 10, 2, h - 20, TEXT_WHITE);
        return;
    }
    const char *shown = text;
    while(*shown&&g.MeasureText(size,shown)>w-50)++shown;
    g.Text(x + 20, y + h / 2 - 15, size, shown, TEXT_WHITE);
    if ((GetTickCount() / 500) % 2 == 0) {
        const float cx = x + 20 + g.MeasureText(size,shown);
        g.Rect(cx, y + 10, 2, h - 20, TEXT_WHITE);
    }
}

static void DrawKeyboard(NuvioGraphics &g, const NuvioState &s, float y0, float xLeft = -1.0f) {
    const float keyW = 78, keyH = 52, gap = 8;
    const float totalW = NUVIO_KEY_COLS * keyW + (NUVIO_KEY_COLS - 1) * gap;
    const float x0 = xLeft >= 0.0f ? xLeft : (SCREEN_WIDTH - totalW) / 2;

    for (int r = 0; r < NUVIO_KEY_ROWS; ++r) {
        for (int c = 0; c < NUVIO_KEY_COLS; ++c) {
            const float x = x0 + c * (keyW + gap);
            const float y = y0 + r * (keyH + gap);
            const bool focused = s.keyboardRow == r && s.keyboardCol == c;
            if (focused) g.RoundedRect(x - 2, y - 2, keyW + 4, keyH + 4, 10, FOCUS_BLUE);
            g.RoundedRect(x, y, keyW, keyH, 8, focused ? BG_HOVER : BG_CARD);
            char label[2];
            label[0] = NuvioKeyboardKeyChar(&s, r, c);
            label[1] = '\0';
            DrawCentered(g, x + keyW / 2, y + 9, 28, label, TEXT_WHITE);
        }
    }

    const int n = NuvioKeyboardActionCount(&s);
    const float actionW = (totalW - (n - 1) * gap) / n;
    const float ay = y0 + NUVIO_KEY_ROWS * (keyH + gap);
    for (int i = 0; i < n; ++i) {
        const float x = x0 + i * (actionW + gap);
        const char *label = NuvioKeyboardActionLabel(&s, i);
        const bool focused = s.keyboardRow == NUVIO_KEY_ROWS && s.keyboardCol == i;
        D3DCOLOR bg = focused ? BG_HOVER : BG_CARD;
        if (!focused && s.keyboardShift && std::strcmp(label, "Shift") == 0) bg = Color(120, 90, 0);
        if (focused) g.RoundedRect(x - 2, ay - 2, actionW + 4, keyH + 4, 10, FOCUS_BLUE);
        g.RoundedRect(x, ay, actionW, keyH, 8, bg);
        DrawCentered(g, x + actionW / 2, ay + 13, 20, label, TEXT_WHITE);
    }
}

// ============ CREATE PROFILE ============
static void DrawCreateProfileScreen(NuvioGraphics &g, const NuvioState &state) {
    DrawGradientBackground(g);
    DrawCentered(g, SCREEN_WIDTH / 2, 28, 40, NuvioTranslate("Create Profile"), TEXT_WHITE);

    DrawTextBox(g, 330, 100, 620, 56, state.textBuffer, NuvioTranslate("Profile name"));

    // Avatar colour row
    g.Text(330, 178, 18, NuvioTranslate("Avatar colour"), TEXT_MUTED);
    for (int i = 0; i < NUVIO_PROFILE_COLORS; ++i) {
        const float cx = 560 + i * 70;
        const bool picked = state.newProfileColor == i;
        const bool focused = state.keyboardRow == -1 && picked;
        if (focused) g.Circle(cx, 200, 28, TEXT_WHITE);
        else if (picked) g.Circle(cx, 200, 26, TEXT_MUTED);
        g.Circle(cx, 200, 22, ProfileColor(i));
    }
    char init[2];
    InitialOf(state.textBuffer, init);
    DrawProfileAvatar(g, 460, 205, 34, ProfileColor(state.newProfileColor),
                      state.textBuffer[0] ? state.textBuffer : "?", false);

    DrawKeyboard(g, state, 262);
    DrawStatusLine(g, 645);
    DrawControllerFooter(g,110,SCREEN_HEIGHT-36,NuvioTranslate("A: Type    X: Delete    Y: Space    LB/RB: Shift    Start: Create    B: Cancel"));
}

// ============ SIDEBAR ============
static void DrawSidebar(NuvioGraphics &g, const NuvioState &state) {
    // Exactly four navigation destinations, matching Nuvio's desktop sidebar.
    const bool expanded=state.sidebarFocused;
    const float width=expanded?248.0f:80.0f;
    g.Rect(0,0,width,720,Color(13,13,13));
    if(g.HasAvatar(state.profileIndex))g.Avatar(state.profileIndex,22,40,37);
    else {g.Circle(41,59,19,Color(65,65,65));g.Text(33,45,23,"N",TEXT_WHITE);}
    if(expanded)g.Text(76,44,21,state.profileName,TEXT_WHITE,165);
    const char *labels[]={NuvioTranslate("Home"),NuvioTranslate("Search"),NuvioTranslate("My Library"),NuvioTranslate("Settings")};
    const int iconIndex[]={0,2,3,4}; // Native atlas: home, search, library, settings.
    for(int i=0;i<4;++i) {
        const float y=278.0f+i*51.0f;
        const bool active=state.sidebarItem==i;
        if(active)g.RoundedRect(17,y-4,expanded?217.0f:46.0f,44,12,TEXT_WHITE);
        g.Icon(iconIndex[i],27,y+5,25,active?BG_DARK:Color(149,154,160));
        if(expanded)g.Text(78,y+7,20,labels[i],active?BG_DARK:TEXT_MUTED,155);
    }
}

// ============ USER BADGE (Top Right) ============
static void DrawUserBadge(NuvioGraphics &, const NuvioState &, bool) {}

// ============ POSTER CARD ============
static void DrawWrapped(NuvioGraphics &g,float x,float y,float size,const char *text,int columns,int lines) {
    if(!text)return;
    while(*text && lines-->0) {
        char line[180];int n=0,lastSpace=-1;
        while(text[n] && text[n]!='\n' && n<columns && n<178) {if(text[n]==' ')lastSpace=n;++n;}
        if(text[n] && text[n]!='\n' && lastSpace>0)n=lastSpace;
        std::memcpy(line,text,n);line[n]=0;g.Text(x,y,size,line,TEXT_MUTED);
        text+=n;while(*text==' '||*text=='\n')++text;y+=size*1.3f;
    }
}
static void DrawSpinner(NuvioGraphics &g,float cx,float cy,float radius) {
    const int phase=(GetTickCount()/90)%12;
    for(int i=0;i<12;++i) {
        const float angle=(float)i*6.2831853f/12;
        const int alpha=45+((i-phase+12)%12)*18;
        g.Circle(cx+std::cos(angle)*radius,cy+std::sin(angle)*radius,4,Color(255,255,255,alpha));
    }
}
static void DrawWatchCard(NuvioGraphics &g,const NuvioCatalog &catalog,int index,float x,float y,bool focused) {
    const float w=322,h=181;
    if(focused)g.RoundedRect(x-3,y-3,w+6,h+6,13,TEXT_WHITE);
    g.RoundedRect(x,y,w,h,10,Color(29,29,29));
    if(g.HasPoster(index))g.PosterRounded(index,x,y,w,h,10,BG_DARK);
    else g.Logo(x+140,y+65,42);
    for(int i=0;i<12;++i)g.Rect(x+3,y+h-72+i*5.7f,w-6,6,Color(0,0,0,20+i*17));
    g.Text(x+10,y+h-30,18,catalog.items[index].title,TEXT_WHITE,w-20);
    {
        int progress=g_watchPercent[index],remain=g_watchRemaining[index];
        if(remain>0) {
            char text[48];std::sprintf(text,NuvioTranslate("%dh %dm left"),remain/3600,(remain/60)%60);
            const float bw=g.MeasureText(15,text)+20;
            g.RoundedRect(x+w-bw-9,y+9,bw,28,5,Color(10,10,10,220));
            g.Text(x+w-bw+1,y+15,15,text,TEXT_WHITE);
        }
        g.Rect(x+10,y+h-8,w-20,3,Color(100,100,100));
        if(progress>0)g.Rect(x+10,y+h-8,(w-20)*progress/100.0f,3,TEXT_WHITE);
    }
}
static void DrawPosterCard(NuvioGraphics &g,const NuvioCatalog &catalog,int index,
                           float x,float y,bool focused,bool) {
    if(index<0||index>=catalog.count)return;
    const NuvioCatalogItem &item=catalog.items[index];
    const float w=180,h=240,r=13;
    if(focused)g.RoundedRect(x-3,y-3,w+6,h+6,r+3,TEXT_WHITE);
    if(g.HasPoster(index))g.PosterRounded(index,x,y,w,h,r,BG_DARK);
    else {
        g.RoundedRect(x,y,w,h,r,Color(28,28,28));
        g.Logo(x+71,y+89,45);
    }
    g.Text(x,y+h+8,17,item.title,TEXT_WHITE,w);
    if(!g_artThread&&!g_catalogLoading) {
        const int progress=NuvioNativeResumePercent(item.imdbId);
        if(progress>0){g.Rect(x+8,y+h-12,w-16,4,Color(65,65,65));g.Rect(x+8,y+h-12,(w-16)*progress/100.0f,4,TEXT_WHITE);}
    }
    if(item.year){char year[12];std::sprintf(year,"%d",item.year);g.Text(x,y+h+31,14,year,TEXT_DIM);}
}
static void DrawHeroBanner(NuvioGraphics &g,const NuvioCatalog &catalog,int index) {
    if(index<0||index>=catalog.count)return;
    const NuvioCatalogItem &item=catalog.items[index];
    // Large cinematic backdrop with soft left and bottom fades for readable details.
    if(g.HasBackdrop()&&g_previewIndex==index)g.Backdrop(80,0,1200,465);
    else g.Rect(80,0,1200,465,Color(17,17,17));
    for(int i=0;i<24;++i)
        g.Rect(80+i*50.0f,0,50,465,Color(13,13,13,i<18?236-i*13:0));
    for(int i=0;i<24;++i)
        g.Rect(80,225+i*10.0f,1200,10,Color(13,13,13,12+i*10));
    g.Text(112,145,48,item.title,TEXT_WHITE,1050);
    char meta[160];
    std::sprintf(meta,"%s  |  %d  %s  %s",item.type=='S'?NuvioTranslate("Series"):NuvioTranslate("Movie"),item.year,
        g_previewIndex==index?g_preview.runtime:"",g_previewIndex==index?g_preview.genres:"");
    g.Text(112,210,19,meta,TEXT_WHITE,1050);
    if(g_previewIndex==index)DrawWrapped(g,112,255,19,g_preview.description,65,3);
    g.RoundedRect(112,365,166,43,22,TEXT_WHITE);
    g.Text(131,375,19,NuvioTranslate("View details"),BG_DARK);
    // A few restrained indicators echo the original featured-content carousel.
    const int dots=FeaturedRail(catalog,0)?catalog.rails[0].count:1;
    for(int i=0;i<dots;++i) {
        const float x=1240-(dots-i)*20.0f;
        if(FeaturedRail(catalog,0)&&index==catalog.rails[0].start+i)g.RoundedRect(x-7,429,14,6,3,TEXT_WHITE);
        else g.Circle(x,432,3,Color(221,221,221));
    }
}

// ============ ROW SECTION ============
static void DrawRowSection(NuvioGraphics &g, const NuvioCatalog &catalog, const NuvioState &state,
                          int row, const char *title, int startIdx, int count, float startY) {
    if(WatchRail(catalog,row)) {
        g.Text(112,startY-31,22,NuvioTranslate("Continue Watching"),TEXT_WHITE);
        const int first=state.selectedRow==row?(state.selectedColumn/3)*3:0;
        for(int i=0;i<3&&first+i<count;++i)
            DrawWatchCard(g,catalog,startIdx+first+i,112+i*342.0f,startY,
                !state.sidebarFocused&&state.selectedRow==row&&state.selectedColumn==first+i);
        return;
    }
    const float startX = 112;
    const float cardW = 180;
    const float gap = 20;

    g.Text(startX, startY - 31, 22, title, TEXT_WHITE);

    const int first = state.selectedRow == row ? (state.selectedColumn / 5) * 5 : 0;
    for (int i = 0; i < 5 && first + i < count; i++) {
        int catalogIdx = startIdx + first + i;
        if (catalogIdx >= catalog.count) break;

        float x = startX + i * (cardW + gap);
        float y = startY;

        bool isSelected = (!state.sidebarFocused &&
                          state.selectedRow == row &&
                          state.selectedColumn == first + i);
        bool isSeries = catalog.items[catalogIdx].type == 'S';

        DrawPosterCard(g, catalog, catalogIdx, x, y, isSelected, isSeries);
    }
}

// ============ HOME SCREEN ============
static void DrawHomeScreen(NuvioGraphics &g,const NuvioState &state,const NuvioCatalog &catalog,bool online) {
    g.Rect(0,0,1280,720,BG_DARK);
    if(!catalog.railCount) {
        g.Text(112,120,30,g_catalogLoading?NuvioTranslate("Loading catalog..."):NuvioTranslate("No titles available"),TEXT_WHITE);
        DrawStatusLine(g,680);return;
    }
    const int row=state.selectedRow<catalog.railCount?state.selectedRow:0;
    const NuvioCatalogRail &rail=catalog.rails[row];
    if(FeaturedRail(catalog,row)) {
        DrawHeroBanner(g,catalog,NuvioCatalogIndexForRow(&catalog,row,state.selectedColumn));
        if(row+1<catalog.railCount) {
            const NuvioCatalogRail &next=catalog.rails[row+1];
            DrawRowSection(g,catalog,state,row+1,next.name,next.start,next.count,515);
        }
    } else {
        g.Text(112,32,30,NuvioTranslate("Home"),TEXT_WHITE);
        DrawRowSection(g,catalog,state,row,rail.name,rail.start,rail.count,115);
        if(row+1<catalog.railCount) {
            const NuvioCatalogRail &next=catalog.rails[row+1];
            DrawRowSection(g,catalog,state,row+1,next.name,next.start,next.count,WatchRail(catalog,row)?360:455);
        }
    }
    DrawStatusLine(g,680);
}
static int DiscoverItem(const NuvioState &state,const NuvioCatalog &catalog,int ordinal) {
    for(int i=0;i<catalog.count;++i) {
        if(FeaturedRail(catalog,0)&&i>=catalog.rails[0].start&&i<catalog.rails[0].start+catalog.rails[0].count)continue;
        if(state.catalogMode==NUVIO_CATALOG_TRENDING && catalog.items[i].type!='M')continue;
        if(state.catalogMode==NUVIO_CATALOG_POPULAR && catalog.items[i].type!='S')continue;
        if(ordinal--==0)return i;
    }
    return -1;
}
static int DiscoverCount(const NuvioState &state,const NuvioCatalog &catalog) {
    int n=0;while(DiscoverItem(state,catalog,n)>=0)++n;return n;
}
static void DrawDiscoverScreen(NuvioGraphics &g,const NuvioState &state,const NuvioCatalog &catalog,bool) {
    g.Rect(0,0,1280,720,BG_DARK);
    g.Text(112,24,32,NuvioTranslate("Movies and series"),TEXT_WHITE);
    const char *filters[3]={NuvioTranslate("Movies"),NuvioTranslate("Series"),NuvioTranslate("All")};
    for(int i=0;i<3;++i) {g.RoundedRect(112+i*146.0f,82,132,36,10,state.catalogMode==i?TEXT_WHITE:BG_CARD);
        g.Text(128+i*146.0f,89,17,filters[i],state.catalogMode==i?BG_DARK:TEXT_MUTED);}
    DrawControllerFooter(g,550,87,NuvioTranslate("Y: Change filter    Start: Search"));
    const int top=(state.selectedRow/2)*2;
    for(int r=0;r<2;++r)for(int c=0;c<5;++c) {
        int index=DiscoverItem(state,catalog,(top+r)*5+c);
        if(index>=0)DrawPosterCard(g,catalog,index,112+c*200.0f,160+r*275.0f,
            !state.sidebarFocused&&state.selectedRow==top+r&&state.selectedColumn==c,false);
    }
    DrawStatusLine(g,680);
}

// Keep artwork and selection in sync for both Home and Discover.
static int FocusedMovieIndex(const NuvioState &state, const NuvioCatalog &catalog) {
    if (state.sidebarFocused || (state.screen != NUVIO_SCREEN_HOME &&
        state.screen != NUVIO_SCREEN_DISCOVER)) return -1;
    if(state.screen==NUVIO_SCREEN_DISCOVER)return DiscoverItem(state,catalog,state.selectedRow*5+state.selectedColumn);
    return NuvioCatalogIndexForRow(&catalog, state.selectedRow, state.selectedColumn);
}

static void DrawPreviewText(NuvioGraphics &g, float x, float y, const char *source) {
    // Word wrapping is handled on the console, not by the bitmap font atlas.
    const char *cursor = source;
    for (int lineNo = 0; lineNo < 2 && *cursor; ++lineNo) {
        int length = (int)std::strlen(cursor);
        if (length > 52) {
            length = 52;
            while (length > 25 && cursor[length] != ' ') --length;
        }
        char line[64];
        std::memcpy(line, cursor, length);
        line[length] = '\0';
        g.Text(x, y + 23 * lineNo, 17, line, TEXT_WHITE, 425);
        cursor += length;
        while (*cursor == ' ') ++cursor;
    }
}

static void DrawFocusPreview(NuvioGraphics &g, const NuvioState &state,
                             const NuvioCatalog &catalog) {
    const int index = FocusedMovieIndex(state, catalog);
    if (index < 0 || index != g_previewIndex) return;
    const NuvioCatalogItem &item = catalog.items[index];
    const float w = 465, h = 404;
    float x = 90.0f + state.selectedColumn * 200.0f - 12;
    if (x + w > SCREEN_WIDTH - 20) x = SCREEN_WIDTH - 20 - w;
    const float y = state.screen == NUVIO_SCREEN_HOME && state.selectedRow == 0 ? 256 : 192;

    g.RoundedRect(x + 9, y + 11, w, h, 18, Color(0, 0, 0, 230));
    g.RoundedRect(x - 2, y - 2, w + 4, h + 4, 17, Color(78, 78, 86));
    g.RoundedRect(x, y, w, h, 15, Color(20, 20, 24));
    if (g.HasBackdrop()) {
        g.Backdrop(x + 3, y + 3, w - 6, 202);
        g.Rect(x + 3, y + 140, w - 6, 65, Color(0, 0, 0, 105));
    } else {
        g.RoundedRect(x + 3, y + 3, w - 6, 202, 13, Color(24, 35, 50));
        g.Text(x + 25, y + 76, 23, item.title, TEXT_WHITE, w - 50);
    }
    g.Text(x + 20, y + 214, 24, item.title, TEXT_WHITE, w - 35);

    char line[125];
    std::sprintf(line, "%s  |  %d  |  IMDb %s", item.type == 'S' ? NuvioTranslate("Series") : NuvioTranslate("Movie"),
                 item.year, g_preview.rating[0] ? g_preview.rating : "--");
    g.Text(x + 20, y + 247, 17, line, TEXT_MUTED, w - 30);
    g.Text(x + 20, y + 275, 17, g_preview.genres[0] ? g_preview.genres : NuvioTranslate("Discover this title"),
           TEXT_MUTED, w - 30);
    DrawPreviewText(g, x + 20, y + 303, g_preview.description[0]
                    ? g_preview.description : NuvioTranslate("Press A to learn more about this title."));

    g.RoundedRect(x + 20, y + h - 48, 290, 36, 12, TEXT_WHITE);
    DrawCentered(g, x + 165, y + h - 45, 18, NuvioTranslate("A  View details"), BG_DARK);
    g.Circle(x + w - 46, y + h - 30, 17, Color(55, 55, 62));
    g.Text(x + w - 53, y + h - 43, 24, "+", TEXT_WHITE);
}

// ============ SEARCH SCREEN ============
static void DrawSearchScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    DrawGradientBackground(g);
    DrawUserBadge(g, state, online);

    // Same content column as the poster rows (x 112..1092) so everything lines up.
    const float left = 112, width = 980;
    g.Text(left, 34, 36, NuvioTranslate("Search"), TEXT_WHITE);
    g.Text(left, 82, 18, NuvioTranslate("Movies and series from installed add-ons"), TEXT_MUTED);

    const bool active = state.searchActive;
    const float boxX = left, boxY = 116, boxW = width, boxH = 60;
    if (active) g.RoundedRect(boxX - 2, boxY - 2, boxW + 4, boxH + 4, 16, FOCUS_BLUE);
    else g.RoundedRect(boxX - 1, boxY - 1, boxW + 2, boxH + 2, 15, Color(70, 70, 78));
    g.RoundedRect(boxX, boxY, boxW, boxH, 14, active ? BG_HOVER : BG_CARD);
    g.Icon(2, boxX + 16, boxY + 6, 48, active ? TEXT_WHITE : TEXT_MUTED);

    // Editing uses textBuffer; searchQuery is the last submitted query.
    const char *text = active ? state.textBuffer : state.searchQuery;
    const float textX = boxX + 78, textMax = boxW - 78 - 24;
    const char *shown = text;
    while (*shown && g.MeasureText(24, shown) > textMax) ++shown;
    if (*shown) g.Text(textX, boxY + boxH / 2 - 15, 24, shown, TEXT_WHITE);
    else g.Text(textX, boxY + boxH / 2 - 15, 24, NuvioTranslate("Search movies and series..."), TEXT_DIM);
    if (active && (GetTickCount() / 500) % 2 == 0) {
        const float cx = textX + (*shown ? g.MeasureText(24, shown) : 0.0f);
        g.Rect(cx + 2, boxY + 12, 2, boxH - 24, TEXT_WHITE);
    }

    if (active) {
        const float kbW = NUVIO_KEY_COLS * 78.0f + (NUVIO_KEY_COLS - 1) * 8.0f;
        DrawKeyboard(g, state, 200, left + (width - kbW) / 2);
    } else if (g_catalogLoading) {
        g.RoundedRect(left, 215, width, 110, 16, BG_CARD);
        DrawCentered(g, left + width / 2, 252, 24, NuvioTranslate("Searching movies and series..."), TEXT_MUTED);
    } else if (g_catalog.railCount) {
        const int r = state.selectedRow < g_catalog.railCount ? state.selectedRow : 0;
        const NuvioCatalogRail &rail = g_catalog.rails[r];
        char header[160];
        std::sprintf(header, "Resultados para \"%.100s\"", state.searchQuery);
        g.Text(left, 206, 20, header, TEXT_MUTED, width);
        DrawRowSection(g, g_catalog, state, r, rail.name, rail.start, rail.count, 272);
    } else {
        g.RoundedRect(left, 215, width, 130, 16, BG_CARD);
        DrawCentered(g, left + width / 2, 246, 26, NuvioTranslate("No results"), TEXT_WHITE);
        DrawCentered(g, left + width / 2, 288, 18, NuvioTranslate("Press B to edit your search or try another term"), TEXT_MUTED);
    }
    DrawStatusLine(g, 642);
    DrawControllerFooter(g, 110, 681, active ? NuvioTranslate("A: Key   X: Delete   Y: Space   Start: Search   B: Back")
                                             : NuvioTranslate("A: Details   B: Edit search   X: Refresh"));
}
// ============ LIBRARY SCREEN ============
static void DrawLibraryScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    DrawGradientBackground(g);
    DrawUserBadge(g, state, online);

    g.Text(110, 40, 36, NuvioTranslate("My Library"), TEXT_WHITE);
    g.Text(110, 90, 18, NuvioTranslate("Existing local videos and cloud saved titles"), TEXT_MUTED);

    if (g_catalog.railCount) {
        const int r = state.selectedRow < g_catalog.railCount ? state.selectedRow : 0;
        const NuvioCatalogRail &rail = g_catalog.rails[r];
        DrawRowSection(g, g_catalog, state, r, rail.name, rail.start, rail.count, 200);
    } else g.Text(110, 180, 24, g_catalogLoading ? NuvioTranslate("Loading library...") : NuvioTranslate("No items saved to this profile"), TEXT_MUTED);
    DrawStatusLine(g, 642);
    DrawControllerFooter(g,110,681,NuvioTranslate("A: Details   X: Refresh   B: Home"));
}

// ============ SETTINGS SCREEN ============
static void DrawSettingsCategories(NuvioGraphics &g,const NuvioState &state) {
    g.Rect(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,BG_DARK);
    // The 80px global navigation rail is drawn above this view.
    g.Rect(80,0,218,720,BG_CARD);
    g.Text(96,127,23,NuvioTranslate("Settings"),TEXT_WHITE,198);
    g.Rect(80,199,218,1,Color(61,61,61));

    const char *categories[]={NuvioTranslate("You"),NuvioTranslate("Appearance"),NuvioTranslate("Media"),NuvioTranslate("Services"),NuvioTranslate("System")};
    // Person, palette, play, chain links, cog (same categories as Nuvio).
    const int categoryIcons[]={5,6,7,8,4};
    for(int c=0;c<5;++c) {
        const float y=221+c*56.0f;
        const bool selected=state.settingsCategory==c;
        const bool focused=selected&&state.settingsCategoriesFocused&&!state.sidebarFocused;
        if(selected)g.RoundedRect(94,y,192,43,8,focused?TEXT_WHITE:Color(44,44,44));
        g.RoundedRect(102,y+4,35,35,8,selected?Color(70,70,70):Color(34,34,34));
        g.Icon(categoryIcons[c],110,y+12,19,selected?TEXT_WHITE:TEXT_DIM);
        g.Text(149,y+10,20,categories[c],focused?BG_DARK:selected?TEXT_WHITE:Color(154,158,163),138);
    }
}
static void DrawSettingsScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    (void)online;
    DrawSettingsCategories(g,state);
    const char *categories[]={NuvioTranslate("You"),NuvioTranslate("Appearance"),NuvioTranslate("Media"),NuvioTranslate("Services"),NuvioTranslate("System")};
    const int cat=state.settingsCategory>=0&&state.settingsCategory<5?state.settingsCategory:0;
    const char *titles[5][3]={
        {NuvioTranslate("Account"),NuvioTranslate("Switch profile"),NuvioTranslate("Group session")},
        {NuvioTranslate("Language"),NuvioTranslate("Layout"),NULL},
        {NuvioTranslate("Add-ons"),NuvioTranslate("P2P Streaming"),NuvioTranslate("Performance & Streaming")},
        {NuvioTranslate("Integrations"),NuvioTranslate("Tracking"),NULL},
        {NuvioTranslate("Advanced"),NuvioTranslate("About"),NULL}
    };
    const char *subtitles[5][3]={
        {NuvioTranslate("Account and synchronization status"),NuvioTranslate("Switch to a different profile"),NuvioTranslate("Join friends with a session code")},
        {NuvioTranslate("Choose English or Portuguese (Brazil)"),NuvioTranslate("Home, cards, details, streams and navigation"),NULL},
        {NuvioTranslate("Manage add-ons and discovery sources"),NuvioTranslate("Enable P2P, hide statistics and clear cache"),NuvioTranslate("Profiles, buffering, cache and live benchmark")},
        {NuvioTranslate("Manage available integrations"),NuvioTranslate("Providers for library and watch progress"),NULL},
        {NuvioTranslate("Startup and profile behavior"),NuvioTranslate("App information, updates and credits"),NULL}
    };
    const int rowIcons[5][3]={{5,5,5},{6,3,0},{8,7,0},{8,5,0},{4,3,0}};
    g.Text(328,112,31,categories[cat],TEXT_WHITE);
    const int count=NuvioSettingsItemCount(cat);
    const float panelX=327,panelY=157,panelW=925,rowH=61;
    g.RoundedRect(panelX,panelY,panelW,count*rowH+16,18,BG_CARD);
    for(int r=0;r<count;++r) {
        const float y=panelY+8+r*rowH;
        const bool enabled=NuvioSettingsItemEnabled(cat,r);
        const bool focused=!state.sidebarFocused&&!state.settingsCategoriesFocused&&state.selectedRow==r;
        if(focused)g.RoundedRect(panelX+8,y,panelW-16,rowH-1,12,BG_HOVER);
        if(focused&&enabled) {
            g.RoundedRect(panelX+8,y,panelW-16,2,1,TEXT_WHITE);
            g.RoundedRect(panelX+8,y+rowH-3,panelW-16,2,1,TEXT_WHITE);
        }
        g.RoundedRect(panelX+17,y+9,37,37,9,Color(51,51,51));
        g.Icon(rowIcons[cat][r],panelX+26,y+18,19,enabled?TEXT_WHITE:Color(109,109,109));
        g.Text(panelX+68,y+8,20,titles[cat][r],enabled?TEXT_WHITE:Color(112,112,112),panelW-105);
        g.Text(panelX+68,y+34,16,subtitles[cat][r],enabled?TEXT_MUTED:Color(99,99,99),panelW-105);
        if(!enabled)g.Text(panelX+panelW-124,y+14,14,NuvioTranslate("Coming soon"),Color(105,105,105));
        if(r<count-1)g.Rect(panelX+67,y+rowH-1,panelW-84,1,Color(37,37,37));
    }
    g.Logo(740,435,26);
    g.Text(772,436,23,"NUVIO",TEXT_WHITE);
    g.Text(665,481,15,NuvioTranslate("Nuvio for Xbox 360"),TEXT_DIM);
    g.Text(655,506,14,"Xbox UI8.9 - Addon benchmark",TEXT_DIM);
    DrawStatusLine(g,645);
    DrawControllerFooter(g,328,685,NuvioTranslate("A: Open    B: Back    Y: Account"));
}

static void DrawAccountScreen(NuvioGraphics &g,const NuvioState &state) {
    DrawSettingsCategories(g,state);
    g.Text(328,112,31,NuvioTranslate("<  Account"),TEXT_WHITE);
    g.RoundedRect(327,157,925,130,18,Color(27,27,27));
    g.Text(347,171,23,NuvioTranslate("Account"),TEXT_WHITE);
    g.Text(347,216,19,NuvioTranslate("Status"),TEXT_MUTED);
    g.Text(347,248,19,NuvioTranslate("E-mail"),TEXT_MUTED);
    const char *status=g_account.state==ACCOUNT_SIGNED_IN?NuvioTranslate("Connected"):NuvioTranslate("Signed out");
    g.Text(1230-g.MeasureText(19,status),216,19,status,TEXT_WHITE);
    const char *email=g_account.email[0]?g_account.email:"-";
    g.Text(1230-g.MeasureText(19,email),248,19,email,TEXT_WHITE,860);
    g.RoundedRect(327,301,925,56,16,TEXT_WHITE);
    DrawCentered(g,789,316,21,g_logoutPending?NuvioTranslate("Signing out..."):
        g_account.state==ACCOUNT_SIGNED_IN?NuvioTranslate("Sign out"):NuvioTranslate("Sign in with QR code"),BG_DARK);
    if(g_logoutPending)g.Text(347,388,18,NuvioTranslate("Wait for the current request to finish."),TEXT_MUTED);
    DrawStatusLine(g,645);
    DrawControllerFooter(g,328,685,g_logoutPending?NuvioTranslate("Please wait..."):NuvioTranslate("A: Select    B: Back"));
}

// ============ STREAMING P2P SETTINGS ============
static void DrawP2PSettingsScreen(NuvioGraphics &g,const NuvioState &state,bool online) {
    DrawGradientBackground(g);
    DrawUserBadge(g,state,online);
    g.Text(110,42,38,NuvioTranslate("P2P Streaming"),TEXT_WHITE);
    g.Text(110,98,18,NuvioTranslate("Torrent settings are saved on this Xbox 360"),TEXT_MUTED);
    const float x=110,w=1060;
    const char *titles[]={NuvioTranslate("P2P Streaming"),NuvioTranslate("Hide torrent statistics"),NuvioTranslate("Clear torrent cache")};
    const char *subtitles[]={
        NuvioTranslate("Allow peer-to-peer streams (torrent), without a PC"),
        NuvioTranslate("Hide technical details while loading"),
        NuvioTranslate("Delete saved metadata (max. 1 MiB); video buffer is temporary")
    };
    for(int i=0;i<3;++i) {
        float y=168+i*136;
        bool active=state.selectedRow==i;
        if(active)g.RoundedRect(x-3,y-3,w+6,119,16,FOCUS_BLUE);
        g.RoundedRect(x,y,w,113,13,active?BG_HOVER:BG_CARD);
        g.Text(x+28,y+22,26,titles[i],TEXT_WHITE);
        g.Text(x+28,y+64,17,subtitles[i],TEXT_MUTED,w-220);
        if(i<2) {
            bool enabled=i==0?g_p2pEnabled:g_hideTorrentStats;
            g.RoundedRect(x+w-132,y+35,92,48,24,enabled?ACCENT_GREEN:BG_SIDEBAR);
            g.RoundedRect(x+w-127+(enabled?44:0),y+41,36,36,18,TEXT_WHITE);
        } else g.Text(x+w-88,y+37,26,"A",TEXT_WHITE);
    }
    DrawStatusLine(g,638);
    DrawControllerFooter(g,110,681,NuvioTranslate("Up/Down: Choose    A: Toggle/Clear    B: Back"));
}

#include "NuvioPerformanceUI.inc"

// ============ PLUGINS SCREEN ============
static void DrawAddonsScreen(NuvioGraphics &g, const NuvioState &state, bool online) {
    DrawGradientBackground(g);
    DrawUserBadge(g, state, online);

    g.Text(110, 36, 36, NuvioTranslate("Add-ons"), TEXT_WHITE);
    g.Text(110, 84, 18, NuvioTranslate("Nuvio cloud addons. A: enable/disable. Y: synchronize."), TEXT_MUTED);

    const int total = g_addons.count + 1; // last row = install new plugin
    const int visible = 6;
    int top = 0;
    if (state.selectedRow >= visible) top = state.selectedRow - visible + 1;

    const float rowH = 74;
    for (int n = 0; n < visible; ++n) {
        const int i = top + n;
        if (i >= total) break;
        const float y = 130 + n * (rowH + 8);
        const bool focused = state.selectedRow == i;
        if (focused) g.RoundedRect(104, y - 3, SCREEN_WIDTH - 208, rowH + 6, 14, FOCUS_BLUE);
        g.RoundedRect(108, y, SCREEN_WIDTH - 216, rowH, 12, focused ? BG_HOVER : BG_CARD);

        if (i == g_addons.count) {
            g.Text(140, y + 20, 26, NuvioTranslate("+  Install plugin from URL"), focused ? TEXT_WHITE : TEXT_MUTED);
            continue;
        }
        const NuvioAddon &a = g_addons.items[i];
        const bool on = a.enabled != 0;
        g.RoundedRect(130, y + 20, 70, 34, 17, on ? Color(0, 140, 60) : Color(70, 70, 80));
        g.Circle(on ? 183.0f : 147.0f, y + 37, 12, TEXT_WHITE);
        g.Text(224, y + 8, 24, a.name, TEXT_WHITE, 380);
        g.Text(224, y + 40, 15, a.desc, TEXT_MUTED, 520);
        g.Text(760, y + 8, 18, on ? "ON" : "OFF", on ? ACCENT_GREEN : TEXT_DIM);
        char shortUrl[56];
        std::strncpy(shortUrl, a.url, 52);
        shortUrl[52] = '\0';
        if (std::strlen(a.url) > 52) std::strcpy(shortUrl + 49, "...");
        g.Text(760, y + 40, 14, NuvioTranslate("Configured via Nuvio cloud"), TEXT_DIM, SCREEN_WIDTH - 790);
    }

    if (total > visible) {
        char pos[24];
        std::sprintf(pos, "%d / %d", state.selectedRow + 1, total);
        g.Text(SCREEN_WIDTH - 200, 90, 16, pos, TEXT_DIM);
    }

    if (!g_addons.fromCloud)
        g.Text(110, 612, 18, NuvioTranslate("Not synchronized. Y: retry cloud sync."), Color(200, 180, 0));
    DrawStatusLine(g, 640);
    DrawControllerFooter(g,110,SCREEN_HEIGHT-36,NuvioTranslate("Up/Down: Choose    A: On/Off or Install    X: Remove    B: Back"));
}

// ============ INSTALL PLUGIN (URL) ============
static void DrawAddAddonScreen(NuvioGraphics &g, const NuvioState &state) {
    DrawGradientBackground(g);
    DrawCentered(g, SCREEN_WIDTH / 2, 24, 38, NuvioTranslate("Install Plugin"), TEXT_WHITE);
    DrawCentered(g, SCREEN_WIDTH / 2, 72, 18, "Type the add-on manifest URL (use the https:// and /manifest.json keys)", TEXT_MUTED);

    DrawTextBox(g, 110, 108, SCREEN_WIDTH - 220, 56, state.textBuffer, "https://...");
    DrawKeyboard(g, state, 200);
    DrawStatusLine(g, 612);
    DrawControllerFooter(g,110,SCREEN_HEIGHT-36,NuvioTranslate("A: Type    X: Delete    Y: Space    LB/RB: Shift    Start: Install    B: Cancel"));
}

// ============ DETAILS SCREEN ============
static void DrawDetailsScreen(NuvioGraphics &g,const NuvioCatalog &catalog,int index) {
    g.Rect(0,0,1280,720,BG_DARK);
    if(index<0||index>=catalog.count)return;
    const NuvioCatalogItem &item=catalog.items[index];
    if(g.HasBackdrop()&&g_previewIndex==index)g.Backdrop(0,0,1280,720);
    for(int i=0;i<16;++i)g.Rect(i*80.0f,0,80,720,Color(13,13,13,225-i*9));
    g.Rect(0,590,1280,130,Color(13,13,13,190));
    DrawPadHint(g,30,24,'B',NuvioTranslate(" Back"));
    g.Text(30,180,42,item.title,TEXT_WHITE,1100);
    char meta[130];std::sprintf(meta,"%d  %s  IMDb %s",item.year,g_previewIndex==index?g_preview.runtime:"",
        g_previewIndex==index&&g_preview.rating[0]?g_preview.rating:"--");
    g.Text(30,252,18,meta,TEXT_WHITE);
    g.Text(30,286,17,g_previewIndex==index?g_preview.genres:"",TEXT_MUTED,950);
    if(g_previewIndex==index)DrawWrapped(g,30,326,19,g_preview.description,84,4);
    else g.Text(30,326,18,NuvioTranslate("Loading information..."),TEXT_DIM);
    g.RoundedRect(30,530,405,58,18,TEXT_WHITE);
    g.Circle(62,559,15,PadColor('A'));
    g.CenteredGlyph(62,559,19,'A',TEXT_WHITE);
    const bool hasResume=!g_catalogLoading&&!g_artThread&&NuvioNativeResumePosition(item.imdbId)>0;
    g.Text(90,546,21,hasResume?NuvioTranslate("Resume watching"):item.type=='S'?NuvioTranslate("Choose episode"):NuvioTranslate("Choose a source"),BG_DARK,332);
    g.RoundedRect(453,530,335,58,18,Color(38,38,38));
    g.Circle(485,559,15,PadColor('X'));
    g.CenteredGlyph(485,559,19,'X',TEXT_WHITE);
    g.Text(511,549,17,NuvioTranslate("Save to library"),TEXT_WHITE,266);
    DrawStatusLine(g,680);
    if(hasResume)DrawPadHint(g,30,622,'Y',NuvioTranslate("Start over"));
}

// Addon stream discovery and series episode selection.
static char g_sourceRows[240][160];
static char g_sourceError[256]="";
static int g_sourceCount = 0, g_sourceCursor = 0, g_sourceEpisode = -1;
static int g_season=-1,g_seasons[128],g_seasonCount=0;
static bool g_episodePicker = false;
static char g_sourceId[128];
static char g_sourceProviders[64][64];
static int g_sourceGroup[240],g_sourceGroupCount=0;
static std::string g_episodeTitle;
static void MoveProvider(int direction) {
    if(!g_sourceCount)return;
    int group=g_sourceGroup[g_sourceCursor]+direction;
    if(group<0||group>=g_sourceGroupCount)return;
    for(int i=0;i<g_sourceCount;++i)if(g_sourceGroup[i]==group){g_sourceCursor=i;return;}
}
static bool ReadSourceRows(const char *path,bool episodes) {
    g_sourceError[0]=0;
    g_sourceCount=g_sourceCursor=0;g_episodePicker=episodes;
    return BeginRenderRequest(episodes?6:5,0,path,60000);
}
static bool LoadSourceRows(bool episodes,bool force=false) {
    char encoded[400], path[512];
    NuvioUrlEncode(encoded,sizeof(encoded),g_sourceId);
    if (episodes) std::sprintf(path,"/videos?id=%s&season=%d%s",encoded,g_season,force?"&refresh=1":"");
    else std::sprintf(path,"/sources?id=%s&episode=%d",encoded,g_sourceEpisode);
    return ReadSourceRows(path,episodes);
}
// Source rows come from the native addon backend: "[BR] ! title | ...".
static StreamCompat SourceCompatibility(const char *row) {
    if(!row)return ClassifyStream("");
    const char *label=row;
    if(label[0]=='['&&label[3]==']'&&label[4]==' ')label+=5;
    const bool flagged=label[0]=='!'&&label[1]==' ';
    if(flagged)label+=2;
    StreamCompat result=ClassifyStream(label);
    if(!NUVIO_ALLOW_ALL_STREAMS&&flagged&&result.support!=STREAM_UNSUPPORTED) {
        result.support=STREAM_UNSUPPORTED;
        result.reason=NuvioTranslate("Conversion required");
    }
    return result;
}
// ---- Sources up to 720p; existing local media is read-only ----
static int g_sourceMap[240];           // visible row -> backend source index
static unsigned char g_sourceTransport[240];  // 0 unchecked, 1 HTTP, 2 existing local file, 3 P2P, 4 unavailable
static unsigned char g_sourceFailed[240];
static StreamTier SourceTier(const char *row) {
    if(!row)return TIER_PLAY;
    const char *label=row;
    if(label[0]=='['&&label[3]==']'&&label[4]==' ')label+=5;
    if(label[0]=='!'&&label[1]==' ')label+=2;
    return ClassifyTier(label);
}
static const char *kDownloadDir="game:\\Downloads";
// File key = info hash (+ "_<index>" when the magnet selects a file).
static bool MagnetKey(const std::string &magnet,std::string &key) {
    key.clear();
    size_t p=magnet.find("btih:");
    if(p==std::string::npos)return false;
    p+=5;
    while(p<magnet.size()&&std::isalnum((unsigned char)magnet[p])&&key.size()<64)
        key+=(char)std::tolower((unsigned char)magnet[p++]);
    if(key.size()!=32&&key.size()!=40)return false;
    size_t so=magnet.find("&so=");
    if(so!=std::string::npos) {
        std::string idx;
        for(so+=4;so<magnet.size()&&std::isdigit((unsigned char)magnet[so])&&idx.size()<5;++so)idx+=magnet[so];
        if(idx.empty()||(so<magnet.size()&&magnet[so]!='&'))return false;
        key+="_"+idx;
    }
    return true;
}
static bool DownloadMediaName(const std::string &name) {
    size_t dot=name.rfind('.');
    if(dot==std::string::npos)return false;
    std::string e=name.substr(dot);
    for(size_t i=0;i<e.size();++i)e[i]=(char)std::tolower((unsigned char)e[i]);
    return e==".mp4"||e==".mkv"||e==".avi"||e==".mov"||e==".m4v"||e==".ts"||e==".wmv"||e==".webm"||e==".mpg"||e==".mpeg";
}
static std::string DownloadFolder(const std::string &key) {
    // FATX components are limited to 42 characters. Keep the full hash/index.
    return std::string(kDownloadDir)+"\\"+key.substr(0,8)+"\\"+key.substr(8);
}
static bool FindDownloaded(const std::string &key,std::string &path) {
    if(key.size()>=32&&key.size()<=48) {
        WIN32_FIND_DATAA d;
        const std::string folder=DownloadFolder(key);
        HANDLE h=FindFirstFileA((folder+"\\media.*").c_str(),&d);
        if(h!=INVALID_HANDLE_VALUE) {
            bool found=false;
            do {if(!(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&DownloadMediaName(d.cFileName)) {
                path=folder+"\\"+d.cFileName;found=true;break;
            }} while(FindNextFileA(h,&d));
            FindClose(h);if(found)return true;
        }
    }
    const std::string dir(kDownloadDir);
    WIN32_FIND_DATAA fd;
    HANDLE h=FindFirstFileA((dir+"\\"+key+".*").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return false;
    bool found=false;
    do {
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
        const std::string name(fd.cFileName);
        if(!DownloadMediaName(name))continue;
        path=dir+"\\"+name;found=true;break;
    } while(FindNextFileA(h,&fd));
    FindClose(h);
    return found;
}
struct LocalDownload {std::string path,title;};
static std::vector<LocalDownload> g_localDownloads;
static void ScanDownloads(const std::string &dir,int depth) {
    WIN32_FIND_DATAA fd;
    HANDLE h=FindFirstFileA((dir+"\\*").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return;
    do {
        std::string name=fd.cFileName;
        if(name=="."||name=="..")continue;
        const std::string path=dir+"\\"+name;
        if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) {
            if(depth<2)ScanDownloads(path,depth+1);
        } else if(DownloadMediaName(name)&&g_localDownloads.size()<240) {
            LocalDownload item;item.path=path;item.title=name;
            HANDLE t=CreateFileA((dir+"\\title.txt").c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
            if(t!=INVALID_HANDLE_VALUE){char buf[96];DWORD n=0;if(ReadFile(t,buf,95,&n,NULL)&&n){buf[n]=0;item.title=buf;}CloseHandle(t);}
            g_localDownloads.push_back(item);
        }
    } while(g_localDownloads.size()<240&&FindNextFileA(h,&fd));
    FindClose(h);
}
static std::string LocalDownloadRows() {
    g_localDownloads.clear();ScanDownloads(kDownloadDir,0);
    std::string out="#catalog\n";
    for(size_t i=0;i<g_localDownloads.size();++i) {
        if(i%20==0)out+="#row\tLocal videos - This Xbox\n";
        char prefix[64];std::sprintf(prefix,"local:%u\tmovie\t0\t",(unsigned)i);
        std::string name=g_localDownloads[i].title;
        for(size_t j=0;j<name.size();++j)if((unsigned char)name[j]<32)name[j]=' ';
        out+=prefix+name.substr(0,71)+"\n";
    }
    return out;
}
static int SourceTransport(int row) {
    if(row<0||row>=240)return 1;
    if(g_sourceTransport[row])return g_sourceTransport[row];
    unsigned char flag=1;
    NuvioPlaybackSource s;
    if(!NuvioNativePlaybackSource(g_sourceMap[row],&s))flag=4;
    else if(s.url.find("magnet:?")==0) {
        std::string key,path;
        if(MagnetKey(s.url,key))flag=FindDownloaded(key,path)?2:3;else flag=4;
    }
    g_sourceTransport[row]=flag;
    return flag;
}
static void ResetSourceTransports() {std::memset(g_sourceTransport,0,sizeof(g_sourceTransport));}
static void RemoveUnavailableRow(int row) {
    if(row<0||row>=g_sourceCount)return;
    const int oldGroup=g_sourceGroup[row];
    for(int i=row;i+1<g_sourceCount;++i){
        CopyField(g_sourceRows[i],160,g_sourceRows[i+1]);g_sourceMap[i]=g_sourceMap[i+1];
        g_sourceGroup[i]=g_sourceGroup[i+1];g_sourceTransport[i]=g_sourceTransport[i+1];g_sourceFailed[i]=g_sourceFailed[i+1];
    }
    --g_sourceCount;bool remains=false;
    for(int i=0;i<g_sourceCount;++i)if(g_sourceGroup[i]==oldGroup)remains=true;
    if(!remains){
        for(int i=oldGroup;i+1<g_sourceGroupCount;++i)CopyField(g_sourceProviders[i],64,g_sourceProviders[i+1]);
        --g_sourceGroupCount;
        for(int i=0;i<g_sourceCount;++i)if(g_sourceGroup[i]>oldGroup)--g_sourceGroup[i];
    }
    if(g_sourceCursor>=g_sourceCount)g_sourceCursor=g_sourceCount?g_sourceCount-1:0;
}

static bool PlaybackFormatError(const std::string &reason) {
    if(reason.find("dados insuficientes")!=std::string::npos||reason.find("Insufficient data")!=std::string::npos)return false;
    return reason.find("Codec")!=std::string::npos||reason.find("codec")!=std::string::npos||
        reason.find("Container")!=std::string::npos||reason.find("container")!=std::string::npos||
        reason.find("Resolucao")!=std::string::npos||reason.find("Resolution")!=std::string::npos||reason.find("Tamanho de parte do torrent nao suportado")!=std::string::npos;
}
static void MarkSourceUnsupported() {
    if(g_sourceCursor<0||g_sourceCursor>=g_sourceCount)return;
    char *row=g_sourceRows[g_sourceCursor];
    const bool country=row[0]=='['&&row[3]==']'&&row[4]==' ';
    const char *title=row+(country?5:0);
    if(title[0]=='!'&&title[1]==' ')return;
    char marked[160];
    // Preserve the language prefix and terminate even when the display title is full.
    if(country)std::sprintf(marked,"%.5s! %.152s",row,title);
    else std::sprintf(marked,"! %.157s",title);
    CopyField(row,sizeof(g_sourceRows[0]),marked);
}
static void DrawPlaybackError(NuvioGraphics &g,const char *reason,bool format) {
    const std::string localized=NuvioLocalizeMessage(reason?reason:"");reason=localized.c_str();
    g.Rect(0,0,SCREEN_WIDTH,SCREEN_HEIGHT,BG_DARK);
    g.RoundedRect(186,146,908,424,22,Color(27,27,27));
    g.Circle(263,223,30,Color(157,57,61));
    g.Text(254,202,36,"!",TEXT_WHITE);
    g.Text(313,190,30,format?NuvioTranslate("Unsupported format on Xbox 360"):
        NuvioTranslate("Could not play this source"),TEXT_WHITE,742);
    g.Text(240,276,21,format?
        NuvioTranslate("Choose another 720p source with a compatible codec."):
        NuvioTranslate("This source did not open. Try another or refresh your add-ons."),TEXT_MUTED,795);
    DrawWrapped(g,240,335,18,reason,74,3);
    g.RoundedRect(238,476,254,50,25,TEXT_WHITE);
    g.Text(266,488,19,NuvioTranslate("Back to sources"),BG_DARK);
    DrawControllerFooter(g,238,538,NuvioTranslate("A: Back    B: Back"));
}
static void DrawSourcesScreen(NuvioGraphics &g) {
    if(g_sourceError[0]) {DrawPlaybackError(g,g_sourceError,true);return;}
    g.Rect(0,0,1280,720,Color(13,13,13));
    g.Text(70,35,34,g_episodePicker?NuvioTranslate("Select episode"):NuvioTranslate("Choose a source"),TEXT_WHITE);
    char count[180];
    if(g_episodePicker)std::sprintf(count,NuvioTranslate("Season %d  -  %d episodes  -  LB / RB: Change season"),g_season,g_sourceCount);
    else std::sprintf(count,NuvioTranslate("%d available sources"),g_sourceCount);
    g.Text(72,78,18,count,TEXT_MUTED);
    int top=g_sourceCursor>=5?g_sourceCursor-4:0,end=g_sourceCount;
    if(!g_episodePicker&&g_sourceCount) {
        const int group=g_sourceGroup[g_sourceCursor];int first=g_sourceCursor;end=g_sourceCursor+1;
        while(first>0&&g_sourceGroup[first-1]==group)--first;
        while(end<g_sourceCount&&g_sourceGroup[end]==group)++end;
        if(top<first)top=first;
        std::sprintf(count,"%s  |  %d/%d  |  %d sources  |  LB / RB",g_sourceProviders[group],group+1,g_sourceGroupCount,end-first);
        g.Rect(70,76,1140,28,BG_DARK);g.Text(72,78,18,count,TEXT_WHITE,1140);
    }
    if(!g_sourceCount) {
        g.RoundedRect(70,135,1140,150,18,Color(34,34,34));
        DrawCentered(g,640,175,24,g_artThread?NuvioTranslate("Loading sources..."):NuvioTranslate("No sources available"),TEXT_WHITE);
        DrawCentered(g,640,221,18,g_artThread?NuvioTranslate("Checking your enabled add-ons"):NuvioTranslate("Check your add-ons or press X to refresh"),TEXT_MUTED);
    }
    for(int n=0;n<5&&top+n<end;++n) {
        int i=top+n;float y=114+n*87.0f;
        bool focus=i==g_sourceCursor;
        if(focus)g.RoundedRect(68,y-2,1144,83,14,TEXT_WHITE);
        g.RoundedRect(70,y,1140,79,12,focus?Color(48,48,48):Color(34,34,34));
        const char *label=g_sourceRows[i];char country[3]="--";
        if(label[0]=='['&&label[3]==']'&&label[4]==' ') {country[0]=label[1];country[1]=label[2];label+=5;}
        if(label[0]=='!'&&label[1]==' ')label+=2;
        char clean[160];CopyField(clean,sizeof(clean),label);
        char *annotation=std::strstr(clean," [Conversao:");if(annotation)*annotation=0;
        char *kind=std::strstr(clean," [Torrent]");if(!kind)kind=std::strstr(clean," [Video]");if(kind)*kind=0;
        char *desc=std::strstr(clean," | ");if(desc){*desc=0;desc+=3;}
        if(g_episodePicker){g.Text(93,y+20,22,label,TEXT_WHITE,1070);continue;}
        DrawLanguageFlag(g,91,y+15,country);
        const StreamTier tier=SourceTier(g_sourceRows[i]);
        const bool failed=g_sourceFailed[i]!=0;
        const int dl=g_sourceTransport[i];
        const bool local=dl==2;
        const bool play=tier==TIER_PLAY&&g_sourceFailed[i]!=2&&(local||dl==1||(dl==3&&g_p2pEnabled));
        g.Text(155,y+9,21,clean,TEXT_WHITE,660);
        g.Text(155,y+43,16,desc?desc:"",TEXT_MUTED,660);
        if(failed)g.Text(810,y+9,14,g_sourceFailed[i]==2?NuvioTranslate("INCOMPATIBLE"):NuvioTranslate("FAILED BEFORE"),Color(236,160,118),165);
        const char *primary=play?(local?NuvioTranslate("A  PLAY LOCAL"):NuvioTranslate("A  WATCH")):NuvioTranslate("UNAVAILABLE");
        g.RoundedRect(975,y+15,216,48,12,play&&focus?TEXT_WHITE:Color(57,57,57));
        DrawCentered(g,1083,y+28,18,primary,play&&focus?BG_DARK:play?TEXT_WHITE:TEXT_MUTED);
    }
    g.Text(70,562,17,g_episodePicker?NuvioTranslate("Select an episode to view sources"):NuvioTranslate("Compatible candidates up to 720p - Availability checked at playback"),TEXT_MUTED,1140);
    DrawStatusLine(g,640);
    DrawControllerFooter(g,70,681,g_episodePicker?NuvioTranslate("A: Select    X: Refresh    B: Back"):NuvioTranslate("A: Watch    LB/RB: Add-on    X: Refresh    B: Back"));
}

// Vertical fade built from thin strips (the 2D renderer has no gradient primitive).
// fromAlpha is the alpha at the top edge, toAlpha at the bottom edge.
static void DrawFade(NuvioGraphics &g,float y,float h,int fromAlpha,int toAlpha) {
    const int steps=16;
    const float strip=h/steps;
    for(int i=0;i<steps;++i) {
        const int a=fromAlpha+(toAlpha-fromAlpha)*i/(steps-1);
        g.Rect(0,y+i*strip,1280,strip+1.0f,Color(0,0,0,a));
    }
}
static void FormatClock(char *out,size_t size,int total) {
    if(total<0)total=0;
    if(total>=3600)_snprintf(out,size,"%d:%02d:%02d",total/3600,(total/60)%60,total%60);
    else _snprintf(out,size,"%d:%02d",total/60,total%60);
    out[size-1]=0;
}

// ============ MAIN DRAW FUNCTION ============
static IDirect3DDevice9 *g_videoDevice=NULL;
static void DrawScreen(NuvioGraphics &g, const NuvioState &state,
                       const NuvioCatalog &catalog, bool online) {
    g.Begin();

    if(state.screen==NUVIO_SCREEN_PLAYER&&g_player) {
        g_player->Update();UpdatePerformanceReport();
        // A decoder/demuxer failure gets a visible error view, not a black frame.
        if(g_player->Failed()) {
            const std::string &reason=g_player->Error();
            DrawPlaybackError(g,reason.c_str(),PlaybackFormatError(reason));
            g.End();
            return;
        }
        g_videoDevice->SetRenderState(D3DRS_VIEWPORTENABLE,TRUE);
        D3DRECT screen={0,0,1280,720};g_player->RenderFrame(screen);
        g.ResumeUI();
        const bool loading=g_player->IsBuffering();
        if(loading)g_playerReadyAt=0;
        else if(!g_player->Failed()&&!g_playerReadyAt)g_playerReadyAt=GetTickCount();
        // Keep the completed 100% briefly visible after the first frame.
        if((loading||(g_playerReadyAt&&GetTickCount()-g_playerReadyAt<700))&&!g_player->Failed()) {
            std::wstring wide=g_player->StatusText();std::string status(wide.begin(),wide.end());
            status=NuvioLocalizeMessage(status);
            if(g_playingTorrent&&g_hideTorrentStats)status=NuvioTranslate("Loading P2P video...");
            const int percent=g_player->StartupPercent();
            g.RoundedRect(242,258,796,168,19,Color(12,12,12,230));
            g.Text(282,284,28,NuvioTranslate("Preparing video"),TEXT_WHITE);
            char amount[40];if(percent>=0){std::sprintf(amount,"%d%%",percent);g.Text(940,286,24,amount,TEXT_WHITE);}
            else DrawSpinner(g,970,302,14);
            // Desktop player: white fill over a 30% white track while buffering.
            g.RoundedRect(282,344,718,14,7,Color(255,255,255,77));
            if(percent>0)g.RoundedRect(282,344,718.0f*percent/100.0f,14,7,TEXT_WHITE);
            g.Text(282,374,18,status.c_str(),TEXT_MUTED,716);
            if(percent>=0&&percent<100) {
                char buffered[90];std::sprintf(buffered,NuvioTranslate("Buffered %.1f / %.1f seconds"),g_player->BufferedSeconds(),g_player->BufferTargetSeconds());
                g.Text(282,402,14,buffered,TEXT_DIM);
            } else g.Text(282,402,14,NuvioTranslate("Buffer target, not full video download."),TEXT_DIM);
        }
        if(g_player->Failed())g.Text(40,90,18,g_player->Error().c_str(),TEXT_WHITE,1140);
        if(loading||GetTickCount()-g_playerInputAt<4000||g_player->IsPaused()||g_player->Failed()) {
            // Same layout as the desktop player: top gradient with the title,
            // bottom gradient with a white timeline over a translucent track.
            DrawFade(g,0,150,170,0);
            DrawFade(g,540,180,0,200);
            if(!g_playerTitle.empty())g.Text(40,36,28,g_playerTitle.c_str(),TEXT_WHITE,1040);
            FFPlayer::Stats stats;g_player->GetStats(stats);
            if(stats.width>0&&stats.height>0) {
                char resolution[40];std::sprintf(resolution,"%dx%d",stats.width,stats.height);
                g.Text(1240-g.MeasureText(20,resolution),44,20,resolution,TEXT_WHITE);
            }
            const double position=g_player->Position(),duration=g_player->Duration();
            char now[24],total[24];
            FormatClock(now,sizeof(now),(int)position);
            FormatClock(total,sizeof(total),(int)duration);
            g.Text(40,632,18,now,TEXT_WHITE,120);
            g.Text(1240-g.MeasureText(18,total),632,18,total,Color(255,255,255,184));
            const float trackX=110,trackW=1060;
            g.RoundedRect(trackX,640,trackW,6,3,Color(255,255,255,77));
            if(duration>0) {
                float ratio=(float)(position/duration);
                if(ratio<0)ratio=0;
                if(ratio>1)ratio=1;
                if(ratio>0)g.RoundedRect(trackX,640,trackW*ratio,6,3,TEXT_WHITE);
                g.Circle(trackX+trackW*ratio,643,8,TEXT_WHITE);
            }
            DrawControllerFooter(g,40,678,g_player->IsPaused()?NuvioTranslate("A: Resume    B: Back"):NuvioTranslate("A: Pause    B: Back"));
            g.Text(1000,682,16,NuvioTranslate("Left/Right: 10s"),Color(255,255,255,153));
        }
        DrawBenchmarkOverlay(g);
        g.End();return;
    }
    switch (state.screen) {
        case NUVIO_SCREEN_RESTORE:
            g.Rect(0,0,1280,720,Color(13,13,13));
            DrawCentered(g,640,220,60,"NUVIO",TEXT_WHITE);
            g.RoundedRect(390,330,500,112,18,Color(34,34,34));
            DrawCentered(g,640,348,25,g_account.error[0]?NuvioTranslate("Restoring session failed"):NuvioTranslate("Restoring your session..."),TEXT_WHITE);
            DrawCentered(g,640,390,18,g_account.error[0]?NuvioTranslate("A: Retry connection"):NuvioTranslate("Checking your saved account"),TEXT_MUTED);
            if(g_account.error[0])DrawWrapped(g,360,470,18,g_account.error,70,3);
            break;
        case NUVIO_SCREEN_LOGIN:          DrawLoginScreen(g, state, online); break;
        case NUVIO_SCREEN_PROFILE:        DrawProfileScreen(g, state, online); break;
        case NUVIO_SCREEN_CREATE_PROFILE: DrawCreateProfileScreen(g, state); break;
        case NUVIO_SCREEN_QR_LOGIN:       DrawQrLoginScreen(g, state); break;
        case NUVIO_SCREEN_HOME:           DrawHomeScreen(g, state, catalog, online); break;
        case NUVIO_SCREEN_DISCOVER:       DrawDiscoverScreen(g, state, catalog, online); break;
        case NUVIO_SCREEN_SEARCH:
        case NUVIO_SCREEN_SEARCH_RESULTS: DrawSearchScreen(g, state, online); break;
        case NUVIO_SCREEN_LIBRARY:        DrawLibraryScreen(g, state, online); break;
        case NUVIO_SCREEN_SETTINGS:       DrawSettingsScreen(g, state, online); break;
        case NUVIO_SCREEN_LANGUAGE:
            g.Rect(0,0,1280,720,BG_DARK);
            g.Text(120,100,34,NuvioTranslate("App language"),TEXT_WHITE);
            for(int i=0;i<2;++i) {
                const bool focused=state.selectedRow==i;const float y=220+i*90.0f;
                g.RoundedRect(120,y,1040,70,14,focused?TEXT_WHITE:BG_CARD);
                g.Text(150,y+22,24,i==0?NuvioTranslate("English"):NuvioTranslate("Portugues (Brasil)"),focused?BG_DARK:TEXT_WHITE);
                if(NuvioLanguage()==i)g.Text(1000,y+24,18,NuvioTranslate("Selected"),focused?BG_DARK:TEXT_MUTED);
            }
            DrawControllerFooter(g,120,640,NuvioTranslate("A: Apply    B: Back"));DrawStatusLine(g,680);
            break;
        case NUVIO_SCREEN_ACCOUNT:        DrawAccountScreen(g,state); break;
        case NUVIO_SCREEN_P2P_SETTINGS:   DrawP2PSettingsScreen(g, state, online); break;
        case NUVIO_SCREEN_PERFORMANCE: DrawPerformanceScreen(g,state);break;
        case NUVIO_SCREEN_SOURCES:        DrawSourcesScreen(g); break;
        case NUVIO_SCREEN_ADDONS:         DrawAddonsScreen(g, state, online); break;
        case NUVIO_SCREEN_ADD_ADDON:      DrawAddAddonScreen(g, state); break;
        case NUVIO_SCREEN_DETAILS:        DrawDetailsScreen(g, catalog, state.selectedCatalogIndex); break;
    }

    if(state.screen==NUVIO_SCREEN_HOME||state.screen==NUVIO_SCREEN_DISCOVER||
       state.screen==NUVIO_SCREEN_SEARCH||state.screen==NUVIO_SCREEN_SEARCH_RESULTS||
       state.screen==NUVIO_SCREEN_LIBRARY||state.screen==NUVIO_SCREEN_SETTINGS||
       state.screen==NUVIO_SCREEN_ACCOUNT)DrawSidebar(g,state);
    if(state.screen==NUVIO_SCREEN_HOME&&g_catalogLoading) {
        g.Rect(0,0,1280,720,Color(0,0,0,175));g.Logo(625,325,30);DrawSpinner(g,640,340,33);
        DrawCentered(g,640,385,22,NuvioTranslate("Loading catalog..."),TEXT_WHITE);
    }
    g.End();
}

// ============ BRIDGE CONNECTION ============
static int g_nextPoster=0;
static int g_artKind=0,g_artIndex=-1,g_artLimit=0;
static char g_artPath[1024];
static NuvioHttpData g_artReply={NULL,0,0};
static bool g_artOk=false,g_mutationOk=false;
static DWORD g_artRetryAt[5][NUVIO_MAX_CATALOG_ITEMS]={0};
static DWORD WINAPI RenderRequestWorker(void*) {
    g_artOk=NuvioHttpGet("native",0,g_artPath,g_artLimit,&g_artReply);
    if(g_artKind==8) {
        g_mutationOk=g_artOk;
        NuvioHttpFree(&g_artReply);
        if(g_artOk)g_artOk=NuvioHttpGet("native",0,"/addons",180000,&g_artReply);
    }
    return 0;
}
static bool BeginRenderRequest(int kind,int index,const char *path,int limit) {
    if(g_artThread||g_catalogLoading)return false;
    g_artKind=kind;g_artIndex=index;g_artLimit=limit;g_artOk=false;
    CopyField(g_artPath,sizeof(g_artPath),path);
    g_artThread=CreateThread(NULL,128*1024,RenderRequestWorker,NULL,0,NULL);
    return g_artThread!=NULL;
}
static void FinishArtwork(NuvioGraphics &gui,const NuvioState &app) {
    if(!g_artThread||WaitForSingleObject(g_artThread,0)!=WAIT_OBJECT_0)return;
    CloseHandle(g_artThread);g_artThread=NULL;
    if(!g_artOk&&g_artKind>0&&g_artKind<5&&g_artIndex>=0&&g_artIndex<NUVIO_MAX_CATALOG_ITEMS) {
        g_artRetryAt[g_artKind][g_artIndex]=GetTickCount()+30000;
    }
    if(g_artOk&&g_artKind==2&&g_artIndex==g_previewFocusIndex) {
        char *cursor=(char*)g_artReply.bytes;
        char *fields[]={g_preview.genres,g_preview.runtime,g_preview.rating,g_preview.description};
        const int sizes[]={sizeof(g_preview.genres),sizeof(g_preview.runtime),sizeof(g_preview.rating),sizeof(g_preview.description)};
        for(int i=0;i<4&&cursor;++i) {
            char *end=std::strchr(cursor,'\n');if(end)*end=0;
            CopyField(fields[i],sizes[i],cursor);cursor=end?end+1:NULL;
        }
        g_previewIndex=g_artIndex;
    } else if(g_artOk&&(g_artKind==1||g_artKind==3||g_artKind==4)&&g_artReply.length>=8&&
        !std::memcmp(g_artReply.bytes,"NVPO",4)) {
        const unsigned char *b=g_artReply.bytes;
        int w=b[4]|b[5]<<8,h=b[6]|b[7]<<8;
        if(w>0&&h>0&&w<=1024&&h<=1024&&g_artReply.length==8+w*h*4) {
            if(g_artKind==1)gui.UploadPoster(g_artIndex,b+8,w,h);
            if(g_artKind==3&&g_artIndex==g_previewFocusIndex)gui.UploadBackdrop(b+8,w,h);
            if(g_artKind==4)gui.UploadAvatar(g_artIndex,b+8,w,h);
        }
    } else if(g_artKind==5||g_artKind==6) {
        if(app.screen!=NUVIO_SCREEN_SOURCES){NuvioHttpFree(&g_artReply);return;}
        if(g_artOk) {
            g_sourceCount=g_sourceCursor=0;
            if(g_artKind==6)g_seasonCount=0;
            int resume=-1;
            ResetSourceTransports();std::memset(g_sourceFailed,0,sizeof(g_sourceFailed));
            int rawIndex=0,hiddenCount=0,group=-1;g_sourceGroupCount=0;
            char *line=std::strtok((char*)g_artReply.bytes,"\n");
            while(line) {
                if(g_artKind==6) {
                    if(!std::strncmp(line,"#season\t",8))g_season=std::atoi(line+8);
                    if(!std::strncmp(line,"#seasonoption\t",14)&&g_seasonCount<128)g_seasons[g_seasonCount++]=std::atoi(line+14);
                    if(!std::strncmp(line,"#resume\t",8))resume=std::atoi(line+8);
                }
                if(g_artKind==5&&!std::strncmp(line,"#provider\t",10)&&g_sourceGroupCount<64) {
                    group=g_sourceGroupCount++;CopyField(g_sourceProviders[group],64,line+10);
                }
                if(line[0]!='#'&&g_sourceCount<240) {
                    const int backendIndex=g_artKind==6?std::atoi(line):rawIndex++;
                    if(g_artKind==6){char *tab=std::strchr(line,'\t');if(tab)line=tab+1;}
                    // 2K/4K/8K sources are hidden from the list (episodes are never filtered).
                    if(g_artKind==5&&SourceTier(line)==TIER_HIDDEN)++hiddenCount;
                    else {
                        if(g_artKind==5&&group<0){group=0;g_sourceGroupCount=1;CopyField(g_sourceProviders[0],64,"Sources");}
                        g_sourceGroup[g_sourceCount]=group;
                        g_sourceMap[g_sourceCount]=backendIndex;
                        CopyField(g_sourceRows[g_sourceCount++],160,line);
                    }
                }
                line=std::strtok(NULL,"\n");
            }
            if(g_artKind==6&&resume>=0)for(int k=0;k<g_sourceCount;++k)if(g_sourceMap[k]==resume)g_sourceCursor=k;
            if(g_artKind==5) {
                int write=0,previous=-1,newGroup=-1;
                for(int k=0;k<g_sourceCount;++k) {
                    const int transport=SourceTransport(k);
                    if(transport==4||(transport==3&&!g_p2pEnabled)){++hiddenCount;continue;}
                    int old=g_sourceGroup[k];
                    if(old!=previous){previous=old;++newGroup; if(old!=newGroup)CopyField(g_sourceProviders[newGroup],64,g_sourceProviders[old]);}
                    if(write!=k){CopyField(g_sourceRows[write],160,g_sourceRows[k]);g_sourceMap[write]=g_sourceMap[k];g_sourceTransport[write]=g_sourceTransport[k];}
                    g_sourceGroup[write++]=newGroup;
                }
                g_sourceCount=write;g_sourceGroupCount=newGroup+1;
            }
            // Start on the first link that plays now (720p/unknown); fall back to the first one listed.
            if(g_artKind==5)
                for(int k=0;k<g_sourceCount;++k)
                    if(SourceCompatibility(g_sourceRows[k]).support!=STREAM_UNSUPPORTED&&
                       SourceTier(g_sourceRows[k])==TIER_PLAY){g_sourceCursor=k;break;}
            SetStatus(g_sourceCount?"":hiddenCount?NuvioTranslate("Only incompatible sources found (HEVC, 10-bit or other formats)."):
                NuvioTranslate("No sources returned by enabled add-ons."));
        } else SetStatus(NuvioNativeLastError());
    } else if(g_artKind==7||g_artKind==8) {
        if(g_artOk) {
            NuvioAddonsParse(&g_addons,(const char*)g_artReply.bytes,g_artReply.length);
            SetStatus(g_artKind==8?NuvioTranslate("Change saved to cloud."):NuvioTranslate("Add-ons synchronized."));
        } else SetStatus(NuvioNativeLastError());
    } else if(g_artKind==9)SetStatus(g_artOk?NuvioTranslate("Added to library."):NuvioNativeLastError());
    NuvioHttpFree(&g_artReply);
}
static bool ArtworkRetry(int kind,int index) {
    return index<0||index>=NUVIO_MAX_CATALOG_ITEMS||!g_artRetryAt[kind][index]||
        (LONG)(GetTickCount()-g_artRetryAt[kind][index])>=0;
}
static void ScheduleArtwork(NuvioGraphics &gui,const NuvioState &app,const NuvioCatalog &catalog) {
    if(g_artThread||g_catalogLoading)return;
    if(app.screen==NUVIO_SCREEN_PLAYER||app.screen==NUVIO_SCREEN_SOURCES)return;
    char path[512];
    if(app.screen!=NUVIO_SCREEN_PROFILE&&app.profileIndex>=0&&app.profileIndex<app.profileCount&&
       !gui.HasAvatar(app.profileIndex)&&app.profiles[app.profileIndex].remoteId>0&&ArtworkRetry(4,app.profileIndex)) {
        std::sprintf(path,"/avatar/%d.rgba",app.profiles[app.profileIndex].remoteId);
        BeginRenderRequest(4,app.profileIndex,path,75000);return;
    }
    if(app.screen==NUVIO_SCREEN_PROFILE) {
        for(int i=0;i<app.profileCount;++i)if(!gui.HasAvatar(i)&&app.profiles[i].remoteId>0&&ArtworkRetry(4,i)) {
            std::sprintf(path,"/avatar/%d.rgba",app.profiles[i].remoteId);BeginRenderRequest(4,i,path,75000);return;
        }
        return;
    }
    int focused=app.screen==NUVIO_SCREEN_DETAILS?app.selectedCatalogIndex:
        app.screen==NUVIO_SCREEN_HOME||app.screen==NUVIO_SCREEN_DISCOVER?FocusedMovieIndex(app,catalog):-1;
    if(focused!=g_previewFocusIndex) {
        g_previewFocusIndex=focused;g_previewFocusAt=GetTickCount();g_previewIndex=-1;
        std::memset(&g_preview,0,sizeof(g_preview));gui.ClearBackdrop();
    }
    if(!NuvioPerformance::Current().lightUI&&app.screen==NUVIO_SCREEN_HOME&&FeaturedRail(catalog,app.selectedRow)&&focused>=0) {
        if(g_previewIndex!=focused&&ArtworkRetry(2,focused)) {
            std::sprintf(path,"/preview/%s.tsv",catalog.items[focused].imdbId);BeginRenderRequest(2,focused,path,4096);return;
        }
        if(g_previewIndex==focused&&!gui.HasBackdrop()&&ArtworkRetry(3,focused)) {
            std::sprintf(path,"/preview/%s.rgba",catalog.items[focused].imdbId);BeginRenderRequest(3,focused,path,2200000);return;
        }
    }
    int visible[12],n=0;
    if(app.screen==NUVIO_SCREEN_DETAILS&&focused>=0)visible[n++]=focused;
    else if(app.screen==NUVIO_SCREEN_DISCOVER) {
        int first=(app.selectedRow/2)*10;
        for(int i=0;i<10;++i){int ix=DiscoverItem(app,catalog,first+i);if(ix>=0)visible[n++]=ix;}
    } else if(app.screen==NUVIO_SCREEN_HOME||app.screen==NUVIO_SCREEN_LIBRARY||app.screen==NUVIO_SCREEN_SEARCH_RESULTS) {
        int last=app.screen==NUVIO_SCREEN_HOME?2:1;
        for(int r=0;r<last&&n<10;++r) {
            int row=app.selectedRow+r;if(FeaturedRail(catalog,row))continue;
            int cols=WatchRail(catalog,row)?3:5;
            for(int c=0;c<cols&&n<10;++c) {
                int ix=NuvioCatalogIndexForRow(&catalog,row,(r?0:(app.selectedColumn/cols)*cols)+c);
                if(ix>=0)visible[n++]=ix;
            }
        }
    }
    for(int i=0;i<n;++i)if(std::strncmp(catalog.items[visible[i]].imdbId,"local:",6)!=0&&!gui.HasPoster(visible[i])&&ArtworkRetry(1,visible[i])) {
        int ix=visible[i];bool landscape=false;
        for(int row=0;row<catalog.railCount;++row)if(WatchRail(catalog,row)&&ix>=catalog.rails[row].start&&ix<catalog.rails[row].start+catalog.rails[row].count)landscape=true;
        std::sprintf(path,landscape?"/landscape/%s.rgba":"/poster/%s.rgba",catalog.items[ix].imdbId);
        BeginRenderRequest(1,ix,path,300000);return;
    }
    if(focused>=0&&focused<catalog.count&&GetTickCount()-g_previewFocusAt>650&&
        g_previewIndex!=focused&&ArtworkRetry(2,focused)) {
        std::sprintf(path,"/preview/%s.tsv",catalog.items[focused].imdbId);BeginRenderRequest(2,focused,path,4096);return;
    }
    if(focused>=0&&focused==g_previewIndex&&!gui.HasBackdrop()&&ArtworkRetry(3,focused)) {
        std::sprintf(path,"/preview/%s.rgba",catalog.items[focused].imdbId);BeginRenderRequest(3,focused,path,2200000);
    }
}

// Loads a catalog page and its posters (old posters are dropped so they never mismatch).
// Network work stays off the render thread; no second request runs concurrently.
static HANDLE g_catalogThread = NULL;
static NuvioHttpData g_catalogReply = {NULL, 0, 0};
static NuvioHttpData g_addonReply = {NULL, 0, 0};
static bool g_catalogOk = false;
static int g_requestPage = 0, g_requestMode = 0;
static char g_requestQuery[512];
static bool g_refreshCloud = false;
static bool g_catalogPending=false,g_pendingRefresh=false;
static int g_pendingPage=0,g_pendingMode=0;
static char g_pendingQuery[512]="";
static DWORD WINAPI CatalogWorker(void *) {
    if (g_refreshCloud) NuvioHttpGet("native", 0, "/addons", 180000, &g_addonReply);
    char path[600];
    if (g_requestMode == 1) std::sprintf(path, "/search.tsv?q=%s", g_requestQuery);
    else if (g_requestMode == 2) std::strcpy(path, "/library/catalog.tsv");
    else std::sprintf(path, "/catalog.tsv?skip=%d%s", g_requestPage * 100,g_refreshCloud?"&refresh=1":"");
    g_catalogOk = NuvioHttpGet("native", 0, path, 250000, &g_catalogReply);
    return 0;
}
static void StartPendingCatalog() {
    if(!g_catalogPending||g_catalogThread||g_artThread||g_logoutPending)return;
    g_requestPage=g_pendingPage;g_requestMode=g_pendingMode;g_refreshCloud=g_pendingRefresh;
    CopyField(g_requestQuery,sizeof(g_requestQuery),g_pendingQuery);
    g_catalogPending=false;
    g_catalogOk = false;
    g_catalogThread = CreateThread(NULL, 128 * 1024, CatalogWorker, NULL, 0, NULL);
    g_catalogLoading = g_catalogThread != NULL;
    if(!g_catalogLoading)SetStatus(NuvioTranslate("Could not start loading. Press X to retry."));
}
static bool ReloadCatalog(NuvioGraphics &, const char *, int page,
                          int mode = 0, const char *query = "", bool refreshCloud = false) {
    // Latest navigation wins. Never run the backend concurrently with artwork or another catalog.
    g_pendingPage=page;g_pendingMode=mode;g_pendingRefresh=refreshCloud;
    NuvioUrlEncode(g_pendingQuery,sizeof(g_pendingQuery),query);
    g_catalogPending=true;g_catalogLoading=true;
    StartPendingCatalog();
    return g_catalogPending||g_catalogThread!=NULL;
}
static bool FinishCatalog(NuvioGraphics &gui, NuvioState &app, bool &online) {
    if (!g_catalogThread || WaitForSingleObject(g_catalogThread, 0) != WAIT_OBJECT_0) return false;
    CloseHandle(g_catalogThread); g_catalogThread = NULL; g_catalogLoading = g_catalogPending;
    if (g_addonReply.bytes) {
        NuvioAddonsParse(&g_addons, (const char*)g_addonReply.bytes, g_addonReply.length);
        NuvioHttpFree(&g_addonReply);
    }
    const bool target=(g_requestMode==1&&app.screen==NUVIO_SCREEN_SEARCH_RESULTS)||
        (g_requestMode==2&&app.screen==NUVIO_SCREEN_LIBRARY)||
        (g_requestMode==0&&(app.screen==NUVIO_SCREEN_HOME||app.screen==NUVIO_SCREEN_DISCOVER));
    if(g_catalogPending||!target) {NuvioHttpFree(&g_catalogReply);return true;}
    bool ok=false;
    if(g_requestMode==2) {
        std::string rows=LocalDownloadRows();
        if(g_catalogOk&&g_catalogReply.bytes) {
            std::string cloud((const char*)g_catalogReply.bytes,g_catalogReply.length);
            size_t newline=cloud.find('\n');if(newline!=std::string::npos)rows+=cloud.substr(newline+1);
        }
        ok=NuvioCatalogLoadText(&g_catalog,rows.c_str(),(int)rows.size());
    } else ok=g_catalogOk&&NuvioCatalogLoadText(&g_catalog,
        (const char*)g_catalogReply.bytes,g_catalogReply.length);
    NuvioHttpFree(&g_catalogReply);
    if (ok) {
        if(g_requestMode==0&&g_requestPage==0)AddFeaturedRail(g_catalog);
        std::memset(g_watchPercent,0,sizeof(g_watchPercent));std::memset(g_watchRemaining,0,sizeof(g_watchRemaining));
        for(int r=0;r<g_catalog.railCount;++r)if(WatchRail(g_catalog,r))
            for(int i=g_catalog.rails[r].start;i<g_catalog.rails[r].start+g_catalog.rails[r].count&&i<g_catalog.count;++i){
                g_watchPercent[i]=NuvioNativeResumePercent(g_catalog.items[i].imdbId);
                g_watchRemaining[i]=NuvioNativeRemainingSeconds(g_catalog.items[i].imdbId);
            }
        gui.ClearPosters(); gui.ClearBackdrop();
        std::memset(g_artRetryAt,0,sizeof(g_artRetryAt));
        g_previewIndex = g_previewFocusIndex = -1; g_nextPoster = 0;
        std::memset(&g_preview, 0, sizeof(g_preview));
        app.selectedRow = app.selectedColumn = 0;
        online = true;
        SetStatus(g_catalog.count ? NuvioTranslate("Synchronized with Nuvio.") : "No titles in this catalog. X: refresh / RB: more categories");
    } else {
        SetStatus(NuvioNativeLastError());
    }
    return true;
}

// ---- Plugins (add-ons live on the bridge; the console mirrors the list) ----
static bool RefreshAddons(const char *) {
    return BeginRenderRequest(7,0,"/addons",180000);
}

static bool BridgeCommand(const char *ip, const char *path) {
    NuvioHttpData result;
    if (!NuvioHttpGet(ip, BRIDGE_PORT, path, 4096, &result)) return false;
    NuvioHttpFree(&result);
    return true;
}

static bool InstallAddon(const char *ip, const char *url) {
    char encoded[900];
    NuvioUrlEncode(encoded, sizeof(encoded), url);
    char path[1000];
    std::sprintf(path, "/addons/add?url=%s", encoded);
    return BeginRenderRequest(8,0,path,4096);
}

// ============ MAIN ============
// Unified, append-only report next to the XEX; no mirror files.
static void OpenErrorLog() {
    const char *paths[]={"game:\\log.txt","D:\\log.txt","log.txt"};
    for(int i=0;i<3;++i) {
        Log::Open(paths[i]);if(Log::Healthy()||Log::Full())break;
    }
    SYSTEMTIME utc;GetSystemTime(&utc);
    Log::Write("[APP SESSION] UI8.9 addon benchmark %04u-%02u-%02uT%02u:%02u:%02uZ; unified log.txt",
        utc.wYear,utc.wMonth,utc.wDay,utc.wHour,utc.wMinute,utc.wSecond);
}

int main() {
    OpenErrorLog();
    NuvioState app;
    NuvioInitialize(&app);
    NuvioProfilesLoad(&app, kProfilesFile);
    NuvioLanguageLoad(kUiConfigFile);
    LoadP2PSettings();
    NuvioPerformance::Load(kPerformanceFile,NuvioPerformance::Current());
    NuvioAddonsLoadDefaults(&g_addons);
    g_catalog.count = 0;
    g_catalog.isDemo = false;

    IDirect3D9 *graphics = Direct3DCreate9(D3D_SDK_VERSION);
    if (!graphics) return 1;

    D3DPRESENT_PARAMETERS present;
    ZeroMemory(&present, sizeof(present));
    present.BackBufferWidth = SCREEN_WIDTH;
    present.BackBufferHeight = SCREEN_HEIGHT;
    present.BackBufferFormat = D3DFMT_A8R8G8B8;
    present.BackBufferCount = 1;
    present.SwapEffect = D3DSWAPEFFECT_DISCARD;
    present.Windowed = FALSE;
    present.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    IDirect3DDevice9 *device = NULL;
    if (FAILED(graphics->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, NULL,
        D3DCREATE_HARDWARE_VERTEXPROCESSING, &present, &device)) || !device) {
        graphics->Release();
        return 2;
    }

    g_videoDevice=device;
    NuvioGraphics gui;
    if (!gui.Initialize(device)) {
        OutputDebugStringA("NUVIO - GPU/font initialization failed\n");
        gui.Shutdown();
        device->Release();
        graphics->Release();
        return 3;
    }

    char bridgeIp[32];
    // IP is ignored by the native router; no PC process or bridge is required.
    std::strcpy(bridgeIp, "native");
    bool networkReady = NuvioNetworkStartup();
    // Restore the saved session before deciding whether QR pairing is required.
    app.screen = NUVIO_SCREEN_RESTORE;
    bool autoQrPending = true;

    OutputDebugStringA("NUVIO - Streaming UI started\n");

    bool online = false;
    int lastPosterFetch = 0;
    int posterPasses = 0;
    int currentCatalogPage = 0;
    bool catalogDirty = false;
    NuvioScreen lastScreen = app.screen;

    // Keep independent edge state for every Xbox controller. Xenia may assign
    // a keyboard/gamepad to a slot other than zero.
    WORD previousButtons[4] = { 0, 0, 0, 0 };
    NuvioInputRepeat inputRepeat[4];
    bool running = true;
    DWORD lastFrameTime = GetTickCount();

    while (running) {
        WORD pressed = 0;
        g_controllerPort = -1;
        for (DWORD port = 0; port < 4; ++port) {
            XINPUT_STATE input;
            ZeroMemory(&input, sizeof(input));
            if (XInputGetState(port, &input) != ERROR_SUCCESS) {
                previousButtons[port] = 0;
                continue;
            }
            if (g_controllerPort < 0) g_controllerPort = (int)port;
            WORD buttons = input.Gamepad.wButtons;
            WORD directions=NuvioStickDirections(input.Gamepad.sThumbLX,input.Gamepad.sThumbLY);
            if(!directions)directions=NuvioStickDirections(input.Gamepad.sThumbRX,input.Gamepad.sThumbRY);
            directions|=buttons&0xF;
            pressed|=NuvioRepeatDirections(inputRepeat[port],directions,GetTickCount());
            pressed|=(buttons&~0xF)&static_cast<WORD>(~previousButtons[port]);
            previousButtons[port] = buttons;
        }

        FinishArtwork(gui,app);
        if(FinishCatalog(gui,app,online))posterPasses=0;
        // The backend has shared session state. Drain its current worker before
        // clearing authentication, and prevent any new artwork/catalog request.
        if(g_logoutPending&&!g_artThread&&!g_catalogThread) {
            g_logoutPending=false;
            if(AccountRequest(bridgeIp,"/account/logout")) {
                NuvioInitialize(&app);
                NuvioCatalogClear(&g_catalog);
                gui.ClearAvatars();gui.ClearPosters();gui.ClearBackdrop();
                std::memset(&g_addons,0,sizeof(g_addons));
                std::memset(&g_preview,0,sizeof(g_preview));
                std::memset(g_artRetryAt,0,sizeof(g_artRetryAt));
                g_previewIndex=g_previewFocusIndex=-1;
                g_nextPoster=0;g_sourceCount=g_sourceCursor=0;g_sourceId[0]=0;
                g_sourceError[0]=0;g_sourceEpisode=-1;g_episodePicker=false;
                g_catalogPending=g_catalogLoading=false;
                g_deferredButtons=pressed=0;
                online=catalogDirty=false;currentCatalogPage=posterPasses=0;
                g_avatarNext=0;g_status[0]=0;g_qrSize=0;
                std::memset(&g_account,0,sizeof(g_account));
                app.screen=NUVIO_SCREEN_QR_LOGIN;
                DrawScreen(gui,app,g_catalog,online);
                BeginQrSignIn(bridgeIp,networkReady,app);
            } else SetStatus(g_account.error[0]?g_account.error:NuvioTranslate("Could not sign out. Please retry."));
        }
        StartPendingCatalog();
        if(g_artThread||g_catalogLoading) {
            const WORD localMask=NuvioInputDuringLoadMask(app,g_catalogLoading);
            // A queued selection must not choose a different episode when its new season arrives.
            if(app.screen!=NUVIO_SCREEN_SOURCES)g_deferredButtons|=pressed&~localMask;
            pressed&=localMask;
        } else {pressed|=g_deferredButtons;g_deferredButtons=0;}
        if (pressed) {
            g_lastInputButtons = pressed;
            g_lastInputAt = GetTickCount();
        }
        const bool bUp    = (pressed & XINPUT_GAMEPAD_DPAD_UP) != 0;
        const bool bDown  = (pressed & XINPUT_GAMEPAD_DPAD_DOWN) != 0;
        const bool bLeft  = (pressed & XINPUT_GAMEPAD_DPAD_LEFT) != 0;
        const bool bRight = (pressed & XINPUT_GAMEPAD_DPAD_RIGHT) != 0;
        const bool bA     = (pressed & XINPUT_GAMEPAD_A) != 0;
        const bool bB     = (pressed & XINPUT_GAMEPAD_B) != 0;
        const bool bX     = (pressed & XINPUT_GAMEPAD_X) != 0;
        const bool bY     = (pressed & XINPUT_GAMEPAD_Y) != 0;
        const bool bStart = (pressed & XINPUT_GAMEPAD_START) != 0;
        const bool bShift = (pressed & (XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER)) != 0;

        if (pressed & XINPUT_GAMEPAD_BACK) running = false;

        // Show a neutral restoration screen before a potentially slow HTTPS call.
        // This also avoids depending on Xenia's keyboard/gamepad mapping for sign-in.
        if (autoQrPending) {
            autoQrPending = false;
            DrawScreen(gui, app, g_catalog, online);
            RestoreAccount(bridgeIp, networkReady, app);
            lastScreen=app.screen;continue; // do not carry startup input into restored account screens
        }


        // Sign in with QR code: check the approval every 3 seconds.
        if (app.screen == NUVIO_SCREEN_QR_LOGIN && g_account.state == ACCOUNT_PENDING &&
            GetTickCount() - g_account.lastPoll > 3000) {
            g_account.lastPoll = GetTickCount();
            if (AccountRequest(bridgeIp, "/account/poll") && g_account.state == ACCOUNT_SIGNED_IN) {
                if(!SyncRemoteProfiles(app,bridgeIp)) {
                    SetAccountError(NuvioTranslate("Profile sync failed. Press A to retry."));
                    app.screen=NUVIO_SCREEN_RESTORE;lastScreen=app.screen;continue;
                }
                g_avatarNext = 0;
                gui.ClearAvatars();
                app.screen = NUVIO_SCREEN_PROFILE;
                app.profileCursor = app.profileIndex;
                if (!g_status[0]) SetStatus("Signed in. Profiles synchronized from Nuvio.");
            }
        }

        switch (app.screen) {
        case NUVIO_SCREEN_LANGUAGE:
            if(bUp)app.selectedRow=0;if(bDown)app.selectedRow=1;
            if(bB)NuvioBack(&app);
            else if(bA) {
                const int previous=NuvioLanguage();NuvioSetLanguage(app.selectedRow);
                if(!NuvioLanguageSave(kUiConfigFile)){NuvioSetLanguage(previous);SetStatus(NuvioTranslate("Could not save app language."));}
                else SetStatus(NuvioTranslate("App language saved."));
            }
            break;
        case NUVIO_SCREEN_ACCOUNT:
            if(!g_logoutPending) {
                if(bB)NuvioBack(&app);
                else if(bA||bStart) {
                    g_logoutPending=true;
                    g_catalogPending=false;
                    g_catalogLoading=g_catalogThread!=NULL;
                    g_deferredButtons=0;
                }
            }
            break;
        case NUVIO_SCREEN_PLAYER:
            if(g_addonBenchmark){if(pressed)g_playerInputAt=GetTickCount();TickAddonBenchmark(app,bB);break;}
            if(pressed)g_playerInputAt=GetTickCount();

            if(!g_player) { // never dereference a released player
                g_playingTorrent=false;g_playerReadyAt=0;app.screen=g_localPlaying?NUVIO_SCREEN_LIBRARY:NUVIO_SCREEN_SOURCES;g_localPlaying=false;
                break;
            }
            if(g_player->Failed()) {
                EndPlaybackReport("failed");
                if(bA||bB||bStart) {
                    Log::Write("Player error shown to user: %s",g_player->Error().c_str());
                    if(!g_localPlaying&&g_sourceCursor>=0&&g_sourceCursor<g_sourceCount) {
                        NuvioNativeRejectSource(g_sourceMap[g_sourceCursor]);
                        RemoveUnavailableRow(g_sourceCursor);
                    }
                    SetStatus(g_player->Error().c_str());
                    delete g_player;g_player=NULL;g_playingTorrent=false;
                    g_playerReadyAt=0;app.screen=g_localPlaying?NUVIO_SCREEN_LIBRARY:NUVIO_SCREEN_SOURCES;g_localPlaying=false;
                }
                break;
            }
            if(!g_localPlaying&&GetTickCount()-g_watchSaveAt>15000&&!g_player->IsBuffering()) {
                if(!NuvioNativeSaveProgress(g_player->Position(),g_player->Duration()))SetStatus(NuvioNativeLastError());
                g_watchDirty=true;
                g_watchSaveAt=GetTickCount();
            }
            if(bA||bStart)g_player->TogglePause();
            if(!g_player->IsBuffering()) {
                if(bLeft)g_player->SeekRelative(-10);
                if(bRight)g_player->SeekRelative(10);
            }
            if(bB||!g_player->IsActive()) {
                EndPlaybackReport(bB?"user-stop":"completed");
                if(!g_localPlaying&&!NuvioNativeSaveProgress(g_player->Position(),g_player->Duration()))SetStatus(NuvioNativeLastError());
                if(!g_localPlaying)g_watchDirty=true;
                delete g_player;g_player=NULL;g_playingTorrent=false;g_playerReadyAt=0;
                app.screen=g_localPlaying?NUVIO_SCREEN_LIBRARY:NUVIO_SCREEN_SOURCES;g_localPlaying=false;
            }
            break;

        case NUVIO_SCREEN_PERFORMANCE: {
            NuvioDiagnostics::Poll();
            if(NuvioDiagnostics::TakeAutoExport())ExportCompleteReport();
            std::vector<std::string> diagnosticUrls;
            if(NuvioDiagnostics::TakeAddonPlayback(diagnosticUrls)){StartAddonBenchmark(app,gui,device,diagnosticUrls,bB);break;}
            if(NuvioDiagnostics::Running()) {
                if(bB){NuvioDiagnostics::Cancel();SetStatus(NuvioTranslate("Cancelling tests; waiting for cleanup..."));}
                break;
            }
            if(app.selectedColumn==5&&(bA||bLeft||bRight)&&app.selectedRow>0) {
                if(app.selectedRow==1&&bA) {
                    if(!NuvioDiagnostics::Start(networkReady,device!=NULL))SetStatus(NuvioTranslate("Could not start diagnostics."));
                    else SetStatus(NuvioTranslate("Running all available tests. Results go to log.txt."));
                } else if(app.selectedRow==2&&bA)ExportCompleteReport();
                break;
            }
            if(bB){NuvioBack(&app);break;}
            if(pressed&(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER)) {
                app.selectedColumn=(app.selectedColumn+6+((pressed&XINPUT_GAMEPAD_LEFT_SHOULDER)?-1:1))%6;
                app.selectedRow=0;
            }
            if(bUp&&app.selectedRow>0)--app.selectedRow;
            if(bDown&&app.selectedRow+1<NuvioPerformance::RowCount(app.selectedColumn))++app.selectedRow;
            if(bA||bLeft||bRight) {
                NuvioPerformance::Options old=NuvioPerformance::Current();
                if(NuvioPerformance::Adjust(NuvioPerformance::Current(),app.selectedColumn,app.selectedRow,bLeft?-1:1)) {
                    if(!NuvioPerformance::Save(kPerformanceFile,NuvioPerformance::Current())) {
                        NuvioPerformance::Current()=old;SetStatus(NuvioTranslate("Could not save performance settings."));
                    } else SetStatus(NuvioTranslate("Settings saved. Apply to the next video."));
                } else SetStatus(NuvioTranslate("Read-only status; this feature cannot be changed."));
            }
            break;

        }

        case NUVIO_SCREEN_P2P_SETTINGS:
            if(bUp&&app.selectedRow>0)--app.selectedRow;
            if(bDown&&app.selectedRow<2)++app.selectedRow;
            if(bB)NuvioBack(&app);
            else if(bA) {
                if(app.selectedRow==0)g_p2pEnabled=!g_p2pEnabled;
                else if(app.selectedRow==1)g_hideTorrentStats=!g_hideTorrentStats;
                else {
                    SetStatus(NuvioTorrentClearCache()?NuvioTranslate("Torrent cache cleared."):NuvioTranslate("Could not clear torrent cache."));
                    break;
                }
                if(!SaveP2PSettings())SetStatus(NuvioTranslate("Could not save P2P settings."));
            }
            break;

        case NUVIO_SCREEN_RESTORE:
            if(bA||bStart) {
                g_account.error[0]=0;
                DrawScreen(gui,app,g_catalog,online);
                if(!networkReady)networkReady=NuvioNetworkStartup();
                RestoreAccount(bridgeIp,networkReady,app);
            }
            break;
        case NUVIO_SCREEN_LOGIN:
            if (bA || bStart) {
                NuvioLoginSelect(&app);
                DrawScreen(gui, app, g_catalog, online);
                BeginQrSignIn(bridgeIp, networkReady, app);
            }
            break;

        case NUVIO_SCREEN_QR_LOGIN:
            if (bB) NuvioBack(&app);
            else if ((bA || bStart) && g_account.state == ACCOUNT_ERROR)
                BeginQrSignIn(bridgeIp, networkReady, app);
            break;

        case NUVIO_SCREEN_PROFILE:
            if (bLeft) NuvioProfileMove(&app, -1);
            if (bRight) NuvioProfileMove(&app, 1);
            if (bUp && app.profileCursor >= 4) NuvioProfileMove(&app, -4);
            if (bDown && app.profileCursor + 4 < app.profileCount + (!app.cloudProfiles && app.profileCount < NUVIO_MAX_PROFILES ? 1 : 0))
                NuvioProfileMove(&app, 4);
            if (bB) NuvioBack(&app);
            if (bX && app.profileCursor > 0 && app.profileCursor < app.profileCount) {
                if (app.profiles[app.profileCursor].remoteId >= 1)
                    SetStatus("Manage cloud profiles in Nuvio account settings.");
                else {
                    NuvioProfileRemove(&app, app.profileCursor);
                    NuvioProfilesSave(&app, kProfilesFile);
                }
            }
            if (bA && app.profileCursor < app.profileCount && app.profiles[app.profileCursor].locked)
                SetStatus("PIN protected profile. Unlock via Nuvio first.");
            if (bA && NuvioProfileSelect(&app) == 1) {
                char profilePath[64];
                std::sprintf(profilePath, "/profile/select?id=%d", app.profiles[app.profileIndex].remoteId);
                if (!networkReady || !BridgeCommand(bridgeIp, profilePath)) {
                    app.screen = NUVIO_SCREEN_PROFILE;
                    SetStatus("Select an unlocked cloud profile and retry.");
                } else {
                    NuvioCatalogClear(&g_catalog);
                    gui.ClearPosters(); gui.ClearBackdrop();
                    online = false;
                    ReloadCatalog(gui, bridgeIp, 0, 0, "", false);
                    currentCatalogPage = 0; posterPasses = 0;
                }
            }
            break;

        case NUVIO_SCREEN_CREATE_PROFILE:
        case NUVIO_SCREEN_ADD_ADDON: {
            int result = NUVIO_KEY_NONE;
            if (bUp) NuvioKeyboardMove(&app, 0, -1);
            if (bDown) NuvioKeyboardMove(&app, 0, 1);
            if (bLeft) NuvioKeyboardMove(&app, -1, 0);
            if (bRight) NuvioKeyboardMove(&app, 1, 0);
            if (bA) result = NuvioKeyboardPress(&app);
            if (bX) NuvioKeyboardBackspace(&app);
            if (bY) NuvioKeyboardSpace(&app);
            if (bShift) NuvioKeyboardToggleShift(&app);
            if (bStart) result = NUVIO_KEY_DONE;
            if (bB) result = NUVIO_KEY_CANCEL;

            if (result == NUVIO_KEY_CANCEL) {
                NuvioBack(&app);
            } else if (result == NUVIO_KEY_DONE) {
                if (app.screen == NUVIO_SCREEN_CREATE_PROFILE) {
                    if (NuvioProfileCreateConfirm(&app)) {
                        NuvioProfilesSave(&app, kProfilesFile);
                    } else {
                        SetStatus("Type a name that is not empty and not already used.");
                    }
                } else {
                    // Install plugin through the bridge
                    if (!networkReady) {
                        SetStatus(NuvioTranslate("Network is not available."));
                    } else if (std::strncmp(app.textBuffer, "http", 4) != 0) {
                        SetStatus("The URL must start with http:// or https://");
                    } else {
                        SetStatus("Installing plugin... please wait");
                        DrawScreen(gui, app, g_catalog, online);
                        if (InstallAddon(bridgeIp, app.textBuffer)) {

                            catalogDirty = true;
                            SetStatus(NuvioTranslate("Installing add-on in cloud..."));
                            NuvioBack(&app);
                            app.selectedRow = g_addons.count > 0 ? g_addons.count - 1 : 0;
                        } else {
                            SetStatus(NuvioNativeLastError());
                        }
                    }
                }
            }
            break;
        }

        case NUVIO_SCREEN_ADDONS: {
            if (bY) {
                if (RefreshAddons(bridgeIp)) { catalogDirty = true; SetStatus("Cloud addons synchronized."); }
                else SetStatus(NuvioNativeLastError());
            }
            const int rows = g_addons.count + 1;
            if (bUp) NuvioMoveVertical(&app, -1, rows);
            if (bDown) NuvioMoveVertical(&app, 1, rows);
            if (bB) NuvioBack(&app);
            if (bA) {
                if (app.selectedRow == g_addons.count) {
                    if (g_addons.count >= NUVIO_MAX_ADDONS) {
                        SetStatus("Plugin limit reached. Remove one first.");
                    } else {
                        NuvioKeyboardBegin(&app, NUVIO_KEYBOARD_URL, "https://");
                        app.screen = NUVIO_SCREEN_ADD_ADDON;
                    }
                } else if (!g_addons.fromCloud || !networkReady) {
                    SetStatus("Synchronize cloud addons first (Y).");
                } else {
                    char path[48];
                    std::sprintf(path, "/addons/toggle?id=%d", g_addons.items[app.selectedRow].id);
                    if (BeginRenderRequest(8,0,path,4096)) {
                        catalogDirty = true;
                        SetStatus(NuvioTranslate("Saving change to cloud..."));
                    } else {
                        SetStatus(NuvioNativeLastError());
                    }
                }
            }
            if (bX && app.selectedRow < g_addons.count) {
                if (!g_addons.fromCloud || !networkReady) {
                    SetStatus("Synchronize cloud addons first (Y).");
                } else {
                    char path[48];
                    std::sprintf(path, "/addons/remove?id=%d", g_addons.items[app.selectedRow].id);
                    if (BeginRenderRequest(8,0,path,4096)) {
                        catalogDirty = true;
                        if (app.selectedRow > g_addons.count) app.selectedRow = g_addons.count;
                        SetStatus(NuvioTranslate("Removing add-on from cloud..."));
                    } else {
                        SetStatus(NuvioNativeLastError());
                    }
                }
            }
            break;
        }

        case NUVIO_SCREEN_SOURCES: {
            if(bB){if(g_artThread){app.screen=NUVIO_SCREEN_DETAILS;break;}}
            if(g_sourceError[0]) {
                if(bA||bB)g_sourceError[0]=0;
                break; // Dismiss the warning without starting playback or leaving the list.
            }
            if (bUp && g_sourceCursor > 0) --g_sourceCursor;
            if (bDown && g_sourceCursor+1 < g_sourceCount) ++g_sourceCursor;
            if (bB) {
                if(g_artThread) {app.screen=NUVIO_SCREEN_DETAILS;break;}
                if (!g_episodePicker && g_sourceEpisode >= 0) {
                    LoadSourceRows(true); g_sourceEpisode = -1;
                } else app.screen = NUVIO_SCREEN_DETAILS;
                break;
            }
            if (bX && !LoadSourceRows(g_episodePicker,true)) SetStatus(NuvioNativeLastError());
            if(!g_episodePicker&&(pressed&(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER))) {
                MoveProvider((pressed&XINPUT_GAMEPAD_RIGHT_SHOULDER)?1:-1);break;
            }
            if(g_episodePicker&&g_seasonCount>1&&(pressed&(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER))) {
                int pos=0;for(int i=0;i<g_seasonCount;++i)if(g_seasons[i]==g_season)pos=i;
                pos+=(pressed&XINPUT_GAMEPAD_RIGHT_SHOULDER)?1:-1;
                if(pos>=0&&pos<g_seasonCount){g_season=g_seasons[pos];LoadSourceRows(true);}
                break;
            }
            if (bA && g_sourceCount) {
                if (g_episodePicker) {
                    g_episodeTitle=g_sourceRows[g_sourceCursor];
                    g_sourceEpisode = g_sourceMap[g_sourceCursor];
                    DrawScreen(gui,app,g_catalog,online);
                    if (!LoadSourceRows(false)) SetStatus(NuvioNativeLastError());
                } else {
                    if(g_sourceTransport[g_sourceCursor]==4){SetStatus("Source could not be resolved. Refresh or choose another.");break;}
                    if(g_sourceFailed[g_sourceCursor]==2){SetStatus("Incompatible video format. Choose another source.");break;}
                    NuvioPlaybackSource source;
                    const StreamCompat compat=SourceCompatibility(g_sourceRows[g_sourceCursor]);
                    const StreamTier tier=SourceTier(g_sourceRows[g_sourceCursor]);
                    if(!NuvioNativePlaybackSource(g_sourceMap[g_sourceCursor],&source)) {
                        Log::Write("Playback source rejected: %s",NuvioNativeLastError());
                        SetStatus(NuvioNativeLastError());
                        if(compat.support==STREAM_UNSUPPORTED)
                            CopyField(g_sourceError,sizeof(g_sourceError),NuvioNativeLastError());
                    }
                    else if(tier!=TIER_PLAY) {
                        SetStatus("Only sources up to 720p are supported.");
                    }
                    else if(compat.support==STREAM_UNSUPPORTED&&source.prepareBody.empty()) {
                        std::sprintf(g_sourceError,"%s (%s)",UnsupportedMessage(),compat.reason);
                    }
                    else if(source.url.find("magnet:?")==0&&!g_p2pEnabled&&g_sourceTransport[g_sourceCursor]!=2)
                        SetStatus(NuvioTranslate("Enable P2P Streaming in Settings to open torrents."));
                    else {
                        std::string key,path;
                        if(source.url.find("magnet:?")==0&&MagnetKey(source.url,key)&&FindDownloaded(key,path)){
                            source.url=path;source.prepareBody.clear();source.headers.clear();
                        }
                        if(!g_player) {g_player=new FFPlayer;if(!g_player->Startup(device)){delete g_player;g_player=NULL;}}
                        if(!g_player)SetStatus(NuvioTranslate("Could not start decoder or audio."));
                        else {
                            gui.ClearPosters();gui.ClearBackdrop();
                            std::vector<std::string> urls;urls.push_back(source.url);
                            std::vector<std::wstring> labels;labels.push_back(L"Nuvio");
                            g_playingTorrent=source.url.find("magnet:?")==0;
                            g_playerTitle="";
                            for(int i=0;i<g_catalog.count;++i)if(!std::strcmp(g_catalog.items[i].imdbId,g_sourceId)){g_playerTitle=g_catalog.items[i].title;break;}
                            if(g_playerTitle.empty())g_playerTitle=g_sourceId;
                            if(g_sourceEpisode>=0&&!g_episodeTitle.empty())g_playerTitle+=" - "+g_episodeTitle;
                            Log::Write("Open source: kind=%s converter=%d extraHeaders=%d",
                                g_playingTorrent?"magnet":source.url.find("https://")==0?"https":
                                source.url.find("://")==std::string::npos?"local-file":"http",
                                source.prepareBody.empty()?0:1,source.headers.empty()?0:1);
                            double resume=NuvioNativeBeginWatching(g_sourceId,g_sourceEpisode);
                            ResetBenchmark();g_player->Open(urls,labels,source.headers,resume,0,0,source.prepareBody);
                            app.screen=NUVIO_SCREEN_PLAYER;g_playerInputAt=GetTickCount();g_playerReadyAt=0;
                        }
                    }
                }
            }
            break;
        }

        case NUVIO_SCREEN_SEARCH: {
            if (!app.searchActive) app.searchActive = true;
            if (bUp) NuvioKeyboardMove(&app, 0, -1);
            if (bDown) NuvioKeyboardMove(&app, 0, 1);
            if (bLeft) NuvioKeyboardMove(&app, -1, 0);
            if (bRight) NuvioKeyboardMove(&app, 1, 0);
            int key = bA ? NuvioKeyboardPress(&app) : NUVIO_KEY_NONE;
            if (bX) NuvioKeyboardBackspace(&app);
            if (bY) NuvioKeyboardSpace(&app);
            if (bShift) NuvioKeyboardToggleShift(&app);
            if (bB || key == NUVIO_KEY_CANCEL) NuvioBack(&app);
            else if (bStart || key == NUVIO_KEY_DONE) {
                CopyField(app.searchQuery, sizeof(app.searchQuery), app.textBuffer);
                if (app.searchQuery[0]) {
                    NuvioSearchSubmit(&app);
                    NuvioCatalogClear(&g_catalog); gui.ClearPosters(); gui.ClearBackdrop();
                    ReloadCatalog(gui, bridgeIp, 0, 1, app.searchQuery);
                }
            }
            break;
        }

        default: {
            if(app.screen==NUVIO_SCREEN_DETAILS&&bY&&app.selectedCatalogIndex>=0&&app.selectedCatalogIndex<g_catalog.count) {
                if(!NuvioNativeRemoveProgress(g_catalog.items[app.selectedCatalogIndex].imdbId))SetStatus(NuvioNativeLastError());
                else SetStatus(NuvioTranslate("Watch progress cleared."));
                g_watchDirty=true;
                break;
            }
            if (app.screen == NUVIO_SCREEN_SETTINGS && bY) {
                app.settingsCategory=0;app.settingsCategoriesFocused=false;
                app.sidebarFocused=false;app.screen=NUVIO_SCREEN_ACCOUNT;
                break;
            }
            const int rowCount = app.screen == NUVIO_SCREEN_SETTINGS ? NuvioSettingsItemCount(app.settingsCategory) :
                app.screen==NUVIO_SCREEN_DISCOVER?(DiscoverCount(app,g_catalog)+4)/5:NuvioCatalogRowCount(&g_catalog);
            if (bLeft) NuvioMoveHorizontal(&app, -1);
            if (bRight) NuvioMoveHorizontal(&app, 1);
            if (bUp) NuvioMoveVertical(&app, -1, rowCount);
            if (bDown) NuvioMoveVertical(&app, 1, rowCount);
            if (g_catalog.railCount && app.screen != NUVIO_SCREEN_SETTINGS && app.screen!=NUVIO_SCREEN_DISCOVER && !app.sidebarFocused) {
                const int rail = app.selectedRow < g_catalog.railCount ? app.selectedRow : 0;
                const int count = g_catalog.rails[rail].count;
                if (app.selectedColumn >= count) app.selectedColumn = count > 0 ? count - 1 : 0;
            }
            if(app.screen==NUVIO_SCREEN_DISCOVER && !app.sidebarFocused) {
                if(app.selectedColumn>4)app.selectedColumn=4;
                while(app.selectedColumn>0&&DiscoverItem(app,g_catalog,app.selectedRow*5+app.selectedColumn)<0)--app.selectedColumn;
            }
            if (bB) NuvioBack(&app);
            if(bA&&app.screen==NUVIO_SCREEN_LIBRARY&&!app.sidebarFocused) {
                int ix=NuvioCatalogIndexForRow(&g_catalog,app.selectedRow,app.selectedColumn);
                if(ix>=0&&ix<g_catalog.count&&!std::strncmp(g_catalog.items[ix].imdbId,"local:",6)) {
                    int n=std::atoi(g_catalog.items[ix].imdbId+6);
                    if(n>=0&&n<(int)g_localDownloads.size()) {
                        const LocalDownload &d=g_localDownloads[n];
                        if(ClassifyTier(d.title)==TIER_HIDDEN){SetStatus("Convert this file to compatible H.264 720p first.");break;}
                        if(!g_player){g_player=new FFPlayer;if(!g_player->Startup(device)){delete g_player;g_player=NULL;}}
                        if(g_player) {
                            std::vector<std::string> urls;urls.push_back(d.path);
                            std::vector<std::wstring> labels;labels.push_back(L"Local video");
                            g_playerTitle=d.title;g_playingTorrent=false;g_localPlaying=true;
                            gui.ClearPosters();gui.ClearBackdrop();
                            ResetBenchmark();g_player->Open(urls,labels,"",0,0,0,"");
                            app.screen=NUVIO_SCREEN_PLAYER;g_playerInputAt=GetTickCount();g_playerReadyAt=0;
                        } else SetStatus("Could not start local player.");
                    }
                    break;
                }
            }
            if (bA) NuvioSelect(&app,
                (app.screen == NUVIO_SCREEN_HOME || app.screen == NUVIO_SCREEN_DISCOVER)
                ? FocusedMovieIndex(app, g_catalog)
                : NuvioCatalogIndexForRow(&g_catalog, app.selectedRow, app.selectedColumn));

            if (bA && app.screen == NUVIO_SCREEN_DETAILS && lastScreen == NUVIO_SCREEN_DETAILS &&
                app.selectedCatalogIndex >= 0 && app.selectedCatalogIndex < g_catalog.count) {
                const NuvioCatalogItem &title = g_catalog.items[app.selectedCatalogIndex];
                CopyField(g_sourceId,sizeof(g_sourceId),title.imdbId);
                g_sourceEpisode = -1;g_episodeTitle.clear();
                g_season=NuvioNativeResumeSeason(g_sourceId);
                DrawScreen(gui,app,g_catalog,online);
                if (LoadSourceRows(title.type == 'S')) app.screen = NUVIO_SCREEN_SOURCES;
                else SetStatus(NuvioNativeLastError());
            }
            // X saves the selected title on the actual Nuvio cloud profile.
            if (bX && app.screen == NUVIO_SCREEN_DETAILS) {
                if (g_account.state != ACCOUNT_SIGNED_IN)
                    SetStatus("Sign in to your Nuvio account to save titles.");
                else if (AddToCloudLibrary(bridgeIp, app, g_catalog))
                    SetStatus(NuvioTranslate("Saving to library..."));
                else SetStatus("Save failed. Check Nuvio connectivity and try again.");
            } else if (bX && networkReady && app.screen != NUVIO_SCREEN_DETAILS) {
                ReloadCatalog(gui, bridgeIp, currentCatalogPage,
                    app.screen == NUVIO_SCREEN_SEARCH_RESULTS ? 1 : app.screen == NUVIO_SCREEN_LIBRARY ? 2 : 0, app.searchQuery, true);
                posterPasses = 0;
            }

            // Y - search
            if (bY && app.screen==NUVIO_SCREEN_DISCOVER) {
                NuvioSetCatalogMode(&app,(NuvioCatalogMode)((app.catalogMode+1)%3));
            } else if (bY || (bStart && app.screen==NUVIO_SCREEN_DISCOVER)) {
                if (app.screen != NUVIO_SCREEN_SEARCH) NuvioOpenScreen(&app, NUVIO_SCREEN_SEARCH);
                else NuvioSearchSubmit(&app);
            }

            // Shoulders - next / previous catalog page
            if ((pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) && networkReady && online && (app.screen == NUVIO_SCREEN_HOME || app.screen == NUVIO_SCREEN_DISCOVER)) {
                ++currentCatalogPage;
                if (!ReloadCatalog(gui, bridgeIp, currentCatalogPage)) --currentCatalogPage;
                posterPasses = 0;
            }
            if ((pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) && networkReady && online && currentCatalogPage > 0 && (app.screen == NUVIO_SCREEN_HOME || app.screen == NUVIO_SCREEN_DISCOVER)) {
                --currentCatalogPage;
                if (!ReloadCatalog(gui, bridgeIp, currentCatalogPage)) ++currentCatalogPage;
                posterPasses = 0;
            }
            break;
        }
        }

        // ---- Screen transitions ----
        if (app.screen != lastScreen) {
            // Never replay a button from a previous screen at a new keyboard key.
            g_deferredButtons=0;
            if (!(lastScreen == NUVIO_SCREEN_ADD_ADDON && app.screen == NUVIO_SCREEN_ADDONS)&&lastScreen!=NUVIO_SCREEN_PLAYER)
                g_status[0] = '\0';

            // Native plugins can be configured locally on the Xbox.
            if (app.screen == NUVIO_SCREEN_ADDONS && lastScreen != NUVIO_SCREEN_ADD_ADDON) {
                if (networkReady && RefreshAddons(bridgeIp)) {
                    // list is now live
                } else {
                    g_addons.fromCloud = 0;
                }
            }

            if (app.screen == NUVIO_SCREEN_SEARCH) NuvioKeyboardBegin(&app, NUVIO_KEYBOARD_SEARCH, app.searchQuery);
            if (app.screen == NUVIO_SCREEN_LIBRARY && lastScreen != NUVIO_SCREEN_DETAILS) {
                NuvioCatalogClear(&g_catalog); gui.ClearPosters(); gui.ClearBackdrop();
                std::string local=LocalDownloadRows();NuvioCatalogLoadText(&g_catalog,local.c_str(),(int)local.size());
                if(networkReady)ReloadCatalog(gui, bridgeIp, 0, 2);
            }
            if ((app.screen == NUVIO_SCREEN_HOME || app.screen == NUVIO_SCREEN_DISCOVER) &&
                lastScreen != NUVIO_SCREEN_DETAILS && lastScreen != NUVIO_SCREEN_HOME &&
                lastScreen != NUVIO_SCREEN_DISCOVER && lastScreen != NUVIO_SCREEN_PROFILE) {
                NuvioCatalogClear(&g_catalog); gui.ClearPosters(); gui.ClearBackdrop();
                ReloadCatalog(gui, bridgeIp, 0);
            }

            // Leaving the plugin list after changes: rebuild the catalog from enabled plugins.
            if(app.screen==NUVIO_SCREEN_HOME&&lastScreen==NUVIO_SCREEN_DETAILS&&g_watchDirty) {
                ReloadCatalog(gui,bridgeIp,0);g_watchDirty=false;
            }
            if (lastScreen == NUVIO_SCREEN_ADDONS && app.screen == NUVIO_SCREEN_SETTINGS &&
                catalogDirty && networkReady) {
                SetStatus("");
                DrawScreen(gui, app, g_catalog, online);
                ReloadCatalog(gui, bridgeIp, 0);
                currentCatalogPage = 0;
                posterPasses = 0;
                catalogDirty = false;
            }
            lastScreen = app.screen;
        }

        if(app.screen==NUVIO_SCREEN_SOURCES&&!g_episodePicker&&!g_artThread&&!g_catalogLoading)
            for(int k=0;k<g_sourceCount;++k)if(!g_sourceTransport[k])SourceTransport(k);
        if(!NuvioPerformance::Current().lightUI&&app.screen==NUVIO_SCREEN_HOME&&FeaturedRail(g_catalog,app.selectedRow)&&!app.sidebarFocused&&
           !g_artThread&&!g_catalogLoading&&GetTickCount()-g_heroAdvanceAt>12000&&GetTickCount()-g_lastInputAt>12000) {
            app.selectedColumn=(app.selectedColumn+1)%g_catalog.rails[app.selectedRow].count;
            g_heroAdvanceAt=GetTickCount();
        }
        if(networkReady&&!g_logoutPending)ScheduleArtwork(gui,app,g_catalog);
        DrawScreen(gui, app, g_catalog, online);

        DWORD frameTime = GetTickCount() - lastFrameTime;
        if (frameTime < 16) Sleep(16 - frameTime);
        lastFrameTime = GetTickCount();
    }

    if (g_catalogThread) { WaitForSingleObject(g_catalogThread, INFINITE); CloseHandle(g_catalogThread); }
    if(g_artThread){WaitForSingleObject(g_artThread,INFINITE);CloseHandle(g_artThread);}
    NuvioHttpFree(&g_artReply);
    NuvioHttpFree(&g_catalogReply); NuvioHttpFree(&g_addonReply);
    if(g_addonBenchmark)FinishAddonBenchmark(app,false,true,"app exit during movie test");
    if(g_player){EndPlaybackReport("app-exit");if(!g_localPlaying&&!g_player->Failed())NuvioNativeSaveProgress(g_player->Position(),g_player->Duration());delete g_player;g_player=NULL;}
    NuvioDiagnostics::Shutdown();
    NuvioNetworkShutdown();
    gui.Shutdown();
    device->Release();
    graphics->Release();
    return 0;
}