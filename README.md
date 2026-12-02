# NUVIO for Xbox 360

**Current and latest release: [v1.0.0](https://github.com/heltindev/NuvioXbox360/releases/tag/v1.0.0) / Xbox UI8.6.**

[Download the Xbox ZIP](https://github.com/heltindev/NuvioXbox360/releases/download/v1.0.0/NUVIO-v1.0.0-Xbox360.zip) · [Latest release](https://github.com/heltindev/NuvioXbox360/releases/latest) · [All releases](https://github.com/heltindev/NuvioXbox360/releases)

Unofficial native media client for Xbox 360 RGH/JTAG. Version 1.0.0 is the current
standard release, replacing the alpha releases. The executable identifies itself
as **Xbox UI8.6 - 02.12.2026** in Settings.

720p playback has been reported working on a physical console with an earlier
build. UI8.6 host tests, the XDK Release build and opcode audit passed. Validation
of this build on a physical console is still pending; some sources may fail or
start slowly. Version 1.0.0 does not guarantee compatibility or availability of
every provider link. See [changes and limits](docs/UI86-CHANGES.md) and
[validation](docs/UI86-VALIDATION.json).

## Install or update

1. Download `NUVIO-v1.0.0-Xbox360.zip` from the release Assets.
2. Extract it on your PC. The ZIP contains a **Nuvio folder**, with
   `NUVIO.xex`, installation instructions and license/documentation files inside.
3. Copy the **entire Nuvio folder** to a writable location on the console,
   for example `Hdd1:\Apps\Nuvio\` or `Usb0:\Apps\Nuvio\`.
4. Launch `NUVIO.xex` through Aurora or XeXMenu. In Aurora, add the parent Apps
   directory to the content scan paths and rescan. If your setup requires
   `default.xex`, rename the executable on the Xbox; keep only one executable.
5. Sign in using the official QR flow, select your cloud profile, and check
   **Xbox UI8.6 - 02.12.2026** in Settings.

For updates, back up your existing app folder and replace the executable and
bundled documentation. **Keep your existing session, preferences, watch history
and cache files** to preserve sign-in and local progress. No PC server is needed
for supported native HTTP/torrent playback.

The application may create `NuvioCache/`, `nuvio_session.dat`,
`nuvio_watch_*.dat`, `nuvio_ui.cfg`, `nuvio_p2p.cfg`,
`nuvio_last_torrent.meta` and `errores.txt` beside the executable as needed.
Keeping the executable in its own writable folder keeps these files together.
Do not share your session or configured provider URLs; redact logs before posting.

## What changed in v1.0.0 (UI8.6)

| Area | Implemented change | Still to verify on Xbox |
| --- | --- | --- |
| Add-ons | Refresh enable/disable flags; separate providers with LB/RB, fair source allocation, strict H.264/up-to-720p hints and ten-minute failed-source suppression | Disable Torrentio, reopen sources and reboot; confirm real Brazuca results |
| Startup and buffering | Verified torrent cache up to 64 MiB, pieces up to 16 MiB, larger packet queues, measured buffer percentage and 10-second startup / 15-second recovery targets | First-frame time on reachable/slow/unavailable swarms |
| Artwork | Smaller TMDB poster requests, RAM/disk cache reuse and less duplicate metadata work | Cold/warm poster and backdrop latency |
| Profile photo | Preserve avatar textures through playback, retry the active avatar, retain resolved URLs during transient catalog failures | Avatar before/after playback and after account changes |
| Series | Season selection with LB/RB; explicit backend episode indexes | Correct episodes, specials, back navigation and refresh |
| Continue Watching | Landscape 16:9 cards, remaining-time badge, local progress per account/profile, matching episode/position resume and Y on Details to start over | Resume after restart, completion and profile isolation |
| Home and player | Shuffled movie carousel, dimmed Home loader, catalog/episode title and actual decoded resolution | Layout, rotation, loading indicator and controller focus |
| Language | English by default; Portuguese (Brazil) under Settings > Appearance > Language | All visible screens and common errors on console |

Continue Watching is saved on this Xbox; it does not yet synchronize progress
with desktop or other devices. The interface setting does not translate provider
metadata or change source audio. Portuguese currently uses the ASCII font atlas.

## How to use

- Select a title with **A**, then open its episodes or sources with **A** again.
- For a series, use **LB/RB** to change season and **A** to select an episode.
- In the source list, **LB/RB** switches add-on groups, **A** plays,
  **X** refreshes and **B** goes back.
- During playback, **A/Start** pauses/resumes, **Left/Right** seeks 10 seconds
  when available, and **B** stops playback.
- Watch at least 10 seconds with a known duration to create local progress.
  Progress is saved periodically and when leaving playback. Titles at 95%
  completion leave the unfinished list. Use **Y on Details** to start over.
- Manage providers in **Settings > Media > Add-ons**. Only enabled, user-installed
  stream providers are queried; no Torrentio or Brazuca provider is bundled.
- Change UI language in **Settings > Appearance > Language**.

## What still needs fixing and testing

These are open tasks, not completed guarantees. See the
[staged console checklist](docs/UI85-HARDWARE-ACCEPTANCE.md) for the next test run.

- [ ] Confirm the UI8.6 changes on physical Xbox hardware: disabled providers,
  real Brazuca links, profile photos, seasons, resume and language persistence.
- [ ] Reduce initial loading time and improve diagnostics/recovery for unavailable
  peers, missing metadata, slow sources and interrupted connections. A 720p label
  does not guarantee reachable peers or a compatible codec.
- [ ] Measure sustained 720p playback, dropped frames, free RAM, A/V synchronization,
  pause/seek, cancellation and long sessions across local files, HTTP and torrents.
- [ ] Add pagination for seasons with more than 240 episodes. Current bounds are
  10,000 metadata episodes, 128 season choices and 240 visible episodes per season.
- [ ] Add cloud progress synchronization and complete account/profile-scoped
  persistent catalog caching, cache controls and cold/offline behavior.
- [ ] Complete accented Portuguese glyphs, remaining UI refinements, subtitles,
  audio-track handling and profile PIN support.
- [ ] Investigate native 1080p separately; it is currently unsupported.

Native playback targets **H.264/AVC 8-bit SDR up to 720p**, preferably AAC stereo.
Known higher-resolution, HEVC/x265, 10-bit, AV1, VP9, HDR and DRM sources are hidden;
unknown format hints are hidden. Listed sources are checked again at playback. Unreachable peers and unsupported
protocols can still cause failure. No native 1080p/4K playback is claimed.
The app is streaming-only: there is no movie download queue. Existing compatible
local videos remain readable.

## Validation and source

Buffer/core/navigation/language tests, mocked cloud/authentication tests and
controlled native torrent tests passed, including 8 MiB pieces, partial metadata,
rejecting peers, corrupted pieces and seeking. The VS2010/XDK Release Xbox 360 build passed the
linked opcode audit: **2,035,968 instruction words, zero forbidden hits**.
These checks do not establish UI8.6 console performance or provider availability.

- [Implementation and limits](docs/UI86-CHANGES.md)
- [Build validation and executable SHA-256](docs/UI86-VALIDATION.json)
- [Physical-console acceptance checklist](docs/UI85-HARDWARE-ACCEPTANCE.md)
- [Open playback issue #4](https://github.com/heltindev/NuvioXbox360/issues/4)
- [Roadmap](ROADMAP.md) · [Development/build instructions](docs/DEVELOPMENT.md)

The release includes an Xbox package, corresponding source archive and
`SHA256SUMS.txt`. The Xbox ZIP has only one executable under `Nuvio/` and contains
no personal session, provider configuration, logs, caches or XDK files.

Build from the corresponding source using **Visual Studio 2010 and Xbox 360 XDK**:
run `VisualStudio2010/BUILD-RELEASE.cmd`. Output is
`VisualStudio2010/Release/NUVIO.xex`. Packaging:
`python tools/prepare_release.py`.

Local `REFERENCIANUVIO/` materials guide independent implementation and are not
distributed. The combined player contains GPL components; corresponding source
and notices are supplied. See [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
Independent, unofficial project; not affiliated with Microsoft or NuvioMedia.
