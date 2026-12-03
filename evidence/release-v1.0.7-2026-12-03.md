# v1.0.7 release verification (2026-12-03, Apple M3 Ultra / macOS 27.2.1)

Branch `codex/ymm4m-macos27-complete`, no push.

| Step | Command | Result |
|---|---|---|
| Release build | `swift build -c release --product YMM4M` | Build complete (54 s), exit 0 |
| App bundle | `tools/build-app.sh release/staging-YMM4M.app` | ad-hoc signed, `codesign --verify --deep --strict` OK |
| DMG | `tools/build-release-dmg.sh release/staging-YMM4M.app release/YMM4M-1.0.7-arm64.dmg` | `hdiutil verify` VALID |
| DMG SHA-256 | `shasum -a 256 release/YMM4M-1.0.7-arm64.dmg` | `62e53fa60f726f63b761d65db6df2b8a9ea7cca02900aa43357c526209f3729e` |
| Signature in image | `codesign --verify --deep --strict` on mounted app | OK; Identifier `dev.yukiorita.YMM4M`, TeamIdentifier not set (ad-hoc, not notarized) |
| Version in image | `plutil -p Info.plist` | CFBundleShortVersionString 1.0.7, CFBundleVersion 20, LSMinimumSystemVersion 26.0, ARM64 |
| Payload scan | name scan of mounted image for YMM4/Wine/DXMT/CrossOver/fonts/.NET/FFmpeg | no forbidden payloads (only YMM4M.app, docs, LICENSE, notice, audit, Applications symlink) |
| Contract tests | `swift run -c release YMM4MContractTests` | "YMM4M contract tests passed" |
| Unit tests | `python3 -m unittest discover -s tests/unit` | 32 tests OK |
| Validators | `tools/validate-bootstrap-lock.py`, `tests/unit/test_inspection.py` | OK |
| Shell syntax | `sh -n tools/*.sh` | OK |

Version bump: Info.plist 1.0.7/20, Localization.swift JA+EN badge v1.0.7,
build-release-dmg.sh defaults (1.0.7 / LEGAL-AUDIT-v1.0.7.md),
docs/MAC_SETUP.md, README.md, STATUS.md, CHANGELOG.md (1.0.7 section),
NEXT_SESSION_HANDOFF.md §0-N, features.yaml save-reopen note,
release-drafts/v1.0.7.md, release-drafts/RELEASE_DMG_NOTICE.txt,
LEGAL-AUDIT-v1.0.7.md (new addendum).

Disclosed known issues carried into 1.0.7: missing-glyph boxes in long
Japanese lines (WPF/DWrite itemization+fallback layer, Wine bug 59925-class;
evidence/glyph-box-exec-2026-12-02.md), Ctrl+S/menu/Space unresponsive after
dialogue entry on 4.57.0.1 (cause unisolated).
