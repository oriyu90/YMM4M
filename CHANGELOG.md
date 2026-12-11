# Changelog

## Unreleased

- Maintenance: add [docs/INDEX.md](docs/INDEX.md) as the single documentation entry point and tidy the workspace for archiving — one-off run clones and disposable build trees move to `YMM4M-mac27-work/ym27-fix4/archive/` with YMM4 logs preserved under `ym27-fix4/isolation/user-logs/`, documented in `YMM4M-mac27-work/ARCHIVE-PLAN.md` and `ARCHIVE-MANIFEST.txt`.

- Integrate the missing-glyph fix and WAV support into the product runtime: the workspace runtime store now stages `wine-11.0-dxmt-e55ad281-patchset6`, whose `d2d1.dll` is rebuilt from the pinned Wine tree with the command-list pointer fixup (`patches/0005-wine-d2d1-command-list-fixup.patch`) and whose `lib/wine/x86_64-unix/qa-gstreamer-libs` bundles a self-contained 25-dylib GStreamer 1.28.2 closure (the eight working plugins included) reachable through a new `@loader_path` rpath on `winegstreamer.so`. The launcher points `GST_PLUGIN_SYSTEM_PATH_1_0` at the bundled directory, the runtime manifest accepts the rebuilt `d2d1.dll` as a third verified variant, and the compatibility catalog requires patchset6. Headless exports on the new runtime reproduce the 2026-12-06 references byte for byte: the mixed-script subtitle renders every glyph (`0aaae189…`), the short-text regression stays byte-identical (`79ca4f31…`), WAV recovers to −17.8/−14.5 dB mean/max, and MP3 is unchanged. No DMG has been rebuilt.
- Suppress the silent-audio notice when the runtime itself bundles the GStreamer libraries: `HostCompatibility.bundledGStreamerAvailable(runtimeRoot:)` checks the bundled `qa-gstreamer-libs` tree, the three host call sites pass the effective runtime root, and the notice only appears when neither the system framework nor the bundled libraries are present.
- Document the File > Open stall and tested ESC workaround. Correct the long-run result to about 631 seconds after file selection (697 seconds from probe start). Without window pings or Esc, a follow-up remained stalled at +801 seconds. A targeted single ping was answered but did not unblock loading; a later Esc did. Document the scoped workaround in the Mac setup guide. Windows .NET dump analysis under Wine identifies a dialog-close worker waiting for a synchronous UI request at the time of capture. The minimal WPF tests did not reproduce it; the natural recovery trigger and a product fix remain open. See the [GUI evidence](evidence/gui-project-open-hang-2026-12-07.md).
- Complete the multi-item and per-item verification round: a three-item fixture (two subtitle VoiceItems on frames 0-149/150-299 plus an AudioItem) exports 300/300 frames with both subtitle segments correct (no missing glyphs) and the GUI preview renders the correct subtitle for a seeked frame (frame 229, vision-checked); ▶ playback ends within 0.5 s because AquesTalk1 VoiceItems carry VoiceLength=00:00:00, so seeked static frames stand in for playback observation. The post-Add save blocker was identified as a foreground-stealing `title=[]` Character-settings residual window (an overwrite save succeeds without a dialog and the post-Add save failure is a "no changes" treatment — the empty-serif Add is a no-op and the Win32Service crash did not reproduce in three runs), the 4.57 Standard edition does not show the 4.55-Lite-style AquesTalk1 consent modal from merely opening Character settings, and the ESC-aftermath high-CPU self-termination did not reproduce.
- Measure GUI preview without synthesized speech: a WAV-only test accepted Play but stayed at frame zero for 15 seconds. The MP4 fixture stalled before playback in both opening routes. The same tone as an MP3 advances and opens the audio stream, and a minimal Windows control confirms the shared-mode output device works, so the WAV stall is not the device. Format-isolated comparison: stereo 16-bit WAV reaches 720/720 and opens the stream, mono int16 (2 runs) neither advances nor opens the stream, and mono float32 reaches 61/720 then stops. This does not change the previously verified WAV export result. See the [GUI preview evidence](evidence/gui-media-preview-2026-12-09.md).
- Measure the two remaining Tier A features and re-verify the release candidate (2026-12-10): `core.clipboard` and `core.finder.drag-drop` move from `untested` to `partial` with measured cases (context-menu paste passes; Ctrl shortcuts do nothing; Finder drags add no item and do not switch projects); all non-GUI gates pass; the rebuilt development DMG differs from build 9 only by the disposable runtime-store wrapper `bin/e1-dbg-wine.sh`.
- Round two of the same measurements: the timeline item band renders only in a tall window, so item Paste and Duplicate now pass (vision-checked) while Cmd+V image paste, Ctrl/Cmd shortcuts and Edit > Item Copy do not move content; Finder drags add no item and do not switch projects. The identical mono int16 WAV that stalled in the morning reached the end in about a second without an audio stream in the evening, so the format narrowing was session-dependent and real-time GUI audio playback stays undemonstrated.
- Round three: in one YMM4 session all three audio assets jump to the end without streaming, so the GUI audio behaviour is session-gated rather than format-gated, and the log adds a MediaFoundation NullReferenceException during an MP3 load. Effect copy/paste and field-to-clipboard copy now pass by measurement; Cmd+V image paste and Ctrl/Cmd shortcuts remain the gaps.
- Isolate the audio preview difference to the WAV container with mono int16: the same tone as stereo WAV or mono MP3 reaches 720/720 with the stream opened, mono int16 WAV never opens it (three observations), and YMM4's log shows `FFmpegAudioFileSource` throwing `NotSupportedException` on WAV loads. Audible output remains unmeasured and export audio is unchanged.
- Clarify the bilingual missing-GStreamer notice: WAV may be silent in an export, while the tested MP3 produced audio without the framework.
- Record isolated WAV recovery and refine the mixed-script subtitle failure to the white fill path, without attributing it to WPF or shipping a runtime patch.
- Measure the GUI voice-synthesis boundary: AquesTalk engines ship as 32-bit PE DLLs and synthesis runs through the x86-required `YukkuriMovieMaker.Win32Service.exe`, which dies at Wine Mono x86 initialisation (`wow64cpu.dll+0x1139`) on every launch; the Character-settings voice-preview button relaunches the same service, which crashes again before any engine load. `core.voice.aquestalk1` is now `fail` with a measured causal chain. A 2026-12-08 Wine rebuild in the new WoW64 mode (`--enable-archs=i386,x86_64`, disposable copy) still crashes at the same site (5/5 runs including the product-runtime baseline and a standalone service launch), because on macOS both WoW64 build modes run 32-bit PE through the same wow64cpu mode switch — the remaining remedies are upstream and transition-free designs.
- Reproduce the WoW64 fault without Mono in a minimal native probe: a 32→64 transition whose call chain includes an RWX (JIT-style) frame corrupts the syscall transition (5/5 runs; an identical stub with a different binary layout passes 5/5). Measured the faulting CPU state (CS=0x0107 in 64-bit code) and Wine's rewind+retry limitation; refuted mscorlib preload order, warm-up calls, concurrent transitions, MAP_JIT, and the existing rescue path.
- Retract the post-Add Ctrl+S attribution to the WoW64 crash: the editor main process is a native x64 apphost and the crashing `Win32Service.exe` is only a child; the save failure remains unisolated.
- Fix the missing-glyph boxes in exports: the root cause is Wine's d2d1 command list storing absolute in-data pointers (glyph arrays, run descriptions, rects) that dangle after a buffer reallocation, so the replay reads garbage glyph indices for the second and later runs. The validated pointer-fixup patch (`patches/0005-wine-d2d1-command-list-fixup.patch`) renders every subtitle glyph correctly in a disposable runtime copy (288/288 replayed runs with correct GIDs); product runtime integration is pending.

