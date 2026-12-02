# NUVIO for Xbox 360

Experimental, unofficial native media client for Xbox 360 RGH/JTAG. Published release: **v0.1.0-alpha.3 / UI8.1**.

**Development milestone (December 1, 2026): 720p video playback reported working on a physical Xbox 360.** Native 1080p playback still fails. The latest UI8.1 hardware log recorded 77 dropped frames out of 1,827 decoded (~4.2%), repeated buffer starvation and peer metadata failures. Stable playback across formats and sources remains a goal. Published alpha.3 is older than these development builds.

## UI8.3 development update ? December 1, 2026

- Back navigation stops at Home; profile selection is accessed deliberately through Settings.
- Startup validates the saved session on a neutral restoration screen. QR pairing is started only if no valid saved session remains. Temporary connection errors preserve the session and offer Retry.
- Source cards distinguish Watch, Download, Play local, Saved, Unavailable, and previously failed sources. High-resolution compatible torrents are download-only.
- Actual resolution is checked by the decoder; videos above 720p are rejected rather than decoded slowly.
- Torrent metadata discovery retries previously reachable peers once, within a bounded extra 15-second window. Missing seeders, unsupported protocols and invalid media can still fail.
- Core navigation and mocked cloud restoration tests passed; Xbox Release build and opcode audit passed. Hardware rendering, startup and playback still require validation. No new binary release.

## Current capabilities and next targets

| Feature | Status |
|---|---|
| Native H.264 720p streaming | Initial physical-console success; stability and frame-drop improvements pending |
| Native BitTorrent | Experimental transport for enabled, user-installed stream add-ons only; no bundled Torrentio provider |
| Integrated 720p / 1080p / eligible 4K downloads | Local experimental build; one active download and up to eight queued jobs |
| Download progress and cancellation | Implemented locally; percentage, downloaded/total MB, queue count and active-job cancellation |
| 1080p / 4K native playback | Not validated; download only, conversion required for the current player |
| HEVC/x265 and 10-bit filtering | Implemented locally using title and available structured metadata; runtime validation still needed |
| QR login, profiles, catalog and search | Implemented; initial local login and settings visual refinements |
| Catalog and artwork RAM cache | Local improvements: 30-minute freshness window, six catalog entries and stale catalog fallback on failed addon requests |
| Persistent disk cache | UI8.2: bounded anonymous official catalog and public TMDB artwork cache; full account-scoped cache pending |
| Download library | UI8.2: completed local downloads appear in My Library; compatible files can play locally |
| Aurora recognition | UI8.2: explicit project-local Title ID and default.xex output; hardware scanning pending |
| Subtitles and additional audio codecs | Planned |

**Development snapshot (UI8.2, December 1, 2026):** experimental code updates for catalog latency, playback buffering, local downloads and Aurora recognition. No new binary release or hardware validation yet.

## Download and install

