# 豆腐（□）欠字の切り分け結果 — EXEC 第1段（2026-12-02）

対象: YMM4 4.57.0.1 Standard / macOS 27.2.1 / Wine 11.0 + DXMT の隔離 prefix（`YMM4M-mac27-work/round6-editor/prefix`）。
PLAN: `evidence/glyph-box-plan-2026-12-02.md`。本記録は PLAN の H1–H9 に対する実測の結果をまとめる。

## 確定した事実

| # | 実験 | 結果 | 判定 |
|---|---|---|---|
| R1 | プレビュー（GUI）と書き出し（`--encode`）の比較。`qa-preview.ymmp`（Serif=`日本語テストあ`）を GUI で開き窓キャプチャ | プレビューにも同じ □（`テ` 位置）が出る（`../shots/round41-preview.png`） | □ は書き出し専用ではなく、**WPF と FFmpeg 出力の共通経路（描画前のテキスト整形/字形）**で発生。H7（YMM4 書き出し専用）を否定 |
| R2 | 文字列の実体依存性。`日本語テストあいうえお` / `おえういあトステ語本日`（逆順）/ `日本語あいうえお` を書き出し | □ は文字の種類（`テ`・`ト`）に従い、文字列の位置や順序に従わない | H8（入力経路で文字列が壊れる）を否定 |
| R3 | フォント族の切替。`メイリオ` / `Noto Sans CJK JP` / `MS Gothic` / `Yu Gothic` | 4 種すべて MP4 がバイト一致 | この prefix では族名の切替が描画に影響しない（後述 R6 で理由が判明） |
| R4 | 別フォントの導入。Arial Unicode MS（TrueType/glyf）、`ZZYMMTest`（Arial Unicode を改名した独自 TTF）、`ZZBoldJP`（Noto CJK JP Bold の CFF）を登録して指定 | いずれも**同一フレーム（SHA-256 一致、`cc64b2a1…`）** | 指定フォントが描画に反映されていない。あるいは描画が同じ字形源を使っている |
| R5 | `Noto Sans CJK JP` の TrueType 変形（TTC から抽出した face 25/35）との比較 | TTC 由来の Regular と CFF OTF は metrics・cmap が同一。Bold も同じ経路で同一出力 | H1 の「CFF 起因」をこの段階では独立には支持しない |
| R6 | 最小プローブ（YMM4 非依存、`YMM4M-mac27-work/gprobe/`）で `GetGlyphIndices`・`GetDesignGlyphMetrics` を計測 | 全文字で HRESULT=0。`日`→20209, `本`→20745, `語`→37829, `テ`→1589, `ス`→1576, `ト`→1591, `あ`→1459 … と**すべて相異なる正しい GID**。metrics も adv=1000/エム、top/bottom が正常 | H3（cmap 誤選択）を否定。H1 のうち「グリフ ID が別になる」型は消えた |
| R7 | グリフの `.notdef` 形状 | Noto の `.notdef` は外枠＋内部に X 字（`moveTo(100,-120) … lineTo`）。画面上の □ はこの字形と一致 | 画面上の □ は **`.notdef` グリフ**。字形取得失敗時、DirectWrite が GID 0 で代替描画している |

## 結論（AC-A の範囲）

- □ は **WPF/`DWrite` のテキスト整形段で、`テ`・`ト` のみ GID 0（`.notdef`）に落ちる**。生の `GetGlyphIndices` は正しい GID を返すので、**`IDWriteTextLayout`/`IDWriteFontFallback` の経路（WPF の行のアイテム化とフォールバック）**が問題の層である。PLAN の H4 に一致する。
- 位置や文字列の長さで変わり、文字の実体で決まる点は「WPF が行を run に分割し、その run のフォールバック解決が失敗する」既知機構（Wine Bug 59925 と同型）と整合する。
- フォント族を替えても同じ結果（R3/R4）は、置換表で全 CJK 族が Noto に別名化されているため**真の対照になっていない**。R6 で GID が正しいことと併せ、「フォント差し替えでは回避できない」現時点の結論とする。
- まだ未確定: 実際に `.notdef` に落ちるのが **WPF の `FontFamily`/`FontFallback` 解決**か、**`TextLayout` の run 分割後にもう一度 `GetGlyphs` を呼ぶ段**か。`dwrite` のデバッグチャネルで `GetGlyphs` の GID を追跡すれば分離できるが、`WINEDEBUG=+dwrite` は出力が多く、時間内では未実施。

## 否定した仮説

- H3（cmap/別 GID）: R6 で否定。
- H7（YMM4 書き出し専用処理）: R1 で否定。
- H8（入力経路）: R2 で否定。
- H1（FreeType の charstring 展開失敗）: GID・metrics が正常（R6）で、単独では説明できない。WPF フォールバック層（H4）が優先。
- H2（D2D の alpha texture）: R1 のプレビュー側でも □ なので、D2D 以前に発生している可能性が高い。ただしプレビュー側も D2D を使うため完全には分離できていない。

## 回避策の見通し

| 案 | 見通し | 根拠 |
|---|---|---|
| フォント差し替え | **不可**（現 prefix 構成） | R3/R4 で同一出力。置換表で族が一つの Noto に集約されている |
| `IsDevidedPerCharacter` | **不可** | 既に `qa-n-div` で同一 |
| WPF のテキスト描画経路の変更 | YMM4 側の設定は無い | 設定 JSON 全走査（PLAN §1） |
| Wine の `dwrite`/WPF フォールバック修正 | **候補**（要パッチとビルド） | H4。Wine Bug 59925 と同型の可能性 |
| `Global User` 複合フォント自体の置き換え | **候補**（prefix 設定のみ） | WPF の fallback が WPF の `GlobalUserInterface.CompositeFont` で解決されるなら、その CompositeFont の fallback 定義を単一の実在フォントに固定すれば回る可能性がある。実装は prefix 内の `Microsoft Windows ...` の `Fonts` か `%WINDIR%\Microsoft.NET\Framework\...\WPF\Fonts` 相当。要確認 |
| YMM4 の書き出しをフォント埋め込み不要な経路に変える | 不可（YMM4 本体） | 変更は禁止 |

## 次の一手

1. `WINEDEBUG=+dwrite`（最大 30 秒）で、`GetGlyphs` に渡る文字列を追い、`テ`/`ト` がどの run で落ちるかを特定する。実装は `round6-editor` ではなく `YMM4M-mac27-work/` 内に作る。
2. WPF の fallback を単一フォントに固定できるか、`GlobalUserInterface.CompositeFont` の実体を確認する（読み取りのみ）。
3. 修正が可能なら、YMM4M 側のセットアップ（`configure-japanese-fonts.sh`）に「WPF の fallback を単一ファミリに固定する」手順を足す（prefix 内の設定変更のみで、既存ストアは触らない）。

## 制約の遵守

- 実装したのは `YMM4M/evidence/` の本記録と、`YMM4M-mac27-work/gprobe/` のプローブ（コミットしない検証用）のみ。YMM4 バイナリは変更していない。
- 隔離 prefix のレジストリ変更（Meiryo 置換先、テストフォント登録）は**すべて元に戻した**（`Meiryo` → `Noto Sans CJK JP`、テストフォント 3 本削除）。`~/Library/Application Support/YMM4M`、`~/.ymm4m-dev`、`~/.wine` はいずれも未変更。
