# Desktop protocol adaptation — December 1, 2026

The installed Windows Nuvio application was inspected locally at
`C:\Program Files\Nuvio`. It is a Kotlin/JVM Compose application. Its Windows
launcher, JVM bytecode, graphics stack and native desktop engine cannot be linked
into the Xbox 360 C++/PowerPC executable.

This change adapts selected stream protocol behavior to the existing native
client. It is not a complete port of the desktop application.

## Reproducible evidence

Run from the project root with Python 3, standard library only:

```powershell
python tools/inspect_nuvio_desktop.py --output docs/desktop-protocol-audit.json
```

The inspector reads nine selected class files from the installed
`composeApp-desktop-5a6b30dcebc8fd6f8c96f89bbf7accd.jar`.
JAR SHA-256:
`521df4b95a8fa75c3e834832c1eea72b8c721d89ce345dbb4529389bbf5deb20`.

The JSON records class fingerprints, fields, method bytecode and resolved
constant-pool references. It does not execute the installed application, inspect
account storage, contact providers or bundle the desktop JAR/runtime.

## Findings and changes

| Observed desktop schema or bytecode | Native adaptation |
| --- | --- |
| `StreamItem.getDirectPlaybackUrl` trims the URL | Trim leading/trailing whitespace on playback URLs, magnets, external URLs and infoHash strings; embedded CR/LF remains invalid |
| `StreamBehaviorHints.filename`, `StreamClientResolve.filename/torrentName` and `stream.raw.filename/torrentName` | Include bounded filename metadata in the existing Xbox compatibility hints |
| `StreamParser.toClientResolveParsed` reads `codec`, `resolution`, `hdr`, `quality`, `bit_depth` and `languages` | Read structured format hints and language tags even when a provider has an uninformative display title |
| `StreamItem.getP2pTrackers` uses distinct trackers | Trim and deduplicate trackers across source lists and an existing magnet |
| `StreamProxyHeaders` distinguishes `request` and `response` | Existing request-header support retained and tested; response headers never become outgoing request headers |
| `notWebReady` is separate from codec metadata | Native-compatible HTTP sources remain usable with this flag |

The desktop schema supplies information; Xbox limits remain an independent
native-client policy. HEVC/AV1/HDR, explicit video depths above 8 bits and known
resolutions above 720p are rejected or routed through an already configured
converter. This change does not add those decoders. Unknown metadata still
reaches the normal decoder, and metadata is not proof of actual media format.

Structured language tags are a fallback after existing explicit language fields.
The UI's existing language/country mapping is unchanged. The classifier reads at
most eight array entries and 512 characters per string hint.

## Validation

The production backend is exercised by `NuvioCloudTests.cpp` with isolated HTTP
fixtures, including nested-only codec/resolution/language hints, numeric and
string bit depth, URL whitespace, embedded CR/LF rejection, response-header
isolation, malformed metadata and duplicate trackers.

The cloud/backend suite, authentication suite and core/UI state suite passed.
The Release Xbox 360 XDK build succeeded. Its existing VMX instruction audit
reported 2,004,736 instruction words and zero forbidden opcode hits.
The build copied the new executable to `VisualStudio2010/Release/NUVIO.xex`.

The original pre-alpha.3 executable hashes and verification results are recorded
in `desktop-integration-validation.json`. For the rebuilt UI8.1 release, use
[the alpha.3 validation manifest](RELEASE-ALPHA3-VALIDATION.json). Local build/test logs are under
`VisualStudio2010/obj/desktop-*.log`. Pre-change copies of the two edited C++
files are in `VisualStudio2010/obj/DesktopProtocolBefore`.

## Remaining limits

No console or public-provider playback test was performed for this change.
The pre-existing end-to-end video-loading failure remains unresolved.
The desktop JVM, debrid services, JavaScript plugin engine, subtitle pipeline
and complete desktop UI have not been ported. Existing torrent transport and
decoder limitations documented in the main README still apply.

## Follow-up: alternative decompiler recovery (December 1, 2026)

The local audit counted 2,751 Java files, 60 CFR failure markers across 42 files, and 435 files with incomplete control-flow warnings. These warning and failure counts are distinct; a warning does not imply total file failure.

The marker at line 415 belongs to `P2pStreamingEngine.startStreamLocked` (method header at line 413 in the original local CFR output). CFR raised `ConfusedCFRException` around a nested switch in a try block; three option combinations did not resolve it.

Vineflower 1.10.1 produced an alternative body for the method and regenerated all 42 affected files in the local `codigo_fonte_vineflower_falhas/` directory. The local directory count was verified as 42 Java files. The audit reports no explicit failure markers in those outputs. This is not proof of semantic equivalence: output includes mixed Kotlin/Java syntax (for example, `var x: type` and `===`), has not been compiled, and requires bytecode comparison and adaptation. The 435 control-flow warnings remain a separate review task. The Windows native engine DLL has not been decompiled.

### Native torrent implementation and partial contract comparison

The experimental native Xbox client is in `VisualStudio2010/src/NuvioTorrent.cpp`, not TubeBox360. It includes DHT `get_peers`, handshake, magnet parsing, SHA-1 and bencode handling; tests are in `VisualStudio2010/tests/NuvioTorrentTests.cpp`.

The follow-up static review of `NuvioNativeBackend.cpp` found handling for `infoHash`, nested `clientResolve.infoHash`, `fileIdx` from stream or resolve metadata, and magnets in `url` or `externalUrl`. A magnet can be constructed from the hash using `magnet:?xt=urn:btih:`. This agrees with the PC contract for the reviewed fields. Default PC trackers and filename behavior were not rechecked in this follow-up; the earlier bounded filename and tracker adaptations described above are separate findings.

### Validation boundary

No new compilation, console playback, real peer/DHT or metadata test, GPU decoder, Vorbis/Opus, TLS 1.3, QR login, subtitle, PIN, cache or UI validation was performed in this follow-up. The immediate priority remains reproducing issue #4 and collecting sanitized `errores.txt` before restarting the app. The local decompiled files, desktop installation, binary DLL and private session data are not included in this documentation update.
