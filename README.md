# NUVIO for Xbox 360

Experimental native client for Xbox 360 RGH/JTAG. Current release: **v0.1.0-alpha.3 / UI8.1**.

**Milestone: 720p playback on physical Xbox 360 reported working by the maintainer on December 1, 2026. 1080p playback still fails.** The development branch now includes experimental source-selection, HTTP, multi-path diagnostics, experimental torrent connection racing and search changes; see the [playback follow-up](docs/PLAYBACK-FOLLOWUP.md). Published alpha.3 build and test results do not validate this newer snapshot.

## Download and install

1. Download `NUVIO.xex` from [Releases](https://github.com/heltindev/NuvioXbox360/releases).
2. Copy it to a writable USB/HDD folder and launch it through Aurora or XeXMenu.
3. Sign in through the official QR flow and select a profile.

Build marker: `Xbox UI8.1 - 01.12.2026`. For testing, prefer **H.264 up to 720p with AAC stereo**. Higher resolutions can now be attempted in the experimental source snapshot but are unverified; HEVC still requires the optional [PC converter](docs/TRANSCODING.md).

## Remaining work

- [x] Achieve initial 720p playback on physical Xbox 360 (maintainer report, 21:01 development build).
- [ ] Validate repeatable local-file, HTTP and torrent playback, audio sync, long sessions and 1080p.
- [ ] Validate compatible add-on filters and PC conversion for 1080p, 4K and HEVC sources.
- [ ] Add and test Vorbis and Opus audio decoding.
- [ ] Support providers that require TLS 1.3.
- [ ] Validate real torrent peers, DHT, metadata retrieval and buffering.
- [ ] Test QR login, account switching, search and controller navigation on hardware.
- [ ] Complete subtitle support and PIN-protected profiles.
- [ ] Persist catalog/image caches and measure memory use, long playback, seeking and A/V sync.
- [ ] Review the 42 desktop files recovered with Vineflower, verify ambiguous control flow and adapt screens/flows.
- [ ] Integrate and validate an experimental GPU H.264 decoder.

[Desktop protocol and recovery audit](docs/DESKTOP-REVERSE-ENGINEERING.md) · [Detailed checklist](docs/CHECKLIST.md) · [Known issues](docs/KNOWN_ISSUES.md) · [Playback issue #4](https://github.com/heltindev/NuvioXbox360/issues/4)

## Build

Requires **Visual Studio 2010 and Xbox 360 XDK**. Run `VisualStudio2010/BUILD-RELEASE.cmd`; output: `VisualStudio2010/Release/NUVIO.xex`. See [development](docs/DEVELOPMENT.md).

Independent, unofficial project. Includes GPL components; see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md).
