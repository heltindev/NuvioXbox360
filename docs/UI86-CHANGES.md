# NUVIO v1.0.0 / UI8.6

Current standard release: v1.0.0. The executable keeps its UI8.6 build marker.

The UI8.5 console log was inspected before these changes. It contains unavailable
TCP/metadata peers, a rejected torrent with pieces above 4 MiB, repeated slow
piece transfers, buffer starvation, and a source whose actual resolution was
rejected only after container probing. These are different failure modes.

## Playback and buffering

- Accept v1 torrent pieces up to 16 MiB. Keep SHA-1 verification before delivery.
- Keep up to 12 verified pieces under a 64 MiB RAM budget, rather than discarding
  header/tail pieces whenever the demuxer seeks between them. Reject filenames
  that explicitly announce an incompatible resolution/codec before reading media.
- Use bounded TCP socket buffers, TCP_NODELAY, and up to 32 in-flight 16 KiB
  requests. Idle and overall piece-transfer deadlines remain bounded.
- Compressed queues allow 24 MiB video / 4 MiB audio and up to 1440 / 3200 packets.
  Initial buffering targets 10 seconds; recovery targets 15 seconds, shortened
  near the end of a known-duration clip. Queue byte/count limits prevent runaway
  allocation. A persistently slow source can still fail to fill the buffer.
- Store packet timestamps with queue entries. The displayed percentage measures
  queued playback time against the current buffer target. Unmeasurable peer,
  metadata, seek and timestamp states are indeterminate; 100% means playback is
  ready. The UI also displays buffered seconds and target seconds.

## Sources

- Keep results in separate add-on groups, selected with LB/RB. Preserve fair
  allocation in the bounded 64-source response and backend indexes for playback.
- List only sources with explicit H.264/AVC and up-to-720p format hints; hide
  unknown/incompatible hints and check conflicting dimensions/bit depth.
- Continue inspecting the actual container/decoder at open. Metadata is not
  proof of media compatibility, and a reachable peer is not a lasting guarantee.
- Remove failed selections from the list. Suppress their stable source key for
  ten minutes in RAM, scoped to the current profile; never log or persist keys.

## Interface

- Continue Watching uses 16:9 landscape artwork, progress and remaining-time
  badges. Three cards fit across the Xbox's 1280x720 layout.
- Featured content is a separately shuffled movie rail; it rotates while Home
  is idle instead of using the unfinished title as the only featured image.
- The player header uses catalog/episode title and actual decoded dimensions.
- Home catalog loading dims the screen and shows the Nuvio logo and spinner.
- Keep English as the default; existing Portuguese preferences remain available.

## Verification and remaining work

See UI86-VALIDATION.json for build identity and checks. Portable buffer/navigation,
mocked cloud and controlled torrent tests cover percentage semantics, strict
format hints, failure suppression, provider groups, large pieces, partial
metadata, rejection, corruption and seeking. Xbox XDK Release includes the
forbidden-opcode audit. Reference decoder VMX paths were preserved.

The local references consulted were ffmpeg360-h264-xenon-main's decoder/build
notes and Nuvio's landscape-card/hero models. No recovered reference source or
personal runtime data is published.

UI8.6 still needs physical-console validation: first-frame time, real provider
results, throughput, cancellation, long playback, A/V sync, visual layout and
controller focus. A larger buffer cannot sustain a source whose transfer rate
stays below the media bitrate. Unknown-format hiding may also exclude working
sources that do not supply enough metadata. No universal playback guarantee.