## 1.0.8 — 2026-12-05: silent-audio host notice, DirectWrite root-cause boundary

Still **EXTERNAL_ONLY**, ad-hoc signed (no notarization). No change to the
shipped runtime, the Wine patchset, or the prefix layout.

### Added

- A non-blocking host notice (`HostCompatibility.silentAudioNotice`) that
  reports a missing GStreamer runtime, because YMM4 imports audio through
  Media Foundation and Wine serves those demuxers from `winegstreamer`. Without
  it an export still "succeeds" with a −91 dB AAC track. Shown at the settings
  gate and after launching/opening, in JA and EN, and covered by
  `testSilentAudioNotice`.
- The audio prerequisite is documented in `docs/MAC_SETUP.md`.

- Seven DirectWrite fixtures under `tests/fixtures/` that isolate the missing
  glyph boxes (`テ`/`ト`) layer by layer: cmap scan, font fallback by range,
  `IDWriteTextAnalyzer::GetGlyphs` across locales and script tags,
  `IDWriteTextLayout::Draw` with the exact WPF parameters,
  `IDWriteGlyphRunAnalysis` alpha textures, `IDWriteFontFace::GetGlyphRunOutline`,
  and a system-collection coverage scan.
- `tools/inspect-font-cmap.py` to dump cmap subtables and per-character glyph
  ids from an OTF/TTF/TTC file.

### Documented findings

- Every Wine DirectWrite layer returns correct glyph ids (テ=1589, ス=1576,
  ト=1591) and correct outlines for the YMM4 subtitle; swapping the prefix font
  (Noto OTF → Noto TTC, 17 replacement families → Hiragino Sans W3) leaves the
  exported frame byte-identical. The boxes therefore originate above Wine's
  dwrite, in the WPF managed text stack, and stay unfixed because YMM4 must not
  be patched.
- File audio decodes to silence. Media Foundation rejects the source with
  `Unsupported demuxer 0xc000007a`; Wine's MF demuxers require
  `winegstreamer`, whose `LC_RPATH` expects `/Library/Frameworks/GStreamer.framework`,
  absent on this host. Disabling `mfplat`/`mfreadwrite` fails with
  `Unable to load DLL 'Mfplat.dll'`, so YMM4 has no alternative path. Remedy is
  host-side (install the official GStreamer runtime).
- `compatibility/features.yaml`: `core.media.audio` corrected from `partial` to
  `fail` for the current host; `core.ui.japanese-fonts` note extended with the
  measured boundary.

