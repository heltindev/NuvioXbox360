<p align="center">
  <img src="assets/nuvio-logo.png" alt="Nuvio logo" width="100">
</p>

<h1 align="center">NUVIO for Xbox 360</h1>

<p align="center">An unofficial media app for your RGH/JTAG Xbox 360.<br>Browse movies and TV shows, connect your Nuvio account and watch compatible streams directly on your console.</p>

<p align="center">
  <a href="https://github.com/heltindev/NuvioXbox360/releases"><img src="https://img.shields.io/badge/Download-Xbox%20360-107C10?style=for-the-badge&logo=xbox&logoColor=white" alt="Download Xbox 360"></a>
  <a href="https://github.com/heltindev/NuvioXbox360/issues"><img src="https://img.shields.io/badge/Report%20a%20bug-GitHub-24292F?style=for-the-badge&logo=github" alt="Report a bug"></a>
</p>

> **Experimental software — still in development.** Some videos may not open, load slowly or pause to buffer. This is not an official Microsoft or NuvioMedia app.


## Automatic Torrentio movie benchmark (UI8.9)

The one-button suite now requests **Sintel** through Torrentio, runs a bounded
60-second player sample when a compatible source exists and automatically exports
the full log on completion, failure or cancellation. No release is published.
See [flow, attribution and limits](docs/TORRENTIO-BENCHMARK.md).

## Unified diagnostics development build (UI8.8)

The Benchmark tab now has **Run all available tests** and **Export complete report**.
Automatic console diagnostics, video-open events and detailed playback samples
append to one **log.txt** beside the XEX. Synthetic 480p/720p H.264/AAC clips are
embedded for decoder checks. See [suite, export and limits](docs/DIAGNOSTICS-LOG.md).
This is source/local-XEX work only; no new release is published.

## Performance Update development preview (UI8.7)

The new **Settings > Media > Performance & Streaming** section includes real
profile, resolution, buffer/cache and discovery controls, theoretical estimates
and a live playback benchmark. See [controls, profiles and current limits](docs/PERFORMANCE-STREAMING.md)
and [validation](docs/UI87-VALIDATION.json). This development build is packaged
locally as v1.1.0-preview.1 and needs physical-console testing.
The published standard release below remains v1.0.0.

## Download

