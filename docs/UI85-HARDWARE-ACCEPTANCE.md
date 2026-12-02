# UI8.5 staged hardware acceptance checklist

## Stage 1 â€” Hardware log (UI8.3, 2026-12-01)

- Successful H.264 1280x528 23.98 fps playback: 2,453 decoded, 2,303 shown, 41 dropped (1.67% of decoded). Seeking can account for other unshown frames; do not classify those as dropped.
- Successful startup: approximately 41.4 seconds from player open to decoder ready, including 32.3 seconds to verified torrent metadata and 9.1 seconds to demuxer/decoder open.
- Failed starts: about 36.0 and 28.1 seconds, both with zero video bytes read and no successful TCP connection. Resolution labels do not guarantee that a source has reachable peers.
- Repeated catalog metadata responses around 200 KB and sequential TMDB image requests around 20â€“100 KB. The log shows TMDB rather than IMDb as the image transport.
- Requests to Torrentio were present; there was no identifiable Brazuca host in the log. HTTP host alone does not distinguish a manifest, a stream request, or cloud state. No conclusions about the actual installed manifest or account are possible from this log.

## Stage 2 â€” Streaming and add-ons

- [ ] With an authorized 720p test source, compare first-frame latency and dropped frames against the baseline above.
- [ ] In Settings > Add-ons, disable one provider, sync, reopen sources, verify no results from it; reboot and repeat. Re-enable and repeat.
- [ ] Test two enabled providers with an authorized title each supports. Confirm the second provider is not crowded out by the first. Record only provider counts, no URLs, keys or session files.
- [ ] Compare a reachable peer, an unreachable peer and a peer without verified metadata; verify cancellation via B and distinct error states.
- [ ] Test a known 1080p or HEVC source and ensure it is rejected, not offered for download.

## Stage 3 â€” Artwork and profile

- [ ] Start on a cold cache, navigate five posters, switch to a different screen and return; repeat with a warm cache.
- [ ] Check hero backdrop and selected-profile avatar before/after playback. Verify switching accounts does not show another account's avatar.
- [ ] Record actual cold/warm times, not just visual impressions.

## Stage 4 â€” Series

- [ ] Test a series with specials and at least three seasons; verify season changes, correct episode IDs, back navigation and retry.
- [ ] Check season-specific empty/failure states and avoid accidental selection while the next list is loading.

## Stage 5 â€” Continue Watching

- [ ] Play authorized content beyond the minimum history threshold, return Home, verify progress and resume.
- [ ] Repeat after app restart and with another profile. A local history must not appear in another account/profile; cloud synchronization is a separate capability.
- [ ] Verify a series resumes the correct episode; completion removes the unfinished entry.

## Stage 6 â€” Language

- [ ] Fresh installation defaults to English. Switch to Brazilian Portuguese in Settings and restart; check persistence.
- [ ] Test all visible screens and error messages; report any untranslated text. Add-on-supplied titles/descriptions are not guaranteed to be translated.

## Release gate

- [x] Core/cloud/authentication/torrent tests and Xbox XDK Release build pass (UI8.5 host validation; see UI85-VALIDATION.json).
- [x] Opcode audit passes; deployment directory has only NUVIO.xex (UI8.5).
- [ ] Hardware validation is recorded before a stable release. Alpha.4 is an experimental pre-release with console acceptance pending.
- [ ] Never commit logs with account/network data, session tokens, configured source URLs, or torrent metadata.
