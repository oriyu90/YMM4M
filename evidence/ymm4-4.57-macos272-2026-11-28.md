# YMM4 4.57.0.1 Standard on macOS 27.2.1: verification in progress

## Scope and inputs (2026-11-28–30 JST)

- Apple M3 Ultra, macOS 27.2.1 (26B131), arm64 host, Swift 6.4.2. Baseline YMM4M v1.0.6, `bddf1d7e9af05350fce5a96e298e85645a157607`.
- The supplied ZIP (517,233,678 bytes, SHA-256 `4e609af08fcbbc7116657b4b4ec900110bbe225154ec6db16bfc462f947f156c`) matches the [official stable Standard asset](https://api.github.com/repos/manju-summoner/YukkuriMovieMaker4/releases/tags/v4.57.0.1). A workspace copy uses the exact official filename `YukkuriMovieMaker_v4.57.0.1.zip`. The extracted AMD64 GUI executable hashes to `9459c62b54eab07d320c5484a86998a5bf6387f52ae84f524f34474e28904f91`.
- .NET/WPF 10.0.14; nine pinned boundary files are recorded in `compatibility/ymm4-releases.json`. Lite is excluded from the 4.57 family because its archive and runtime behavior were not exercised. The Standard archive is a maintenance candidate, not a known-compatible release.
- Prebuilt Wine 11.0 / DXMT patchset5; newly configured workspace test prefix with WPF software rendering and Noto Sans CJK JP. This is a reuse test, not a fresh source build or a cross-Mac hardware matrix.

## Results

| Check | Result |
|---|---|
| Release verification and safe install | Receipt metadata fixture matched the official response. Real archive passed maintenance install and reclassification via Swift contracts; exact-known install rejected it as intended. The live GUI install flow was not used. |
| Runtime fixtures | 8/8, D3D11 compute 100/100. |
| YMM4 CLI | `tools/run-ymm4.sh --help` exited 0 and printed encoder usage. |
| YMM4 Standard GUI startup | Initial run showed splash/About, but no ready main-window evidence. On the later run a titled main window appeared; declining file association and acknowledging the notification left the main window visible. A subsequent launch in the same isolated prefix reached the titled main window without these dialogs. The unnamed 500×500 windows from the initial run do not establish a main-window rendering failure. |
| Japanese input workaround | The original helper returned 2 with the 4.57 window open. An intermediate helper found the exact application title and changed the dialogue field after returning 0 in a fresh Wine session. The final implementation restricts accepted titles to 4.55.1.1 Lite and 4.57.0.1 Standard, refuses ambiguity and disabled targets, and checks foreground ownership before sending. GCC warning-as-error build and six title probes passed. Full native overlay and direct macOS IME are separate gates. |
| Editing and menus | Win32-relative Add click changed the field back to its placeholder; this alone does not prove an item was added or persisted. File menu popup was captured separately from its parent. Save/reopen/export are not verified by these observations. |
| Native YMM4M host | Built and strictly verified an ad-hoc-signed audit bundle with a separate bundle identifier. Both `-AppleLanguages (en)` and `(ja)` launched and exposed the initial setup through the app-specific accessibility tree: consent unchecked, installation and launch disabled. Initial captures found a stale helper heading and an unnamed text field; after the fixes both trees reported the supported editions and the appropriate input label. This is an initial-screen check, not end-to-end setup or a visual/VoiceOver pass. |
| Automated regression | Warning-as-error Swift build, default and both opt-in real ZIP contracts, 32 Python unit tests, three validators, and `git diff --check` passed. The Swift compiler trapped with the long workspace `TMPDIR`; the same command succeeded with the toolchain's inherited temporary directory. |

## Reproduction / local evidence

From the repo root, set `YMM4M_ARCHIVE_TEST` to the official-named ZIP in the enclosing workspace and `YMM4M_YMM4_CATALOG` to the catalog. Run `swift run YMM4MContractTests` with `YMM4M_ARCHIVE_EXPECT_MAINTENANCE=1` for the Standard receipt/install/reclassification check, or `YMM4M_ARCHIVE_EXPECT_REFUSED=1` for exact-known-path rejection. The negative check does not imply that the same archive is outside the new maintenance family.

The bridge build command is in `bridge/TextInput/README.md`. In the isolated prefix, `--probe-title` accepts the two exact titles and returns 3 for 4.57.0.1 Lite, 4.57.0.2, the startup splash, and Notepad. Probing does not click or send text.

Workspace logs: `../YMM4M-mac27-work/logs/{runtime-fixtures,ymm4-457-cli,ymm4-457-gui3,ymm4-457-gui4,helper-fixed-457b,helper-title-regression,regression-final-2026-11-30}.log`. Window captures (not committed): `../shots/ymm4-457-{clean,helper-b,add4,filemenu-popup}.png`.

Window-only OCR (`../YMM4M-mac27-work/logs/gui-window-ocr.log`) confirms the 4.57.0.1 title, menu labels, Preview, Item, Main, and the separate File popup entries including Save Project and Video output. It did not reliably transcribe the Japanese input string. In a follow-up on the isolated untitled project, the final helper returned 0 for a synthetic ASCII/Japanese marker, but the before/after window captures had identical SHA-256 and OCR continued to show `Enter lines here`. CoreGraphics reported the target as off-screen and targeted AppKit activation returned false. The helper exit code confirms input submission, not delivery to the field. This run did not verify live transfer; repeat with a freshly launched, confirmed on-screen test window. The host now describes exit 0 as event submission, asks the user to check the dialogue field, and keeps the source text instead of clearing it. Swift warnings-as-errors and default contracts passed; this does not fix delivery to off-screen windows. See `../YMM4M-mac27-work/logs/helper-scoped-live.log` and `helper-scoped-ocr.log`.

On the native host, setting all four `YMM4M_RUNTIME`, `YMM4M_PREFIX`, `YMM4M_EXE`, and `YMM4M_MEDIA_ROOT` overrides to the same nonexistent path incorrectly showed **4 / 4** while launch was disabled. After sharing the selection checks between progress and launch, the audit bundle showed **0 / 4** for four invalid paths and **1 / 4** when only the existing workspace runtime was selected. Launch stayed disabled in both cases. See `../YMM4M-mac27-work/logs/host-invalid-paths-before.log`, `host-invalid-paths-after.log`, and `host-partial-paths-after.log` in the same directory. Swift warnings-as-errors and default contracts passed again. The progress checks do not replace full runtime and archive validation.

In the English audit bundle, the consent checkbox enabled installation; pressing Install reached the native ZIP chooser with the expected instructions after the Rosetta preflight. Cancel closed the chooser and returned to 0 / 4 with launch disabled. No ZIP was selected and no installation was started. The return-state AX capture is `../YMM4M-mac27-work/logs/host-cancel-return.log`.

No GUI-wide pass is claimed. Native-host setup past ZIP selection, verified project editing/persistence, export, accessibility and display combinations, 4.57 Lite, other macOS versions/hardware, and independent review remain open. Synthetic-input/foreground failures during unattended runs are not proof that a user cannot operate YMM4 or that its native dialogs caused a Wine defect.