1. Download the available `NUVIO.xex` from [Releases](https://github.com/heltindev/NuvioXbox360/releases).
2. For UI8.2 source builds, copy only the generated `default.xex` to a writable folder such as `Hdd1:\Apps\Nuvio\`. Add the parent Apps folder to Aurora > Content > Manage Paths and rescan; choose the Homebrew/Applications filter. Older releases can still be launched manually through XeXMenu.
3. Sign in through the official QR flow and select a profile.

Published release marker: `Xbox UI8.1 - 01.12.2026`. Development marker: `Xbox UI8.2 - 01.12.2026`. Homebrew Title ID: `4E560360` (project-local; Aurora detection still requires verification). Prefer H.264/AVC 8-bit SDR up to 720p with AAC stereo for playback. Use only media and torrents you are authorized to access.

## Development checklist

Checked items describe completed implementation or explicitly reported validation, not a guarantee of stability. Items marked **local** are present in the development workspace and are not necessarily available in the published release or public source.

### P0 — Playback stability and validation

- [x] Increase bounded compressed-video/audio queues and PCM buffers; add torrent startup preroll and bounded rebuffering after audio starvation (UI8.2).
- [x] Prevent repeated seeks while buffering (UI8.2).
- [ ] Verify whether buffering changes reduce 720p stalls and dropped frames on Xbox hardware. Low-throughput or unavailable peers can still fail.

- [x] Initial 720p playback on physical Xbox 360 (maintainer report).
- [x] Preserve the previous local executable before experimental changes.
- [x] Build the updated local Xbox 360 XEX successfully (December 1, 2026).
- [x] Pass native core tests, including new source-tier tests; executable audit: zero forbidden opcode hits.
- [ ] Retest 480p/720p H.264 8-bit SDR with AAC using authorized local files, HTTP and torrents.
- [ ] Diagnose the reported ~11% dropped frames, measure RAM usage and validate A/V synchronization.
- [ ] Validate long sessions, pause, seeking, cancellation, network recovery and repeatability.
- [ ] Test the new experimental XEX on physical hardware and synchronize reviewed source changes before publishing a new release.

### P1 — Integrated torrent downloads

- [x] Query only enabled, user-installed streaming add-ons; no hardcoded Torrentio provider.
- [x] List completed downloads in My Library and keep partial files hidden; use FATX-safe directory components (UI8.2).
- [ ] Verify completed downloads and local playback on hardware. Local files are console-wide and are not synced to cloud profiles.

- [x] Native background magnet download to `game:\Downloads` (local).
- [x] In-memory queue with one active job and up to eight pending jobs (local).
- [x] Download action for eligible 720p, 1080p and 4K torrent sources (local).
- [x] Progress bar, percentage, downloaded/total MB and pending queue count (local).
- [x] Cancel the active download and detect already downloaded files (local).
- [x] Reject files exceeding the conservative 4 GiB single-file limit and avoid overwriting completed files (local).
- [ ] Dedicated Downloads screen with job list, completed files and individual queue controls.
- [ ] Download speed, ETA, peers, retry, pause/resume and durable resume after restart.
- [ ] HDD/USB destination selection, free-space checks, interrupted-write recovery and filesystem-specific limits.
- [ ] Validate piece integrity, sustained throughput, peer recovery and complete downloads on Xbox hardware.

### P1 — Source compatibility and conversion

- [x] Hide known HEVC/H.265/x265 and 10-bit sources using available title and structured metadata (local).
- [x] Hide known AV1, VP9, HDR and DRM sources from the default source list (local).
- [x] Separate 720p playback/download from eligible 1080p/4K download-only sources (local).
- [x] Add core tests for resolution tiers and incompatible formats (local).
- [ ] Verify actual codec, bit depth and resolution at runtime; test missing or misleading metadata.
- [ ] Integrate optional [PC conversion](docs/TRANSCODING.md) to H.264 8-bit SDR 720p/AAC with clear status and local-file playback.
- [ ] Investigate native 1080p performance independently of the download system. No native 4K playback claim.

### P1 — Nuvio-style interface

- [x] Existing QR sign-in, profile selection, home, catalog, search, details and settings flows.
- [x] Initial login/QR panel and settings card refinements based on Nuvio theme references (local).
- [ ] Complete shared theme tokens, typography, spacing, focus indicators and reusable components.
- [ ] Finish redesign of login/QR, profile selection, home/sidebar, catalog, search/keyboard, details and source selection.
- [ ] Finish player, dedicated Downloads screen and all settings categories.
- [ ] Validate controller navigation, safe areas, readability and visual consistency on a physical Xbox.

### P1 — Catalog and artwork cache

- [x] Reduce home catalog page size from eight to four categories; avoid clearing caches when cloud add-ons are unchanged.
- [x] Store anonymous official catalog rails (2-hour TTL) and public TMDB artwork (24-hour TTL) in bounded on-disk cache slots (UI8.2).
- [x] Explicit home refresh bypasses catalog freshness; private add-on URLs, credentials and search terms are excluded from disk cache.
- [ ] Measure cold/warm startup time on hardware and complete per-account disk cache, background refresh and clear-cache settings.

- [x] Existing in-memory catalog and image caches.
- [x] Extend cache freshness from five to 30 minutes and catalog capacity from three to six entries (local).
- [x] Reuse matching stale RAM catalog data if addon catalog requests fail (local).
- [ ] Extend the bounded public disk cache to an explicitly account/profile-scoped catalog cache.
- [ ] Show cached catalog immediately after restart and refresh in the background without clearing the visible catalog.
- [ ] Scope disk cache by account/profile/add-on configuration and query; exclude credentials and private URLs.
- [ ] Implement disk limits, eviction, atomic writes, corruption recovery, manual refresh and clear-cache settings.
- [ ] Test cold startup, offline behavior, profile changes and invalidation.

### P2 — Additional media and system features

- [x] Generate `default.xex` with project-local Title ID `4E560360` for Aurora scanning.
- [ ] Verify Aurora Homebrew/Applications recognition and display name/cover on real hardware.

- [ ] Complete subtitles and audio-track selection/validation.
- [ ] Investigate GPU-assisted H.264 decoding.
- [ ] Evaluate Vorbis/Opus, TLS 1.3 and PIN support.

Local reference materials are organized under `REFERENCIANUVIO/` (not distributed). Desktop design is a visual reference, not an instruction to publish recovered proprietary code. See [roadmap](ROADMAP.md), [detailed checklist](docs/CHECKLIST.md), [known issues](docs/KNOWN_ISSUES.md), [playback follow-up](docs/PLAYBACK-FOLLOWUP.md), [desktop audit](docs/DESKTOP-REVERSE-ENGINEERING.md) and [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).

## Build

Requires **Visual Studio 2010 and Xbox 360 XDK**. Run `VisualStudio2010/BUILD-RELEASE.cmd`; outputs: `VisualStudio2010/Release/NUVIO.xex` and `VisualStudio2010/Release/default.xex` (identical binaries). See [development](docs/DEVELOPMENT.md).

Independent, unofficial project. Includes GPL components; see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
