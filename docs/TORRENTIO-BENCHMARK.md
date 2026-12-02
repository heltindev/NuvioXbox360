# Torrentio movie benchmark — UI8.9

In **Settings > Media > Performance & Streaming > Benchmark**, select
**Run all available tests**. After the local diagnostics, the application:
1. Reads the public Torrentio manifest at https://torrentio.strem.fun/manifest.json.
2. Requests sources for **Sintel (2010), IMDb tt1727587**.
3. Filters for an explicitly identified H.264 source within the selected
   resolution limit, preferring an AAC/MP4 hint. At most two candidates are tried.
4. Opens the result in the real FFPlayer renderer/audio/torrent path.
5. Measures 60 seconds outside buffering, with a 180-second wall-clock deadline.
6. Stops, frees player resources, returns to Benchmark and automatically appends
   the complete report/checkpoint to the existing **log.txt**.

**Export is automatic on completion, failure, offline/no-source paths and
cancellation.** The manual export button remains available. Every log write is
closed/flushed, and no upload is performed. B cancels the movie sample.
The usual detailed playback/startup/buffering/FPS/queue/RAM/input logs are included.

This is a temporary public add-on probe, not a cloud add-on installation:
it does not change enabled add-ons, install providers in the account, use debrid
credentials or write test viewing progress into Continue Watching/library.
The test title/source ID is fixed to Sintel, not a randomly selected commercial
movie. It respects the selected maximum resolution, including Economy/480p.
If no eligible sources exist, that is recorded as a failure, not a successful
playback test. A returned source is still validated by the container/decoder.

The sample passes only after 60 measured non-buffering wall seconds, at least
100 presented frames and at least 55 seconds of media time. This means the
sample played, not that smoothness, subjective A/V sync, every source or the
whole movie has been validated. Performance counters and errors remain in the log.
Missing peers, TLS/network errors, unsupported media and deadlines produce a
failed report automatically; they are not replaced by an unrelated HTTP source.

## Provenance

Torrentio's developer identifies torrentio.strem.fun as the official service:
https://github.com/TheBeastLT/torrentio-scraper/issues/431
The torrentio.org configurator link redirects to this service; its HTML homepage
is not a Stremio manifest endpoint. The test requests the public manifest/stream
endpoints directly with a browser-compatible User-Agent and no authentication.

Sintel: Blender Foundation / durian.blender.org, Creative Commons Attribution 3.0.
https://durian.blender.org/about/
https://wiki.creativecommons.org/Sintel
The player displays attribution during the test. No film is bundled in the XEX.
At development time the public PC-side request returned 33 Sintel sources,
including a 720p x264/AAC MP4 candidate. That does not prove Xbox connectivity
or stable peer availability.

## Validation and distribution

Portable source-selection tests cover malformed manifests/responses, compatibility,
file index zero and tracker encoding. The mocked runner checks movie handoff,
deferred completion until playback finishes, automatic export, offline/manifest
failure/no-source cases and cancellation. Existing diagnostic/log tests remain
applicable. Physical-console movie playback is still pending.
See UI89-VALIDATION.json for the XDK build and hash.

The executable is compiled to VisualStudio2010/Release/NUVIO.xex. No release,
version tag or ZIP package is created by this change.