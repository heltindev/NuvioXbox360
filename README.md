# NUVIO for Xbox 360

Experimental, unofficial native media client for Xbox 360 RGH/JTAG. Published release: **v0.1.0-alpha.3 / UI8.1**.

**Development milestone (December 1, 2026): 720p video playback reported working on a physical Xbox 360.** Native 1080p playback still fails; the maintainer reports approximately 11% dropped frames in a 720p log. Stable playback across formats and sources remains a goal. Published alpha.3 is older than these development builds.

## Current capabilities and next targets

| Feature | Status |
|---|---|
| Native H.264 720p streaming | Initial physical-console success; stability and frame-drop improvements pending |
| Native BitTorrent | Experimental; metadata and piece recovery implemented |
| Integrated 720p / 1080p / eligible 4K downloads | Local experimental build; one active download and up to eight queued jobs |
| Download progress and cancellation | Implemented locally; percentage, downloaded/total MB, queue count and active-job cancellation |
| 1080p / 4K native playback | Not validated; download only, conversion required for the current player |
| HEVC/x265 and 10-bit filtering | Implemented locally using title and available structured metadata; runtime validation still needed |
| QR login, profiles, catalog and search | Implemented; initial local login and settings visual refinements |
| Catalog and artwork RAM cache | Local improvements: 30-minute freshness window, six catalog entries and stale catalog fallback on failed addon requests |
| Persistent disk cache | Planned |
| Subtitles and additional audio codecs | Planned |

**Local development snapshot (December 1, 2026, 21:45 BRT):** Xbox 360 Release build succeeded, native core tests passed and the executable audit found zero forbidden instruction opcodes. These results do not establish physical-console download or playback stability. The latest local source changes and XEX have not been published in a new release.

## Download and install

1. Download the available `NUVIO.xex` from [Releases](https://github.com/heltindev/NuvioXbox360/releases).
2. Copy it to a writable USB/HDD folder and launch through Aurora or XeXMenu.
3. Sign in through the official QR flow and select a profile.

Build marker: `Xbox UI8.1 - 01.12.2026`. Prefer H.264/AVC 8-bit SDR up to 720p with AAC stereo for playback. Use only media and torrents you are authorized to access.

## Development checklist

Checked items describe completed implementation or explicitly reported validation, not a guarantee of stability. Items marked **local** are present in the development workspace and are not necessarily available in the published release or public source.

### P0 — Playback stability and validation

- [x] Initial 720p playback on physical Xbox 360 (maintainer report).
- [x] Preserve the previous local executable before experimental changes.
- [x] Build the updated local Xbox 360 XEX successfully (December 1, 2026).
- [x] Pass native core tests, including new source-tier tests; executable audit: zero forbidden opcode hits.
- [ ] Retest 480p/720p H.264 8-bit SDR with AAC using authorized local files, HTTP and torrents.
- [ ] Diagnose the reported ~11% dropped frames, measure RAM usage and validate A/V synchronization.
- [ ] Validate long sessions, pause, seeking, cancellation, network recovery and repeatability.
- [ ] Test the new experimental XEX on physical hardware and synchronize reviewed source changes before publishing a new release.

### P1 — Integrated torrent downloads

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

- [x] Existing in-memory catalog and image caches.
- [x] Extend cache freshness from five to 30 minutes and catalog capacity from three to six entries (local).
- [x] Reuse matching stale RAM catalog data if addon catalog requests fail (local).
- [ ] Persist bounded catalog and artwork caches to writable console storage.
- [ ] Show cached catalog immediately after restart and refresh in the background without clearing the visible catalog.
- [ ] Scope disk cache by account/profile/add-on configuration and query; exclude credentials and private URLs.
- [ ] Implement disk limits, eviction, atomic writes, corruption recovery, manual refresh and clear-cache settings.
- [ ] Test cold startup, offline behavior, profile changes and invalidation.

### P2 — Additional media and system features

- [ ] Complete subtitles and audio-track selection/validation.
- [ ] Investigate GPU-assisted H.264 decoding.
- [ ] Evaluate Vorbis/Opus, TLS 1.3 and PIN support.

Local reference materials are organized under `REFERENCIANUVIO/` (not distributed). Desktop design is a visual reference, not an instruction to publish recovered proprietary code. See [roadmap](ROADMAP.md), [detailed checklist](docs/CHECKLIST.md), [known issues](docs/KNOWN_ISSUES.md), [playback follow-up](docs/PLAYBACK-FOLLOWUP.md), [desktop audit](docs/DESKTOP-REVERSE-ENGINEERING.md) and [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).

## Build

Requires **Visual Studio 2010 and Xbox 360 XDK**. Run `VisualStudio2010/BUILD-RELEASE.cmd`; output: `VisualStudio2010/Release/NUVIO.xex`. See [development](docs/DEVELOPMENT.md).

Independent, unofficial project. Includes GPL components; see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
