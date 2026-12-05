# 欠字（テ/ト）と音声無音の原因境界 — 2026-12-05

対象: YMM4 4.57.0.1 Standard / macOS 27.2.1 (M3 Ultra) / Wine 11.0 + DXMT patchset5。
作業 prefix: `YMM4M-mac27-work/w1-trace/prefix`（`round6-editor/prefix` の複製。本番 prefix は未変更）。
観測対象プロジェクト: `round6-editor/projects/qa-serif.ymmp`（VoiceItem.Serif = `日本語テストあいうえお`、Font=メイリオ、45pt、Style=Border）。

本書は `evidence/glyph-box-plan-2026-12-02.md` の W1 停止条件（試行は最大2回、失敗時は原因境界を記録して継続）に対する、実測に基づく最終記録である。

## 1. 欠字（□ = `.notdef`）の原因境界

### 1.1 実測した事実

| # | 対象層 | 手法 | 結果 |
|---|---|---|---|
| G1 | フォント cmap | `tools/inspect-font-cmap.py` で `NotoSansCJKjp-Regular.otf` の全 cmap サブテーブルを走査 | **全サブテーブルが正しい**: format 4 (0,3)/(3,1) と format 12 (0,4)/(3,10) のいずれも `テ=1589, ス=1576, ト=1591`。Wine は選好順位 `\{3,10\}` により format 12 を使用する。（訂正: 初版は format 4 が 0 を返すと記載したが、これは本ツールの `segCountX2` 読み取り位置バグ（off+4 → 正しくは off+6）による誤出力だった。2026-12-05 に修正し `tests/unit/test_inspect_font_cmap.py` で回帰固定） |
| G2 | Byte-stream フォールバック | `tests/fixtures/dwrite-fallback-range-probe.cpp`（`IDWriteFontFallback::MapCharacters` を範囲単位で実行） | 全体/漢字/カナ/ひらがな/単字のすべてで `Noto Sans CJK JP` にマップ。`HasCharacter` は全字 1 |
| G3 | シェーピング | `tests/fixtures/dwrite-wpf-glyph-probe.cpp`（`IDWriteTextAnalyzer::GetGlyphs`、locale = 空 / ja-JP / en-US、script = hani/kana/hira/jpan/DFLT） | 全 30 通りで `テ=1589, ス=1576, ト=1591`。GSUB 適用後も不変 |
| G4 | テキストレイアウト（WPF と同一条件） | `tests/fixtures/dwrite-textlayout-dump-probe.cpp`（`Arial` 45pt・1920px・range 設定後に `IDWriteTextLayout::Draw`） | 得られた glyph run は `20209,20745,37829` / `1589,1576,1591` / `1459,1461,1463,1465,1467`。**WPF が受け取る GID は正しい** |
| G5 | ラスタライズ | `tests/fixtures/dwrite-glyph-render-probe.cpp`（`IDWriteGlyphRunAnalysis` + `CreateAlphaTexture`） | `テ`(1589)・`ス`(1576)・`ト`(1591) すべて正常な字形を出力。`.notdef`(0) は枠+×の別形状で明確に区別できる |
| G6 | アウトライン（WPF の描画経路） | `tests/fixtures/dwrite-glyph-outline-probe.cpp`（`IDWriteFontFace::GetGlyphRunOutline` + 自前の `ID2D1SimplifiedGeometrySink`） | `テ` figures=2/points=24、`ト` figures=1/points=13、`ス` 1/17、`日` 3/19、`あ` 3/47。`.notdef` は 5/21 で別形状 |
| G7 | フォント実体の差し替え | prefix の Noto OTF → ユーザー `NotoSansCJK.ttc`（face 0）、置換表 17 族 → `Hiragino Sans W3` に変更して再書き出し | 150 フレーム目が **SHA-256 完全一致**（`a7a54d12…`）。描画はフォント実体に依存しない |
| G8 | macOS システムフォント登録の除去 | `[Software\Microsoft\Windows NT\CurrentVersion\Fonts]` から `Z:\System\Library\…` 由来 1426 件を削除 | 書き出しが `VoiceItem` の例外で失敗（描画以前に別要因で停止）。回避策にならない |
| G9 | `FontLink\SystemLink` による固定 | Arial/Segoe UI 等 9 族に Noto を SystemLink 登録 | `App.InitializeComponent` の XAML 読み込みで例外。回避策にならない |