See `evidence/w1-stop-conditions-2026-12-03.md`.

## 1.0.7 — 2026-12-03

macOS 27.2.1 / YMM4 4.57.0.1 Standard audit release. EXTERNAL_ONLY, ad-hoc
signed, not notarized; no runtime, patch, fixture, catalog, or pinned
bootstrap sources/hashes changed. Evidence:
`evidence/ymm4-4.57-macos272-2026-11-28.md`,
`evidence/glyph-box-plan-2026-12-02.md`,
`evidence/glyph-box-exec-2026-12-02.md`.

### Added

- Added a provisional Standard-only 4.57.0.x maintenance family anchored at
  the official 4.57.0.1 ZIP and its .NET 10.0.14 boundary. The existing official
  receipt, boundary hash and confirmation gates still apply.
- Added real-archive regression coverage for maintenance install and exact
  install rejection. These tests require explicit local archive inputs.
- Scoped the Japanese text helper to the observed 4.55.1.1 Lite and 4.57.0.1
  Standard titles; it refuses ambiguous or disabled windows and checks
  foreground ownership before dispatching input.
- Updated the Japanese input panel's supported editions in both languages and
  gave its text field a localized accessibility label.
- Setup progress no longer counts missing paths as configured. The counter
  and launch controls now use the same lightweight selection checks.
- After sending Japanese input events, ask the user to verify the text in
  YMM4 and keep the source text available for retry. Event submission does
  not prove delivery.
- Documented that YMM4 4.57 export requires completed FFmpeg writer settings:
  with 0 size/rate the FFmpeg child receives 0 Hz audio and framerate 0 and
  YMM4 fails; with settings matching the project the export completes.

### Documented findings (no code change, disclosed known issues)

- On 4.57.0.1 Standard / macOS 27.2.1, long Japanese subtitle lines render
  some glyphs (テ/ト from `日本語テストあ` onward) as `.notdef` boxes in both
  the WPF preview and the exported MP4. Raw `GetGlyphIndices` returns correct
  distinct GIDs and font swaps produce byte-identical frames, isolating the
  fault to WPF/DirectWrite text itemization + font fallback (Wine bug
  59925-class). Workaround: none found in-prefix; see features.yaml
  `core.ui.japanese-fonts`.
- After dialogue-field entry, Ctrl+S / menu save / Space are unresponsive in
  the 4.57.0.1 GUI under this runtime; the no-input control still opens the
  save dialog. Cause not isolated; YMM4-internal patching is out of scope.

## 1.0.6 — 2026-10-15

Open-failure repair: fixes the reported "does not work (cannot even open)"
states without changing runtime, patch, fixture, catalog, or pinned
bootstrap sources/hashes. All changes are fail-closed and bilingual.

### Fixed

- **Launch buttons no longer look ready before setup is real.** Empty folders
  picked for the one-shot setup used to count as configured (3/4 ready),
  then failed late with manifest/hash messages. Launch/check now require an
  existing runtime manifest (`ymm4m-runtime.json` or `bin/wine`), an existing
  prefix registry (`user.reg`), a readable exe, and an existing media folder.
  Custom `.../current` pairs also verify their binding (schema + profile)
  before Wine starts.
- **No more hang/crash on the launch click.** All setup/check/launch/rollback/
  IME tasks now run as `Task { @MainActor in }`, `NSAlert` stays on the main
  actor, and `projectURL!` force-unwraps are gone. Untested macOS notice now
  appears on launch too, not only on check.
- **Rosetta without `arch` no longer passes.** A bare host without
  `/usr/bin/arch` used to trust the stale `oahd` marker and spend hours
  building an unrunnable runtime. It now stops immediately with the
  reinstall + `xcode-select --install` guidance (Swift, bootstrap script,
  and `--plan` text agree).
- **Custom folders with colons stop before the build.** A colon would
  silently split colon-joined `WINEDLLPATH`; tabs/newlines break shell
  quoting. The UI and the bootstrap script reject them with a bilingual
  message. Spaces stay allowed (the standard Application Support path
  itself contains a space).
- **Renamed ZIPs stop before the build.** The one-shot setup hashes the
  archive first: known releases proceed regardless of filename, unknown
  hashes with a non-official filename stop immediately with the
  official-filename message instead of after hours.
- **Free-space checks measure the right volumes.** The full bootstrap checks
  ~10 GiB on the cache volume plus ~2 GiB on each distinct runtime/prefix
  destination (custom external-disk stores included). The prefix-only path
  checks its own volume and preflights `hb-subset` before `wineboot`.
- **Interrupted Japanese font no longer sticks.** An empty
  `NotoSansCJKjp-Regular.otf` left by a killed run used to count as
  installed. Only a non-empty file is reused now.
- **Docs no longer point at old versions.** `MAC_SETUP.md` v1.0.3 → v1.0.6,
  DMG name, Gatekeeper steps (copy to /Applications, Right-click Open,
  Open Anyway, SHA-256 check, never disable), toolchain auto-fetch
  correction, custom-volume space and whitespace/renamed-ZIP notes.
  `RELEASE_DMG_NOTICE.txt` and `build-release-dmg.sh` defaults to v1.0.6.

