# Playback compatibility checklist

**December 1, 2026 milestone:** the maintainer reports successful 720p playback on physical Xbox 360 after the latest torrent piece-recovery patch. 1080p still fails. This is not confirmation of all 720p files or codecs.

Updated December 1, 2026 — v0.1.0-alpha.3 / Xbox UI8.1.

For the complete prioritized backlog, see [the project checklist](CHECKLIST.md).
The newest local build enables file diagnostics; those source changes are not
included in the published alpha.3 release yet.

The reported video-loading failure remains open in
[issue #4](https://github.com/heltindev/NuvioXbox360/issues/4).
Incompatible sources are a possible contributor. We have not established that
most links returned by this user's add-ons are incompatible, or that this is the
root cause. A trace identifying the failure stage and actual media is still needed.

## 1080p, 4K and HEVC sources

- [x] Recognize incompatible formats in display labels and desktop-style filename,
  codec, resolution, HDR and bit-depth metadata.
- [x] Keep native decoding within the existing 1280x720 limit.
- [x] Retain the optional authenticated PC conversion path.
- [ ] Record which add-on/source fails and whether it fails before metadata,
  during transport, while opening the container or in the decoder.
- [ ] Configure the user's add-on, where supported, to return H.264/AVC <=720p,
  8-bit SDR and preferably AAC stereo. The client cannot force every add-on to
  expose a format filter.
- [ ] Alternatively configure and validate conversion for every source:

  ```powershell
  tools/start_transcoder.ps1 -Mode always
  ```

  Copy its private `nuvio.cfg` next to the XEX on Xbox and keep the PC reachable.
  Incompatible magnets also require a real TorrServer. See
  [conversion setup](TRANSCODING.md). Conversion prepares a complete file; it
  does not run in real time on Xbox. No private server/token is configured by
  this release, and conversion is not made the default without that service.

## Vorbis and Opus audio

- [x] Inspect the bundled FFmpeg configuration: `CONFIG_VORBIS_DECODER 0`.
- [x] Inspect the bundled codec sources: no `*opus*` decoder sources are present.
- [ ] Enable/build the Vorbis decoder with its dependencies and check the
  VS2010/XDK project file lists.
- [ ] Port an appropriate Opus decoder or update FFmpeg compatibly with the XDK
  ABI; simply enabling a missing decoder is insufficient.
- [ ] Validate short authorized Vorbis/Opus samples in host tests and on Xbox,
  including demuxing, A/V sync, seeking, sustained CPU use and RAM.
- [ ] Until then, prefer AAC stereo or use the PC converter.

This release does not add Vorbis or Opus decoding. VS2010 and the XDK are
available on the development PC; successful compilation alone would not
establish correct audio on physical hardware.

## TLS 1.3-only endpoints

- [x] Identify the installed transport library as mbedTLS 2.16.12.
- [ ] Capture a reproducible handshake failure against a provider that requires
  TLS 1.3. A server offering TLS 1.3 may also allow TLS 1.2.
- [ ] Evaluate a newer compatible TLS library, including XDK compiler support,
  entropy, certificate validation, memory use and provider regression tests.
- [ ] Validate authentication, add-ons, artwork and media requests on hardware.

The current transport does not implement TLS 1.3. This version does not replace
mbedTLS or bypass certificate validation.

## Nuvio PC reverse engineering

- [x] Inspect selected desktop class schemas/bytecode and adapt stream metadata,
  URL whitespace handling and tracker deduplication in independent C++.
- [x] Review the additional local extraction: 7,568 signature/constant stubs and
  278 resource files were supplied. They are not complete Java/Kotlin source.
- [x] Run CFR on the desktop app JAR and generate 2,751 Java reference files.
- [ ] Recover the 60 failed methods in 42 files, including
  `P2pStreamingEngine.startStreamLocked`.
- [ ] Review 435 files containing unstructured-control-flow warnings and separate
  actual theme colors from Compose bit masks. Generated files are not complete
  recovered or verified compilable source.
- [ ] Review resulting business logic before porting additional screens/flows.
- [ ] Validate each native adaptation against desktop behavior and Xbox limits.

The local `NUVIO_PC_CODIGO_FONTE` reference extraction and installation archives
are excluded from publication. The independent inspector, selected evidence,
adapted Xbox source and regression tests are included. See
[desktop findings](DESKTOP-REVERSE-ENGINEERING.md).

## Experimental GPU decoder

- [ ] Adapt the TubeBox360 H.264/XAV path to the native player while retaining
  FFmpeg demuxing and a software fallback.
- [ ] Validate dashboard-component compatibility, threading, shutdown and known
  stalls before enabling 1080p sources.

No GPU integration or 1080p hardware result is claimed by the current build.

## Release validation and hardware follow-up

- [x] Initial 720p playback reported working on physical Xbox 360.
- [ ] Confirm repeatable local-file, HTTP and torrent playback and diagnose 1080p failure.
- [ ] Confirm UI8.1 settings marker, QR login, search and account switching.
- [ ] Confirm long playback, cancellation, pause/seek and A/V synchronization.

Host checks and the XDK build are recorded in
[the alpha.3 validation manifest](RELEASE-ALPHA3-VALIDATION.json).
Unchecked items are pending work, not fixes claimed by this release.
