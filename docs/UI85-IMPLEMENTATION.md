# UI8.5 - staged fixes (December 1, 2026)

This development build preserves the streaming-only, up-to-720p policy. It is
experimental and has not yet been retested on the physical console. The user's
UI8.3 log confirms working 1280x528 H.264/AAC playback, but other torrents failed
before any video bytes arrived. The successful start took about 41.4 seconds.

## 1. Playback and enabled add-ons

- Source discovery refreshes the active cloud profile's add-on flags on every
  request. A failed cloud refresh returns an error instead of querying stale
  enabled providers. Changing flags invalidates old source handles.
- Each enabled provider gets queried before compatible results are interleaved
  into the bounded 64-source list. One provider returning 64+ results can no
  longer crowd out the next provider. Cards include the installed provider name.
- Logs record provider indexes and returned/compatible/filtered counts, without
  configured URLs or credentials. These help distinguish an empty result from
  compatibility filtering when validating Brazuca on the console.
- DHT discovery tests new peers after small, time-bounded batches, retaining
  discovered nodes for later batches. Verified metadata can be reused even when
  the first tracker pass finds no peers. Piece hashes remain verified.
- Unreachable peers, missing seeders, uTP/encryption-only peers, TLS limitations
  and unsupported codecs can still prevent playback. These changes cannot make
  an unavailable torrent work, and real startup gains have not been measured.

## 2. Posters, metadata and profile photos

- Request TMDB w185 images for small poster cards; reuse the existing bounded
  public disk cache and decoded RAM cache across add-on/catalog refreshes.
- Visible posters are scheduled before full detail metadata. Cached series
  metadata serves season changes; X explicitly fetches fresh metadata. Catalog
  backdrops can load without a duplicate full metadata request.
- Keep profile textures through playback and retry the active avatar outside
  the profile picker. Account logout still clears account image state.
- Preserve resolved avatar URLs when the avatar catalog has a temporary error.
  Avatar decoding accepts images up to 4096 per axis, eight million pixels and
  three million encoded bytes. Oversized/unavailable images retain a fallback.

## 3. Seasons

- Episode rows carry explicit backend indexes, sorted by season and episode.
  Later seasons are no longer lost at the old 240-episode total limit.
- LB/RB changes season, including season zero when supplied. A selects an
  episode, X refreshes and B returns to the previous list/details.
- Selection buttons pressed during a list load are discarded to avoid choosing
  an episode from the wrong season after the response arrives.
- Bounds: 10,000 metadata episodes, 128 season choices, 240 visible episodes per
  season. Series with more than 240 episodes in one season need pagination.

## 4. Continue Watching

- Saves up to 20 unfinished titles in the Xbox app folder, isolated by cloud
  owner and profile. A stored scope guard prevents hash collisions from reading
  another account's history. Missing/corrupt files are ignored.
- Saves every 15 seconds during normal playback and when leaving the player;
  entries require at least 10 seconds and a known duration. At 95% completion
  the title leaves the unfinished list. Initial buffering creates no progress.
- Home shows a Continue Watching rail and progress bars. Resume uses the saved
  position and the correct series episode; a different episode starts at zero.
  Y on Details clears progress and allows starting over.
- Writes replace a temporary file; failures are reported. Source URLs, headers,
  session tokens and configured add-on URLs are excluded from history.
- History is local to this Xbox, not synchronized to desktop/cloud progress.
  Persisted metadata lookup falls back to the official catalog; nonstandard
  provider-only content IDs may need their original catalog loaded again.

## 5. Language

- A missing UI preference defaults to English. Settings > Appearance > Language
  offers English and Portuguese (Brazil), applies immediately and saves locally.
- Application labels, navigation, settings, season hints and common player/error
  messages are translated. Provider titles/descriptions and source audio remain
  independent. The current Xbox font atlas uses ASCII Portuguese without accents.

## Validation

Core, mocked cloud, authentication and controlled torrent checks are recorded in
`UI85-VALIDATION.json`. Cloud regressions cover a 70-result first provider plus a
second provider, remote disable, sync failure, later seasons, history after
restart, account/profile isolation, completion, avatar retry state and thumbnail
requests. Authentication tests now explicitly opt into isolated mock-session
persistence; production session behavior is unchanged.

The Xbox XDK Release build runs the linked executable opcode audit. These checks
do not measure real provider availability, console image latency, controller
rendering, A/V sync or sustained playback. Use
[the staged hardware checklist](UI85-HARDWARE-ACCEPTANCE.md) before a stable release. Alpha.4 is an experimental pre-release with console acceptance pending.

References were inspected locally for season/resource models, continue-watching
presentation and theme behavior. Implementation is original C++; private
reference material is excluded from publication.