### Tests

- Contract tests: Rosetta no-arch fail-closed assertion, 8 newly covered
  `CoreMessages` bilingual pairs.
- `swift build` (warnings-as-errors), contracts JA/EN, Python 32, validators,
  `sh -n`, DMG audits, GUI launch + clean quit on M1 Max / macOS 27.0.

## 1.0.5 — 2026-09-21

Simple-setup GUI audit fixes: a fresh user reaches YMM4 in five GUI steps
(consent → ZIP → folder → check settings → open), and four pieces of
friction found by auditing that flow are fixed. No runtime, patch, fixture,
catalog, or macOS-host behavior changed; pinned bootstrap sources and
hashes are identical to 1.0.4.

### Fixed

- **Rosetta is checked before the file panels.** The one-shot setup used to
  ask for the ZIP and media folder first and only then report a broken
  Rosetta. The UI now runs the same functional check up front
  (`workingTranslationAvailable()`, shared by the probe, the setup gate,
  and the UI so the three can never disagree) and shows the reinstall
  command without wasting file picking.
- **First-run dialogs are announced.** The usage help now says YMM4 itself
  may show confirmation dialogs (such as an update check) on its first
  launch, so pressing "Open YMM4" and waiting is no longer a dead end.
- **Do-not-quit and time expectations.** The setup-start status says not to
  quit until it finishes, and the free-space note states one to several
  hours (1.5–2 hours measured on M1 Max).

### Docs

- New evidence: `evidence/simple-setup-gui-audit-2026-09-21.md` with
  fresh-state captures (JA/EN) and the full stop-message catalog.

## 1.0.4 — 2026-09-21

YMM4 v4.56 maintenance-train support: official 4.56.1.0 (Standard/Lite)
installs as a provisional candidate with user confirmation, and same-train
micros with an unchanged runtime boundary are covered automatically. No
runtime, patch, fixture, or macOS-host behavior changed; pinned bootstrap
sources and hashes are identical to 1.0.3.

### Added

- **New catalog family `4.56-runtime-boundary-1`** (prefix `4.56.1`,
  testedThrough `4.56.1.0`, both editions, .NET 10.0.11 boundary). 4.56.1.0
  completed official asset verification, candidate install, CLI help, and a
  visibly rendered Standard main window on the current runtime profile.
  It stays `maintenanceCandidate`: no promotion to known-compatible without
  Tier A evidence.

### Fixed

- **Maintenance candidates accept their train anchor.** `accepts()` used to
  require a version strictly newer than `testedThroughVersion`, so a new
  train's first version could never be installed. The anchor is now
  installable as a provisional candidate (official receipt, unchanged
  boundary, explicit confirmation, previous version kept). Exact-hash known
  releases still take precedence.
- **Install receipts stay readable on macOS 27.** Receipts were written with
  `.completeFileProtectionUnlessOpen`, which macOS 27 enforces literally
  (EPERM after close), permanently breaking candidate reuse,
  reclassification, and rollback. Receipts are now atomic-only writes (the
  content is public hashes), and an unreadable receipt classifies as
  unverifiable (Recovery/warning path) instead of surfacing a raw I/O error.

### Docs

- `docs/MAC_SETUP.md`: 4.56 provisional-candidate note and the
  original-filename requirement for update ZIPs.
- New evidence: `evidence/ymm4-4.56-maintenance-2026-09-21.md` with install,
  CLI, and Standard main-window captures.

## 1.0.3 — 2026-09-21

macOS 27 support: fixes the "setup completes but YMM4 will not open" reports
and validates the full setup→launch path on macOS 27.0. No runtime, patch,
fixture, or catalog behavior changed; pinned bootstrap sources and hashes are
identical to 1.0.2.

### Fixed

- **Rosetta availability is now a functional check.** macOS 27.0 removes the
  installed Rosetta runtime during the OS upgrade while leaving
  `/usr/libexec/rosetta/oahd` in place, so the old marker check reported
  "available" on machines where no x86_64 process can run — exactly the
  reported "setup is complete but it will not open" state. `rosettaAvailable`
  now requires a real `arch -x86_64 /usr/bin/true` execution whenever
  `/usr/bin/arch` exists; the marker is only a fallback for bare-bones hosts
  without `arch`. The failure message (Japanese/English) names the exact
  remedy including the post-upgrade reinstall case:
  `softwareupdate --install-rosetta --agree-to-license`.
- **Setup fails fast without Rosetta.** `RuntimeBootstrapper.install` runs the
  same functional gate before any download or build, and the bootstrap
  preflight does too — a machine that cannot launch Wine stops in seconds
  instead of after a multi-hour build (or "completing" into an unlaunchable
  state).
- **DXMT Metal-shader prerequisite is detected up front.** DXMT compiles one
  `.metal` shader with Apple's `metal` compiler, which ships only in full
  Xcode (never in the command line tools) and needs the downloadable Metal
  Toolchain component on recent Xcode. The bootstrap probes once before
  downloading; when the current developer directory lacks the compiler but
  `/Applications/Xcode.app` works, only the DXMT build step uses it via a
  process-local `DEVELOPER_DIR` (the machine-wide `xcode-select` setting is
  never changed). Otherwise setup stops with the exact install commands.
