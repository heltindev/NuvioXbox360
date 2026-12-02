## UI8.9: automatic Torrentio movie sample

The one-button suite now also requests Sintel through the public Torrentio add-on
and runs a 60-second real player sample if a compatible source exists. Full reports
are exported automatically on success, failure or cancellation. No account add-on
or watch history is changed. See [movie test flow and limits](TORRENTIO-BENCHMARK.md).

# Unified diagnostics and log.txt — UI8.8 development build

Open **Settings > Media > Performance & Streaming > Benchmark**:
1. Select **Run all available tests** with A.
2. Wait for the stage and PASS/FAIL/SKIP summary.
3. Select **Export complete report**. Copy **log.txt** from the Nuvio folder.

The report is written throughout the run; Export adds a summary/checkpoint to the
same file. Every record closes/flushed its file handle, so there is no second
export file or automatic upload. The overlay toggle is independent: detailed
playback logging runs even when the on-screen benchmark is hidden.

## One-button console suite

| Check | What it actually tests |
| --- | --- |
| Buffer/settings policy | Presets, supported resolutions, time targets, percentage semantics, RAM budget and estimate arithmetic |
| RAM | Allocate 4 MiB, fill and verify a deterministic byte pattern |
| Writable storage/settings | Write/read/verify/remove 1 MiB temporary data; round-trip a temporary settings file |
| BitTorrent core | SHA-1 empty/abc vectors; bounded bencode; valid/invalid v1 magnet parsing; no swarm contacted |
| TCP/UDP | Socket creation if the network stack is ready; this is not proof of peer reachability |
| 480p decoder | Embedded synthetic 854x480 H.264 + AAC clip, 24 expected video frames, PCM output and VMX verdicts |
| 720p decoder | Embedded synthetic 1280x720 H.264 + AAC clip with the same checks |
| Public HTTPS | Cinemeta public manifest request, including DNS/TLS; HTTP status, bytes and elapsed time; skipped offline |
| Graphics presence | Existing rendering-device presence; not GPU decoding or a rendered-image correctness test |

Clips are generated from FFmpeg testsrc2/sine, contain no movie or personal media,
and are embedded in the XEX. tools/generate_diagnostic_clips.py documents their
generation; DIAGNOSTIC-CLIPS.json records dimensions, frame counts and SHA-256.
Decode throughput is measured unpaced and is not smooth-playback FPS.
The tests do not emit sound or show the synthetic clips onscreen.

Tests run on a worker while the UI stays responsive. B requests cancellation;
the UI waits for the current bounded operation to unwind and free its resources.
Settings/navigation changes are held until cleanup, avoiding decoder/config races.
Results distinguish failed, passed and skipped checks. No missing technology is
reported as passing. The complete report is automatically saved at suite end.

The UI8.8-only suite below did not open real media; UI8.9 adds the sample above.\nDHT/PEX end-to-end discovery, full-film swarm stability, speaker
output, A/V sync, subtitles, real-source seeking and long playback need selected
media and/or human observation. These are explicitly SKIP in the automated suite.
Unsupported GPU decode, native 1080p, multi-peer transfer and uTP remain SKIP.

## Detailed video records

Every playback attempt records the catalog title, option snapshot and existing
player, HTTP/TLS, FFmpeg and torrent events. The report adds:
- time until the first displayed/ready frame and decoded dimensions;
- buffering transitions, elapsed buffering time and number of buffer entries;
- one-second presented/decoded FPS, frame totals, dropped frames and catch-ups;
- buffered seconds versus target, measured/indeterminate percentage, video/audio
  packet queues and decoded-audio buffered milliseconds;
- RAM available/system-used, actual RAM-limited torrent cache;
- received torrent payload KiB/Mbps and source bytes read/Mbps (different metrics);
- end reason, position/duration, totals and final error.

Benchmark samples include paused/buffering flags. System RAM use is not a
per-process allocation measurement. Source-read rate may include cache/re-reads;
torrent payload rate can include data later rejected by SHA-1. Export includes the
last sample, whether or not a video was opened. No sample is invented.

## File behavior

The application uses one active **log.txt**, preferring the writable XEX directory
(`game:\\log.txt`), with D: and current-directory fallbacks. It no longer creates
new errores.txt or USB/HDD mirror copies. Old files are left untouched.
Sessions append to the same file and include a UTC session header; restarting does
not erase a previous failure. Messages are serialized across threads, line breaks
are flattened and URLs/credential-marked content are omitted at the logging sink.

The text file is bounded to **16 MiB** to avoid exhausting the console's disk.
At the limit, the UI reports that the file is full. Copy log.txt, remove the old
copy from the console manually, then restart to begin a fresh report. Export never
silently overwrites it. Check free space/permissions if writing fails.
The temporary test files are removed after testing. Logs and runtime test data are
excluded from GitHub/source-package publication.

## Validation

Host tests cover real file append/reopen, concurrent writers, redaction, write
failure and size limits. A separate mocked decoder/HTTP harness checks worker
lifecycle, offline skips, decoder failure, repeated runs, cancellation, cleanup
and summary export. It does not validate the Xenon decoder. Existing performance,
core, cloud, buffer and torrent tests are also run before compiling.
See UI88-VALIDATION.json for the compiled XEX identity and opcode audit.
Physical-console suite execution, file copying, visuals and long playback remain
pending. This change is source plus a local XEX only; no release has been created.