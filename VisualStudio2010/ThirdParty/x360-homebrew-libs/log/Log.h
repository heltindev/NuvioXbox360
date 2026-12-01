#pragma once

// Timestamped log to the debug output, a file (Open) and optionally UDP (SetRemote).
namespace Log
{
    void Open( const char* path );
    void Write( const char* fmt, ... );

    // Also append every line to this file (USB/HDD copy of the log). Returns false if it cannot be created.
    bool AddMirror( const char* path );

    // Also send each line over UDP (tools\loglisten.ps1). Call after the network is up.
    void SetRemote( const char* ip, int port );
}