- **DXMT Unix library loads on macOS 27.** The DXMT `winemetal.so` links the
  LLVM 15 toolchain's libc++ by its `@rpath` install name, which cannot
  resolve inside the staged runtime (the toolchain is a build-only input;
  macOS 27 also removed the `/usr/lib/libc++.1.dylib` symlink). Wine refused
  to load it (`Library not loaded: @rpath/libc++.1.dylib`, fixture gate
  failure `c0000142`). The bootstrap now points the reference at the system
  C++ runtime with `install_name_tool` (loader path only, no code change) and
  fails closed if any unstaged `@rpath` libc++ remains. The schema-2 fixture
  gate (8 fixtures + compute100) passes against these exact binaries, so the
  trust anchor is unchanged.
- **macOS 27 is a validated host.** `HostCompatibility` accepts majors 26 and
  27; other majors still get the non-blocking bilingual notice. Verified by a
  full clean bootstrap on Apple M1 Max / macOS 27.0: production setup path,
  official 4.55.1.1 Lite install, M: mapping, launch, and a visibly rendered
  main window (menu, preview, timeline, dialogue field).

### Docs

- `docs/MAC_SETUP.md`: macOS 26/27 validated surface, post-upgrade Rosetta
  reinstall note, full-Xcode + Metal Toolchain prerequisite for the DXMT
  build step.
- `docs/RUNTIME_BOOTSTRAP_DESIGN.md`: Rosetta functional probe (not
  marker-only).
- New evidence: `evidence/v1.0.3-macos27-setup-launch-2026-09-21.md` with
  setup-window (JA/EN), YMM4 splash, update-check, and main-window captures.

## 1.0.2 — 2026-09-11

Setup hardening so a one-shot install behaves the same on any Apple Silicon
Mac on macOS 26+. No runtime, patch, fixture, or catalog behavior changed;
pinned bootstrap sources and hashes are identical to 1.0.1.

### Fixed

- **Brewfile now ships in the DMG** (`Contents/Resources/RuntimeBootstrap/`).
  The setup remedy pointed at `brew bundle --file=Brewfile`, which a DMG-only
  install did not have. The bootstrap resolves the shipped copy, else the
  repository copy, and prints the exact usable command; when Homebrew itself
  is missing it says so first instead of printing a `brew` command that
  cannot run.
