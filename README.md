# NUVIO for Xbox 360

Experimental, unofficial native media client for Xbox 360 RGH/JTAG. Published release: **v0.1.0-alpha.3 / UI8.1**.

**Development milestone (December 1, 2026): 720p video playback reported working on a physical Xbox 360.** Native 1080p playback still fails; the maintainer reports approximately 11% dropped frames in a 720p log. Stable playback across formats and sources remains a goal. Published alpha.3 is older than these development builds.

## Current capabilities and next targets

| Feature | Status |
|---|---|
| Native H.264 720p streaming | Initial hardware success; improve stability and frame drops |
| Native BitTorrent | Experimental; metadata and piece recovery implemented |
| 1080p download-to-disk | Local prototype, not yet published or hardware-validated |
| 720p / 1080p / 4K download manager | Planned |
| 1080p / 4K native playback | Not supported as a validated feature |
| HEVC/x265 and 10-bit source filtering | Local title-based filter; robust metadata validation pending |
| QR login, profiles, catalog and search | Implemented; full hardware regression and redesign pending |
| Persistent catalog and artwork cache | Planned; current backend cache is in RAM |
| Subtitles | Planned |

## Download and install

1. Download the available `NUVIO.xex` from [Releases](https://github.com/heltindev/NuvioXbox360/releases).
2. Copy it to a writable USB/HDD folder and launch through Aurora or XeXMenu.
3. Sign in through the official QR flow and select a profile.

Build marker: `Xbox UI8.1 - 01.12.2026`. Prefer H.264/AVC 8-bit SDR up to 720p with AAC stereo for playback. Use only media and torrents you are authorized to access.

## Development priorities

- [x] Initial 720p playback on physical Xbox 360 (maintainer report).
- [ ] Stabilize playback: reduce dropped frames, validate local files, HTTP and torrents, A/V sync and long sessions.
- [ ] Build an integrated BitTorrent download manager inspired by desktop torrent clients: queue, progress, speed, ETA, pause/resume, cancel, retry, completed files and storage selection.
- [ ] Allow eligible 720p, 1080p and 4K sources to be downloaded for offline use; high-resolution download is not native playback support. Enforce disk-space and filesystem file-size limits.
- [ ] Hide known HEVC/H.265/x265 and 10-bit links from the default source list; verify codec/bit-depth metadata and safely handle unknown formats. Keep DRM unsupported.
- [ ] Integrate optional [PC conversion](docs/TRANSCODING.md) to H.264 8-bit 720p for otherwise incompatible authorized local files, with clear conversion status.
- [ ] Redesign the entire UI in the Nuvio desktop style: login/QR, profile selection, home, catalogs, search, details, player, downloads and settings. Use controller-friendly focus, typography, spacing, colors and reusable components.
- [ ] Add persistent catalog/artwork cache: cached-first startup, background refresh, bounded disk usage, manual refresh/clear, and account/profile/add-on invalidation.
- [ ] Complete subtitle support and validate audio tracks.
- [ ] Investigate GPU-assisted H.264 decoding, Vorbis/Opus, TLS 1.3 and PIN support after core priorities.

Local reference materials are organized under `REFERENCIANUVIO/` (not distributed). Desktop design is a visual reference, not an instruction to publish recovered proprietary code. See [roadmap](ROADMAP.md), [detailed checklist](docs/CHECKLIST.md), [known issues](docs/KNOWN_ISSUES.md), [playback follow-up](docs/PLAYBACK-FOLLOWUP.md), [desktop audit](docs/DESKTOP-REVERSE-ENGINEERING.md) and [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).

## Build

Requires **Visual Studio 2010 and Xbox 360 XDK**. Run `VisualStudio2010/BUILD-RELEASE.cmd`; output: `VisualStudio2010/Release/NUVIO.xex`. See [development](docs/DEVELOPMENT.md).

Independent, unofficial project. Includes GPL components; see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
