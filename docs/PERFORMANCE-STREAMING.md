# Performance & Streaming — UI8.7 / 1.1 development preview

Open **Settings > Media > Performance & Streaming**. Use LB/RB for sections,
Up/Down for rows, Left/Right or A to change supported settings, B to return.
English is the default; Portuguese (Brazil) follows the existing UI language.

## Connected controls

- Automatic / Advanced controls buffer adaptation. Presets apply actual limits.
- Maximum resolution: 480p or 720p; both source hints and decoded dimensions
  enforce the limit. Refresh the source list after changing it.
- Parallel connection attempts: 2/4/8/16 TCP handshakes. The transfer engine still
  downloads from **one data peer at a time**. This is not multi-peer downloading.
- Torrent cache ceiling: 32/64/96/128 MiB. Playback snapshots the settings;
  available RAM at open can lower this ceiling to preserve a 96 MiB reserve
  (minimum piece-cache budget 16 MiB). This is not a guarantee of total memory use.
- Buffer targets: 10/20/30/60 s, limited by remaining duration and existing
  24 MiB video / 4 MiB audio queue and packet-count budgets.
- Trackers, DHT and basic inbound PEX can be enabled/disabled. Turning both
  discovery paths off can leave no peers except explicit peer hints/cached data.
- Light interface disables automatic Home carousel rotation.
- Restore defaults resets performance options; it preserves account, add-ons,
  language, history and the separate P2P enable setting.

Settings are saved in `nuvio_performance.cfg` beside the executable and apply
to the next video. This file is excluded from source/release publication.
Worker threads use immutable option snapshots. Save failures revert the in-memory
edit; unsupported/corrupt saved values fall back to bounded defaults.

## Profiles

| Setting | Economy | Balanced (default) | Performance | Experimental |
| --- | --- | --- | --- | --- |
| Effective max resolution | 480p | 720p | 720p | 720p |
| Parallel connection attempts | 2 | 4 | 8 | 16 |
| Requested torrent cache | 32 MiB | 64 MiB | 96 MiB | 128 MiB |
| Base buffer target | 10 s | 20 s | 30 s | 60 s |
| Decoder | CPU | CPU | CPU | CPU |
| Light interface | On | On | On | On |

These are test starting points. Experimental does not enable an unavailable GPU
decoder or native 1080p. Actual cache can be lower under memory pressure.

## Automatic mode, currently partial

Measured torrent payload rate is compared with the file's average media bitrate
when length and duration are known. Under 130% of bitrate, or during recovery,
the buffer target grows to 150% of the selected base; above 200%, initial buffering
can use 75%. All targets are clamped to 10–60 seconds and shortened near EOF.
A zero/unmeasurable rate does not invent throughput. Queue caps may end buffering
before the time target. Measurements can reflect bursty cached/prefetched input;
they are not an instantaneous guarantee of future playback.

Continuous peer scaling, live cache shrinking and a complete adaptive controller
remain pending. Packet prefetch, mandatory SHA-1 verification, existing VMX paths
and GPU image scaling retain their existing implementation.

## Estimate

The inputs are hypothetical useful Mbps per peer and total media Mbps.
The page shows the ideal multi-peer aggregate/load time and, separately, the
current one-peer load estimate. It never labels multi-peer estimates as measured.
For 8 configured attempts, 1 Mbps per peer, 4 Mbps media and 30 seconds:
ideal aggregate 8 Mbps, target 15 MB, ideal load 15 s, **current one-peer load
120 s**; requested cache plus compressed queues 92 MiB. A sustained 1 Mbps peer
cannot maintain 4 Mbps playback, regardless of cache size.
Memory totals exclude decoded frames, PCM, graphics and other allocations.

## Live benchmark

Enable the overlay, then play an actual video. One-second windows show presented
FPS, decoded FPS, cumulative dropped frames, received BitTorrent piece payload
Mbps (including rejected data), and available RAM. HTTP/local files show source
read Mbps, not fabricated network throughput. The last sample also shows total
system RAM in use; this is not per-process memory. Buffering samples are marked.
The UI sample is reset for each new video. UI8.8 also appends detailed samples and a summary to log.txt; earlier records remain after restart. The heuristic
suggestion considers free RAM and cumulative frame loss; it is not a validated
hardware performance score or a synthetic decoder benchmark.

## Explicitly pending

Multi-peer transfer, partial-block reuse, optimized SHA-1, memory-copy reduction,
HDD video cache, uTP, GPU video decoding and native 1080p are not exposed as working
toggles. VMX and adaptive-buffer status are partial. Hardware layout, controller
focus, throughput, long sessions and benchmark accuracy still need console testing.

Portable policy/persistence/navigation tests, real source-filter tests (480p/720p),
cloud regressions, controlled torrent integration and the XDK opcode audit are
recorded in UI87-VALIDATION.json. The published v1.0.0 assets remain unchanged.

## UI8.8 diagnostics\n\nThe Benchmark section now includes a one-button console suite and an export\ncheckpoint in the unified log.txt. See [diagnostics and report details](DIAGNOSTICS-LOG.md).\n