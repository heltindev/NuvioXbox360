# NUVIO for Xbox 360

## UI8.5 development - staged reliability and navigation fixes

December 1, 2026: the maintainer reports smooth 720p playback after startup, with
some sources still failing to open. The inspected UI8.3 log distinguishes a
successful H.264/AAC start from failures with no connected TCP peers or video data.

- Refresh cloud add-on flags before source discovery; interleave compatible
  results so one provider cannot hide later providers such as Brazuca.
- Try new DHT peers in smaller batches, reuse verified torrent metadata, request
  smaller poster images and preserve/retry profile photos through playback.
- Select series seasons with LB/RB; retain explicit indexes for later episodes.
- Local per-account/profile Continue Watching, progress bars, episode resume and
  Y on Details to start over. This history is not synchronized to other devices.
- English by default; Settings > Appearance > Language enables Portuguese (Brazil).

Implementation, bounds and test evidence: [UI8.5 changes](docs/UI85-IMPLEMENTATION.md),
[validation](docs/UI85-VALIDATION.json), [hardware checklist](docs/UI85-HARDWARE-ACCEPTANCE.md).
The new XEX still needs console testing; real provider availability and startup
speed are not established by host tests. Published alpha.3 remains unchanged.

Experimental, unofficial native media client for Xbox 360 RGH/JTAG. Published release: **v0.1.0-alpha.3 / UI8.1**.

**Development milestone (December 1, 2026): 720p video playback reported working on a physical Xbox 360.** Native 1080p playback still fails. The latest UI8.1 hardware log recorded 77 dropped frames out of 1,827 decoded (~4.2%), repeated buffer starvation and peer metadata failures. Stable playback across formats and sources remains a goal. Published alpha.3 is older than these development builds.

## UI8.3 development update ? December 1, 2026

- Back navigation stops at Home; profile selection is accessed deliberately through Settings.
- Startup validates the saved session on a neutral restoration screen. QR pairing is started only if no valid saved session remains. Temporary connection errors preserve the session and offer Retry.
- Source cards distinguish Watch, Download, Play local, Saved, Unavailable, and previously failed sources. High-resolution compatible torrents are download-only.
- Actual resolution is checked by the decoder; videos above 720p are rejected rather than decoded slowly.
- Torrent metadata discovery retries previously reachable peers once, within a bounded extra 15-second window. Missing seeders, unsupported protocols and invalid media can still fail.
- Core navigation and mocked cloud restoration tests passed; Xbox Release build and opcode audit passed. Hardware rendering, startup and playback still require validation. No new binary release.

## UI8.4 development update - streaming only

- Removed movie download actions, queue, progress, cancellation and background file writer.
- Hide known sources above 720p and incompatible formats; unknown formats are verified at playback.
- Existing local videos remain readable; no user files are deleted.
- One deployment executable: NUVIO.xex. Rename it to default.xex on the console only if required for Aurora scanning.
- Native 1080p remains unsupported by the current build.

## Current capabilities and next targets

| Feature | Status |
|---|---|
| Native H.264 720p streaming | Initial physical-console success; stability and frame-drop improvements pending |
| Native BitTorrent | Experimental transport for enabled, user-installed stream add-ons only; no bundled Torrentio provider |
| 1080p / 4K native playback | Blocked in UI8.4; native 1080p is not validated |
| HEVC/x265 and 10-bit filtering | Implemented locally using title and available structured metadata; runtime validation still needed |
| QR login, profiles, catalog and search | Implemented; initial local login and settings visual refinements |
| Catalog and artwork RAM cache | Local improvements: 30-minute freshness window, six catalog entries and stale catalog fallback on failed addon requests |
| Persistent disk cache | UI8.2: bounded anonymous official catalog and public TMDB artwork cache; full account-scoped cache pending |
| Local library | Existing local files remain playable if compatible; no new downloads |
| Aurora recognition | UI8.2: explicit project-local Title ID and default.xex output; hardware scanning pending |
| Subtitles and additional audio codecs | Planned |

