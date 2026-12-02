# NUVIO v1.1.0-preview.1 - Performance Update / UI8.7

Local development package for the new Settings > Media > Performance & Streaming
section. This preview has not been published as a GitHub release. The standard
published release remains v1.0.0.

Actual controls: four presets, automatic/manual buffer policy, 480p/720p limit,
2/4/8/16 parallel connection attempts, 32/64/96/128 MiB cache ceilings,
10/20/30/60-second buffer targets, trackers/DHT/PEX, light interface and live
benchmark. Changes persist on this Xbox and apply to the next video.

The transfer engine still uses one data peer. GPU decoding, 1080p and other
pending technologies cannot be enabled. Estimates show multi-peer ideals and
current single-peer limits separately. Full implementation/measurement details
and remaining hardware validation: PERFORMANCE-STREAMING.md and UI87-VALIDATION.json.

XDK Release and opcode audit passed (2,040,064 instruction words, zero forbidden
hits). Physical-console performance/layout testing remains pending.

---

## Historical release notes

# NUVIO v1.0.0 - Xbox UI8.6

**Current and latest release.** This standard release replaces the alpha releases
and contains the UI8.6 playback and interface fixes. Tag: `v1.0.0`.
The executable's Settings marker remains `Xbox UI8.6 - 02.12.2026`.

## Changes

- Landscape Continue Watching cards with remaining time and saved progress.
- Independently shuffled featured-movie carousel.
- Separate add-on source groups with LB/RB, strict H.264/up-to-720p hints,
  contradictory-format checks and ten-minute suppression of failed sources.
- Verified torrent cache bounded to 64 MiB, torrent pieces up to 16 MiB,
  larger compressed packet queues and tuned TCP requests/socket buffers.
- Startup buffer target of 10 seconds and recovery target of 15 seconds,
  shortened near the end of a clip and bounded by memory limits.
- Buffer percentage based on queued playback time; indeterminate loading
  uses a spinner instead of an invented percentage.
- Player header with catalog/episode title and actual decoded resolution.
- Dimmed Home loading overlay with the Nuvio logo and spinner.
- Retain season selection, avatar/artwork retry, local profile history,
  English by default and Portuguese (Brazil) in Settings.

## Install or update

