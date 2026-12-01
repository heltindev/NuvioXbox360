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
