# Checklist — NuvioXbox360

Updated December 1, 2026. Initial 720p playback works according to the maintainer; general stability and 1080p remain unresolved.

The Xbox project already includes an experimental native BitTorrent client. The newer local build reportedly enables diagnostic logging; these changes are not part of the alpha.3 release. Desktop decompilation remains partial and the GPU decoder is not integrated.


## Current product priorities (December 1)

- [x] Local prototype: background single-magnet download, progress, cancel and completed-file lookup; title filter hides HEVC/x265, 10-bit and 2K/4K/8K, routes 1080p to download only. Not published or hardware-validated.
- [ ] Review and test the prototype before synchronizing it; add 720p/1080p/eligible 4K download choices, queue, persistent resume, speed/ETA, retry and completed-file management.
- [ ] Verify HDD/USB destination, available space, filesystem size limits, piece integrity and partial-file recovery.
- [ ] Hide known HEVC/H.265/x265 and 10-bit links by default using title and structured codec metadata; verify actual formats at runtime.
- [ ] Integrate optional conversion to 720p for incompatible authorized files; higher-resolution downloads do not imply native playback.
- [ ] Redesign all screens using local Nuvio desktop visual references, including QR login, profiles, home, search, source picker, player, Downloads and all Settings categories.
- [ ] Add persistent catalog and artwork cache with cached-first rendering, background refresh, TTL/eviction, account/profile/add-on scoping, atomic writes and clear-cache control.
- [ ] Improve reported 720p frame drops (~11% in maintainer report); verify audio sync, memory and long sessions.
- [ ] Prioritize subtitles; GPU decoder, extra audio codecs, TLS 1.3, PIN and broad decompiler review are secondary unless needed.

See [prioritized roadmap](../ROADMAP.md). The local reference directory is excluded from public source packages.

## 1. Priority: investigate video-loading failure

- [x] Initial 720p playback on physical hardware reported working by the maintainer (21:01 development build; source/codec details not independently verified).
- [ ] Repeat controlled 720p H.264/AAC HTTP, local-file and torrent tests; measure audio, frame drops and stability.
- [ ] Reproduce the failure and copy `errores.txt` before restarting the application (the file is recreated at startup).
- [ ] Identify the failing stage: DNS/TLS, HTTP, peers/metadata, demuxer, decoder or audio/video output.
- [ ] Audit logs and redact tokens, private headers and full private URLs, including error messages.
- [x] Identify title/metadata rejection and the explicit player resolution cap; remove these blocks experimentally. See [follow-up](PLAYBACK-FOLLOWUP.md).
- [ ] Validate cancellation, pause, seeking and A/V synchronization on hardware.

## 2. Torrentio and native BitTorrent

- [x] Locate the experimental native client in `VisualStudio2010/src/NuvioTorrent.cpp` and tests in `VisualStudio2010/tests/NuvioTorrentTests.cpp`.
- [x] Compare the PC and Xbox handling of `infoHash`, `clientResolve.infoHash`, `fileIdx` and magnets in `url`/`externalUrl` (static audit only).
- [ ] Complete the latest desktop contract comparison for default trackers and filename handling.
- [ ] Run the native torrent tests and full XDK build for the current local source snapshot.
- [x] Implement experimental parallel TCP connection attempts and expanded tracker discovery; controlled Windows torrent fixtures passed.
- [ ] Validate tracker/DHT peer discovery and metadata retrieval with authorized test sources on hardware.
- [x] Implement piece availability checks, longer unchoke wait, peer reuse and parallel TCP fallback with tracker/DHT refresh.
- [ ] Validate long reads, failure recovery and episode selection on Xbox; implement multi-peer piece downloading and buffering.
- [ ] Measure memory use, buffering and behavior with few peers.

Debrid is optional. The Windows x64 DLL cannot run on Xbox; a native client already exists and does not need to be started from scratch.

## 3. Experimental GPU H.264 decoder

- [ ] Prepare isolated integration using TubeBox360 as a reference, preserving credits and licenses.
- [ ] Keep FFmpeg for MP4/MKV demuxing and adapt H.264 packets to Annex B with SPS/PPS and timestamps.
- [ ] Integrate XAV, frame rendering, queues, threads and shutdown without interfering with the UI.
- [ ] Check dashboard video-component version dependencies and recovery from hangs.
- [x] Initial 720p playback milestone reported by maintainer.
- [ ] Diagnose 1080p failure and validate hardware acceleration, memory, smoothness and A/V sync while retaining software fallback.
- [ ] Establish safe runtime resolution/codec limits and fallback; 1080p currently fails on the console.

This integration does not add HEVC, AV1, DRM or 10-bit video.

## 4. Audio, formats and network

- [ ] Enable and test Vorbis in FFmpeg/XDK.
- [ ] Port a compatible Opus decoder or update FFmpeg with required adaptations.
- [ ] Validate add-on filters for H.264 up to 720p or configure the external converter for incompatible sources.
- [ ] Test real authorized sources and magnets through a configured TorrServer, including long files.
- [ ] Investigate providers requiring TLS 1.3; the TubeBox360 mbedTLS 2.28.8 port remains limited to TLS 1.2.

See [playback compatibility](PLAYBACK-CHECKLIST.md) and [PC conversion](TRANSCODING.md).

## 5. Desktop recovery

- [x] Identify 60 CFR failure markers across 42 files and 435 files with incomplete control-flow warnings.
- [x] Locate the failed `P2pStreamingEngine.startStreamLocked` method and recover an alternative decompiler output using Vineflower 1.10.1.
- [x] Regenerate all 42 affected files locally with no explicit decompilation-failure markers.
- [ ] Verify recovered methods against bytecode; adapt mixed Kotlin/Java output and validate compilation.
- [ ] Review the 435 files with control-flow warnings, prioritizing modules relevant to the port.
- [ ] Separate real theme colors from internal Compose bit masks.
- [ ] Use recovered contracts, tokens and routes as reference and validate each native adaptation.

See [desktop recovery audit](DESKTOP-REVERSE-ENGINEERING.md). Recovered desktop files, runtime and native DLL remain local and are not published. No complete source recovery or successful recompilation is claimed.

## 6. UI and remaining features

- [ ] Adapt remaining desktop screens to Xbox controller focus and display resolution.
- [ ] Test QR login, account/profile switching and search with real add-ons on hardware.
- [ ] Implement and validate subtitles and audio track selection.
- [ ] Complete PIN-protected profile unlocking.
- [ ] Persist catalog/image cache across sessions while respecting account/profile changes.
- [ ] Implement currently disabled settings or clearly indicate their availability.

## 7. Validation and next delivery

- [ ] Measure RAM, frame rate, buffering, stability and A/V sync during prolonged playback.
- [ ] Give the next build a distinct identifier from alpha.3.
- [ ] Run affected tests and full build with updated libraries and Xenon audit.
- [ ] Review and synchronize local diagnostic/player changes; publish matching XEX, source, notes and hashes only after validation.
- [ ] Update this checklist with implementation and test evidence.

A successful build does not establish console playback. Track [playback issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).