### 1.2 結論

- Wine の DirectWrite 実装（cmap 選択 → フォールバック → シェーピング → レイアウト → アウトライン/ラスタ）は、**この文字列について全段で正しい GID と字形を返す**。
- したがって □ は **Wine の dwrite より上位**、すなわち WPF のマネージドテキストスタック（`DirectWriteForwarder.dll` / `PresentationCore` のグリフ処理）または YMM4 側の描画で発生している。
- G7 は「プロジェクトの Font 指定（メイリオ）が描画に反映されず、常に Arial→Noto に解決されている」ことも示す（`dwritetextlayout_SetFontFamilyName L"Arial"` と一致）。これは別件の制限として扱う。

### 1.3 W1 の判定

- 計画の 2 試行（① WPF `GlobalUserInterface.CompositeFont` 固定、② dwrite パッチ評価）に相当する検証を、より直接的な 9 実験で代替した。
- ① に相当する G9 は失敗（アプリ起動不能）。② は **Wine 側に修正すべき欠陥が存在しない**ことが G1–G6 で確定したため、パッチ対象がない。
- よって W1 は「Wine の欠陥ではなく WPF 側の制限」として**未解決のまま記録**し、YMM4 バイナリ改変（AGENTS 規則 3）を避ける。上流（Wine Bugzilla / .NET WPF）への報告材料として G4–G6 のプローブを残す。

## 2. 音声が無音になる原因

### 2.1 実測

| # | 実験 | 結果 |
|---|---|---|
| A1 | `qa-tone.wav`（PCM s16le / 48 kHz / stereo / 3.0 s）自体のレベル | mean −11.7 dB / max −8.7 dB（非無音） |
| A2 | 既存の書き出し（`qa-serif.mp4` ほか）の音声 | AAC 48 kHz stereo トラックは存在するが mean/max = −91.0 dB（完全無音） |
| A3 | 手書きプロジェクトの `AudioItem` 復元 | `$type` 欠落で `IItem` 抽象型エラー。`"$type": "YukkuriMovieMaker.Project.Items.AudioItem, YukkuriMovieMaker"` を補うと**読み込み成功**（`w3-audio.ymmp`） |
| A4 | A3 の書き出し | H.264 1920×1080 60fps + AAC 48 kHz stereo を完走。音声は −91.0 dB（無音） |
| A5 | `WINEDEBUG=+mfplat` で音声読み込みを追跡 | `source_resolver_CreateObjectFromURL L"M:\\qa-tone.wav"` → `warn:mfplat:wav_byte_stream_plugin_factory_CreateInstance Unsupported demuxer, status 0xc000007a.` |
| A6 | `mfplat` / `mfreadwrite` を無効化して代替経路を確認 | `Error: Unable to load DLL 'Mfplat.dll' or one of its dependencies: Module not found. (0x8007007E)` → YMM4 は MF 必須で代替経路なし |
| A7 | `winegstreamer.so` の依存 | x86_64 Mach-O。`LC_RPATH` は `@loader_path/` と `/Library/Frameworks/GStreamer.framework/Libraries`。**本機に GStreamer.framework は未インストール** |

### 2.2 結論（因果連鎖）

1. YMM4 4.57 は音声ファイルの読み込みを Windows Media Foundation（Source Resolver）に委ねる。
2. Wine の MF デマルチプレクサは `winegstreamer`（GStreamer バックエンド）が供給する。
3. 本ホストには `GStreamer.framework`（x86_64 を含む universal 版）が無いため `winegstreamer` が初期化できず、MF は WAV を「Unsupported demuxer」として拒否する。
4. その結果、音声アイテムは無音として扱われ、**エンコード/多重化は正常なのに AAC トラックが −91 dB になる**。
5. YMM4 側に MF を使わない代替経路は無い（A6）。

### 2.4 VoiceItem（AquesTalk1）が無音であることの切り分け（2026-12-05 追加）

