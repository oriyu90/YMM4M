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

A fresh workspace-only Wine session reached an on-screen 4.57.0.1 Standard main window at the 84-second observation. The final helper exited 0 and replaced the placeholder with visible input: OCR recovered part of the synthetic ASCII marker, but did not verify the complete string or its Japanese portion. The before/after image hashes differ. See `../YMM4M-mac27-work/logs/round6-helper-ocr.log` and `../shots/round6-{before,after}.png`. The startup log contains a Mono native crash banner even though the main window appeared; the affected component was not independently identified. No project was saved during this test.

### Empty project save and recovery prompt

On the next launch after stopping the previous audit process, YMM4 displayed an abnormal-termination recovery prompt for its auto-created, empty verification project. Declining recovery returned to the main window. Ctrl+S opened a rendered Save picker (window capture `../shots/round7-save-dialog.png`); submitting a new `M:\saved-round7.ymmp` via the same-process Win32 dialog created the file inside the workspace media mapping. The JSON was readable, with one timeline and zero items (20,553 bytes, SHA-256 `3d11c287896d27c19af49795aa3dc6bb7a69b710cc786e1c05acc00484fa469d`). This verifies empty-project save only, not text-item persistence or reopening. A synchronous close request hid the main window without returning within the observation window; the dedicated test jobs were stopped, so normal quit was not verified on this run.

### 4.57 Standard export isolation

Using the same workspace prefix, `--encode M:\saved-round7.ymmp --output M:\round8-export.mp4` logged `Encoding started`, then `FFmpeg video process error`, and exited 1 without an MP4. The input hash stayed unchanged. The Windows FFmpeg bundled with this asset runs `-version`, rejects an explicit `libx264` request (`Encoder not found`), and successfully writes a one-second 320×240 MPEG-4 control to the same M: mapping (`ffprobe` verified). Thus the mapping and basic child executable are usable; neither the unavailable encoder nor the empty timeline is yet established as the cause of the YMM4 failure. Logs: `../YMM4M-mac27-work/logs/round8-encode.log`, `round8-ffmpeg-version.log`, `round8-ffmpeg-control.log`, and `round8-ffmpeg-mpeg4.log`.

Recorded presets map "MP4 / H.264+AAC" to `-c:v h264` and "MP4 / AV1+AAC" to `-c:v libsvtav1`; `-c:v h264` and `-c:v libopenh264` both reached `Output #0` and produced decoder-valid H.264/AAC MP4 controls through the same bundled FFmpeg and M: mapping (`round9-ffmpeg-encoders.log`, `round9-h264.log`, `round9-libopenh264.log`). The encoder presets are therefore not excluded as a cause; the remaining open question is which arguments YMM4 actually passes and whether the child starts under its job object. The failed run printed no FFmpeg child output.

### Japanese dialogue entry and Add, with save unavailable (2026-12-01)

Two isolated sessions (workspace prefix, `M:` to workspace projects) reached an on-screen 4.57.0.1 Standard main window. The scoped Japanese helper exited 0 and the dialogue field visibly contained `日本語テストあいうえおROUND14` (capture `../shots/round14-input.png`); an Add click then reset the field to its placeholder. In both sessions Ctrl+S produced no dialog even though the diagnostic showed the main window as foreground, focused, and enabled with a successful `SendInput`; a File-menu click and a Space key also produced no follow-up window. The first session's process exited around the save attempt, and the second exited after `WM_CLOSE`. No `.ymmp` was created under `M:` and no backup file changed. A third session was blocked by YMM4's own update prompt (4.57.0.1 → 4.58.0.0) before reaching the main window, so the no-input save control was not run.

Assessment: Japanese entry into the field and the Add action are observed; **persistence of a text item is not verified** on this candidate. The failure is not attributed to Wine or to YMM4 internals; the sequence loses input responsiveness in the main window around save, and the cause is unidentified. Logs: `../YMM4M-mac27-work/logs/round13-*.log`, `round14-*.log`, `round15-*.log`; notes in `.agent-state/ac3-findings.md`.

### Save-control isolation (2026-12-02)

A fresh session that performed **no input and no Add** opened the Save picker on Ctrl+S (660×520 window) and wrote `M:\round16-jp.ymmp` (1 timeline, 0 items). In another session the same field was typed (`日本語テストあいうえおROUND17`, capture `../shots/round17-input.png`) and one Add click cleared it, after which Ctrl+S produced no dialog and the only window was the main window. So the save path works on this candidate until dialogue input and Add are exercised; the warning-and-crash behaviour reported by the first two sessions is not reproduced in the no-input control. Both sessions were blocked at launch by YMM4's update prompt (4.57.0.1 → 4.58.0.0), closed through the Cancel position, and in the second session an abnormal-termination prompt was answered "No" before the main window appeared. Logs: `round16-save1.log`, `round16-save2.log`, `round17-*.log`.