- **Preflight covers `flex`** (required by Wine's configure alongside bison)
  and still aggregates every missing prerequisite before any download.
- **Free-space gates:** the full bootstrap refuses to start below ~10 GiB
  free (LLVM extraction included); the prefix-only path refuses below
  ~2 GiB. Both stop before downloading anything.
- **Liveness during long silent steps:** downloads, Wine/DXMT compiles,
  wineboot, and the fixture gate now emit a bracketed progress line every
  ~2 minutes (`[download]`/`[prepare]`/`[build]`/`[stage]`/`[prefix]`/`[gate]`,
  the last newly forwarded by the host), so the setup status never looks
  stuck during the multi-hour build.
- **Whitespace-safe build cache:** a home directory containing a space or tab
  (possible on any Mac) no longer fails deep into the Wine build. The host
  selects a whitespace-free per-user temporary build root automatically;
  `YMM4M_COMPILE_CACHE_ROOT` still overrides. Pure, unit-tested decision.

### Docs

- `docs/MAC_SETUP.md`: Brewfile locations, free-space gates, liveness lines,
  Homebrew-first remedy, whitespace-home fallback.

## 1.0.1 — 2026-09-11

Portability and diagnostics hardening. Ad-hoc signed, not notarized
(Developer ID unavailable). EXTERNAL_ONLY, same as 1.0.0: the DMG ships only
YMM4M's own MIT code, its bootstrap scripts, `bootstrap.lock.json`, the four
Wine/DXMT patches, the eight gate fixtures, and the compatibility catalogue.
No runtime, patch, fixture, or catalog behavior changed; pinned bootstrap
sources and hashes are identical to 1.0.0.

### Fixed

- **Runtime-URL availability gate:** two Internet Archive mirrors
  (`wineMacBase`, `llvm15Toolchain`) never had a verified capture (confirmed
  via the CDX API: zero status-200 captures), so `--check-urls` and the
  scheduled `runtime-availability` CI job always failed. The dead mirrors are
  now documentation-only (no `sha256`, never downloaded), and `--check-urls`
  probes exactly the effective download candidates (primary + mirrors with
  `sha256`). New unit tests guard both properties.
- **Fully bilingual core diagnostics:** every user-visible `YMM4MCore`
  message (runtime validation, setup progress, ZIP/catalog handling,
  prefix/channel management, text-input bridge, research-backend notice) now
  renders in Japanese and English via `CoreLanguage` / `CoreMessages` and
  `message(for:)`, selected by the same preferred-languages rule as the setup
  window. Error cases and APIs are unchanged; `error.localizedDescription`
  call sites needed no edits. Contract tests cover all 70+ messages in both
  languages, including interpolation of paths, hashes, schema numbers, and
  errno.
- **Rosetta detection fallback:** `probe()` still checks
  `/usr/libexec/rosetta/oahd` first (zero added latency), but now falls back
  to actually executing `arch -x86_64 /usr/bin/true` when the marker is
  absent, instead of reporting Rosetta unavailable. The decision is a pure,
  unit-tested function.
- **Clearer launch error:** `launch()` / `runAuxiliary()` preflight
  `/usr/bin/arch` and fail closed with a bilingual message when the host
  tool is missing, instead of surfacing a raw spawn error.
- **Untested-host notice (non-blocking):** on macOS majors other than the
  validated 26, the settings check appends a short bilingual notice
  recommending macOS 26 for fresh setups. Nothing is refused.

### Docs / audit

- `LEGAL-AUDIT-v1.0.1.md` addendum (incorporates v1.0.0 by reference; no new
  bundled content kinds). `tools/build-release-dmg.sh` accepts the release
  version, notice, and audit file instead of hardcoding 1.0.0.
- `docs/RUNTIME_BOOTSTRAP_DESIGN.md` documents the effective-URL probing rule.

### Still open (disclosed, unchanged from 1.0.0)

- No Developer ID signature or notarization.
- Windows-reference frame/audio comparison, the full Tier A editing/playback
  matrix, Win32Service crash-impact confirmation, GPU Metal-work tracing, and
  a clean-machine hardware matrix (M2/M3/M4/Ultra and 26.x point releases
  beyond the tested M1 Max / macOS 26.5 remain unmeasured).

## 1.0.0 — 2026-09-07

First tagged release. Ad-hoc signed, not notarized (Developer ID unavailable).
EXTERNAL_ONLY: the DMG ships only YMM4M's own MIT code, its bootstrap scripts,
its Wine/DXMT patches, the gate fixtures, and the compatibility catalogue. YMM4,
Wine, DXMT, fonts, LLVM, and CrossOver are never bundled.

### Portability (§4.1 案3)

- `RosettaWineBackend.validateCleanRuntime` accepts **schema-2** runtime
  manifests. Whole-file PE hashes are no longer pinned to a small set of audited
  toolchain outputs; a schema-2 runtime must instead attest, and the app
  re-checks: each file matches its recorded SHA-256; the build used exactly the
  pinned bootstrap sources and the four patches; the 8-fixture + compute-100
  gate passed against *these* binaries; and the recorded `winemac.so`
  loadable-image hash matches the file on disk. The schema-1 audited-variant
  path is unchanged, so existing verified runtimes keep working.
- The bootstrap no longer pins MinGW GCC to 15.2.0 / 16.2.0. It fails fast below
  major 13, warns outside 15–18, and lets the fixture gate be authoritative.
- `runtime/bootstrap.lock.json` is schema 2 with verifiable `mirrors[]` per
  source. `download()` falls through the mirrors (each still SHA-256 checked)
  and `--check-urls` probes every host. New `tools/validate-bootstrap-lock.py`.
- The staging script emits a schema-2 manifest with a pending gate; the
  bootstrap runs `run-runtime-fixtures.sh` after prefix creation and
  `finalize-runtime-gate.sh` flips the gate to pass, failing closed otherwise.

### Runtime / setup

- Wine launch environment and `run-ymm4.sh` default `WINEDEBUG` to `-all`.
  Verbose tracing is opt-in via `YMM4M_WINEDEBUG` (B5).
- `LaunchConfiguration.UIProfile` keeps only `wpf-software`; the
  never-buildable `wined3d-vulkan` / `wined3d-opengl` cases and the
  `runtime/profiles/wined3d-vulkan` file are removed (B6).
- The bootstrap preflight now collects every missing prerequisite and prints
  one `brew bundle` / `xcode-select` remediation block. New `Brewfile` (A3).
- `Info.plist` `LSMinimumSystemVersion` is 26.0 and `Package.swift` targets
  `.macOS("26.0")`, matching the actual support surface (A9). Free-space text is
  10 GB everywhere (A10).

### UI

- Full Japanese / English localization of the setup window via a
  compile-time-checked `Loc` table (`app/YMM4M/App/Localization.swift`).

### Docs / audit

- `LEGAL-AUDIT-v1.0.0.md` resolves every prior `UNKNOWN` in `LICENSE_MATRIX.md`
  for the DMG contents (D1/D2). `docs/WIN32SERVICE_INVESTIGATION.md` (B1) and
  `docs/GPU_EXPECTATIONS.md` (B4) record the static analyses.
- CI validates `bootstrap.lock.json`, runs a no-network bootstrap `--plan`, and
  adds a scheduled `runtime-availability` job (URL preflight + fixture syntax
  check) for macOS/upstream tracking (A8).

### Still open (disclosed, not release blockers for this EXTERNAL_ONLY build)

- No Developer ID signature or notarization.
- Windows-reference frame/audio comparison, the full Tier A editing/playback
  matrix, Win32Service crash-impact confirmation, GPU Metal-work tracing, and a
  clean-machine hardware matrix.

## 0.1.0 development build 12 (draft) — 2026-09-01

### Fixed

- "個別セットアップ・開発者向け詳細設定" で互換ランタイムと専用prefixに
  フォルダ（空でも可）を指定した状態で「互換環境を一括インストール」を押すと、
  その指定フォルダを版管理ストアの起点として `versions/<profile>` と `current`
  を作成し、標準の場所と同じ手順（回復退避・atomic切替・binding検証）で
  セットアップを完了できるようにした。以前は選択パスを無視して常に
  `~/Library/Application Support/YMM4M` 配下へインストールしていた。
- ランタイムとprefixのフォルダが同一、ホーム、filesystem root などの場合は
  セットアップ開始前に理由を表示して停止する。環境変数
  `YMM4M_RUNTIME` / `YMM4M_WINE` / `YMM4M_PREFIX` 指定時は従来どおりそれらを優先する。

## 0.1.0 development build 11 (draft) — 2026-09-01

### Fixed

- The one-pass installer no longer requires a hand-provisioned x86_64 LLVM 15
  toolchain that had no documented acquisition path. When
  `YMM4M_LLVM15_ROOT` is absent, the pinned upstream LLVM 15.0.7 x86_64 release
  is downloaded and SHA-256 verified like every other bootstrap input, then used
  only as a DXMT build tool (never staged into or shipped with the runtime).
- The bootstrap now preflights Rosetta 2 before downloading or building, instead
  of failing at the `[stage]` step after a long compile on a Mac without it. The
  failure message points at `softwareupdate --install-rosetta`.
- Missing Homebrew build tools and unverified MinGW GCC versions now print the
  exact install / `brew pin` commands, and the MinGW message explains that other
  GCC majors are rejected by the app's runtime hash validation.
- `docs/MAC_SETUP.md` now lists the concrete `softwareupdate` / `brew install`
  prerequisites and the corrected (~10 GB) free-space requirement.

## 0.1.0 development build 10 (draft) — 2026-08-31

### Added

- A single guided installer now asks only for the official Standard/Lite YMM4
  ZIP and the media/project folder, then prepares the runtime, prefix, managed
  YMM4 copy, M: mapping, validation, and persisted settings as one operation.
- Explicit recovery contracts cover an empty install, interrupted runtime and
  prefix destinations, invalid managed channels, partial YMM4 extraction, and
  an idempotent second run.

### Fixed

- Incomplete managed destinations are retained under each store's `Recovery`
  directory and rebuilt instead of making every retry fail with an existing-path
  error. Valid current and older versions are preserved.
- Fresh Wine prefix initialization no longer leaves an orphaned `winedbg`
  process holding the setup log pipe open. Prefix-scoped Wine processes are
  always shut down on success or failure, and completion markers remain required.
- A valid relative YMM4 `current` symlink is no longer mistaken for an external
  link during a repeated installation.
- Setup values are saved only after runtime, prefix, YMM4, and media mapping all
  pass validation, so an interrupted run cannot appear complete on next launch.

## 0.1.0 development build 9 (draft) — 2026-08-31

### Fixed

- Automatic setup now streams download, preparation, build, staging, and prefix
  phases to the app and writes `Logs/automatic-setup.log` for failures.
- Wine source/build workspaces moved from the whitespace-containing Application
  Support path to the disposable macOS cache tree, fixing false MinGW
  `x86_64 PE cross-compiler not found` failures.
- Pinned DXMT submodule archives now replace the empty GitHub archive placeholder
  directories instead of being nested one level too deep.
- Network downloads now fail with bounded connect/low-speed timeouts and retry
  transient errors.
- The audited legacy runtime hashes remain accepted alongside the reproduced
  GCC 16.2 variant; both variants still require complete matching hash sets and
  the corresponding `winemac.so` loadable-image hash.

### Changed

- The setup counter now says that paths are specified but not yet validated,
  and explains that the runtime destination stays empty until final validation.
- Runtime generation advances to `wine-11.0-dxmt-e55ad281-patchset5`.

## 0.1.0 development build 8 (draft) — 2026-08-30

- Rebuilt the audited development artifact from the final reviewed source and
  documentation state. Functional changes are the build 6/7 entries below.
- Ad-hoc signing, non-notarized status, and all documented limitations remain.

## 0.1.0 development build 7 (draft) — 2026-08-30

### Fixed

- Reused maintenance candidates now revalidate their PE type, family ID,
  runtime profile, archive receipt fields, release-directory identity, and
  shared user-data link before activation.
- Exact known-version switches now preserve the displaced active version in
  `previous`, matching provisional update behavior.
- Rollback validates the previous executable and managed-store containment
  before changing `current`; a failed validation leaves the active version intact.

### Known limitations

- All build 6 maintenance-candidate limitations below still apply. This is an
  ad-hoc, non-notarized development artifact.

## 0.1.0 development build 6 (draft) — 2026-08-30

### Added

- Provisional intake for future stable YMM4 4.55.1.x Standard/Lite ZIPs after
  official GitHub asset name, size, SHA-256, safe archive, AMD64 GUI PE, and
  fixed .NET/WPF runtime-boundary verification.
- One-click rollback to the previous managed YMM4 version.
- Standard/Lite-separated shared YMM4 user-data storage so managed version
  switches retain the same edition's settings, logs, and backups.

### Fixed

- Small upstream maintenance candidates no longer require an exact executable
  hash merely to be staged and tried, while still remaining distinct from
  `knownCompatible` releases.
- Versioned YMM4 installs no longer hide the previous version's `user` root.
  Legacy Lite data is copied once and retained; conflicting roots stop safely.

### Known limitations

- Structural and official-source checks do not prove UI, IME, editing, plug-in,
  preview, or export behavior. Exact hashes are promoted to known-compatible
  only after the normal runtime workflow evidence is recorded.
- Only future stable 4.55.1.x versions with the unchanged recorded runtime
  boundary are eligible. Other release trains and runtime changes fail closed.
- Rollback is manual and retains one previous active version; automatic
  crash-loop detection is not implemented.
- The DMG remains ad-hoc and non-notarized because Developer ID is unavailable.

## 0.1.0 development build 5 (draft) — 2026-08-30

### Added

- Hash-pinned official YMM4 4.55.1.1 standard-edition ZIP installation, CLI,
  and GUI-startup support alongside Lite.
- Restart contracts for all five persisted setup values and safe migration of
  legacy managed paths to existing `current` channels.

### Fixed

- Setup copy now tells users to keep the official ZIP in a location that will
  not be automatically deleted and confirms that YMM4M does not move or delete it.
- App updates no longer leave old managed runtime, prefix, or YMM4 version paths
  selected when a valid current channel exists. Custom paths remain untouched.

### Known limitations

- Detailed editing, media, export, and IME regression coverage remains primarily
  on Lite; standard-edition support currently claims installation, CLI, first-run,
  main-window startup, and restart persistence only.
- The DMG remains ad-hoc and non-notarized because Developer ID is unavailable.

## 0.1.0 development build 4 (draft) — 2026-08-30

### Added

- In-app official YMM4 ZIP selection, strict archive/executable hash validation,
  versioned installation, and a clear `YMM4をMacで開く` launch action.
- Machine-readable YMM4 release catalog with required runtime-profile binding.
- Versioned runtime and prefix stores with atomic active-channel switching.
- Runtime/prefix binding metadata, legacy-layout migration, and update-resilience
  design audit.

### Fixed

- Runtime and prefix updates no longer overwrite a single active destination.
- Managed YMM4 executables changed after installation are refused at launch.
- Unknown YMM4/runtime combinations fail closed instead of being guessed
  compatible.

### Known limitations

- The catalog and strict runtime hashes require a tested YMM4M update before a
  new upstream YMM4 or runtime is accepted.
- A signed remote catalog and rollback selection UI are not implemented.
- The DMG remains ad-hoc and non-notarized because Developer ID is unavailable.

## 0.1.0 pre-alpha development build 3 (draft) — 2026-08-30

### Added

- One-confirmation automatic bootstrap for pinned Wine, DXMT, build dependencies,
  clean runtime staging, and the dedicated WPF-profiled prefix.
- Pinned FreeType headers and prefix-local Noto Sans CJK JP setup.
- Download hash/path validation, build preflight, reproducible Wine PE paths,
  and phase-specific progress/error reporting.
- Runtime bootstrap design, architecture maintenance guide, and reproducible
  end-to-end evidence indexed from `COMMON_RULES.md`.

### Fixed

- Fresh prefixes no longer depend on a host-installed Japanese font.
- The recorded Wine patch now includes the tested Direct2D Premultiply effect.
- Prefix setup shuts down Wine services instead of waiting indefinitely.

### Known limitations

- This remains an ad-hoc, non-notarized development build because Developer ID
  signing is unavailable.
- The app builds the compatibility runtime locally; the DMG does not bundle
  YMM4, Wine/DXMT binaries, proprietary Microsoft files, fonts, or CrossOver.
- Toolchain prerequisites and the remaining Tier A/final-license gates remain
  documented in `STATUS.md`.

## 0.1.0 pre-alpha development build 2 (draft) — 2026-08-30

### Added

- Four-step macOS setup screen for the validated runtime, dedicated Wine
  prefix, official YMM4 executable, and optional project/media root.
- Explicit `Check settings`, `Launch YMM4`, and `Open project` actions.
- Runtime hash, Rosetta, WPF profile, safe-prefix, and YMM4-version feedback in
  the setup UI.
- UI-selected prefix support without requiring `YMM4M_PREFIX` in the launch
  environment.
- In-app explanation of the pre-alpha/ad-hoc limitations and the macOS launch
  workflow.
- `docs/MAC_SETUP.md`, also included in the development DMG.

### Changed

- The misleading ZIP-selection control, which did not install YMM4, has been
  removed from the main flow.
- Finder project opening and the project picker now share the same contained
  `M:` mapping and launch path.
- The main window enforces a readable minimum content size.

### Known limitations

- This is not a release-ready build. It has no Developer ID signature or
  notarization.
- The DMG does not bundle or automatically install YMM4, Wine, DXMT, CrossOver,
  Microsoft runtimes/fonts, or voice engines.
- See `STATUS.md` and `compatibility/features.yaml` for the remaining functional
  and stability gates.

## 0.1.0 pre-alpha development build 1 (local draft) — 2026-08-29

- First local ARM64 ad-hoc development app and DMG draft.
- Host sanitizer, runtime fixture, and low-level Metal trace audit recorded.
