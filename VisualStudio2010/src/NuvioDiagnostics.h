#ifndef NUVIO_DIAGNOSTICS_H
#define NUVIO_DIAGNOSTICS_H
namespace NuvioDiagnostics {
    bool Start(bool networkReady,bool graphicsReady);
    void Poll();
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