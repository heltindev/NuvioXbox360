#ifndef NUVIO_NATIVE_BACKEND_H
#define NUVIO_NATIVE_BACKEND_H

struct NuvioHttpData;

// All requests run on the Xbox 360's network stack: no PC gateway is needed.
bool NuvioNativeStartup();
void NuvioNativeShutdown();
bool NuvioNativeGet(const char *path, int maxBody, NuvioHttpData *result);
const char *NuvioNativeLastError();
void NuvioNativeRejectSource(int index);
// Render thread only, while the serialized backend workers are idle.
double NuvioNativeBeginWatching(const char *id,int episode);
bool NuvioNativeSaveProgress(double seconds,double duration);
double NuvioNativeResumePosition(const char *id);
int NuvioNativeResumeSeason(const char *id);
int NuvioNativeResumePercent(const char *id);
int NuvioNativeRemainingSeconds(const char *id);
bool NuvioNativeRemoveProgress(const char *id);

#endif
