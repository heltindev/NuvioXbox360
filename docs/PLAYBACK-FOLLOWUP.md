# Experimental playback follow-up — December 1, 2026

This source snapshot follows the published alpha.3 release; it is not a new release. The maintainer's console diagnostics showed two separate failure modes: title/metadata compatibility rejection before player entry, and TCP peers failing to deliver torrent metadata. A subsequent torrent attempt reached FFmpeg and identified H.264, then hit the player's explicit 1280x720 limit. Playback was not established; another attempt failed at metadata acquisition. Reported opening time was about 190 seconds, with roughly 64 seconds for peers/metadata and 90 seconds for stream probing. These are observations, not benchmark guarantees.

## Changes

- Stream compatibility hints are advisory by default (`NUVIO_ALLOW_ALL_STREAMS=1`); the decoder still determines actual support. Setting the macro to 0 restores strict metadata classification, not the old player resolution cap.
- Removed the explicit player resolution rejection above 720p for experimentation. 1080p is **not validated**, and HEVC, AV1, HDR, 10-bit and DRM support are not added. Higher resolutions may exhaust RAM or decode too slowly. Prefer H.264/AAC up to 720p for testing; the converter is still optional.
- HTTP page requests now attempt up to six redirects and three attempts for transient failures, check response completeness, and use a 16 MiB response budget. During synchronization, retry logging was stripped of full URLs, cross-origin redirects drop custom headers, HTTPS downgrades are rejected, non-GET/HEAD requests are not retried, and incomplete final responses are returned as failures. These changes need regression tests, including redirects, chunk framing/trailers, POST behavior and memory use.
- Search screen layout aligns the input, keyboard and artwork; loading/empty states added. Physical controller and visual verification pending.
- File diagnostics (`errores.txt`) record playback stages and errors. Review and redact before sharing; no blanket assurance that all upstream error strings are safe.
- Native torrent engine is unchanged. Multi-peer concurrency, metadata retry/availability and buffering improvements remain pending. No decompiled desktop code or private logs are distributed.

## Verification and next steps

The pre-sync local Release build was reported successful and its two XEX copies matched. The HTTPS library and application were rebuilt successfully after the security changes (exit code 0); the executable audit found 2,006,912 instruction words and zero forbidden opcode hits. Local Release XEX SHA-256: `5810ac8385b228a150a935bea2aebb3d59ae7a1a77ccb827848b85af503405f5`. No fresh host regression suite or console test was run. Historical alpha.3 manifests describe only that release, not this snapshot. No hardware playback success is claimed. The desktop design references are archived locally outside the source tree; complete UI adaptation is pending. Decoder verification failures were reported to be missing test fixtures, not established decoder defects.

Use an authorized 720p H.264/AAC HTTP sample first, then an authorized torrent sample. Copy `errores.txt` before restarting, redact private URLs/credentials, and report frame count, drops, free RAM, time to first frame and source type. Keep issue #4 open until full playback works on hardware.

## Follow-up: metadata connection racing and diagnostic mirrors (20:49 local)

- The native torrent client now races up to eight nonblocking TCP connections, then negotiates the BitTorrent/BEP 10 handshake with the selected socket. It retries other eligible peers if negotiation or metadata acquisition fails. This is not parallel metadata or piece downloading. Tracker discovery considers up to 12 trackers, stopping the tracker loop once 48 peers have been collected (the overall peer cap remains separate).
- Logs record tracker results, connection races, extension handshakes, metadata size and received/rejected blocks. The five-second player statistics also include bytes read and torrent phase.
- The primary diagnostic file uses the existing writable-path fallback; after opening it, the app attempts USB/HDD mirrors at `usb0:`, `usb:`, `hdd:`, `hdd1:` and `e:`. The implementation stores at most four mirrors, and availability or aliases depend on the launcher. Files are recreated at launch. Review all logs for private information before sharing. If no primary path opens, the mirror setup is not reached.
- No application Title ID or launcher classification change was made. Homebrew categorization remains launcher-dependent.

### Validation of the 20:49 snapshot

The local XDK rebuild log reports `Build succeeded`. The 10,596,352-byte Release XEX matches the bin/Release copy, SHA-256 `1ac1aedf1afcb66d41b0dd86b37ae538759f11bfaea3fdc49adb8fcd430b5cc2`. The executable audit records 2,007,808 instruction words and zero forbidden opcode hits. Fresh Windows tests passed: SHA-1, bounded bencode, magnet parsing, plus four loopback integration scenarios (standard, multi-file, large/pipelined metadata with split handshake and rejection fallback, corrupted data rejection). The three successful transfer scenarios verified 4,608,000 bytes each, seek and abort. No external swarm or physical console was tested. These checks do not establish sustained throughput, mirror behavior on hardware or reliable playback.

Remaining: reproduce issue #4 with an authorized HTTP H.264/AAC sample and an authorized torrent, inspect sanitized `errores.txt`, validate the connection race on hardware, improve piece scheduling/cache and multi-peer throughput, and validate decoding, audio, RAM and frame drops. No new public release is implied by this source update.

## Follow-up: first successful 720p playback (21:01 local)

The maintainer reports that 720p videos now load and play correctly on physical Xbox 360, while 1080p attempts fail. This is a milestone, not universal 720p or codec compatibility. Earlier diagnostics reportedly showed complete verified metadata (6/6 blocks) but zero piece bytes after about 79 seconds.

The native torrent patch tracks peer bitfield/HAVE messages, skips unavailable pieces, waits up to 20 seconds for unchoking, prefers previously reachable peers, races up to eight TCP connections and permits a tracker/DHT refresh. Compact peer collection is capped at 160; the per-piece outer retry window is 90 seconds (individual operations may exceed that window). Piece outcome logs were added. Downloads remain single-peer, and deadlines, partial bitfields and peer recovery need further review. No DRM bypass or additional codec support is added.

The 21:01:38 local XDK rebuild succeeded, with matching 10,596,352-byte XEX copies, SHA-256 `cffbd0e4286ae2912d2cc3b284c2a356f13aa7d53cc390f2171243cc74a112eb`. Opcode audit: 2,008,448 words, zero forbidden hits. The maintainer hardware report is not an independently observed test. Preserve this working build before experimenting with higher resolutions. Investigate 1080p using authorized H.264/AAC samples, decoder diagnostics, frame rates and RAM; prioritize hardware acceleration and safe format negotiation or optional conversion rather than promising arbitrary native formats.