### Export now succeeds with a configured writer (2026-12-02)

The earlier export failure was traced through YMM4's own log (`round6-editor/editor/user/log/2026-11-30_16-37-44_55.log` and `2026-12-02_09-46-17_03.log`), not guessed: the FFmpeg audio input arrived as `pcm_f32le` 0 channels/0 Hz, the rawvideo input had `framerate 0`, and rendering ended in `ArgumentOutOfRangeException` in `FFmpegVideoFileWriter.ReadbackToBuffer`. Both root causes were the unconfigured writer state (all of `Width/Height/FPS/Hz/Length` were 0 in `FFmpegVideoFileWriterSettings.json`, because no export wizard had been completed in this isolated prefix).

After setting the writer settings to the project's own timeline parameters (1920×1080, 60 fps, 48 kHz, 3–5 s), the bundled FFmpeg encoded normally through YMM4's public `--encode`:

| Case | Result |
|---|---|
| VoiceItem project, writer still unconfigured | exit 1, no MP4 (reproduces the original) |
| Writer 1280×720/30 fps vs 1920×1080/60 fps project | MP4 written but video stream empty; `No filtered frames`, readback length mismatch |
| Writer matching the project (1920×1080/60 fps) | **exit 0**: `qa-write4.mp4`, 5.000 s, 300 H.264 frames (1920×1080, 60 fps) plus AAC 48 kHz stereo (236 frames, 2 kbit/s), decodes cleanly end-to-end |

Log `2026-12-02_09-48-44_57.log` shows a complete FFmpeg pipeline (BGRA upload, `libopenh264` encoding, `aac`, `mux`). The sample content is an intentional blank timeline (the only VoiceItem has `Serif=""` and no voice engine), so frame luminance is ~16 (black), audio is silent, and the renderer's D2D readback path is exercised rather than claimed visually correct. A content-bearing render (text/image/shape item) is not yet verified: hand-edited `.ymmp` items fail polymorphic deserialization (`IItem` cannot be instantiated) and the UI "Text item" command creates a `VoiceItem`.

### Content-bearing render: subtitle font defect (2026-12-02)

Editing the existing `VoiceItem.Serif` (no voice engine) renders the subtitle, so content-bearing export is reachable. Two findings:

- Rendered text is clipped at the sample's font metrics: only about six glyphs appear for a ten-character line (`qa-serif-frame150.png`, `qa-h-orig.png`). This is a separate layout observation, not yet isolated.
- Certain glyphs render as missing-glyph boxes (U+FFFD-style) **only in longer runs**: `日本語テスト` renders correctly, but `日本語テストあ` onward boxes the `テ` and `ト` slots (`qa-k-7.png`, `qa-k-maxw1000.png`, `qa-l-rev.png`). Two-character pairs (hiragana+Latin, katakana+Latin, kanji+katakana, kanji+Latin) and single scripts (`あああああああ`, `アイウエオカキクケコ`, `日本語文字漢字`) render correctly. The boxed positions move with the reversed string, so it is a per-glyph shaping failure, not a character-set failure.
- Not explained by: font family (`メイリオ`, `Noto Sans CJK JP`, `MS Gothic`, `Yu Gothic` all map to Noto and all show the box), font size (40–60), `WordWrap`/`MaxWidth`, `LetterSpacing`, `IsDevidedPerCharacter`, or border style. All of those variants produced identical frames.
- Because the Wine font-replacement table maps every CJK family to `Noto Sans CJK JP`, the failure sits in DirectWrite glyph lookup/fallback as driven by YMM4's text layout, not in the YMM4 item data.

Status: content-bearing export **runs and produces a valid file**, but long Japanese lines are not visually correct on this candidate. Captures: `../shots/qa-{serif-frame150,h-orig,h-noTesuto,i-*,j-*,k-*,l-*,m-*,n-*}.png`; logs `../YMM4M-mac27-work/logs/round2[89]-*.log`, `round3[0-8]-*.log`.

No GUI-wide pass is claimed. Native-host setup past ZIP selection, verified project editing/persistence, export, accessibility and display combinations, 4.57 Lite, other macOS versions/hardware, and independent review remain open. Synthetic-input/foreground failures during unattended runs are not proof that a user cannot operate YMM4 or that its native dialogs caused a Wine defect.