| Version | Status |
| --- | --- |
| **[v1.0.0 (UI8.6)](https://github.com/heltindev/NuvioXbox360/releases/tag/v1.0.0)** | Current published release; real-console validation pending |
| [v0.1.0-alpha.4 (UI8.5)](https://github.com/heltindev/NuvioXbox360/releases/tag/v0.1.0-alpha.4) | Previous experimental release |

**[⬇ Download NUVIO v1.0.0 for Xbox 360](https://github.com/heltindev/NuvioXbox360/releases/download/v1.0.0/NUVIO-v1.0.0-Xbox360.zip)** · [All releases](https://github.com/heltindev/NuvioXbox360/releases)

The v1.0.0 release contains UI8.6, including the changes from [PR #7](https://github.com/heltindev/NuvioXbox360/pull/7). In Settings, the app identifies itself as **Xbox UI8.6 - 02.12.2026**. Although this is the first numbered standard release, playback stability still needs testing on a physical console.

## Before you start

- An Xbox 360 already modified with **RGH or JTAG** (an unmodified retail console cannot run this XEX).
- Aurora or XeXMenu to open homebrew apps.
- An internet connection and a Nuvio account.
- A USB drive or FTP access to copy files to the console.
- A writable folder on the HDD or USB drive.

You do **not** need a PC server to watch supported native streams. You only need a way to transfer the app to the Xbox.

## Install in 5 steps

1. Download the Xbox ZIP above (not the source code ZIP).
2. Extract it on your computer. You will find a folder called **Nuvio**.
3. Copy the entire folder to your console, for example `Hdd1:\Apps\Nuvio\` or `Usb0:\Apps\Nuvio\`.
4. Open **NUVIO.xex** using Aurora or XeXMenu.
5. Scan the QR code shown on the TV with your phone, follow the Nuvio sign-in instructions and select your profile.

**Can't see Nuvio in Aurora?** Add the parent Apps folder to Aurora's content scan paths, set a scan depth that reaches the Nuvio folder and rescan. You can also launch the XEX from the file manager. If your setup needs default.xex, rename NUVIO.xex on the console; keep only one executable in the app folder.

**Updating an existing installation:** Back up your Nuvio folder, replace the executable and bundled documentation, and keep your existing session, settings, watch history and cache files. Check the build marker in Settings to confirm the update.

## How to watch

1. Open Home or Search and select a movie or TV show.
2. Press A to open the details, then A again to view sources.
3. For a TV show, choose a season and episode first.
4. Select an available compatible source and press A.
5. Wait for the video to prepare. If it fails, try another source you are authorized to access.

An **add-on** is an optional extension that supplies catalog entries or video links. Nuvio itself does not host movies or TV shows. Manage your installed add-ons in **Settings > Media > Add-ons**. No Torrentio or Brazuca streaming provider is bundled; only enabled, user-installed stream providers are queried. Use add-ons and media you have permission to access.

To change the interface to Brazilian Portuguese, go to **Settings > Appearance > Language**. English is the default.

## Controller guide

| Button | Action |
| --- | --- |
| A | Select / watch / pause or resume in the player |
| B | Go back / stop playback |
| X | Refresh the catalog, source list or episodes where available |
| LB / RB | Change seasons; switch between add-on groups |
| D-pad / left stick | Navigate menus |
| Left / Right during playback | Skip back or forward 10 seconds when available |
| Start during playback | Pause or resume |
| Y on Details | Clear saved watch progress and start over |

## What works today?

These features exist in the project. UI8.6 changes still need testing on a real Xbox.

| Feature | Status |
| --- | --- |
| QR sign-in, cloud profiles and add-on settings | Implemented |
| Home, catalog, search, details and library | Implemented |
| Movies, TV shows and season selection | Implemented |
| Native HTTP and compatible BitTorrent streaming | Implemented; source availability varies |
| 720p H.264 playback | Worked on an earlier physical-console build; stability still being improved |
| Continue Watching | Local progress saved per account/profile; no cross-device sync yet |
| English and Brazilian Portuguese | Implemented; some text and accents still need refinement |
| 1080p / 4K playback | Not supported |
| Downloading movies for offline viewing | Not supported; streaming only |

Existing compatible local video files remain readable by the native player. There is no active download queue.

Watch history is saved after at least 10 seconds of playback when the video duration is known. Finished titles (95% or more) leave Continue Watching.

## What's new in UI8.6?

- **A better Home screen:** random featured movies, a dimmed screen and centered Nuvio loading indicator.
- **Continue Watching:** horizontal 16:9 cards, remaining time and a progress bar.
- **Organized links:** sources grouped by add-on; use LB/RB to switch between them.
- **Better compatibility filtering:** hide known incompatible sources and sources without clear H.264/up-to-720p format information. Failed sources are temporarily hidden for ten minutes.
- **Improved buffering:** a temporary verified torrent cache of up to 64 MiB, larger packet queues and support for torrent pieces up to 16 MiB.
- **Real buffer progress:** the percentage measures available playback time against a buffer target, not the full movie download. When the amount cannot be measured, a loading animation is shown instead.
- **Cleaner player:** displays the movie/episode title and decoded video resolution.

These changes are included in the v1.0.0 release. [Technical details](docs/UI86-CHANGES.md).

## Which video formats should I use?

| Format | Recommendation |
| --- | --- |
| 360p / 480p H.264 (AVC), 8-bit SDR | Good starting point when troubleshooting |
| 720p H.264 (AVC), 8-bit SDR | Main playback target (up to 1280 × 720) |
| AAC stereo | Preferred audio format |
| 1080p, 1440p, 4K, 8K | Not supported by the current native player |
| HEVC/H.265/x265, AV1, VP9, 10-bit, HDR, DRM | Not supported |

A link marked 720p is not a guarantee that the actual file is compatible. UI8.6 checks the source information and then checks the actual media when opening it. The stricter filter may also hide working links with incomplete information.

## What if something goes wrong?

| Problem | What to try |
| --- | --- |
| No sources appear | Check whether an authorized add-on is installed and enabled. Press X to refresh. Incomplete format information may be filtered out. |
| Video stays on loading | Try a lower-resolution H.264 source or another authorized provider. A torrent with no reachable peers cannot deliver video. |
| Video keeps freezing | Try a smaller/lower-bitrate H.264 source and a wired connection if possible. A bigger buffer cannot fix a permanently slow source. |
| Unsupported format error | Choose H.264 8-bit SDR at 720p or lower. |
| Home or images load slowly | Allow the first catalog load to finish; cached public images and catalog data may help subsequent loads. |
| App is missing from Aurora | Open NUVIO.xex from the file manager and check Aurora scan paths. |
| Continue Watching is missing on another device | Watch history is currently stored on this Xbox, not synchronized to other devices. |

## What still needs to be done?

The following checklist shows the real remaining work. Checked items are previous milestones or development tests, not a guarantee that every stream works.

### Priority 1 — Make playback reliable

- [x] Earlier 720p playback demonstrated on a physical Xbox 360.
- [x] Implement larger verified torrent cache and timestamp-based buffering in UI8.6.
- [x] Pass controlled torrent, core, cloud and Xbox build tests for UI8.6.
- [ ] Test UI8.6 on a physical Xbox 360 with authorized local files, HTTP links and torrents.
- [ ] Reduce time to start a video and investigate sources that never open.
- [ ] Reduce freezing and dropped frames; measure memory use, sustained speed and audio/video synchronization.
- [ ] Verify long playback sessions, pause/resume, seeking, cancellation and recovery after losing the connection.
- [ ] Improve peer discovery and recovery from slow or unavailable sources; investigate multiple-peer transfers.

### Priority 2 — Make the app easier and faster to use

- [ ] Test add-on groups, enabled/disabled providers and strict compatibility filtering with real sources.
- [ ] Validate Home carousel, loading animation, horizontal cards, player header and controller focus on TV.
- [ ] Speed up catalog and artwork loading, especially on first launch; improve offline/cache recovery.
- [ ] Complete profile-scoped persistent catalog caching and cache management.
- [ ] Confirm QR sign-in, profile photos, profile switching, Aurora recognition and settings after restart.
- [ ] Test Continue Watching after restart, episode resume and completion; add cross-device watch-progress sync.
- [ ] Improve subtitles, audio-track selection, Portuguese accents and remaining translations.
- [ ] Add pagination for seasons with more than 240 episodes and complete profile PIN support.

### Future investigations (not promised)

- [ ] Explore native 1080p playback and decoder optimization without sacrificing 720p stability.
- [ ] Evaluate optional improvements to media/protocol support.

The project currently focuses on streaming, not movie downloads or native 4K playback. There is no promised delivery date.

## Testing status

| UI8.6 check | Result |
| --- | --- |
| Core/navigation/profile and language tests | ✅ Passed |
| Buffer policy and progress calculations | ✅ Passed |
| Cloud integration with simulated responses | ✅ Passed |
| Controlled torrent transfers, including 8 MiB pieces | ✅ Passed |
| SHA-1 integrity, seek and corrupted-data rejection | ✅ Passed |
| Visual Studio 2010 / Xbox 360 XDK Release build | ✅ Passed |
| Xenon instruction audit | ✅ 2,035,968 instruction words; zero forbidden hits |
| Current UI8.6 on a real Xbox 360 | ⏳ Pending |

PC tests use controlled fixtures. They do not prove real-world streaming speed, visual quality or compatibility with every provider. [Full validation](docs/UI86-VALIDATION.json) · [Console test checklist (UI8.5 baseline)](docs/UI85-HARDWARE-ACCEPTANCE.md).

## Report a problem

Found a bug? Open an [issue on GitHub](https://github.com/heltindev/NuvioXbox360/issues).

Include the build marker in Settings, console type (RGH/JTAG), source type (HTTP/torrent/local), resolution/codec if known, what you expected and what actually happened. If the app produces errores.txt, share only a **redacted copy**: remove private URLs, IP addresses, keys and personal details. Never upload nuvio_session.dat, torrent metadata or private add-on configuration.

## For developers

[Roadmap (includes historical plans)](ROADMAP.md) · [Known issues](docs/KNOWN_ISSUES.md) · [Build instructions](docs/DEVELOPMENT.md) · [UI8.6 changes](docs/UI86-CHANGES.md) · [Validation](docs/UI86-VALIDATION.json)

Build with Visual Studio 2010 and the Xbox 360 XDK using **VisualStudio2010/BUILD-RELEASE.cmd**. Output: **VisualStudio2010/Release/NUVIO.xex**. Packaging: **python tools/prepare_release.py**. Published releases include the corresponding source archive and SHA256SUMS.txt; do not distribute the XDK, private runtime files or local reference materials.

See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md) for GPL components and third-party notices. This is an independent, unofficial project; not affiliated with Microsoft or NuvioMedia.