Download **NUVIO-v1.0.0-Xbox360.zip**, extract and copy its **Nuvio** folder to
`Hdd1:\Apps\Nuvio\` or `Usb0:\Apps\Nuvio\`. Open `Nuvio/NUVIO.xex` in
Aurora or XeXMenu on an RGH/JTAG console. Keep the folder writable so the app
can create its cache, session, settings, watch history and logs inside it.
Back up the existing folder and preserve personal runtime files when updating.

## Validation and known limits

Earlier 720p console playback was reported working. This build passed local
buffer/core/cloud and controlled torrent tests, including 8 MiB pieces, partial
metadata, rejecting peers, corrupted pieces and seeking. The Xbox XDK Release
build and opcode audit passed: **2,035,968 instruction words, zero forbidden hits**.

**Physical-console validation of UI8.6 remains pending.** A standard release
number does not establish smooth playback of every source. Peers can be absent
or slower than the video bitrate. Strict filtering may hide working links that
lack format metadata. Native playback targets H.264/AVC 8-bit SDR up to 720p,
preferably AAC stereo; native 1080p/4K, HEVC, HDR and DRM are unsupported.
Watch progress is local; no cloud progress sync or movie download queue.

See [changes and remaining work](https://github.com/heltindev/NuvioXbox360/blob/v1.0.0/docs/UI86-CHANGES.md)
and [validation](https://github.com/heltindev/NuvioXbox360/blob/v1.0.0/docs/UI86-VALIDATION.json).

## Assets

- `NUVIO-v1.0.0-Xbox360.zip`: one executable at `Nuvio/NUVIO.xex`, guides and notices.
- `NUVIO-v1.0.0-source.zip`: corresponding source, without XDK or personal runtime files.
- `SHA256SUMS.txt`: executable and ZIP checksums.

XEX SHA-256: `45acea9cb15c02eef503a91d07ac11052747be5680f8ae8ebe9e7f2de3d3c9b1`
XEX size: 10,760,192 bytes. GPL-containing player source and notices are supplied.
No personal sessions, provider configuration, logs, caches or proprietary XDK files.

Independent, unofficial project; not affiliated with Microsoft or NuvioMedia.

---

## Historical release notes

# NUVIO v0.1.0-alpha.4 - Xbox UI8.5 experimental pre-release

This release packages the UI8.5 fixes for console testing. Earlier UI8.3 720p
playback was reported working; some sources still fail or start slowly. The
new UI8.5 executable has passed host checks and the XDK build, with physical
console acceptance still pending.

## Changes

- Refresh enabled cloud add-ons before source lookup and interleave compatible
  results; one large provider can no longer crowd out later providers.
- Test newly discovered DHT peers after smaller batches and reuse verified
  torrent metadata. Unavailable peers still cannot supply a video.
- Smaller TMDB poster requests, cache/metadata reuse and avatar persistence/retry.
- Series season selection with LB/RB, stable episode indexes and fresh metadata
  through X. Ignore selection input while the next list is loading.
- Local Continue Watching per account/profile, saved position/episode resume,
  progress bars, completion removal and Y on Details to start over.
- English by default; Portuguese (Brazil) under Settings > Appearance > Language.
- Folder-based ZIP: extract and copy the entire Nuvio folder to writable HDD/USB.

## Install

Download NUVIO-v0.1.0-alpha.4-Xbox360.zip. Extract and copy its Nuvio folder to
Hdd1:\Apps\Nuvio\ or Usb0:\Apps\Nuvio\, then launch NUVIO.xex in Aurora/XeXMenu.
Keep the folder writable so the app can create its cache, session, settings,
watch history and log beside the executable. Preserve existing personal runtime
files when updating. Check Xbox UI8.5 - 01.12.2026 in Settings.

## Remaining work

- Test real Torrentio disable, Brazuca results, avatar, poster latency, seasons,
  resume and UI language persistence on Xbox.
- Measure initial loading, sustained playback, dropped frames, RAM and A/V sync;
  improve slow/unavailable peer handling and network recovery.
- Pagination above 240 episodes per season, cloud watch-progress sync, complete
  account-scoped catalog cache, accented glyphs, subtitles/audio tracks and PIN.
- Native 1080p/4K and incompatible codecs remain unsupported. Streaming only;
  no movie download queue. Local history is not synchronized to other devices.

## Files and validation

- Xbox360.zip: one executable at Nuvio/NUVIO.xex, guides and license notices.
- source.zip: corresponding source under Nuvio-source/, without XDK or runtime data.
- SHA256SUMS.txt: executable and archive checksums.

XEX SHA-256: c7fb6a137be1bf344160c7624da97b20b6d7dda0cca56f044970e86aa4dd7d7a
XEX size: 10,694,656 bytes. Core/cloud/authentication and controlled torrent checks
passed. VS2010/XDK Release and opcode audit passed (2,028,288 instruction words,
zero forbidden hits). See UI85-VALIDATION.json and UI85-HARDWARE-ACCEPTANCE.md.

No personal session, private provider configuration, cache, logs or proprietary
XDK files are distributed. GPL-containing player sources and notices are supplied.

---

## Historical release notes

# NUVIO v0.1.0-alpha.3 — Xbox UI8.1 experimental pre-release

The reported video-loading failure is still unresolved.
This release improves stream metadata handling and documents the remaining
playback work. It does not establish successful end-to-end playback.
Track [issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).

## Changes since alpha.2

- Include local player improvements: longer probing for finite files, a clear
  error for unknown video dimensions and a diagnostic when an audio decoder
  is unavailable and the source opens as video only.
- Send a default User-Agent for media requests and support bounded skipping
  (up to 24 MiB) when a static server ignores Range. Media redirects can follow
  HTTP destinations; sensitive provider headers are stripped on host, port or
  scheme changes.
- Read format hints from `behaviorHints.filename`, `clientResolve` filenames
  and `clientResolve.stream.raw.parsed`, including codec, resolution, quality,
  HDR, bit depth and fallback language tags.
- Trim surrounding whitespace on playback URLs, magnets and hash strings;
  continue rejecting embedded CR/LF in playback URLs.
- Deduplicate trackers across source lists and an existing magnet.
- Retain provider request headers and test that response-only headers are not
  forwarded as outgoing request headers.
- Add reproducible desktop class/bytecode inspection, regression coverage and
  explicit provenance notes for the independent native adaptation.
- Add a playback checklist for 1080p/4K/HEVC sources, PC conversion, Vorbis/Opus,
  TLS 1.3-only providers and remaining desktop decompilation.
- Update the HTTP regression test for the existing bounded fallback when a
  static server ignores Range; verify byte position and rejection past EOF.
- Update the settings marker to `Xbox UI8.1 - 01.12.2026`.
- Exclude local PC reference extractions and installation archives from
  repository/source packaging.
- Synchronize the native application sources on main with this release.
  UI8 search/account changes from alpha.2 are retained.

## What this version does not fix

- Native HEVC/AV1/HDR, video above 720p and DRM are not added.
- Vorbis is still disabled in the bundled FFmpeg; Opus decoder sources are absent.
- mbedTLS remains 2.16.12; TLS 1.3-only providers are unsupported.
- A PC converter is optional and must be configured separately. `-Mode always`
  routes all sources through it; incompatible magnets need an actual TorrServer.
- Desktop class signatures are not recovered Java/Kotlin method implementations.
- Physical-console playback, sustained performance and A/V sync remain unverified.

See the [playback checklist](PLAYBACK-CHECKLIST.md),
[known issues](KNOWN_ISSUES.md) and [conversion guide](TRANSCODING.md).

## Validation and files

The alpha.3 validation manifest records the current XDK build, relevant host
regression results, VMX audit, executable hashes and build freshness checks.
These checks do not prove playback with real providers or on physical hardware.

- `NUVIO.xex`: compiled executable for testing on an RGH/JTAG console.
- `NUVIO-v0.1.0-alpha.3-Xbox360.zip`: executable, setup, checklist and notices.
- `NUVIO-v0.1.0-alpha.3-source.zip`: corresponding sources and dependency notices.
- `SHA256SUMS.txt`: integrity hashes for the release downloads.

Copy the XEX to a writable Aurora/XeXMenu folder and launch that exact file.
If your dashboard uses `default.xex`, replace the executable it actually launches.
Check `Xbox UI8.1 - 01.12.2026` in Settings.

This independent, unofficial project includes GPL components and corresponding
source/license notices. No proprietary XDK files, account sessions or private
configuration are included.