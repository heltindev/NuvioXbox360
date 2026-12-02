#pragma once
// One append-only text report. Each write is flushed/closed before returning.
namespace Log {
    void Open(const char *path);
    void Write(const char *fmt,...);
    const char *Path();
    bool Healthy();
    bool Full();
    // Deprecated: unified reporting deliberately uses one file.
    bool AddMirror(const char *path);
    void SetRemote(const char *ip,int port);
}