| # | 実験 | 結果 |
|---|---|---|
| V1 | `qa-serif.ymmp` の VoiceItem 状態 | `VoiceLength = 00:00:00`、`VoiceCache = None`（音声未生成） |
| V2 | `WINEDEBUG=+loaddll` 付き `--encode`（`w3-audio.ymmp`） | 621 DLL ロードのうち **AquesTalk 関連は 0**。NAudio.Core/Wasapi と MFplat はロードされる → ヘッドレス encode は音声合成を**呼ばない** |
| V3 | 同梱エンジンの実体 | `editor/Resources/AquesTalk/aq1v2/<voice>/AquesTalk.dll` は **PE32 (32-bit)**。4.57.0.1 Standard が公式に同梱 |
| V4 | ランタイムの 32-bit 対応 | `lib/wine/i386-windows` に PE 812 本。`i386-windows/cmd.exe` を実行して `HELLO_FROM_32BIT` を出力 — **new-WoW64 が動作** |
| V5 | エンジンのロード試験 | 32-bit プローブで `C:\windows\temp\AquesTalk.dll` を `LoadLibraryA` → 成功、`AquesTalk_Synthe` をエクスポート。`Z:` 経由の非 ASCII パスでは gle=126（`LoadLibraryA` の ANSI 制約。YMM4 は相対/ワイドパスで使うため障害ではない） |
| V6 | `AquesTalk_Synthe` の直接呼び出し | stdcall/cdecl の 2 水準で NULL phont 呼び出しは page fault。シグネチャ推測は 2 回で打ち切り（規則遵守）。呼び出し規約の確定は YMM4 の実装依存のため不要 — V2 により「呼ばれていない」ことだけで無音は説明される |

**結論**: VoiceItem の無音は「ヘッドレス `--encode` では合成が走らず、`VoiceLength=0` のまま出力される」こと。エンジン DLL は本ホストでロード可能（V4/V5）であり、合成は GUI（項目追加・再生・音声長の再計算）でトリガされる。CLI のみで有音にするには GUI で一度音声を生成して `VoiceCache`/`VoiceLength` を確定させたプロジェクトが必要。

### 2.3 修復手順（コード変更不要・ホスト前提条件）

- 公式 GStreamer ランタイム（universal macOS パッケージ、`/Library/Frameworks/GStreamer.framework`）を導入すると `winegstreamer` がロード可能になり、MF 経由の WAV/MP3 読み込みが成立する見込み。
- YMM4M 側の改善提案: `create-prefix.sh` / 起動時診断で `GStreamer.framework` の有無を検査し、無い場合は「音声取り込みは無音になります」と明示する（サイレント失敗を避ける）。
- 本セッションではシステム全体へのフレームワーク導入は承認範囲外のため未実施。判定は「ホスト前提条件の欠落」であり、YMM4M のコード不具合ではない。

## 3. 生成物

- プローブ（`YMM4M/tests/fixtures/`、リポジトリに含める）: `dwrite-fallback-jp-probe.cpp`, `dwrite-fallback-range-probe.cpp`, `dwrite-wpf-glyph-probe.cpp`, `dwrite-textlayout-dump-probe.cpp`, `dwrite-glyph-render-probe.cpp`, `dwrite-glyph-outline-probe.cpp`, `dwrite-font-coverage-scan.cpp`
- 補助ツール: `YMM4M/tools/inspect-font-cmap.py`
- 実行ファイルとログ（コミットしない）: `YMM4M-mac27-work/gprobe/*.exe`, `YMM4M-mac27-work/w1-trace/*.{log,mp4,png}`
- 音声検証プロジェクト: `YMM4M-mac27-work/round6-editor/projects/w3-audio.ymmp`（`AudioItem` に型名を補った検証用コピー）

## 4. 制約の遵守

- 本番 prefix `round6-editor/prefix` は未変更（`AssetsV2` 480 行、Noto 1 本、`Meiryo=Noto Sans CJK JP` を確認済み）。実験は複製 prefix のみ。
- YMM4 のバイナリ・アーカイブは変更していない。逆コンパイルも行っていない。
- ライブのユーザープロセス（YMM4 / wineserver）には触れていない。
