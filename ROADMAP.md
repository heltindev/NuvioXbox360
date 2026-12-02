# Roadmap

## Current development snapshot - UI8.5

The local implementation now includes refreshed enabled-provider flags, fair
source aggregation, smaller poster requests, persistent avatar textures, season
selection, local Continue Watching and an English/Portuguese UI setting.
See [implementation](docs/UI85-IMPLEMENTATION.md) and
[pending console acceptance](docs/UI85-HARDWARE-ACCEPTANCE.md).

UI8.4 superseded the download prototype below with streaming-only playback up to
720p; no download queue is active. Public TMDB artwork and anonymous official
catalog rails have a bounded disk cache. Full account-scoped persistent catalog
cache and hardware validation remain pending. Earlier planning sections below
are retained for context; these current policies take precedence.

## P0 — Preserve the working 720p playback baseline

- [x] Initial physical-console 720p playback reported by maintainer (December 1, 2026).
- [ ] Repeat authorized local-file, HTTP and torrent tests; diagnose the reported ~11% dropped frames, measure free RAM, A/V sync and prolonged playback.
- [ ] Validate seeking, pause, cancellation, network recovery and repeatability. Keep [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4) open.
- [ ] Preserve a known-good build and separate experimental builds from validated releases.

## P1 — Integrated downloads and source compatibility

Local snapshot at 21:36 has a single background magnet downloader, progress/cancel, completed-file lookup and title-based tiers (720p plays, 1080p downloads, 2K/4K/8K hidden; HEVC/x265 and 10-bit hidden). This prototype is not yet synchronized to the public source or validated on hardware. Its partial files are deleted on failure; no persistent resume or queue exists.

- [ ] Review, test and publish the local downloader and filter prototype.
- [ ] Add a Downloads screen and durable queue for authorized sources: 720p, 1080p and eligible 4K; separate Watch now, Download and Convert actions.
- [ ] Add bytes/total, percentage, speed, ETA, peers, pause/resume, retry, cancel, remove and completed-file library.
- [ ] Verify pieces before writing; persist resume state safely, use bounded memory, check free disk space and file-size limits (including FATX/FAT32 constraints); handle removable media and interrupted writes.
- [ ] Select HDD/USB destination safely and avoid overwriting existing files.
- [ ] Hide known HEVC/H.265/x265 and 10-bit from default source list; classify using structured metadata where possible, validate actual codec after opening, and handle unknown/AV1/VP9/HDR/DRM safely.
- [ ] Expose compatible 4K downloads without claiming 4K decoding. Native playback remains 720p-first; downloading 1080p does not fix decoding limitations.
- [ ] Connect optional external conversion for authorized incompatible files to 720p H.264 8-bit SDR/AAC; do not require a PC for supported native streams.
- [ ] Validate peer availability, DHT, metadata, piece recovery and sustained throughput; investigate multi-peer piece scheduling for legitimate transfers.

## P1 — Complete Nuvio-style redesign

Use local `REFERENCIANUVIO/01_Nuvio_PC/nuvio_ref/` theme tokens, QR login and profile components and `NUVIO_PC_CODIGO_FONTE/design/` visual documentation. Implement original C++ UI; preserve licenses and avoid publishing private reference files.

- [ ] Establish shared colors, typography, spacing, corner radii, focus ring, motion and responsive layout.
- [ ] Redesign login/QR and account switching, profile picker, home/sidebar, catalogs, search/keyboard, details, source picker, player and Downloads screen.
- [ ] Redesign every Settings category (appearance, layout, account, integrations, P2P/storage/cache, playback and system); show disabled features honestly.
- [ ] Maintain consistent controller focus, safe-area layout, readable text and loading, empty and error states.
- [ ] Validate QR pairing, profile switching, navigation and visual consistency on Xbox.

## P1 — Persistent catalog and artwork cache

The current catalog/image caches are in-memory only.

- [ ] Store bounded, versioned catalog/artwork cache on writable storage; load it immediately on launch or return to Home.
- [ ] Refresh expired data in background without clearing the visible catalog; retain last good data on network failure.
- [ ] Namespace by account/profile/add-on configuration and query, invalidate on account/profile/add-on changes, and exclude credentials, private URLs and tokens from persisted entries.
- [ ] Add TTL/eviction, disk limits, atomic writes, corruption recovery, manual refresh and clear-cache controls; test restart and offline behavior.

## P2 — Media and optional enhancements

- [ ] Subtitles, audio track selection and hardware tests.
- [ ] GPU-assisted H.264 investigation for native 1080p; no guarantee of feasibility or performance.
- [ ] Vorbis/Opus and TLS 1.3 when required by sources; PIN profiles and deeper desktop recovery when needed.
- [ ] Review existing implemented QR/session, cloud add-ons, catalogs, search, settings, FFmpeg/XAudio2 and torrent functionality for hardware regressions.

Native HEVC/AV1/DRM, uTP, BitTorrent v2 and IPv6 are not implemented. No delivery date or universal codec support is promised.
