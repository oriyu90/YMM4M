# v1.0.8 release verification — 2026-12-05

Host: Apple M3 Ultra, macOS 27.2.1 (26B131). Branch `codex/ymm4m-macos27-complete`.
Artifact: `release/YMM4M-1.0.8-arm64.dmg` (local only; not published, not pushed).

## Change in this release

One user-visible behaviour: `HostCompatibility.silentAudioNotice` reports a
missing GStreamer runtime at the settings gate and after launch/open, in
Japanese and English, because audio import silently decodes to silence without
it. No runtime, Wine patch, fixture or catalog change. Root cause and the
DirectWrite boundary for the missing glyphs are in
`evidence/w1-stop-conditions-2026-12-03.md`.

## Verification

| Check | Command | Result |
|---|---|---|
| Contract tests | `swift run -c release YMM4MContractTests` | `YMM4M contract tests passed` (includes the new `testSilentAudioNotice`) |
| Python unit tests | `python3 -m unittest discover -s tests/unit` | 32 tests, OK |
| Compatibility catalog | `python3 tools/validate-compatibility.py` | `validated 20 compatibility features` |
| Shell syntax | `sh -n tools/*.sh` | clean |
| App build | `tools/build-app.sh release/staging-YMM4M.app` | `Build complete!` (10.49 s), ad-hoc re-sign applied |
| DMG build | `tools/build-release-dmg.sh <app> <dmg>` | created, `hdiutil verify` **VALID** |
| DMG SHA-256 | `shasum -a 256` | `21049fca0772f9426768c4a8a8aaa01c8cbcb51b23afa5e196c56446030f5308` |
| DMG size | `ls -l` | 873,064 bytes |
| Bundle version | `PlistBuddy` on the mounted image | `CFBundleShortVersionString` 1.0.8, `CFBundleVersion` 21 |
| Signature | `codesign --verify --deep --strict` | OK; `flags=0x2(adhoc)`; `Identifier=dev.yukiorita.YMM4M`; `TeamIdentifier=not set` |
| Architecture | `lipo -archs` | `arm64` |
| Image contents | `ls` on the mounted image | `Applications`, `LEGAL-AUDIT-v1.0.8.md`, `LICENSE.txt`, `MACでYMM4を開く手順.md`, `READ-ME-FIRST.txt`, `YMM4M.app` |
| Payload scan | `find` for `*.exe|*.dll|*.dylib|*.otf|*.ttf|*.ttc` under `Contents` | none — no YMM4, Wine, DXMT, font or FFmpeg payload is bundled |
| Executables in bundle | `find -perm -u+x` (excluding `*.sh`) | only `Contents/MacOS/YMM4M` |
| New notice shipped | `strings -a .../MacOS/YMM4M` | `/Library/Frameworks/GStreamer.framework`, the EN notice sentence and the JA fragment are present |

The version badge (`v1.0.8`, JA and EN) is a Swift inline small string, so it
does not appear in `strings`; it is verified in `app/YMM4M/App/Localization.swift`
(lines 172 and 301) instead.

## Version bumps

- `app/YMM4M/Resources/Info.plist`: 1.0.8 / build 21
- `app/YMM4M/App/Localization.swift`: `versionBadge` v1.0.8 (JA and EN)
- `tools/build-release-dmg.sh`: defaults 1.0.8 and `LEGAL-AUDIT-v1.0.8.md`
- `release-drafts/RELEASE_DMG_NOTICE.txt`, `docs/MAC_SETUP.md`, `README.md`
- `LEGAL-AUDIT-v1.0.8.md`, `release-drafts/v1.0.8.md`

## Carried-over open issues (disclosed in the DMG)

- Long Japanese lines render some glyphs as `.notdef` boxes; the fault is above
  Wine's DirectWrite (WPF managed text stack) and YMM4 is not patched.
- Audio import needs the GStreamer runtime; the host now warns instead of
  exporting silence.
- After dialogue text entry, Ctrl+S / menu / Space are unresponsive
  (cause unisolated; YMM4-internal patching is out of scope).
