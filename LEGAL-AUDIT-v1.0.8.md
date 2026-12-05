# License audit addendum — YMM4M v1.0.8

Audit date: 2026-12-05
Audited artifact: `YMM4M-1.0.8-arm64.dmg` (built by `tools/build-app.sh` +
`tools/build-release-dmg.sh` with the v1.0.8 notice and this addendum),
ad-hoc signed, not notarized.
Basis: `LEGAL-AUDIT-v1.0.7.md` (incorporated by reference) and the v1.0.8
diff on `codex/ymm4m-macos27-complete`.

> This addendum records changed bundled files beyond v1.0.7. No new bundled
> file kinds were added. Every other determination in
> `LEGAL-AUDIT-v1.0.0.md` through `LEGAL-AUDIT-v1.0.7.md` still holds. It
> does not grant any right in YukkuriMovieMaker4, Wine, DXMT, CrossOver, or
> Microsoft components; it records that none of them are distributed by
> YMM4M.

## 1. What changed in the DMG since v1.0.7

`YMM4M.app/Contents/` layout is unchanged (no added or removed files).
Content deltas, all YMM4M-authored:

| Path | Change since v1.0.7 | Determination |
|---|---|---|
| `MacOS/YMM4M` | Recompiled Swift: version badge v1.0.8 in JA/EN and a new host notice that reports a missing GStreamer runtime instead of letting audio export silently. No new linked frameworks (still only Apple system frameworks + compiled YMM4M sources); the check is a `FileManager` path test, not a new dependency. | **OPEN_OK (MIT)** — YMM4M's own code, author `Yuki_Orita`. No new third-party bytes. |
| `Info.plist` | `CFBundleShortVersionString` 1.0.8, `CFBundleVersion` 21. | Metadata only. |
| `Resources/RuntimeBootstrap/*`, `Resources/YMM4/ymm4-releases.json` | Unchanged since v1.0.7 (scripts, lock, patches, fixtures, catalog identical). The 4.57.0.x maintenance family was already registered in the v1.0.6-line catalog on this branch and is carried unchanged. | Prior determinations stand. |
| `MACでYMM4を開く手順.md` (from `docs/MAC_SETUP.md`) | Version references bumped to v1.0.8, plus the audio prerequisite note. | YMM4M-authored. |
| `READ-ME-FIRST.txt` | v1.0.8 notice. | YMM4M-authored. |
| `LEGAL-AUDIT-v1.0.8.md` (this file) | Replaces the v1.0.7 audit file in the image. | YMM4M-authored. |

**Still present nowhere in the DMG:** YukkuriMovieMaker4 or any of its files,
Wine, DXMT, FreeType, Noto Sans CJK JP, LLVM, NVAPI, mingw-directx-headers,
CrossOver, D3DMetal, Microsoft .NET / Windows Desktop runtime or fonts, FFmpeg,
AquesTalk. Verified the same way as v1.0.0–v1.0.7: `tools/build-app.sh`
review plus a `shasum` bundle listing before packaging (recorded in
`evidence/`).

## 2. Determination

For **v1.0.8 as an EXTERNAL_ONLY, ad-hoc-signed distribution of YMM4M's own
MIT software**, the same determination as v1.0.6 applies: no redistribution
obligations attach to third-party components because none are distributed.
