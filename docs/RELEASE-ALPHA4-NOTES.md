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

