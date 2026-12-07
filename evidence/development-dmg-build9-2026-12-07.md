# Development DMG build 9 (runtime-bundled) — 2026-12-07

Worker: `prod-int-pm/dmg-build` (task `ym27-prod-int-2` / logical `dmg-build` /
Phase D). User instruction (2026-12-07 17:55): build a development DMG that
bundles the patchset6 product runtime.

## Artifact

- DMG: `release/YMM4M-1.0.9-development-arm64.dmg` (repo-local, untracked,
  not published, not pushed)
- Size: **465,030,065 bytes**
- SHA-256: `ca0ca211d1f22b8f7d8383f157ba8e3577ca460365009857e72881f004cb8ff9`
- Bundle: `CFBundleShortVersionString` **1.0.9**, `CFBundleVersion` **22**
- Architecture: `arm64` (`lipo -archs`)
- Signature: explicit ad-hoc (`Signature=adhoc`, `TeamIdentifier=not set`),
  `codesign --verify --deep --strict` valid on the staging app and on the
  mounted image; notarization not attempted (no Developer ID)
- Gatekeeper: `spctl --assess --type execute` → rejected (exit 3), as expected
  for an ad-hoc, non-notarized development image
- Host: Apple M3 Ultra, macOS 27.2.1. Repo HEAD during the build:
  `b6a2f72` ("Align the runtime profile pin and the development badge with
  patchset6") + uncommitted `Info.plist` version bump to 1.0.9/22 (this task).

## Build flow

1. `swift build -c release -Xswiftc -warnings-as-errors --product YMM4M` — pass.
2. `tools/build-app.sh release/staging-YMM4M-runtime.app` — pass (existing
   flow, unmodified; app bundle = host binary + Info.plist + RuntimeBootstrap
   scripts/lock/patches/fixtures + bundled catalog).
3. New `tools/build-development-dmg-runtime.sh <app> <store> <dmg>` (added by
   this task; no existing script was modified):
   - embeds the active runtime version directory from the workspace runtime
     store (`YMM4M-mac27-work/runtime-store`, `current` →
     `versions/wine-11.0-dxmt-e55ad281-patchset6`) as
     `YMM4M.app/Contents/Resources/RuntimeStore/{versions/<profile>, current}`
     via `ditto` (unmodified copy),
   - verifies the embed with a full SHA-256 tree comparison of every file
     (4,801 files) plus the symlink list, before **and after** signing,
   - re-seals the bundle with `codesign --force --deep --sign -` and strict
     verification,
   - stages the DMG root (Applications symlink, generated
     `READ-ME-FIRST.txt`, `LICENSE.txt`, `MACでYMM4を開く手順.md` from
     `docs/MAC_SETUP.md`, generated `RUNTIME-NOTICES.txt`), creates the UDZO
     image (`-nospotlight -noanyowners`), runs `hdiutil verify`, prints
     `shasum -a 256`.
   - A codesign experiment before adoption confirmed `--deep` does not
     re-sign or modify loose dylibs under `Contents/Resources` (a
     `qa-gstreamer-libs` dylib kept its SHA-256 through a sign cycle).

## Bundled runtime

- Profile: `wine-11.0-dxmt-e55ad281-patchset6` (Wine 11.0 + patched DXMT +
  bundled GStreamer 1.28.2), copied from the workspace runtime store.
- Payload: 4,801 files + 67 symlinks, 1,074,080 KiB on disk (~446 MiB
  compressed in the UDZO image — the whole DMG is 465 MB vs 873 KB for the
  runtime-free v1.0.8 release image).
- Byte-identity: full-tree SHA-256 comparison source ↔ embedded copy passed
  pre-sign and post-sign (the script fails closed on any difference). On the
  mounted image, spot hashes re-matched the store: `d2d1.dll`
  (`64efc5cc…` fixup build), `ymm4m-runtime.json`, `winegstreamer.so`,
  `bin/wine`, `winemac.so`.
- `lib/wine/x86_64-unix/qa-gstreamer-libs/` ships all 25 dylibs including the
  9 libraries `HostCompatibility.bundledGStreamerRequiredLibraries` checks
  (WAV demuxer closure), so the silent-audio notice stays suppressed without
  a system GStreamer framework.

## Mounted-image content audit (read-only mount)

- DMG root contains exactly: `Applications`, `LICENSE.txt`,
  `MACでYMM4を開く手順.md`, `READ-ME-FIRST.txt`, `RUNTIME-NOTICES.txt`,
  `YMM4M.app`. (An earlier build attempt leaked the script's verification
  listings into the image root; the script was fixed to stage the image root
  in a dedicated subdirectory and the image was rebuilt. A third attempt had
  a backtick inside the unquoted README heredoc executed as command
  substitution, corrupting one README line; it was rewritten and rebuilt.
  Only the final image above is the deliverable.)
- Catalog equality: mounted
  `Contents/Resources/YMM4/ymm4-releases.json` SHA-256 equals the repo file
  (`62d15a4a21a184e305589901adbb5df6e8965f7f25717bcabd74d87b74a312be`).
- Forbidden-payload scan over the whole image: no `YukkuriMovieMaker*`, no
  `*.zip`, `*.ymmp`, `*.ymme`, no CrossOver, no YMM4-side .NET boundary files
  (`coreclr.dll`, `hostfxr.dll`, `hostpolicy.dll`,
  `*runtimeconfig.json`, `D3DCompiler_47_cor3.dll`), and no font files
  outside `share/wine/fonts/`. `share/wine/fonts/` contains Wine's own
  font implementations (tahoma/marlett/symbol/webdings/wingding
  replacements) and `share/wine/mono` contains Wine Mono 10.4.1 — both are
  parts of the Wine distribution shipped inside the runtime, which is the
  intended bundled payload; they are not Microsoft-redistributed files and
  no YMM4 archive/binary is included.
- Executables outside `RuntimeStore/versions/`: only
  `Contents/MacOS/YMM4M` and the RuntimeBootstrap `.sh` scripts. No
  `.dylib` outside `RuntimeStore/versions/`.
- `hdiutil verify`: VALID.

## License notices

- `RUNTIME-NOTICES.txt` (generated into the DMG root) lists the bundled
  components: Wine 11.0 (LGPL-2.1 — `COPYING.LIB` verified in the pinned
  Wine source), DXMT e55ad281 (LGPL-2.1-or-later — verified in the pinned
  DXMT source; per COMMON_RULES rule 5 it is not treated as MIT), GStreamer
  1.28.2 libraries/plugins (LGPL), Wine Mono 10.4.1, Wine Gecko, MoltenVK
  (Apache-2.0), SDL2 (zlib), support libraries, and Wine's own bundled
  fonts. It states that the complete per-file inventory, exact upstream
  notice texts, and corresponding-source/relink obligations are resolved at
  the final release audit gate, that the DXMT distribution decision remains
  open until then, and that the image is for local development evaluation
  only and must not be redistributed. This follows the established
  DMG-root-document notice mechanism of the v1.0.x releases
  (`LEGAL-AUDIT-v1.0.x.md` style); the app bundle itself contains no
  third-party notice files (only `Info.plist`), unchanged from v1.0.8.
- `YMM4M ライセンス監査・実装判断指示.md` was not opened (deferred gate).
- The tracked `THIRD_PARTY_NOTICES.md` / `LICENSE_MATRIX.md` still describe
  the runtime-free release flow and were not modified (outside this task's
  write scope); the runtime-free release flow itself is untouched.

## GUI smoke (from the read-only mount)

- Final build: launched with `YMM4M_RUNTIME` pointing at the embedded
  runtime (`…/Resources/RuntimeStore/versions/wine-11.0-dxmt-e55ad281-patchset6`),
  `YMM4M_PREFIX` at the workspace prefix store, `YMM4M_EXE` at the installed
  Lite executable, and `YMM4M_MEDIA_ROOT` set. The window rendered normally
  (`shots/screenshot-194044.png`), the setup counter showed **4/4**
  (environment-sourced selections recognized), and the app quit cleanly on
  SIGTERM. `screenshots/screenshot-194156.png` shows the resized window.
- Runtime-profile gate (measured on the pre-fix build, HEAD `2a981c7` +
  version bump only): with the same environment, 「1. 設定を確認」refused with
  「このYMM4に必要なランタイム wine-11.0-dxmt-e55ad281-patchset6 は現在のYMM4Mには
  ありません。YMM4Mを更新してください。」 (`shots/screenshot-191931.png`). The
  refusal happened **after** the app had validated the embedded runtime
  (manifest + recorded hashes + winemac loadable image), the safe-prefix and
  WPF software-profile checks, and the catalog classification — so the
  bundled runtime itself passes the app's own validation, and the refusal was
  the `RuntimeSetupPaths.currentRuntimeProfile` (patchset5) vs catalog
  (patchset6) inconsistency reported to the PM.
- PM fixed the pin during this task in commit `b6a2f72` (also bumps the
  in-app version badge to `v1.0.9-development`); the final image above
  includes that commit. The passing settings check was **not re-measured in
  the GUI**: while re-running the smoke, another session's GUI automation
  was actively driving the same desktop (an unrelated Wine YMM4 instance
  from `ym27-fix4/isolation/editor` appeared at 19:40:23, before this
  task's clicks), so further synthetic clicks were stopped to avoid
  interfering. The pass outcome for catalog-classified executables follows
  from the `b6a2f72` change and the passing contract tests; the earlier GUI
  run already proved every preceding gate (probe, WPF profile, catalog)
  passes with the bundled runtime. Old prefixes created under patchset5 keep
  their `patchset5` binding and fail closed when selected through a
  `current` path (documented in the image README).

## Disclosed known issues (in the image's `READ-ME-FIRST.txt`)

- GUI File > Open project hang (new, 2026-12-07; headless `--encode` fine).
- GUI voice synthesis broken (32-bit `Win32Service.exe` dies at Wine Mono x86
  init — WoW64 RWX-frame transition; AquesTalk loads 0 engines).
- Post-Add save (Ctrl+S) unresponsive — same WoW64/Mono root cause.
- The runtime-profile gate history above (fixed at `b6a2f72`; old-prefix
  binding note).
- Japanese missing-glyph fix verified headless in this runtime; GUI preview
  confirmation blocked by the open-project hang.
- Upstream report (Bug 58197 draft) prepared, submission pending user
  approval.
- Development-only, ad-hoc, non-notarized, runtime-bundled ahead of the
  distribution gates; not release-ready; work on an isolated copy.

## Quality gates run during this task

- `swift build -c release -Xswiftc -warnings-as-errors --product YMM4M`: pass
- `swift run -c release YMM4MContractTests`: pass (run on `2a981c7` and on
  `b6a2f72`)
- `python3 -m unittest discover -s tests/unit`: 36 tests, OK
- `python3 tools/validate-compatibility.py`: 22 features validated
- `python3 tools/validate-runtime-lock.py`: pass
- `sh -n tools/*.sh`: clean (existing scripts unmodified;
  `git status` shows only the `Info.plist` modification and the new script)

## Remaining open items

- The passing settings-check screen for the final (b6a2f72) binary was not
  re-captured (desktop contention; see GUI smoke section).
- Full clean-machine bootstrap from the embedded store (bulk installer into
  a copied writable store) was not exercised — the embed is byte-identical to
  the store the product runtime was validated against, and the app-side
  validation of the embedded copy passed.
- The in-app GUI project-open hang and the WoW64 synthesis/save failures are
  unchanged by this task (see `evidence/gui-project-open-hang-2026-12-07.md`
  and `evidence/win32service-aquestalk-2026-12-06.md`).
