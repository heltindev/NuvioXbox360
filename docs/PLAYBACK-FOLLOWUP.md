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
