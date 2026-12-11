# Status

## Documentation and workspace maintenance (2026-12-11)

- [Documentation index](docs/INDEX.md) is the entry point. [Compatibility registry](compatibility/features.yaml) is authoritative for individual feature ratings.
- [Workspace inventory and recovery](../YMM4M-mac27-work/ARCHIVE-PLAN.md) records the local paths for archived test runs, active runtime, official assets, and development DMGs. These materials are local-only. The rebuilt DMG contains an extra diagnostic wrapper and is not the reference image.

## Current compatibility assessment (2026-12-11)

**Development candidate only; full macOS 27 support is not established.** ARM64 host build, contract tests, 36 unit tests and three validators passed. The tested subtitle rendering and WAV export fixes are integrated in patchset6. GUI project opening can still stall (Esc helps in some cases), AquesTalk synthesis fails, audible preview is unverified, and clipboard and Finder drag-and-drop remain partial. The December 11 WAV control jumped to the end with no audio-stream start. Earlier tests showing timeline advancement and buffer submissions are not evidence of audible output, and the difference between runs has not been attributed to a specific cause. No public release audit has been passed.

## Historical measurements and development releases

- **Product runtime `wine-11.0-dxmt-e55ad281-patchset6` is built and active** in the workspace runtime store (patchset5 retained): `d2d1.dll` is rebuilt from the pinned Wine tree with the command-list pointer fixup, and GStreamer 1.28.2 ships bundled inside the runtime (`lib/wine/x86_64-unix/qa-gstreamer-libs`, 25-dylib closure, 8 plugins) with an `@loader_path` rpath on `winegstreamer.so`. The launcher points GStreamer at the bundled directory, the runtime manifest gained a third verified variant, and the compatibility catalog now requires patchset6. Headless verification on the new runtime reproduces every 2026-12-06 reference byte for byte. See the [patchset6 integration evidence](evidence/runtime-patchset6-integration-2026-12-07.md). No DMG has been rebuilt.
- **File audio:** the WAV silence is fixed in the product runtime — the same isolated tone exports at −17.8/−14.5 dB (mean/max) from WAV with the bundled GStreamer (byte-identical to the A/B positive control), while MP3 stays unchanged and byte-identical. The host notice now treats the bundled libraries as present, so no warning appears without a system framework. GUI playback is a separate issue: a WAV-only 12-second test starts Play but the position stays at frame 0 for 15 s, with no audio stream opened in the WASAPI trace. Format-isolated comparison: stereo 16-bit WAV (48000 or 44100) reaches 720/720 and opens the stream; mono int16 (2 runs) neither advances nor opens the stream; mono float32 reaches 61/720 then stops. The same tone as an MP3 advances to 692/720, and a minimal Windows control confirms the shared-mode output device works, so the difference is not the device. The MP4 fixture did not finish opening through either tested route, so playback was not reached. Other codecs remain unverified. See the [GUI preview evidence](evidence/gui-media-preview-2026-12-09.md). See the [audio A/B](evidence/audio-gstreamer-ab-2026-12-06.md) and the [patchset6 evidence](evidence/runtime-patchset6-integration-2026-12-07.md).
- **Japanese subtitles:** root cause found in Wine's d2d1 command list — in-data pointers recorded during `DrawGlyphRun` dangle after the buffer is reallocated, so the replay reads garbage glyph indices for the second and later runs. The pointer-fixup patch (`patches/0005-wine-d2d1-command-list-fixup.patch`) is now integrated in the product runtime: headless exports on patchset6 reproduce the validated fixup output byte for byte (`0aaae189…`, mixed script; `79ca4f31…`, short-text regression), extracted frames show every glyph correctly with no `.notdef` boxes, **and the GUI preview confirms the same — after opening `qa-h-orig.ymmp` through the documented open-modal workaround, the preview pane renders 日本語テストあいうえお with every glyph correct and no boxes** (2026-12-07, vision-checked). The earlier WPF attribution is fully retracted. See the [fixup evidence](evidence/d2d1-command-list-fixup-2026-12-06.md).
- **GUI project open: manual workaround, not fixed.** On 4.57.0.1 Standard with patchset6, File > Open can stall in the "Loading project file" dialog. A long observation detected one completion about **631 s after file selection** (697 s from probe start); it used periodic window pings but no ESC. A follow-up with neither pings nor ESC still showed the original dialog at **+801 s**; automatic recovery is not predictable. A single ping to the loading dialog at +90 s received a reply but left the same dialog for another 52 s. Esc then restored the main window in approximately 6 s, and the project name, timeline and preview were confirmed. This supports the [documented workaround](docs/MAC_SETUP.md#5-既存のymmpを開く), not a fix or long-duration stability guarantee. The stalled memory snapshot shows the dialog-close worker waiting for a synchronous request to be executed by the UI, which was inside the dialog. Minimal WPF tests do not reproduce the failure; neither the natural recovery trigger nor the component responsible for leaving the request pending is established. Startup-load results vary, and 4.55 Lite stalled at a different stage. See the [GUI evidence](evidence/gui-project-open-hang-2026-12-07.md).
- **Multi-item regression and preview rendering (2026-12-08):** a three-item fixture (two VoiceItems with subtitles on frames 0-149/150-299 plus one AudioItem) exported 300/300 frames with both subtitle segments rendering correctly (no missing glyphs), and the GUI preview renders the correct subtitle for the seeked frame (frame 229 → あいうえおかきくけこ, vision-checked). Playback with the ▶ button ends within 0.5 s because AquesTalk1 VoiceItems carry VoiceLength=00:00:00, so in-preview playback observation is replaced by seeked static frames. The save-blocking layer after dialogue Add was identified as a foreground-stealing `title=[]` WPF window (Character settings) residual — an overwrite save with no dialog succeeds, the post-Add save failure is a "no changes" treatment (the empty-serif Add is a no-op, and the Win32Service crash did not reproduce in three runs), and the 4.57 Standard edition does not show the 4.55-Lite-style AquesTalk1 consent modal just from opening Character settings. See `YMM4M-mac27-work/PLAN-items1-6-2026-12-08.md` and `.agent-state/ym27-fix4/gui-tasks-findings.md`.
- **Release-candidate verification (2026-12-10, two isolated workers under one PM):** non-GUI gates all pass — `swift build -c release`, `YMM4MContractTests`, 36 unit tests, and the three validators (22 features, pinned archive/executable hashes, 8 bootstrap sources + 8 mirrors). Rebuilding the development DMG from HEAD produces an image that differs from build 9 by exactly one file (`bin/e1-dbg-wine.sh`, a 745-byte disposable analysis wrapper added to the runtime store on 2026-12-08); the app binary hash is identical and `hdiutil verify` is VALID. Both images are kept locally: `YMM4M-1.0.9-development-arm64.dmg` (465,030,065 B / `ca0ca211…cb8ff9`) and `…-rebuild.dmg` (466,991,118 B / `9cbe4eed…3851`).
- **Tier A measurements (2026-12-10):** dialogue-field typing and host-to-field paste through the field context menu pass; Ctrl/Cmd shortcuts produce no visible change and do not sync the host clipboard (the known no-response Ctrl symptom), and image/item/effect paste could not be judged because the timeline item band does not render for the tested project. Finder drags reach the YMM4 window but add no item and do not switch projects. `core.clipboard` and `core.finder.drag-drop` are now `partial` from `untested`.
- **Audio playback isolation (2026-12-10):** one 440 Hz 12 s tone shows stereo int16 WAV (48000 and 44100) and mono MP3 completing 720/720 with the audio stream opened, while mono int16 WAV never starts the stream (0/720, three observations, waveform display on or off) and mono float32 WAV stops at 61/720. A minimal Windows control confirms the shared-mode output device works; YMM4's own log shows `FFmpegAudioFileSource` throwing `NotSupportedException` on WAV loads. Export audio is unaffected. See the [GUI preview evidence](evidence/gui-media-preview-2026-12-09.md).
- **Round two of the completion push (2026-12-10, same PM, two new workers on the local Qwen4-35B-A3B):** the timeline item band renders only in a tall window (window height is the controlling variable, not zoom), which unblocked item measurements — item Paste and Duplicate from Edit > Item add visible items, while Cmd+V image paste adds nothing and Edit > Item Copy does not sync the macOS clipboard. Finder drags onto the band row, the preview, and the Item panel create no item and do not switch projects. The audio result changed between sessions: the identical mono int16 WAV that stalled at 0/720 in the morning reached 720/720 in about a second in the evening without opening the audio stream, so the earlier format narrowing was session-dependent and real-time GUI audio playback is not demonstrated. See the [GUI preview evidence](evidence/gui-media-preview-2026-12-09.md).
- **Round three (2026-12-10 night, same PM and local model):** inside a single YMM4 process, stereo 16-bit WAV, mono 16-bit WAV and mono MP3 all jumped to the end within about a second without streaming audio, so the morning real-time behaviour is session-gated rather than format-gated; the default output device and its Wine enumeration were identical before and after, and YMM4's log adds a MediaFoundation `NullReferenceException` in `MFAudioFileSource.Read` during an MP3 load. The remaining Tier A gaps closed as well: an audio effect copies and pastes (two checked Compressor rows, vision-checked) and a typed string reaches the macOS clipboard through the field context menu (independent pbpaste check), leaving Cmd+V image paste and the Ctrl/Cmd shortcuts as the measured gaps. See the [GUI preview evidence](evidence/gui-media-preview-2026-12-09.md).
- **Voice synthesis (GUI):** measured as failing for a structural reason. YMM4 4.57.0.1 Standard ships AquesTalk engines as 32-bit PE DLLs and synthesises through the x86-required `YukkuriMovieMaker.Win32Service.exe`; in isolated GUI runs that child process dies at Wine Mono x86 initialisation with `wow64cpu.dll+0x1139`, and pressing the Character-settings voice-preview button relaunches the same service, which crashes the same way before any AquesTalk load. A 2026-12-08 rebuild in Wine's new WoW64 mode (`--enable-archs=i386,x86_64`, disposable copy) still crashes at the same `wow64cpu+0x1139` (mono x86 probe, product-runtime baseline, and a standalone Win32Service launch — 5/5 runs), because on macOS both WoW64 build modes run 32-bit PE through the same wow64cpu mode switch; the remaining remedies are upstream (WineHQ bug 58197 draft, submission pending user approval) and designs that keep the 32-bit engines out of the transition path. See the [bridge analysis](evidence/win32service-aquestalk-2026-12-06.md) and `core.voice.aquestalk1` in `compatibility/features.yaml`.
- **WoW64 boundary:** the crash was reproduced without Mono in a minimal native probe — a 32→64 transition whose call chain includes an RWX (JIT-style) frame corrupts the syscall transition (syscall number in rax becomes garbage, execute violation), 5/5 runs, while the identical stub with a different binary layout passes 5/5. The faulting CPU state (CS=0x0107 in 64-bit code) and Wine's rewind+retry limitation were measured directly. Refuted hypotheses: mscorlib preload order, warm-up calls, concurrent transitions (~7.45 M calls/4 s), MAP_JIT, and the existing Wine rescue path. See the [save/save A/B evidence](evidence/gui-dialogue-save-ab-2026-12-06.md) and the upstream draft in `.agent-state/ym27-fix4/upstream-bug-58197-draft.md` (submission pending user approval).
- **Ctrl+S after dialogue Add:** measured alongside the synthesis bridge failure — the Add click relaunches `Win32Service.exe` within 3 s, which crashes again at Wine Mono x86 init, and abnormal-termination backups from three separate sessions that each pressed Add contain zero timeline items. The post-Add save failure therefore belongs to the same WoW64/Mono root cause as synthesis (the exact save-blocking mechanism is still not isolated); it is no longer attributed to keyboard delivery alone.
- The source changes (including the patchset6 runtime integration and the notice detection update) are not in the existing v1.0.8 DMG, and no DMG has been rebuilt. The sections below record the historical releases.

## v1.0.8 release (2026-12-05): silent-audio host notice

v1.0.8 adds one user-visible behaviour and no runtime change: the host now
tells the user when the GStreamer runtime is missing, because YMM4 imports
audio through Media Foundation and Wine's demuxers come from `winegstreamer`.
Previously that failure was silent — the export completed and produced an AAC
track at −91 dB. The notice appears at the settings gate and after
launch/open, in Japanese and English. `evidence/w1-stop-conditions-2026-12-03.md`
records the measurement that led here, including the DirectWrite boundary for
the missing glyphs.

## v1.0.7 release (2026-12-03): macOS 27.2.1 / YMM4 4.57.0.1 Standard audit

On Apple M3 Ultra / macOS 27.2.1 (26B131), the supplied official Standard
archive passed maintenance-candidate installation and receipt revalidation.
Using the existing Wine 11.0 / DXMT patchset5 runtime and a workspace prefix,
8 runtime fixtures and 100 compute iterations passed. YMM4 CLI help and its
main window, first-run dialogs, and File menu were observed. The native host's
English and Japanese initial screens passed targeted accessibility checks;
an empty project saved through the YMM4 GUI. Japanese text reached the
dialogue field and an Add click consumed it, but no dialog appeared on save
and no project was written, so text-item persistence is unverified. The
empty-project CLI export failed while the FFmpeg writer settings were
unconfigured (0 Hz / framerate 0). Once the writer settings matched the
project timeline, YMM4's public `--encode` produced a decoder-valid 5 s
H.264 1920×1080/60 fps + AAC 48 kHz MP4. That render was a blank timeline.
A content-bearing export (VoiceItem.Serif set) then completed as a valid
1920×1080/60 fps, 300-frame H.264/AAC MP4 (`qa-serif.mp4`), but long
Japanese lines render some glyphs as `.notdef` boxes (テ/ト from
`日本語テストあ` onward) in both the WPF preview and the export; raw
`GetGlyphIndices` returns correct distinct GIDs, font swaps are
byte-identical. A 2026-12-05 measurement of every Wine DirectWrite layer
(cmap, `IDWriteFontFallback::MapCharacters`, `IDWriteTextAnalyzer::GetGlyphs`,
`IDWriteTextLayout::Draw` with the exact WPF parameters,
`IDWriteGlyphRunAnalysis`, `IDWriteFontFace::GetGlyphRunOutline`) returns the
correct glyph ids (テ=1589, ス=1576, ト=1591) and correct outlines, so the
fault sits above Wine's dwrite in the WPF managed text stack and is left
unfixed (YMM4 must not be patched). File audio also decodes to silence:
Media Foundation rejects WAV with `Unsupported demuxer 0xc000007a` because
the host lacks GStreamer.framework for `winegstreamer`, so exported AAC is
−91 dB even though muxing is correct; the remedy is host-side and documented.
After dialogue
entry, Ctrl+S/menu/Space are unresponsive (cause unisolated; YMM4-internal
patching is out of scope). Full one-shot setup and project round trip
remain unverified. 4.57 Lite is not enabled in the new maintenance family.
See [evidence](evidence/ymm4-4.57-macos272-2026-11-28.md),
[evidence](evidence/glyph-box-exec-2026-12-02.md),
[evidence](evidence/glyph-box-plan-2026-12-02.md), and
[evidence](evidence/w1-stop-conditions-2026-12-03.md) for scope and
reproduction.

## v1.0.6 release (2026-10-15)

Open-failure repair, still **EXTERNAL_ONLY** (YMM4M's own MIT code,
bootstrap/stage/gate scripts, `bootstrap.lock.json`, the bundled `Brewfile`,
four Wine/DXMT patches, eight gate fixtures, compatibility catalogue —
nothing else). Ad-hoc signed, not notarized. `LEGAL-AUDIT-v1.0.6.md` is the
executed Phase G gate for this artifact; it incorporates v1.0.5 by reference
(no new bundled file kinds, only YMM4M-authored content changes).

Changes since 1.0.5 (see `CHANGELOG.md`):

- Launch/check require existing runtime manifest, prefix registry, readable
  exe, and existing media folder; custom `.../current` pairs verify binding.
- All UI tasks run as `Task { @MainActor in }`; `projectURL!` removed; host
  notice also on launch.
- Rosetta without `/usr/bin/arch` fails closed (Swift + bootstrap + plan).
- Custom runtime/prefix whitespace/colon rejected before the build (UI +
  bootstrap); renamed ZIPs hashed before the build (known hashes pass
  regardless of filename).
- Free-space measured per destination volume; prefix-only path preflights
  `hb-subset`; empty Japanese font file is regenerated.
- Docs: `MAC_SETUP.md` v1.0.6 Gatekeeper/toolchain/space/whitespace notes,
  `RELEASE_DMG_NOTICE.txt` + `build-release-dmg.sh` defaults to v1.0.6.

Verified on Apple M1 Max / macOS 27.0: `swift build` (incl.
warnings-as-errors), contract tests in Japanese and English locales
(Rosetta no-arch fail-closed, 8 new bilingual pairs), all 32 Python unit
tests, runtime-lock / compatibility / bootstrap-lock validators, `sh -n`,
DMG read-only mount, strict ad-hoc signature, ARM64, catalog equality,
forbidden-payload scan, and GUI launch + clean quit. Production
runtime/prefix/YMM4 (4.55.1.1 Standard current, Lite previous) still pass
CLI help. Full log: `evidence/v1.0.6-open-failure-repair-2026-10-15.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix (including all 4.56-specific behavior),
Win32Service crash-impact confirmation, GPU Metal-work tracing across a
real session, and a clean-machine hardware matrix beyond this M1 Max /
macOS 27.0 run. Concurrent-setup mutual exclusion stays open (every step
is fail-closed, so nothing breaks, but a double run wastes hours).

## v1.0.5 release (2026-09-21)

Simple-setup GUI audit fixes, still **EXTERNAL_ONLY** (YMM4M's own MIT code,
bootstrap/stage/gate scripts, `bootstrap.lock.json`, the bundled `Brewfile`,
four Wine/DXMT patches, eight gate fixtures, compatibility catalogue —
nothing else). Ad-hoc signed, not notarized. `LEGAL-AUDIT-v1.0.5.md` is the
executed Phase G gate for this artifact; it incorporates v1.0.4 by reference
(no new bundled files, only YMM4M-authored content changes).

Changes since 1.0.4 (see `CHANGELOG.md`):

- Rosetta functional check runs before the one-shot setup's file panels.
- Usage help announces YMM4's own first-run dialogs; setup-start status
  says not to quit; free-space note states the hour-scale time expectation.

Verified on Apple M1 Max / macOS 27.0: fresh-state (settings cleared) host
window in Japanese and English (v1.0.5 badge, 0/4 counter, gated launch
buttons), live preflight remedy text, `swift build` (incl.
warnings-as-errors), contract tests in Japanese and English locales,
all 32 Python unit tests, runtime-lock / compatibility / bootstrap-lock
validators, DMG read-only mount, strict ad-hoc signature, ARM64, catalog
equality, forbidden-payload scan, and GUI launch + clean quit. Full log:
`evidence/simple-setup-gui-audit-2026-09-21.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix (including all 4.56-specific behavior),
Win32Service crash-impact confirmation, GPU Metal-work tracing across a
real session, and a clean-machine hardware matrix beyond this M1 Max /
macOS 27.0 run. Concurrent-setup mutual exclusion stays open (every step
is fail-closed, so nothing breaks, but a double run wastes hours).

## v1.0.4 release (2026-09-21)

YMM4 v4.56 maintenance-train support, still **EXTERNAL_ONLY** (YMM4M's own
MIT code, bootstrap/stage/gate scripts, `bootstrap.lock.json`, the bundled
`Brewfile`, four Wine/DXMT patches, eight gate fixtures, compatibility
catalogue — nothing else). Ad-hoc signed, not notarized.
`LEGAL-AUDIT-v1.0.4.md` is the executed Phase G gate for this artifact; it
incorporates v1.0.3 by reference (no new bundled files, only YMM4M-authored
content changes).

Changes since 1.0.3 (see `CHANGELOG.md`):

- New catalog family `4.56-runtime-boundary-1`: official 4.56.1.0
  Standard/Lite install as provisional candidates with confirmation;
  same-train micros with an unchanged boundary are covered automatically.
- Maintenance candidates accept their train anchor (`accepts()` `>=`).
- Install receipts stay readable on macOS 27 (atomic-only writes;
  unreadable receipts classify as unverifiable, fail-closed).

Verified on Apple M1 Max / macOS 27.0: official 4.56.1.0 asset verification,
candidate install and reclassification (both editions), CLI help (both
editions), a visibly rendered Standard 4.56.1.0 main window, and a
production-path Standard→Lite rollback — all in an isolated YMM4 store.
`swift build` (incl. warnings-as-errors), contract tests in Japanese and
English locales (train accept/deny, receipt re-read regression), all 32
Python unit tests, runtime-lock / compatibility / bootstrap-lock validators,
DMG read-only mount, strict ad-hoc signature, ARM64, catalog equality,
forbidden-payload scan, and GUI launch + clean quit. Full log:
`evidence/ymm4-4.56-maintenance-2026-09-21.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix (4.56 behavior beyond install/CLI/main-window is
unverified), Win32Service crash-impact confirmation, GPU Metal-work tracing
across a real session, and a clean-machine hardware matrix beyond this M1
Max / macOS 27.0 run. Upstream v4.56.1.1 exists but was not installed.

## Implemented

- SwiftPM build graph for ARM64 host, core, protocol, and separate native encoder
- `RuntimeBackend` boundary with safe Rosetta/Wine probing and disabled research backend
- WPF software profile as the default configuration
- M: media-root path containment
- Versioned, length-prefixed localhost bridge protocol with session-token authentication
- Native raw video/audio receiver for protocol and format discovery
- Dependency-free YMM4 ZIP, PE architecture, and .NET deployment inspection
- Hash-verified, traversal-safe installation of a user-supplied YMM4 archive
- Redacted environment evidence and diagnostic text
- Compatibility registry, legal boundaries, third-party notice structure, and tests
- Wine 11.0, Wine 11.15, and CrossOver 26.3 runtime baselines
- CrossOver WineD3D, DXMT, and D3DMetal comparison with application-owned logs
- Isolated Noto Sans CJK JP font fallback for Wine prefixes
- Full Xcode 26.6 toolchain selected at `/Applications/Xcode.app/Contents/Developer`
- Source-built DXMT and Wine Direct2D compatibility patches with standalone public-API reproducers
- Sanitized Wine launch environment that excludes host credentials, agent sockets, and dynamic-loader injection variables
- YMM4 public-UI image/audio import, isolated project save/reopen, and preview playback probes
- Wine DirectWrite locale-fallback correction with a documented `MapCharacters` reproducer and regression assertion
- DXMT compute-pipeline device initialization-order correction with a documented D3D11 dispatch/readback reproducer
- Public-UI H.264/AAC video import, normal save/close/reopen, FFmpeg software-frame upload, and matched-setting export evidence
- Public-UI JPEG, MP3, and animated-GIF import, persistence, and matched-setting export evidence; one non-reproduced DXMT pure-virtual observation retained without a speculative patch
- CrossOver-free Wine 11.0 + source-built DXMT candidate with a small macOS-driver Metal-view bridge for top-level and child HWND swap chains
- Reproducible clean-runtime staging script that rejects CrossOver-derived inputs and reproduces the verified candidate hashes without overwriting an existing destination
- Host-side clean-runtime discovery and pinned SHA-256 manifest validation; only the verified Wine 11.0/DXMT file set receives the required library paths and DLL overrides
- Wine-managed client-surface Metal bridge that keeps DXMT's child-HWND preview confined to the preview pane while preserving WPF software rendering
- Version-scoped native macOS Japanese-input overlay and private temporary-file/Unicode-event bridge for YMM4 Lite 4.55.1.1; it never presses Add automatically
- Allow-listed developer launch environment matching the product backend; arbitrary host credentials and loader settings are no longer inherited by `tools/run-ymm4.sh`
- ARM64 development app-bundle builder plus Finder `.ymmp` intake, contained `M:` media mapping, non-overwrite protection, and SHA-256 YMM4 compatibility gating
- Atomic YMM4 version selection/rollback primitive that preserves installed versions and refuses non-symlink channels or escaping version links
- Hash-pinned YMM4 4.55.1.1 standard-edition ZIP installation and startup alongside Lite
- Persistent setup settings with safe legacy managed-path normalization to existing `current` channels
- Official GitHub asset-receipt verification for provisional same-family YMM4 maintenance candidates; exact known-compatible hashes remain a separate classification
- Standard/Lite-separated shared YMM4 user-data roots plus one-click `current`/`previous` rollback, preserving settings across managed version switches

## Verified baseline

- YMM4 v4.55.1.1 Lite is AMD64 and self-contained on .NET 10.0.10.
- YMM4 v4.55.1.1 standard edition is AMD64 and self-contained on .NET 10.0.10. Its official ZIP passes safe inventory and install checks, CLI help completes, first-run prompts reach the enabled main window, and a second launch in the same prefix reaches the main window directly.
- All five YMM4M setup values survive an isolated defaults-domain reload. Legacy managed runtime, prefix, and YMM4 paths migrate idempotently only when the corresponding `current` channel exists; source-ZIP/media paths and arbitrary custom paths remain unchanged.
- Official 4.55.1.0 Lite, verified 4.55.1.1 Lite, and official 4.55.1.1 Standard have identical self-contained .NET/WPF host-boundary hashes. A synthetic future 4.55.1.2 contract proves official receipt validation, provisional classification, shared edition settings, and atomic rollback without promoting the candidate to known-compatible.
- The YMM4 CLI loads successfully on Wine 11.0, Wine 11.15, and CrossOver 26.3.
- The unpatched WineD3D and D3DMetal baselines stop at `ID2D1Device6.CreateDeviceContext`; unpatched DXMT stops at `IDXGISwapChain.GetBuffer(IDXGISurface2)`.
- The isolated, source-patched DXMT/Wine development runtime passes the eight-fixture D3D11, DXGI, Direct2D, and DirectWrite regression suite.
- YMM4 v4.55.1.1 Lite opens a project, advances preview playback, and visibly renders an imported 640x360 PNG.
- YMM4's own log confirms the imported 48 kHz WAV reaches FFmpeg open, resample, seek, and first read.
- YMM4 FFmpeg software export produces a 5.000-second H.264/AAC MP4 at 1920x1080/60 fps with 48 kHz stereo audio; the extracted 2-second frame places the 640x360 PNG exactly at canvas center and the audio stream is non-silent.
- Project save and reopen preserve TextItem, ImageItem, and AudioItem records in the isolated test project.
- Fifteen consecutive Direct2D create/render/destroy cycles pass with the candidate patch set.
- Wine's system font fallback now maps Japanese from an Arial base to Noto Sans CJK JP with complete glyph coverage in isolated/shared factories and empty/`ja-JP` locales.
- YMM4 Lite preview and a 10.000-second 1280x720/30 fps H.264/AAC export visibly preserve `日本語テストABC123` without missing-glyph boxes.
- One hundred D3D11 device/compute/dispatch/readback cycles pass after correcting `ArgumentEncodingContext` member initialization order; the final build contains neither the diagnostic receiver fallback nor temporary tracing.
- An isolated three-second H.264/AAC video survives public-UI import, normal save/close/reopen, and preview decoding; matching the project and FFmpeg-writer dimensions produces a valid 1920x1080/60 fps H.264/AAC round trip. The earlier readback exception is reproduced only when those dimensions differ, before Direct2D bitmap readback is entered.
- Isolated JPEG and MP3 items survive public-UI import and normal save/close/reopen. An animated GIF imports through YMM4's video path, persists as a `VideoItem`, and produces distinct frames in valid five-second H.264/AAC exports. Three additional matched-setting exports are byte-identical; the prior DXMT pure-virtual/illegal-instruction stop has not recurred in four controlled runs.
- A clean candidate assembled from Wine Stable 11.0 resources plus only source-built patched Wine/DXMT files passes the eight-fixture suite, including 100 compute iterations and child-HWND swap-chain creation. YMM4 Lite CLI help exits successfully, and the GUI reaches the titled main window and closes normally without using CrossOver files.
- The reproducibly staged clean candidate completes YMM4 Lite's own FFmpeg export of the isolated Japanese project: H.264 1280x720/30 fps plus non-silent AAC 48 kHz stereo, 3.000 seconds. The extracted frame visibly preserves `日本語テストABC123`, and the project and writer settings hashes remain unchanged.
- With `DisableHWAcceleration=1` present in the dedicated prefix, the clean managed-surface candidate visibly renders YMM4's menus, item pane, preview pane, timeline, and dialogue field; its eight-fixture suite still passes, including 100 compute iterations and top-level/child HWND swap chains.
- The macOS Japanese Romaji IME confirms `日本語` in Wine Notepad and in a standalone WPF TextBox built with .NET 10.0.10. The fixture's `PresentationCore.dll` and `PresentationFramework.dll` hashes exactly match YMM4 Lite's corresponding self-contained runtime files. YMM4's dialogue field still accepts the ASCII control but not the confirmed Japanese composition, narrowing the failure to YMM4's input-control path rather than macdrv or WPF generally.
- A correctly focused Wine boundary trace shows the marked-text progression and completed `日本語` reaching YMM4's Wine content view while the dialogue field remains unchanged, so no speculative Wine patch was added. The native-host committed-text workaround then transferred `日本語` into that field under the clean candidate and exited zero without pressing Add or modifying a project.
- The native-overlay `日本語` string was added through YMM4's public button, visibly rendered, and saved in a new isolated project whose public JSON retains the exact string. Follow-up isolation showed that both former failure controls select AquesTalk1, which vanilla YMM4 Lite does not include. Empty, Text-only, and Text/Image/Audio projects open; the current candidate reopens the saved Japanese Text/Image/Audio control 3/3 times in fresh Wine-server sessions. PROJECT001 is restored to pass for the tested Lite-supported item set.
- The new allow-listed `tools/run-runtime-fixtures.sh` rebuilt and reran the complete current-runtime suite: all eight fixtures pass, including 100/100 D3D11 compute iterations, top-level/child-HWND swap chains, Direct2D contracts and complete Japanese DirectWrite fallback.
- The isolated JPEG/MP3/animated-GIF project completed three matched 1920x1080/60 exports on the current candidate. The outputs are byte-identical and contain distinct decoded frames at 0.5, 1.5 and 2.5 seconds. The old one-time DXMT native stop has now failed to reproduce in four controlled runs and remains historical rather than a current blocker.
- The isolated H.264/AAC project visibly renders frame 0 and the officially documented Ctrl-middle-click action changes the in-memory timeline, confirmed by YMM4's unsaved-project dialog on normal close. The original project remains byte-identical. Persisted split/reopen is still open because the current custom WPF Save As picker renders as a blank top-level surface and exposes no focused edit control.
- A reproducible unsigned ARM64 development bundle contains the expected `.ymmp`/`.ymme` document declarations. LaunchServices delivered an isolated `.ymmp`; the host mapped it to `M:\core-japanese-noto.ymmp`, YMM4's public settings recorded that path, the main window appeared, and normal close preserved the source hash. Contract tests cover containment, idempotent `M:` creation, conflict preservation, and executable hash classification. `.ymme` installation behavior is not guessed.

## v1.0.3 release (2026-09-21)

macOS 27 support, still **EXTERNAL_ONLY** (YMM4M's own MIT code,
bootstrap/stage/gate scripts, `bootstrap.lock.json`, the bundled `Brewfile`,
four Wine/DXMT patches, eight gate fixtures, compatibility catalogue —
nothing else). Ad-hoc signed, not notarized. `LEGAL-AUDIT-v1.0.3.md` is the
executed Phase G gate for this artifact; it incorporates v1.0.2 by reference
(no new bundled files, only YMM4M-authored content changes).

Changes since 1.0.2 (see `CHANGELOG.md`):

- Rosetta availability is a functional x86_64-execution check (the macOS
  27.0 upgrade wipes the installed runtime while keeping the oahd marker);
  setup and the bootstrap preflight fail fast with the exact reinstall
  command instead of "completing" into an unlaunchable state.
- DXMT build prerequisites detected up front: the Metal shader compiler
  (full Xcode only) is reused process-locally for the DXMT step when needed,
  and the DXMT Unix library's toolchain `@rpath` libc++ reference is pointed
  at the system C++ runtime so Wine can load `winemetal.so` on macOS 27.
- macOS 27 joins macOS 26 as a validated host (`HostCompatibility` 26/27).

Verified on Apple M1 Max / macOS 27.0 (Command Line Tools + Xcode.app 26.4.1
with the Metal Toolchain component; Rosetta 2 reinstalled after the OS
upgrade wiped it): a full clean bootstrap (Wine 11.0 + DXMT build, stage,
prefix, 8-fixture + compute100 gate pass with `finalized runtime fixture
gate`), the production setup path with a hash-verified official 4.55.1.1
Lite ZIP (fresh install, M: mapping), launch, and a visibly rendered Lite
main window (menu, preview, timeline, dialogue field) after its first-run
update-check and About dialogs. The host setup window was verified in both
Japanese and English locales with the v1.0.3 badge. `swift build` (incl.
warnings-as-errors), contract tests (Rosetta/HostCompatibility/metal-gate
assertions), all 32 Python unit tests, runtime-lock / compatibility /
bootstrap-lock validators, bootstrap `--plan` and `--check-urls` (exit 0),
`sh -n`, and `plutil -lint` all pass. Full log:
`evidence/v1.0.3-macos27-setup-launch-2026-09-21.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix, Win32Service crash-impact confirmation, GPU
Metal-work tracing across a real session, and a clean-machine hardware matrix
beyond this M1 Max / macOS 27.0 run. YMM4 v4.56.1.0 exists upstream
(2026-09-05 builds; the Lite first-run updater offers it) but is not in the
catalog and was not installed; 4.56.x compatibility remains a separate,
evidence-gated catalog decision.

## v1.0.2 release (2026-09-11)

Setup hardening, still **EXTERNAL_ONLY** (YMM4M's own MIT code,
bootstrap/stage/gate scripts, `bootstrap.lock.json`, the bundled `Brewfile`,
four Wine/DXMT patches, eight gate fixtures, compatibility catalogue —
nothing else). Ad-hoc signed, not notarized. `LEGAL-AUDIT-v1.0.2.md` is the
executed Phase G gate for this artifact; it incorporates v1.0.1 by reference
(the only added file is YMM4M's own MIT Brewfile).

Changes since 1.0.1 (see `CHANGELOG.md`):

- The setup remedy's `Brewfile` ships inside YMM4M.app; missing-prerequisite
  detection covers `flex` and missing Homebrew with exact commands.
- Free-space gates (~10 GiB full / ~2 GiB prefix-only) stop before any download.
- Long silent steps emit liveness lines; the host forwards the new `[gate]` tag.
- Whitespace-safe compile-cache fallback (`YMM4M_COMPILE_CACHE_ROOT` wins).

Verified on Apple M1 Max / macOS 26.5 (Command Line Tools only, no full
Xcode): `swift build` (incl. warnings-as-errors), contract tests including the
new whitespace-cache test, all 31 Python unit tests, runtime-lock /
compatibility / bootstrap-lock validators, bootstrap `--plan`, preflight
aggregation with exit 2 before downloads, bundled-layout Brewfile resolution,
DMG read-only mount, strict ad-hoc signature, ARM64, catalog equality,
forbidden-payload scan, and GUI launch + clean quit in both Japanese and
English locales. ASan-instrumented contract tests could not run on this host:
even a minimal ASan binary spawning `/bin/echo` hangs (macOS 26.5 CLT Swift
6.2.3 toolchain behavior, unrelated to YMM4M code). Full log:
`evidence/v1.0.2-setup-hardening-2026-09-11.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix, Win32Service crash-impact confirmation, GPU
Metal-work tracing across a real session, and a clean-machine hardware matrix
(including full bootstrap timing).

## v1.0.1 release (2026-09-11)

Portability and diagnostics hardening, still **EXTERNAL_ONLY** (YMM4M's own
MIT code, bootstrap/stage/gate scripts, `bootstrap.lock.json`, four
Wine/DXMT patches, eight gate fixtures, compatibility catalogue — nothing
else). Ad-hoc signed, not notarized. `LEGAL-AUDIT-v1.0.1.md` is the executed
Phase G gate for this artifact; it incorporates v1.0.0 by reference because
no new bundled content kinds were added.

Changes since 1.0.0 (see `CHANGELOG.md`):

- Core diagnostics are fully Japanese/English (`CoreLanguage` /
  `CoreMessages`, `message(for:)`); error cases and APIs unchanged.
- Dead Internet Archive mirrors demoted to documentation-only; `--check-urls`
  probes effective download candidates only (scheduled availability gate green
  again). Pinned sources/hashes identical to 1.0.0, so staged runtimes need no
  re-validation.
- Rosetta execution-probe fallback plus a bilingual `arch` preflight error.
- Non-blocking untested-OS notice on macOS majors other than 26.
- `tools/build-release-dmg.sh` takes version/notice/audit arguments.

Verified on Apple M1 Max / macOS 26.5 (Command Line Tools only, no full
Xcode): `swift build`, contract tests including the five new
bilingual/Rosetta/host tests, all Python unit tests including the two new
mirror/check-urls tests, runtime-lock/compatibility/bootstrap-lock validators,
bootstrap `--plan` and `--check-urls` (exit 0), and a `tools/inspect-system.py`
capture. Full log: `evidence/v1.0.1-audit-fixes-2026-09-11.md`.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature /
notarization, Windows-reference frame/audio comparison, the full Tier A
editing/playback matrix, Win32Service crash-impact confirmation, GPU
Metal-work tracing across a real session, and a clean-machine hardware matrix
(M2/M3/M4/Ultra and other 26.x point releases unmeasured).

## v1.0.0 release (2026-09-07)

This is the first tagged release. It is an **EXTERNAL_ONLY** distribution of
YMM4M's own MIT code: the DMG bundles the app, the bootstrap/stage/gate scripts,
`bootstrap.lock.json`, the four Wine/DXMT patches, the eight gate fixtures, and
the compatibility catalogue — and nothing else. YMM4, Wine, DXMT, FreeType,
Noto, LLVM, NVAPI, mingw-directx-headers, CrossOver, and Microsoft components
are never bundled. `LEGAL-AUDIT-v1.0.0.md` records the resolved public level for
every DMG component (no `UNKNOWN` remains) and is the executed Phase G gate for
this artifact.

Changes since build 12:

- Runtime trust: `RosettaWineBackend.validateCleanRuntime` accepts schema-2
  manifests — pinned source + patch attestation plus a recorded 8-fixture /
  compute-100 gate against the exact staged binaries, instead of matching one of
  a few audited whole-file PE hashes. Schema 1 is unchanged. MinGW GCC is no
  longer pinned to an exact patch level.
- Download resilience: `bootstrap.lock.json` schema 2 with verifiable
  `mirrors[]`; `download()` falls through them, `--check-urls` probes every
  host, and a scheduled CI job tracks upstream availability.
- `WINEDEBUG` defaults to `-all` (opt in with `YMM4M_WINEDEBUG`).
- Unbuildable `wined3d-vulkan` / `wined3d-opengl` UI profiles removed.
- `LSMinimumSystemVersion` / `Package.swift` platform set to macOS 26.
- Bootstrap preflight collects all missing prerequisites at once; new `Brewfile`.
- Full Japanese / English localization of the setup window.
- `docs/WIN32SERVICE_INVESTIGATION.md` (B1) and `docs/GPU_EXPECTATIONS.md` (B4)
  record the static analyses; no launch-path behaviour changed for either.

Unchanged and still open (disclosed in `README.md`; not blockers for an
EXTERNAL_ONLY build of YMM4M's own code): Developer ID signature / notarization,
Windows-reference frame/audio comparison, the full Tier A editing/playback
matrix, Win32Service crash-impact confirmation, GPU Metal-work tracing across a
real session, and a clean-machine hardware matrix.

## Blocking gates

> The gates below remain open. For v1.0.0 they are **disclosed limitations of an
> EXTERNAL_ONLY release**, not blockers, because the artifact distributes none
> of the third-party runtime. They must all be closed before any release that
> bundles a prebuilt Wine/DXMT runtime.

- Direct Japanese IME composition still fails in YMM4's dialogue field even though the same Wine/prefix passes standard Win32 and runtime-matched WPF controls. The native ARM64 overlay passes the IME001 hiragana, katakana, kanji-candidate, Space/Enter, phrase, cursor, Backspace, and shortcut-suppression matrix, and explicitly transfers committed text to the tested YMM4 Lite 4.55.1.1 field; this remains a version-scoped workaround. Video thumbnail/split editing, audible playback, effects, remaining media-format cases, and Windows-reference export comparison still need repeatable Tier A verification.
- AquesTalk1 VoiceItem projects reach an enabled owner-modal window titled `AquesTalk1`, while the main window is disabled. Its WPF surface is black and exposes no MSAA child controls under the current candidate. Official YMM4 documentation confirms that vanilla Lite omits AquesTalk and provides it only as an optional plug-in; it was not installed because component/license decisions are deferred to the final release audit. This is tracked separately from PROJECT001 as unsupported on the tested vanilla Lite component set.
- The clean Wine 11.0 + source-built DXMT candidate is not yet a shipping runtime: full component/source inventory, licensing decision, packaging, and release validation remain open. Its local staging script reproduced identical verified binaries and passed the eight-fixture suite; the older CrossOver-derived staging root remains strictly non-distributable.
- Clean-candidate GUI startup reproducibly emits a native-crash banner during `YukkuriMovieMaker.Win32Service.exe` Mono initialization. A process trace identifies that child process; the traced YMM4 main process still reaches the titled window and closes with status zero. YMM4's public log separately records repeated `System.Management.WmiNetUtilsHelper` initialization failures. The service role and feature impact remain unassigned, and no speculative workaround is applied.
- No Windows reference renders or hardware/OS test matrix are available.
- A Developer ID identity and Apple restricted cross-architecture entitlement have not been supplied.
- Signing, notarization, YMM4's own in-app updater behavior, automatic crash-loop rollback, and the release-time license audit remain unexecuted. User-selected official ZIP maintenance intake and manual previous-version rollback are implemented.
- Development packaging is implemented and audited. It remains runtime-free, ad-hoc, non-notarized, and not release-ready.

## Full-audit update (2026-08-29)

- Swift warning-as-error, AddressSanitizer, and ThreadSanitizer builds and contract tests pass. The C# warning gate is blocked because the `dotnet` SDK is not installed.
- The runtime fixture runner now builds all eight Win32 fixtures with `-Wall -Wextra -Werror`; all eight pass and compute remains 100/100. The text-input helper also rebuilds warning-clean with its pinned reproducible hash.
- A separate warning-clean D3D11 create/compute/dispatch/readback stress run passes 1,000/1,000. Direct2D remains evidenced at 15 cycles, so its required 1,000-cycle stress gate is still open.
- A Metal System Trace directly records 200 command-buffer submissions, 300 encoders, and 300 GPU intervals for the DXMT compute fixture, with zero command-buffer-error rows. This proves the low-level compute path uses the GPU, not the complete YMM4 rendering matrix.
- Tier A drag-and-drop (`DND001`) and clipboard (`CLIP001`) are now explicitly registered as `untested` instead of being absent from the machine-readable registry.
- Developer ID signing is unavailable by user confirmation. Release signing, notarization, stapling, Gatekeeper release assessment, and a release-ready DMG are not possible in this environment.
- A runtime-free ARM64 development app was built at `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-29/YMM4M-pre-alpha-development.app`. It has only a linker-generated ad-hoc signature and is not a release artifact.
- With explicit user authorization, that app was packaged as the development-only `YMM4M-0.1.0-prealpha-development-adhoc.dmg`. Its internal checksum and read-only mount inspection pass, but Gatekeeper rejects it as expected because it has no Developer ID signature or notarization. The unpublished local release draft is `release-drafts/v0.1.0-prealpha-development.md`; no GitHub draft exists because the repository has no HEAD commit or remote.
- Full results and trace inventory hashes are in `evidence/full-audit-gates-2026-08-29.md`. The final release-license audit document remains unopened because the pre-release gates are not complete.

## Guided setup and development build 2 (2026-08-30)

- The native host now exposes the actual launch requirements as a numbered setup flow: validated Wine/DXMT runtime, dedicated WPF-profiled prefix, official YMM4 executable, and optional project/media root.
- Users can check settings, launch YMM4 without a project, or choose and open a contained `.ymmp` directly from the app. UI-selected prefixes use the same sanitized backend and do not bypass runtime hashes, safe-prefix checks, WPF profile checks, executable classification, or M: containment.
- `docs/MAC_SETUP.md` documents how to open the ad-hoc app on Mac without globally disabling Gatekeeper, which paths to select on the current development machine, how to launch YMM4/open a project, and the Japanese input workaround.
- Development build 2 is `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-prealpha2-development-adhoc.dmg`, SHA-256 `f12f7ace403d8a95834dfb4aa0e12e71c2b68d0bb142b7e2370b9c656b199746`. It remains ad-hoc, non-notarized, Gatekeeper-rejected, and not release-ready.
- UI and DMG evidence is in `evidence/setup-ui-development-dmg-2026-08-30.md`. The local release draft is updated to pre-alpha 2; no hosted draft exists because Git still has no HEAD or remote.

## Automatic runtime/prefix bootstrap (2026-08-30)

- The setup action now fetches only lock-pinned HTTPS inputs, verifies every archive SHA-256 and member path, applies the recorded Wine/DXMT patches, builds, clean-stages, and creates a dedicated WPF-profiled prefix after explicit confirmation.
- Wine now uses FreeType with pinned 2.14.3 source headers. The pinned Noto TTC is converted to a prefix-local Japanese OTF, so the result does not depend on a user-installed host font.
- The missing Direct2D Premultiply implementation was recovered into the recorded compatibility patch after a fresh-build fixture exposed it. Prefix service shutdown no longer waits indefinitely.
- Wine PE source/build paths are normalized. Two independent build roots produced byte-identical `d2d1.dll` and `dwrite.dll`, allowing strict whole-file runtime hashes to remain enabled.
- A new runtime and new prefix passed all eight fixtures, including compute 100/100, Premultiply/3D transform, Japanese output (`wrote=1`), and shared/isolated DirectWrite fallback. Evidence is in `evidence/automatic-runtime-prefix-bootstrap-2026-08-30.md`.
- This validates local bootstrap only. Generated runtime redistribution and the remaining Tier A/release gates are still open.
- Development build 3 is `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-prealpha3-development-adhoc.dmg`, SHA-256 `33248b15eae13b1d7a87b4fbeb90145e6d77461963ebb86d2bfd9996b7adabfe`. The completed bundle has a valid explicit ad-hoc signature; the DMG contains no YMM4/Wine/DXMT binaries or font payloads and remains Gatekeeper-rejected/non-notarized by design.

## v0.1.0 update-resilience and ZIP setup (2026-08-30)

- Runtime and prefix are created in version-specific directories and activated through validated `current` channels. Prefix binding records the runtime profile and prefix schema; mismatches fail closed.
- The UI accepts the user-supplied official YMM4 ZIP, validates archive/exe SHA-256 and archive structure, installs under `YMM4/versions`, and exposes `YMM4をMacで開く`.
- `compatibility/ymm4-releases.json` schema 2 binds exact known Standard/Lite 4.55.1.1 hashes and a narrow future 4.55.1.x maintenance family. Unknown stable assets require official name/size/SHA-256, safe ZIP, AMD64 GUI PE, and unchanged .NET/WPF boundaries; they remain provisional rather than known-compatible.
- Swift warnings-as-errors/contracts, the real official ZIP contract, Python 16/16, validators, and all eight runtime fixtures with compute 100/100 pass.
- v0.1.0 development build 4 DMG is `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-development-adhoc.dmg`, 607,858 bytes, SHA-256 `9bc7987d87f967fa967382f110a1dfe0064a2a634d1130a03ee4e2e57df3e2de`. Read-only mount, ad-hoc signature, ARM64, bundled catalog, forbidden-payload scan, GUI launch and clean quit pass.
- Design/limitations: `docs/UPDATE_COMPATIBILITY_AUDIT.md`. Evidence: `evidence/update-resilience-zip-launch-v0.1.0-2026-08-30.md`.
- GitHub CI run `33274607296` passed. A `v0.1.0` draft prerelease (release ID `379098975`) with the matching DMG asset exists; it is not published.

## YMM4 maintenance candidates and development build 8 (2026-08-30)

- Managed Standard and Lite installs have separate shared `user-data` roots, preserving settings/logs/backups across managed version switches without rewriting YMM4 settings formats. Legacy Lite data is copied and retained.
- The app exposes a confirmed previous-version rollback. Candidate and previous targets are revalidated before an atomic channel switch; tampered or escaping targets leave `current` unchanged.
- Official 4.55.1.0 Lite, verified 4.55.1.1 Lite, and official 4.55.1.1 Standard share the recorded nine-file .NET/WPF host boundary. This evidence justifies only the narrow provisional family, not app-layer behavior claims.
- Current development DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build8-development-adhoc.dmg`, 709,530 bytes, SHA-256 `6577e5be1aa053d5829827e9033715f7a993ec00b83765d5f59082e2237b8a40`. Read-only mount, strict ad-hoc signature, ARM64, catalog equality, forbidden-payload scan, and GUI launch/quit pass.

## Automatic setup repair and development build 9 (2026-08-31)

- Reproduced and fixed the empty-runtime setup report: subprocess progress is streamed, full output is logged, compile work moved out of the whitespace-containing Application Support path, and pinned DXMT dependencies replace empty archive placeholders correctly.
- A complete local bootstrap produced and atomically activated `wine-11.0-dxmt-e55ad281-patchset5`; host runtime/prefix validation, 8/8 fixtures, and D3D11 compute 100/100 pass with the GCC 16.2 variant.
- Current development DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build9-development-adhoc.dmg`, 716,434 bytes, SHA-256 `e09ceaf0152c3f7e71ac4a7b561b7d2d6f8abf6dc444d0496e4c70333d6db302`. Read-only mount, strict ad-hoc signature, ARM64, catalog equality, forbidden-payload scan, and GUI launch/quit pass.
- Detailed evidence: `evidence/automatic-setup-debug-build9-2026-08-31.md` and `evidence/development-dmg-build9-2026-08-31.md`.

## One-pass complete setup and recovery build 10 (2026-08-31)

- The normal-user flow now asks only for an official Standard/Lite YMM4 ZIP and
  the media/project folder after the existing third-party build consent. Runtime,
  prefix, managed YMM4 copy, M: mapping, validation, and persisted settings run
  as one operation.
- Interrupted managed runtime, prefix, channel, and YMM4 destinations are retained
  under `Recovery` and rebuilt. Valid active/older versions and external paths are
  not overwritten. A repeated complete setup reuses the verified installation.
- A real isolated standard-path recovery pass created a fresh runtime/prefix,
  copied official YMM4 4.55.1.1 Standard, mapped the selected media folder, and
  passed a second idempotent run. The Lite ZIP contract also passes.
- Fresh Wine prefix setup now prevents an orphaned interactive debugger from
  holding the setup pipe and always performs prefix-scoped Wine cleanup while
  retaining all completion validation.
- Detailed evidence: `evidence/complete-setup-recovery-build10-2026-08-31.md`.
- Current development DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build10-development-adhoc.dmg`, 734,530 bytes, SHA-256 `45c11ce14839d3839976d0cad4d38c35834eb38f057a46135cf6513be01a8308`. Read-only mount, strict ad-hoc signature, ARM64, catalog equality, forbidden-payload scan, and GUI launch/quit pass.

## Portable bootstrap prerequisites and development build 11 (2026-09-01)

- The one-pass installer no longer requires a hand-provisioned x86_64 LLVM 15
  toolchain with no acquisition path. `runtime/bootstrap.lock.json` pins the
  upstream LLVM 15.0.7 x86_64 release (SHA-256
  `d16b6d536364c5bec6583d12dd7e6cf841b9f508c4430d9ee886726bd9983f1c`);
  `bootstrap-wine-dxmt-runtime.sh` fetches and hash-verifies it when
  `YMM4M_LLVM15_ROOT` is absent and uses it only as a DXMT build tool. It is
  never staged into or shipped with the runtime.
- The bootstrap preflights Rosetta 2 before any download/build and prints the
  `softwareupdate --install-rosetta` remediation. Missing Homebrew build tools
  and unverified MinGW GCC versions now print exact install / `brew pin`
  commands. The MinGW gate stays pinned to 15.2.0 / 16.2.0 because the app
  validates staged PE hashes against `RosettaWineBackend.verifiedRuntimeVariants`.
- `docs/MAC_SETUP.md`, `docs/RUNTIME_BOOTSTRAP_DESIGN.md`,
  `THIRD_PARTY_NOTICES.md`, and `LICENSE_MATRIX.md` record the pinned build-tool
  acquisition (Apache-2.0 WITH LLVM-exception) and the ~10 GB free-space need.
- Full clean-machine bootstrap was not re-run in this environment; a fresh
  Apple Silicon Mac still needs Homebrew build tools and Rosetta 2, and the
  MinGW-major and Developer-ID/notarization gates remain.
- Current development DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build11-development-adhoc.dmg`, 736,476 bytes, SHA-256 `734dca85817449312e9083b6f43a13a41bb9a3a91f35337cffd2700c077f4f7d`. Read-only mount, strict ad-hoc signature, ARM64, catalog equality, forbidden-payload scan, and GUI launch/quit pass.
- Detailed evidence: `evidence/development-dmg-build11-2026-09-01.md`.

## Developer-selected setup folders and development build 12 (2026-09-01)

- "個別セットアップ・開発者向け詳細設定" で互換ランタイムと専用prefixのフォルダ
  （空でも可）を指定した状態で「互換環境を一括インストール」を押すと、その指定
  フォルダを起点に標準と同じ `versions/<profile>` + atomic `current` を作成し、
  runtime・prefix・YMM4コピー・M:割当・回復退避・binding検証・設定保存まで完了する。
  以前は選択パスを無視して常に `~/Library/Application Support/YMM4M` 配下へ
  インストールしていた。
- `RuntimeSetupPaths.custom(runtimeStore:prefixStore:)` を追加。ランタイムとprefixが
  同一フォルダ、ホーム、filesystem root の場合はセットアップ開始前に停止する。
  `YMM4M_RUNTIME` / `YMM4M_WINE` / `YMM4M_PREFIX` 指定時は従来どおり優先する。
- カスタムストアの版レイアウト・回復・atomic activation は新しい contract test
  `testAutomaticSetupPopulatesDeveloperSelectedStoreRoots` で担保。カスタム
  フォルダへの実クリーンブートストラップは本環境で未実行。
- Current development DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build12-development-adhoc.dmg`, 738,724 bytes, SHA-256 `2891f917ded6710909ced501c4c0f88f6f8a5bc5ecf1f3952a980189a18ded4c`. Read-only mount, strict ad-hoc signature, ARM64, catalog equality, forbidden-payload scan, and GUI launch/quit pass.
- Detailed evidence: `evidence/development-dmg-build12-2026-09-01.md`.

The project remains Discovery / pre-alpha and must not be tagged v1.0 or `milestone-core-workflow`.

The 2026-08-29 host/tooling gate passes Swift build and contracts, all 14 Python tests, runtime-lock and compatibility validation, shell/plist checks, credential-pattern scanning, process cleanup, and ABC input-source restoration. The Git index is empty, so all repository files remain untracked and no commit was created.