**Development snapshot (UI8.2, December 1, 2026):** experimental code updates for catalog latency, playback buffering, local downloads and Aurora recognition. No new binary release or hardware validation yet.

## Download and install

1. Download the available `NUVIO.xex` from [Releases](https://github.com/heltindev/NuvioXbox360/releases).
2. For UI8.4 source builds, copy only the generated `NUVIO.xex` (rename to `default.xex` on the Xbox if required for Aurora scanning) to a writable folder such as `Hdd1:\Apps\Nuvio\`. Add the parent Apps folder to Aurora > Content > Manage Paths and rescan; choose the Homebrew/Applications filter. Older releases can still be launched manually through XeXMenu.
3. Sign in through the official QR flow and select a profile.

Published release marker: `Xbox UI8.1 - 01.12.2026`. Development marker: `Xbox UI8.5 - 01.12.2026`. Homebrew Title ID: `4E560360` (project-local; Aurora detection still requires verification). Prefer H.264/AVC 8-bit SDR up to 720p with AAC stereo for playback. Use only media and torrents you are authorized to access.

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

### P1 - Streaming-only policy (UI8.4)

- [x] Query enabled, user-installed streaming add-ons only.
- [x] Remove movie download queue and file writer.
- [x] Keep existing local videos without deleting user files.
- [ ] Verify streaming stability on physical hardware.

### P1 — Source compatibility and conversion

- [x] Hide known HEVC/H.265/x265 and 10-bit sources using available title and structured metadata (local).
- [x] Hide known AV1, VP9, HDR and DRM sources from the default source list (local).
- [x] Hide known resolutions above 720p from the source list (UI8.4).
- [x] Add core tests for resolution tiers and incompatible formats (local).
- [ ] Verify actual codec, bit depth and resolution at runtime; test missing or misleading metadata.
- [ ] Integrate optional [PC conversion](docs/TRANSCODING.md) to H.264 8-bit SDR 720p/AAC with clear status and local-file playback.
- [ ] Investigate native 1080p performance in a separate experimental build. No native 4K playback claim.

### P1 — Nuvio-style interface

- [x] Existing QR sign-in, profile selection, home, catalog, search, details and settings flows.
- [x] Initial login/QR panel and settings card refinements based on Nuvio theme references (local).
- [ ] Complete shared theme tokens, typography, spacing, focus indicators and reusable components.
- [ ] Finish redesign of login/QR, profile selection, home/sidebar, catalog, search/keyboard, details and source selection.
- [ ] Finish player and all settings categories.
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

- [x] Generate `NUVIO.xex` with project-local Title ID `4E560360` for Aurora scanning.
- [ ] Verify Aurora Homebrew/Applications recognition and display name/cover on real hardware.

- [ ] Complete subtitles and audio-track selection/validation.
- [ ] Investigate GPU-assisted H.264 decoding.
- [ ] Evaluate Vorbis/Opus, TLS 1.3 and PIN support.

Local reference materials are organized under `REFERENCIANUVIO/` (not distributed). Desktop design is a visual reference, not an instruction to publish recovered proprietary code. See [roadmap](ROADMAP.md), [detailed checklist](docs/CHECKLIST.md), [known issues](docs/KNOWN_ISSUES.md), [playback follow-up](docs/PLAYBACK-FOLLOWUP.md), [desktop audit](docs/DESKTOP-REVERSE-ENGINEERING.md) and [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).

## Build

Requires **Visual Studio 2010 and Xbox 360 XDK**. Run `VisualStudio2010/BUILD-RELEASE.cmd`; output: `VisualStudio2010/Release/NUVIO.xex` (the only deployment executable). See [development](docs/DEVELOPMENT.md).

Independent, unofficial project. Includes GPL components; see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
