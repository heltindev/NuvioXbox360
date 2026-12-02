#ifndef NUVIO_DIAGNOSTICS_H
#define NUVIO_DIAGNOSTICS_H
#include <string>
#include <vector>
namespace NuvioDiagnostics {
    bool Start(bool networkReady,bool graphicsReady);
    void Poll();
    bool TakeAddonPlayback(std::vector<std::string> &urls);
    void FinishAddonPlayback(bool success,bool wasCancelled,const char *reason);
    bool TakeAutoExport();
    bool Running();
    int Stage();
    int Passed();
    int Failed();
    int Skipped();
    bool HasResults();
    bool WasCancelled();
    void Cancel();
    void Shutdown();
    void ExportSummary(); // appends to the same log.txt; every record is closed/flushed
}
#endif