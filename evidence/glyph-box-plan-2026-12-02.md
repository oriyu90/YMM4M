# 豆腐（□）欠字の切り分け設計 — PLAN（2026-12-02）

対象: YMM4 4.57.0.1 Standard / macOS 27.2.1 / Wine 11.0 + DXMT（隔離 prefix）。
契約: `.agent-state/heavy-contract.md`（AC-A / AC-B）。前段の証跡: `evidence/ymm4-4.57-macos272-2026-11-28.md` §Content-bearing render、`NEXT_SESSION_HANDOFF.md` §0-M / §0-L。
本書は**設計のみ**。実作業・変更は EXEC で行う。PLAN 時点で行ったのは読み取りと web 取得（一次資料・Wine ソース）だけである。

---

## 0. 用語と証拠の区分

- **FACT**: 本 PLAN で自分が実行・観測した、または一次資料を取得して読んだ内容。URL と取得日を添える。
- **INFERENCE**: 事実から立てた推測。断定しない。
- 取得日はすべて **2026-12-02 JST**。Wine ソースは `gitlab.winehq.org` の GitLab API（`ref=wine-11.0`）から取得した。

---

## 1. PLAN 時点の再観測（既知事実の補強）

PLAN 中に読み取りだけで確定できた事項。従来の証跡に対して**新事実が 4 点**ある。

| # | 観測 | 内容 | 区分 |
|---|---|---|---|
| O1 | 実 MP4 内の □ 位置 | `qa-h-orig.mp4`（`Serif="日本語テストあいうえお"`、1920×1080/300f）を frame 150 でデコードし、□（`□` は白枠・X の字形）が **2 番目の テ**（index 2）と **2 番目の ト**（index 5）に実在することを目視確認。PNG キャプチャ列 `qa-k-7.png` の □ 2 個は罫線文字ではなく、**この MP4 由来の同じ □** である。 | FACT（PNG デコードと MP4 デコードの両方で目視） |
| O2 | 文字幅は正しい | 同フレームで漢字前半の字送りを測ると **46 px/字**、フォントサイズ 45 と一致。□ の底敷き（赤）も文字位置に出ている。つまり**レイアウト（advance）は正しく、字形だけが欠ける**。 | FACT（グレースケール列のインク境界を測定） |
| O3 | □ はファイルに入る | 欠字はデコード後の MP4 に焼き込まれている（後段のクリップや表示問題ではない）。 | FACT |
| O4 | 決定性 | 同一 `Serif` で 4 種のフォント族（`メイリオ`/`MS Gothic`/`Noto Sans CJK JP`/`Yu Gothic`）の MP4 が**バイト一致**（`qa-h-orig.mp4` と `qa-i-noto.mp4` は SHA-256 とも `36ba6f98…204`）。少なくともこの prefix では**ファミリ選択が描画結果を変えない**。 | FACT |

既存証跡との差分・訂正:
- 従来の「長い行の右端付近で□」という説明は不正確。□ は**文中の位置**（2 文字目・5 文字目）に固定であり、行長・左右端の位置とは無関係に見える（`qa-k-7`/`qa-k-8`/`qa-h-orig` で同じ）。
- 入力経路は Win32 `SendInput` + `KEYEVENTF_UNICODE`（`tests/fixtures/win32-enter-dialogue.c`）。**クリップボード経路は未検証**（§2 H8）。

環境の再確認（FACT、読み取りのみ）:
- 置換表 `HKCU\Software\Wine\Fonts\Replacements` は **17 件**（Ebrima, Gulim, Lucida Sans Unicode, Malgun Gothic, Meiryo, Meiryo UI, Microsoft JhengHei UI, Microsoft Sans Serif, Microsoft YaHei UI, MingLiU, MS Gothic, MS UI Gothic, Segoe UI, Segoe UI Symbol, SimSun, Yu Gothic, Yu Gothic UI）。→ 従来記録の「大量の CJK ファミリ」より小さい。
- `HKLM\Software\Microsoft\Windows NT\CurrentVersion\Fonts` は 808 件、うち Noto 由来は 13 件。**`Noto Sans CJK JP Regular (OpenType)` = `NotoSansCJKjp-Regular.otf`（CFF/CFF1、OTTO、16,420,880 B、unitsPerEm=1000、cmap は (3,10) format12 を含む）** と、**`Noto Sans CJK JP Medium (TrueType)` = `Z:\Users\user\Library\Fonts\NotoSansCJK.ttc` の 1 フェイス**が別登録。Regular 名の登録はこの 2 つだけで、TTC 側の Regular フェイス（face 1723 `NotoSansCJKjp-Regular`）は**登録されていない**。
  - INFERENCE: 「Noto Sans CJK JP」= Regular（OTF/CFF ファイル）＋ Medium（TTC フェイス）の 1 家族。要求ウェイト 400 で distance が同点のため、Wine は先勝ち（`GetFirstMatchingFont`）で番号順の先頭を選ぶ。どちらが先かは未確認。
- 実行時 DLL は**すべて Wine ビルトイン**（`runtime-store/current/lib/wine/x86_64-windows/` に `dwrite.dll`, `d2d1.dll`, `d3d11.dll`, `dxgi.dll` があり、prefix に native override は無い）。
- Wine の dwrite デバッグチャネルは **`dwrite`（と `dwrite_file`, `bidi`）のみ**（`strings` で確認）。`dwrite:font` 等のサブチャネルは無い。
- YMM4 側に描画方式の切替設定は無い。設定 JSON 90 件を走査して、GPU 系は `OpenFx.UseGpuRendering`（エフェクト用）、`VOICEVOX.UseGpu`、`MFVideoFileWriter.IsHardwareAcceleration`（MediaFoundation writer）だけ。**書き出しフォントはアイテムの `Font` 文字列で決定**（`アイテム設定` の `TextItem.Font = "Meiryo"`）。
- 利用可能なのは Wine 11.0 のみ（`runtime-store/versions/` に 1 つ）。4.57.0.1 の更新プロンプトは起動を止めない。

---

## 2. 仮説一覧（優先度順）

優先度は「(a) 観測 O1–O4 のどれを説明できるか」「(b) 実装評価装置なしで 10 分/試行で判定できるか」で決めた。**順位は断定ではなく、判定コストの安い順**。

| # | 仮説 | 既知事実との整合 | 優先 |
|---|---|---|---|
| H1 | **グリフ字形の取得失敗が黙って捨てられる**（DirectWrite `GetGlyphRunOutline` が該当グリフだけ落とす / FreeType が該当 GID の CFF charstring を展開できない） | O2（advance は正しい）、O4（フォント族を替えても同じ）と整合。Wine 顔のキャッシュが同じフォントを共有するので、族を替えても結果が変わらない。 | **1** |
| H2 | **字形は取れているが描画が欠ける**（D2D `DrawGlyphRun` の alpha-texture 経路で該当字形が空/失敗。または D2D 側のエラーでその run の描画が途中で止まる） | O2 と整合。□ の白枠はアプリ側（WPF）の描画なので、D2D には何も出ていないとする。 | **2** |
| H3 | **該当文字だけ正しい GID にならない**（dwrite の cmap 選択が (3,10) ではなく別サブテーブルや別フェイスを引く） | 同じ文字が他位置では正しく出る（`ja-j-k` 系列）ため、**良性コピーの不一致**が必要。その条件が静的には説明できない。H1/H2 と排他ではない。 | **3** |
| H4 | **WPF のテキスト整形（アイテム化・フォールバック）が誤る**（複合 `GlobalUserInterface.CompositeFont` や `FamilyMap` が Wine 上で期待通りに解決されない） | 「同じ文字でも位置により成否が変わる」は説明しやすい（WPF がハードブレークで run を分け、片方の run のフォールバックだけが失敗する）。ただし O4（族を替えても同一）と **間接的に矛盾**：WPF の fallback は族名に依存するため、族を替えても完全同一になるのは不自然。また Wine の Font Replacements は**族の別名を追加するだけ**で、各アイテムの `Font` 値（Meiryo / Noto Sans CJK JP …）は依然として別名になるため、WPF の挙動が完全一致するのは偶然でしかない。 | 4 |
| H5 | **HarfBuzz 整形のバグ**（Noto の `kern`/`vert`/`palt` で cluster が失われる） | 「同じ文字が位置によって欠ける」は整形の cluster 復元で起こり得る。Wine の dwrite は解析用の scriptshaping と描画用の文字マップを別に持つ（`font.c` の `fontface_get_shaping_cache`）。H3 と近縁。 | 5 |
| H6 | **Wine の置換表の副作用**（`Replacements` で Noto の別名族が増え、`Noto Sans CJK JP` 自身が別の名前の族としても存在して、選択が二重化・重複する） | O4（族を替えても同じ）と整合するが、描画欠けそのものの機構を説明しない。実装上の懸念として低下見込み。 | 6 |
| H7 | **YMM4 の埋め込み・書き出し処理（FFmpeg BGRA への枠線処理など）** | 文字単位の □ を説明できない。O2（advance・底敷き）はこの経路で問題なし。**実装は読まない**（逆コンパイル禁止）ので評価は観測側からだけ行う。 | 7（保留） |
| H8 | **入力経路（SendInput/IME）で該当文字の文字列が変質している** | 同じ文字なら同じ位置で□になることと整合。入力は `SendInput` + `KEYEVENTF_UNICODE`（`tests/fixtures/win32-enter-dialogue.c`）。Wine の `SendInput` は Unicode 入力を IME 経路（`ImeProcessKey` など）に流すことがあり、アプリが受け取る文字列が変質する余地は残る。 | 8（§4 E2 で短時間に潰せる） |
| H9 | **修正版の Wine 11.11 以降にある win32u の字形寸法バグ**（`66a1d049`, 2026-06-08, Wine-Bug 58314） | 該当修正は「top < bottom のときの高さ」であり、**該当グリフの字形が無くなる説明にはならない**。ただし念のため E5 で確認。 | 9 |

### H1 の根拠（FACT、Wine 11.0 ソース）
- `dlls/dwrite/font.c` `dwritefontface_GetGlyphRunOutline()`: `UNIX_CALL(get_glyph_outline, …)` が失敗すると `WARN("Failed to get glyph outline for glyph %u.\n")` を出して **`continue`（そのグリフだけ落とし、`S_OK` を返す）**。
- `dlls/dwrite/freetype.c` `get_glyph_outline()`: `FT_Load_Glyph(face, glyph, FT_LOAD_NO_BITMAP)` の成功と `FT_Outline_Decompose` の成功を前提に頂点を積む。CFF charstring の展開に失敗すれば**頂点ゼロ**。
- `dlls/d2d1/device.c` `d2d_device_context_draw_glyph_run()`: レンダリング既定は `IDWriteFontFace_GetRecommendedRenderingMode()` で決まる。失敗時は `OUTLINE`。`OUTLINE` 以外は `draw_glyph_run_bitmap()` に渡り、`IDWriteGlyphRunAnalysis_GetAlphaTextureBounds()` が空なら `/* Empty run, nothing to do. */` で**無音で捨てる**。
- 参考（別環境差）: Wine 11.11 の ANNOUNCE に `win32u: Fixed incorrect glyph outline size.` がある。

### 仮説間の依存関係
H1–H3・H5 は「同じコマンド列を **YMM4 なしで再現できる**」系列であり、E3 で一挙に分けられる。E1–E2 で WPF と Wine の責任分界（H4/H8）を先に測れる。したがって EXEC の順序は §4 の通り。

---

## 3. 決定的な切り分け実験

共通手順（E1–E5 共通）:
```
cd YMM4M
YMM4M_WINE=../YMM4M-mac27-work/runtime-store/current/bin/wine \
YMM4M_PREFIX=../YMM4M-mac27-work/round6-editor/prefix \
<コマンド>
```
- `WINEPREFIX` は必ず明示。`~/.wine` を作らない。
- 実験用 prefix は `round6-editor/prefix` の上に**作らない**。E3/E4 は**同一 prefix の中で `reg edit` で一時変更し、直後に戻す**（置換表の BACKUP を先に取る）。または既存 prefix を `round6-editor/prefix-e*` に**コピー**して使う（数十 MB 程度、ディスク可）。
- 出力（PNG/ログ）は `YMM4M-mac27-work/evidence/glyph-e*`（ワークスペース内）に置く。`shots/` には出さない。

### E1: プレビュー vs 書き出し（H4 / H2 の分界、最初の 3 実験の 1 つ）
- **目的**: 同じ文字列で、書き出し（D2D オフスクリーン → FFmpeg）だけでなく、画面（WPF/winemac → Metal）でも同じ □ が出るか。
- **手順**: 隔離 prefix で YMM4 を GUI 起動（更新プロンプトは `click-update.exe` で Cancel）。対話欄に `日本語テストあいうえお` を 1 文字ずつ入れる（`tests/fixtures/win32-enter-dialogue.c`）。プレビューを frame 150 相当にして、`screencapture -l <window id>` で窓キャプチャ（窓画像は 892×598 で Win32 クライアント 1:1、原点 (4,31)）。同一 prefix で `run-ymm4.sh --encode` した MP4 の frame 150 と比較する。
- **入力**: `日本語テストあいうえお`、`Font=メイリオ`、45px、Style=Border。既存 `qa-h-orig.ymmp` の値。
- **期待結果と判定**:
  - **両方に □** → WPF/DirectWrite 共通経路。**H4 が大幅に強化**され、E4/E3 を WPF 単体の再現に切り替える。
  - **プレビューだけ正常** → Wine の **D2D/D3D 経路（H2）**が本命。E3 のレンダリングモードで追う。
  - **両方正常** → □ は**書き出し専用の経路**（YMM4 のオフスクリーン出力経路に限る）。H7 を優先。
- **注意**: GUI 1 セッション 10 分。プレビューだけで「当該文字の □ が見える」ことを確認できたら**打ち切ってよい**。

### E2: 入力経路の切り分け（H8 を先に潰す）
- **目的**: □ が「文字列の内容」に依存するのか「入力経路」に依存するのか。
- **手順**: 既存 `qa-h-orig.ymmp` を**コピーしてキー順を入れ替えた `.ymmp` を作り**（これは YMM4 のファイルであり、手書き追加ではなく**既存アイテムの `Serif` 文字列の差し替え**なので、従来できている編集と同じクラス）、`--encode` で書き出す。**既存 `qa-l-rev.ymmp`（`おえういあトステ語本日`）の結果**との一致を見てもよい（逆順で同じ □ 位置 = 文字実体依存）。
- **入力**: `日本語テストあいうえお`、`おえういあトステ語本日`、`日本語あいうえお`。
- **期待結果と判定**: 文字実体依存（既に O1 の範囲で確認済み、追加確認はコスト小）→ **H8 除外**。入力経路依存（GUI 入力版と .ymmp 版で □ 位置が違う）→ **H8 残存**、IME 経路の調査に移る。
- **判定基準**: 同一 `Serif` で GUI 入力と .ymmp 書き出しが同じ □ 位置なら H8 を除外してよい。

### E3: YMM4 なしの再現（H1 / H2 の決定的分離）
- **目的**: 同じ前提（Wine 11.0 / 同一フォント / Direct2D オフスクリーン / `DrawGlyphRun` / bg なし）を持つ**最小の独自プログラム**で □ を再現する。
- **入力（`.ymmp` から起こす）**:
  - テキスト列 = `日本語テストあいうえお`
  - フォント = `Noto Sans CJK JP`（Wine 置換で Meiryo の別名として登録される。ただし `CreateTextFormat` には**解決後の族名**を渡す）
  - em = 45 px × (dpi 72/96) 等、YMM4 の見積り `45 px = 45 * designEm / 1000` を再現
  - ターゲット = `ID2D1DCRenderTarget` または `ID2D1BitmapRenderTarget`（1024×96, BGRA）
  - 測定 = `DWRITE_MEASURING_MODE_NATURAL`（GDI 測定 2 種も切替）
  - 描画 = `ID2D1RenderTarget::DrawGlyphRun`
- **出力（各 1 行のテキスト）**:
  - ① `IDWriteTextLayout::GetLineMetrics` / `HitTestTextPosition` で**各文字の advance と原点**
  - ② `IDWriteTextAnalyzer::GetGlyphs` の**文字 → GID と cluster**（`テ`=U+30C6, `ト`=U+30C8 の GID が他と同じか）
  - ③ `IDWriteFontFace::GetGlyphRunOutline` リターン値＋頂点/輪郭数（**GID ごと**）
  - ④ `IDWriteGlyphRunAnalysis::CreateAlphaTexture` の `GetAlphaTextureBounds` と bitmap の非ゼロ画素数（同じ GID ごと）
  - ⑤ D2D の `EndDraw()` HRESULT
  - ⑥ 出力 BMP の PNG 化（`ID2D1Bitmap::CopyFromRenderTarget` → WIC PNG）
- **判定**:
  - **③ で `テ`/`ト` の GID だけ頂点 0** → **H1 確定**（字形取得、Wine dwrite/FreeType）。→ E5。
  - **③ は全 GID が頂点を持ち、④ の当該 GID だけ bitmap 空** → **H2 確定**（alpha texture/レンダリングモード）。→ E6。
  - **② の GID が他と同じなのに ③④ が当該コピーだけ空** → **位置依存のキャッシュ破損**（H3/H5）。→ E7（キャッシュの影響を分離）。
  - **最小プログラムで再現しない（すべて正常）** → YMM4 側の呼び出し方（H7）または WPF（H4 が残る）。
- **最小化**: 1 文字ずつ（`日` / `テ` / `本` / `ト`）だけで同じ系列を流す。1 文字で □ になれば**グリフ単位・位置非依存**の欠損と確認できる。
- **ヒント**: 既存 `tests/fixtures/win32-dwrite-font-probe.cpp` は `IDWriteTextRenderer::DrawGlyphRun` の GID を印字するだけ。ここに outline/alpha texture の検査を足せば**WPF プロジェクトを新規に作らずに**済む（`tests/fixtures/` に新規 .cpp を追加）。既存の `d2d-japanese-text-reproducer.cpp` も**使い回せるかの確認**が先。

### E4: WPF のみの再現（H4 の決定的実験）
- **目的**: WPF の描画経路だけで □ が出るか。
- **手順**: 新規の `net10.0-windows` WPF プロジェクト（`tests/e2e-local/` 配下）を 1 つ作る。`TextBlock` / `FormattedText` / `RenderTargetBitmap` で `日本語テストあいうえお` を描画（族 = `Meiryo`, `FontSize=45`, `Foreground=White`, 背景透明, `FormattedText.SetFontWeight(Normal)`）。`dotnet publish` で exe を作り、**同一 prefix、同一 Wine** で `wine <exe> --render out.png`。
- **期待・判定**:
  - **□ が出る** → **H4 確定**（WPF/Wine の fallback 層）。→ E4b へ。
  - **出ない** → H4 は否定。E3 の結果を優先する（E3 で再現しなければ **H7 の疑い**）。
- **E4b（H4 が立った場合）**: WPF の複合フォント解決が効いているかを、`FontFamily` を `Arial, Meiryo`（ロケール付き）、`@"Global User"`、`Meiryo` の 3 通りで比べる。`Meiryo` だけ □ が出るなら **Wine Replacements 経由の別名族**が犯人。加えて `HKCU\Software\Microsoft\Avalon.Graphics\DisableHWAcceleration=1` を**実験 prefix だけ**で設定して比べる（Bugzilla 59925 のスレッドで指示されている WPF/Wine のソフトウェアレンダリング。既定値の確認は EXEC で）。

### E5: フォント提供者（FT レベル）の切替（H1 の決定的実験）
- **目的**: CFF OTF（`NotoSansCJKjp-Regular.otf`）が原因の**字形**なのか、Wine 側の読み取り実装なのか。
- **手順**: 同一家族の別提供形式を**実験用の prefix だけ**で試す。
  - **E5a**: `Noto Sans CJK JP` の TTC 側 Regular フェイス（`NotoSansCJK.ttc` face 1723）を、`reg add "HKLM\Software\Microsoft\Windows NT\CurrentVersion\Fonts" /v "Noto Sans CJK JP Regular (TrueType)"` で登録。OTF の Regular 登録は退避（キー削除）。
  - **E5b**: 字形比較だけなら **`fc-scan`/`hb-view`/`ftdump`** で `テ`(U+30C6) と `ト`(U+30C8) の charstring 展開ができるか確認する（ホストは `hb-view` が入るかは EXEC で確認。`fc-scan` はあり）。
- **判定**: E5a で □ が消える → **H1 の狭義**（CFF OTF の charstring）に限定され、**回避策が「TTF/TTC に差し替え」**になる。E5a でも □ が出る → **Wine の読み取り実装（H2/E6）**。E5b でホスト側の展開も失敗 → **フォントファイル側の問題**（再現性確認のみ）。

### E6: 描画モード（H2 の決定的実験）
- **目的**: OUTLINE 経路ではなく alpha-texture（bitmap）経路の欠損か。
- **手順**: E3 のプログラムで `IDWriteRenderingParams1` を `CreateCustomRenderingParams` で作成し、`SetRenderingMode` を `DWRITE_RENDERING_MODE_GDI_NATURAL` / `NATURAL_SYMMETRIC` / `OUTLINE` に切り替えて比べる。加えて `SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE/ALIASED)`。
- **判定**: **OUTLINE だけ □ が消える** → H2 確定（CFF→FreeType の頂点は取れている、D2D/alpha texture が失敗）。**どのモードでも □** → H1 寄り。**ALIASED だけ消える** → ビット真取りの合流の問題。

### E7: キャッシュ分離（H3/H5 の決定的実験）
- **目的**: 同じ GID が「1 個目」で再現し「2 個目」で□なら、**グリフキャッシュの衝突**か。
- **手順**:
  - E3 を「テ単体」「テテ（2 連）」「テスト」「日本語テストあ」の 4 水準で回す。
  - 同種の文字列で、**空の理屈（位置依存・文字ローカル）を切る**ために、`日本語語あいうえお`（語のみ 2 個）と `日本人テトあいうえお` を作る。
  - Wine の `dwrite` 顔のビットマップキャッシュは `max_size = 0x8000` バイト（`font.c`）。□ の位置が**キャッシュの eviction の後にだけ**出るかを、E3 で `fontface` 数を 2（別々の `CreateTextFormat` / 別 `FontFamily`）にして比べる。
- **判定**: 「2 個目だけ□」が**同じフォントフェイスインスタンスだけで再現し、別フェイスに分けると消える** → **キャッシュ衝突確定**（Wine 側、パッチは `cache_key`/`entry->has_bitmap` の読み書きを見る）。
- **注意**: これは「アプリ（WPF）側のアイテムキャッシュ（DWrite）か、Wine 側か」を分けるのに効く。

### 参考になる外部事実（E3/E4 の設計に直接効く）
- **Bugzilla 59925**（2026-06-27, UNCONFIRMED, wine-devel/staging 11.10, macOS）: **WPF が行を分けて** ハイフンを run から孤立させ、その run が `GetGlyphs` に至らない → `.notdef` □。**公開 DirectWrite API（`IDWriteTextLayout`, `MapCharacters`, `GetGlyphIndices`）は正しい**。報告者の切り分けでは `RenderTargetBitmap`（オフスクリーン）でも再現、`+dwrite,+font` で `GetGlyphs` に当該文字が**一度も届かない**。→ **H4 の「WPF の run 分割＋fallback が Wine で破綻」は現実に観測されている機構**（日本語記事ではないが、証拠として強い）。
- **Bugzilla 59365**（2026-02, wine 11.0）: `d2d1` の `OUTLINE` モードが Wine の FreeType で**空のグリフ**を出し、「ALIASED と OUTLINE で結果が悪化」。→ **E6 の表で期待する方向**。
- Wine 11.0 の dwrite には**run ごとの致命傷を無音で捨てる経路**が複数ある（`GetGlyphRunOutline` の `continue`、`GetAlphaTextureBounds` が空なら `nothing to do`）。→ E3 の ③④ は**失敗を握りつぶす API ではなく、粗い段階の API**（`GetGlyphIndices`/`GetDesignGlyphMetrics`）と**出力ピクセル**で判定する。
- Noto CJK は Source Han で `tx -cff +S` による**サブルーチン化**を施して出荷している（Adobe `COMMANDS.txt`）。AFDKO `tx -maxs` の既定は旧来 16K → 32K。→ **CFF サブルーチン（Local/Global Subrs）の展開はレンダラ依存**である事実は確認できる（§6）。

---

## 4. 実行順序・停止条件

### 順序（EXEC はこの順に進める）
1. **E2**（入力経路の切り分け。既存 .ymmp で 1 試行）
2. **E3-instrumentation**（既存 `win32-dwrite-font-probe.cpp` に ①②③④ を足す。ビルドは minGW 既存手順で 1 試行）
3. **E3-run**（`日本語テストあいうえお` と `テ` 単体。Wine 11.0 ビルトインの `dwrite`/`d2d1` のまま実行。まずは何も差し替えない）
4. **E1**（GUI が再利用できる時だけ。プレビュー確認 1 試行）
5. **E4**（WPF 最小プロジェクト。E3 で再現しなかった時、または E1 でプレビュー側も □ の時）
6. **E5 / E6 / E7**（E3 の分岐に従う）

### 停止条件
| 条件 | 扱い |
|---|---|
| 1 試行 10 分を超える（ビルドを含む） | 打ち切り。失敗として記録。**同じコマンドの連打は禁止**。 |
| GUI セッション | 10 分で 1 セッション打ち切り。PID 36169/36176 は触らない。 |
| 3 試行続けて同じ原因不明の失敗 | EXEC 停止し、`evidence/` に停止記録を残して Main へ |
| E3 で当該 GID が `GetGlyphIndices` で別 GID を返す | H3 確定として E5/E7 を**スキップ**し、cmap 選択の追跡に移る |
| E1 で両方とも □ | H2/H4 の判別を打ち切り、E4 に直行 |
| 外部リソース（GUI枠・WPF SDK・minGW）が無い | その実験をスキップし、`未検証` として記録。代替実験（E3 のバイナリ化だけ）に縮退 |

### 安全・分離（既存契約の遵守）
- **隔離 prefix 必須**: `WINEPREFIX` を明示。`~/.wine`・`~/Library/Application Support/YMM4M`・`~/.ymm4m-dev` へ書かない。
- **レジストリ変更は実験 prefix だけ**。変更前に `reg export` でバックアップし、**実験後すぐに戻す**。
- `DisableHWAcceleration`・フォント登録の変更は**実験 prefix だけ**。既存 `round6-editor/prefix` をそのまま使う場合は、`prefix-e1` 等の**コピー**を作ってそこで行う（元の証拠データを失わない）。
- ワークスペース外に書かない。`YMM4M ライセンス監査・実装判断指示.md` は開かない。
- YMM4 バイナリの文字列解析・逆コンパイルはしない。**行うのは出力ピクセルと Wine のデバッグログ、Wine ソースの読み取りだけ**。
- `WINEDEBUG=+dwrite` は、1 試行あたり**最大 30 秒**、`2>&1 | grep` で文字列を絞る。

---

## 5. 回避策候補（実装難度・リスク・上流可）

| # | 候補 | どの仮説に効く | 実装難度 | リスク | 上流可 | 位置づけ |
|---|---|---|---|---|---|---|
| W1 | **書き出し用フォントを TTC の Noto（CFF でない）に固定**（`ItemSettings.TextItem.Font` とテンプレートを YMM4M 側で設定） | H1 の狭義 | 小（設定 JSON / テンプレート） | ユーザーのフォント選択を決めつけないこと。**Windows の Meiryo 等は Microsoft 所有（再配布不可）**。Noto は OFL で同梱可。 | 不要（アプリ側） | 「CFF OTF を使わなければ □ が消える」かだけを測る（E5a の結果次第） |
| W2 | **Wine の `dwrite` / `d2d1` の DLL 再指定**（`winecfg` の DLL override で `dwrite` を native、または `d2d1` だけ別実装に） | H1/H2 | 中（native DLL が無い） | 組み込み方針（AGENTS.md 1/12）と衝突する可能性。Windows の dwrite.dll は再配布不可。 | 不可 | **原則不可**。実験としてのみ（この prefix の中でどちらが原因かを測るため）。回避策として採用はしない |
| W3 | **Wine パッチ**: `GetGlyphRunOutline` のグリフ単位の失敗を **`GetGlyphRunOutline` の呼び出し元（D2D）** に伝えて、別経路（`IDWriteGlyphRunAnalysis`）にフォールバック | H1 と H2 の合流 | 中（`font.c` と `device.c` の < 40 行） | 失敗を隠すのではなく**経路を選び直す**だけなら安全。ただし**根本原因が FreeType/CFF なら**効果は「□ が消える」ではなく「別の誤り方」になる。 | **可**（Wine のコード形状に沿うが、まずバグ報告が先） | E3/E6 の結果が「OUTLINE の失敗」と「bitmap の失敗」のどちらかによって**書き分ける** |
| W4 | **Wine パッチ**: `cache_key` と `entry->has_bitmap` のキャッシュ不整合を直す | H3/E7 | 小（`font.c` の `dwrite_fontface_get_glyph_bitmap` の周辺） | キャッシュの前後で結果が変わることが前提。 | 可 | **E7 で確定した場合のみ** |
| W5 | **YMM4M 独自コード**: 書き出しの前段で `Serif` を文字分割（`IsDevidedPerCharacter=true`）して別 run にする | H4（WPF の run 分割） | 小（`.ymmp` のフィールドを YMM4M が設定するだけ） | **既に `qa-n-div` で「変わらない」**。根拠不足。この候補は「変わらない」という証拠に反するので保持しない。 | 不要 | 既存結果により**却下**（代替案として再確認は不要） |
| W6 | **YMM4M 独自コード**: 書き出しの後段（FFmpeg 前）で □ を検出し、YMM4M の PP で該当文字を別フォントで合成 | すべて | 大（FFmpeg のフィルタ or フレーム後処理） | 「ユーザーのフォント選択を無視する」。検出ロジックが脆い。 | 不要 | **最後の手段**。W3 と併存させる可能性の判断に使う |
| W7 | **YMM4M 独自コード**: Wine の `Fonts\Replacements` から自前の YMM4 用 alias を削り、`Noto Sans CJK JP` を**明示的に 1 つだけ**登録する | H6 | 小（`configure-japanese-fonts.sh` の変更） | 他の CJK アプリのフォント解決に影響する（この prefix の中だけなら安全）。 | 不要（アプリのセットアップ） | **E5 と相性が良い**ので、E5 の後に自然に試せる（副作用は小さい） |
| W8 | **Wine パッチ**: `win32u` の字形寸法（`66a1d049` を 11.0 に backport） | H9 | 小（8 行） | 本症状の説明にならないので**効果は低い**。 | 可（上流修正の backport） | **E5 の結果次第で切る**（11.0 が該当修正を含むかは要確認。`git log` 上の日付 2026-06-08 は 11.11 の ANNOUNCE に一致。11.0 のブランチが切られた日付との前後は EXEC で `git describe` で確認） |

**W6 の前提**: YMM4 の書き出しは**ユーザーの `Serif` 文字列をそのまま FFmpeg に流す**ので、YMM4 の外側でフレームを加工できるのは FFmpeg のフィルタ（`run-ymm4.sh` を経由する場合）だけ。`--encode` 内部の FFmpeg に自作フィルタを差し込むのは**FFmpeg の差し替え**であり、YMM4M の範囲では**不可**（AGENTS.md 9）。したがって W6 は「別の FFmpeg で後処理」に限られ、実装難度は「大」で、upstreamable でもない。

---

## 6. AC-A / AC-B の合格判定基準

### AC-A（原因の特定）
**合格** = 次のすべて:
1. **最小再現**: YMM4 を含まない 1 個のプログラム（または Wine の `dwrite`/`d2d1` の 1 API 呼び出し）で、**同じ文字（`テ`/`ト`）を同じ結果（□）**に再現できる。再現手順・入力・出力・SHA-256 を `evidence/` に残す。
2. **否定側**: 「再現しない」対照（他 GID／他モード／他提供形式）が**同じプログラムの引数違い**で出ており、差分が原因に直結している。
3. **層の特定**: YMM4 / Wine-DirectWrite / Wine-D2D / フォント提供者 / レイアウト（WPF）の**どれが原因か**を 1 つ以上に特定し、**それを支持する観測**（E3 の項目のうち最低 2 つ）が一致している。
4. **否定した仮説**: 除外した仮説（少なくとも H4/H7/H8）について「除外した根拠」が上記の観測にある。
5. **再現性**: 同一手順 2 回で同じ結果。

**不合格になり得る状態**: 「ファミリを替えても変わらない」だけで終わる（原因の層が特定できていない）。Bugzilla の既知バグを**そのまま引用して特定済みと言う**（本 prefix での実測が無い）。`dwrite` のログの 1 行だけで断定する。

### AC-B（回避策または修正の実装・検証）
**合格** = 次のすべて:
1. **効果**: 最小再現（AC-A で作ったもの）で**□ が消える**、または YMM4 の MP4 で `日本語テストあいうえお` の全部の文字が **OCR もしくは目視で正しく出る**。
2. **回帰**: 既存の合格済みケース（`qa-write4.mp4` 5 秒 300 フレーム、`qa-serif.mp4` の字幕）と**同じか、改善している**こと。新しい □ を出さないこと（同じ `Serif` で □ が 0 個）。
3. **範囲**: 変更が **`YMM4M/` 内（独自コード）か `YMM4M/` のパッチ（Wine, 小・上流可）か、隔離 prefix の設定だけ**のどれかに収まること。YMM4 本体の変更が無いこと。
4. **記録**: 変更ファイル、Wine パッチなら `patches/` と `README` の 1 行、戻す条件、適用時の `dwrite.dll` の SHA-256 を `evidence/` に残す。
5. **上流に向く形**: Wine パッチがある場合、**そのまま上流に報告できる**（対象コミット・再現子・症状・修正の意図）。

**合格の最低線**: AC-A が「原因の層」まで，AC-B が「効果 + 回帰」まで。ウィンドウの見た目や「たまたま通った」は合格にしない。

---

## 7. Web 調査項目（参照 URL と取得日: すべて 2026-12-02 JST）

| 項目 | URL | 取得結果 |
|---|---|---|
| Wine 11.0 `dwrite/font.c`（`GetGlyphRunOutline` の silent `continue`、キャッシュ） | https://gitlab.winehq.org/api/v4/projects/wine%2Fwine/repository/files/dlls%2Fdwrite%2Ffont.c/raw?ref=wine-11.0 | FACT: 11.0 で `WARN("Failed to get glyph outline")` → `continue`；`cache.max_size = 0x8000`；`GLYPH_MAX 65536`。 |
| Wine 11.0 `dwrite/freetype.c` | 同 API `.../dlls%2Fdwrite%2Ffreetype.c/raw?ref=wine-11.0` | FACT: `FT_Load_Glyph(..., FT_LOAD_NO_BITMAP)` + `FT_Outline_Decompose`。失敗を返せば頂点 0。 |
| Wine 11.0 `d2d1/device.c`（`draw_glyph_run`） | 同 API `.../dlls%2Fd2d1%2Fdevice.c/raw?ref=wine-11.0` | FACT: `GetRecommendedRenderingMode` 失敗→`OUTLINE`；bitmap 経路で `GetAlphaTextureBounds` が空なら `/* Empty run, nothing to do. */`（無音）。 |
| Wine 11.0 `dwrite/gdiinterop.c`（`rendertarget_DrawGlyphRun`） | 同 API `.../dlls%2Fdwrite%2Fgdiinterop.c/raw?ref=wine-11.0` | FACT: `IntersectRect(&target_rect, &target_rect, &bounds)` でターゲット境界外を切る（**左端マージン<0 で内側が切れる**機構）。 |
| Wine 11.0 `dwrite/font.c`（Replacements） | 同上 | FACT: 置換は**族の別名を追加するだけ**（`add a new family with target name, reuse font data from replacement`）。`collection_find_family` は GDI 名と typographic 名の両方を見る。 |
| Wine 11.0 `dwrite_private.h` | 同 API | FACT: dwrite のデバッグチャネルは `dwrite` / `dwrite_file`（`bidi` 別）。 |
| Wine 11.11 ANNOUNCE（`win32u: Fixed incorrect glyph outline size.`） | https://gitlab.winehq.org/api/v4/projects/wine%2Fwine/repository/files/ANNOUNCE.md/raw?ref=wine-11.11 | FACT（上記 1 行）。 |
| Wine commit `66a1d049`（2026-06-08, Bug 58314） | https://gitlab.winehq.org/api/v4/projects/wine%2Fwine/repository/commits/66a1d049 | FACT: `freetype_get_glyph_outline` の height clipping の `top < bottom` 修正（8 行）**のみ**であり、字形の消失は説明しない。 |
| Wine commit `81537369`（2026-03-23, fallback_map_characters second chance） | gitlab API `commits/81537369` は未取得。`dwrite/analyzer.c` の履歴で「Fix second chance fonts handling in fallback_map_characters()」 | FACT（タイトルのみ）。未確認: 11.0 が含むか。 |
| **Bugzilla 59925**（WPF .NET 8: U+002D が .notdef, wine-devel/staging 11.10, macOS） | https://bugs.winehq.org/show_bug.cgi?id=59925 （REST `.../rest/bug/59925/comment`） | FACT: 「WPF itemizes the line and splits it at every hyphen, orphans the hyphen into its own run, and its font-fallback for that run fails to produce a glyph — the box is laid down without the hyphen ever being shaped.」「The public DirectWrite APIs are NOT broken … MapCharacters, GetGlyphIndices … resolve U+002D correctly」「offscreen RenderTargetBitmap … the hyphen-dropping lives in the platform-independent WPF text/font-fallback layer」（UNCONFIRMED）。 |
| Bugzilla 59365（d2d1 OUTLINE, 2026-02, wine 11.0） | https://bugs.winehq.org/show_bug.cgi?id=59365 | FACT（報告者の要約。原文取得は未確認）: 「ALIASED and OUTLINE modes produce poor results … OUTLINE generates empty glyphs」。**本 PLAN の subagent 報告の要約であり、原文の引用は EXEC で確認する**。 |
| Bugzilla クエリ（dwrite notdef） | https://bugs.winehq.org/rest/bug?quicksearch=dwrite%20notdef | FACT: 2 件のみ（59925, 60172）。CJK/長文/位置依存の既知報告は**無い**。 |
| YMM4 公式リリースノート 4.55–4.58 | https://manjubox.net/ymm4/release/4.58.0.0/ / 4.57.0.1 / 4.57.0.0 / 4.56.1.0 / 4.56.0.0 / 4.55.1.0 / 4.55.1.1 | FACT（subagent の取得結果。代表 1 つを主引用）: 4.56.1.0 に「SVG カラーフォント／ビットマップフォントの描画修正」「絵文字を含むテキスト…余分な余白」がある。**長い行の一部が □ になる修正の記述は無い**。 |
| YMM4 公式 FAQ「字幕やテキストが文字化けする」 | https://manjubox.net/ymm4/faq/aviutl/字幕やテキストが文字化けする/（URL エンコード版を subagent が取得） | FACT: 「文字が「□」や「・・」…」「一部の文字が空白に…」の原因は「日本語非対応のフォント」「文字に対応していないフォント」。**長さ・文中位置による要因への言及は無い**。 |
| YMM4 プラグイン例（描画 API） | https://raw.githubusercontent.com/manju-summoner/YukkuriMovieMaker4PluginSamples/…/SampleVideoSource.cs | FACT: `public ID2D1Image Output` / `using Vortice.Direct2D1`（**公式サンプルは Direct2D**）。 |
| YMM4 GitHub Issues | https://api.github.com/repos/manju-summoner/YukkuriMovieMaker4/issues?state=all | FACT: `[]`（0 件）。**公開トラッカーでは追えない**。 |
| Noto CJK / Source Han の CFF サブルーチン化 | https://github.com/adobe-fonts/source-han-sans/blob/master/COMMANDS.txt ; https://github.com/adobe-type-tools/afdko/blob/develop/NEWS.md | FACT: COMMANDS に `tx -cff +S cidfont.ps.JP CFF.JP`（サブルーチン化）；AFDKO NEWS に `tx -maxs` 既定 32K（旧来 16K の記述あり）。**「Wine/FreeType が 16K 超で壊れる」という記述は見つかっていない**。 |
| MS Docs: WPF のフォント解決 | https://learn.microsoft.com/en-us/dotnet/desktop/wpf/advanced/typography-in-wpf ; https://learn.microsoft.com/en-us/dotnet/api/system.windows.media.fontfamily?view=windowsdesktop-11.0 | FACT: 「Font linking and font fallback in a portable XML file, using composite font technology」「The WPF font fallback mechanism replaces previous Win32 font substitution technologies」 |
| MS Docs: MapCharacters | https://learn.microsoft.com/en-us/windows/win32/api/dwrite_2/nf-dwrite_2-idwritefontfallback-mapcharacters | FACT: 「If it returns NULL … mappedLength is the number of characters to skip (rendered with a missing glyph)」 |

**未取得（EXEC で確認すること）**:
- `bugs.winehq.org` 59365 の **原文**（上表は subagent の要約）。
- `www.winehq.org` の release notes ページ（**403 Cloudflare で取得不可**。GitLab の `ANNOUNCE.md` で代替済み）。
- Wine MR（Bug 59925 関連の上流修正）があるか。
- 11.0 ブランチの `win32u/freetype.c` に `66a1d049` が含まれるか（`git describe --contains`）。

---

## 8. 変更予定ファイルの境界

| 層 | パス | EXEC で触ってよい範囲 | 禁止 |
|---|---|---|---|
| **YMM4M リポジトリ内** | `YMM4M/tests/fixtures/win32-dwrite-font-probe.cpp`（既存の拡張）または `YMM4M/tests/fixtures/win32-d2d-glyph-probe.cpp`（新規 1 本）, `YMM4M/tests/fixtures/dwrite-font-fallback-reproducer.cpp` | **検証用の独自コードのみ**。`Makefile` 相当（ツールのビルド手順）は最小限 | 既存の証跡 (`evidence/`) の上書き、`compatibility/features.yaml` / `STATUS.md` の更新 (これは PLAN の外、AC は EXEC 後の文書同期 AC-F) |
| **YMM4M リポジトリ内（WPF）** | `YMM4M/tests/e2e-local/wpf-glyph-<name>/`（新規 1 プロジェクト、`net10.0-windows`, `EnableWindowsTargeting`） | 新規だけ | 既存の YMM4M ホスト（Swift）側コードへの混入 |
| **YMM4M リポジトリ内（回避策）** | `YMM4M/tools/configure-japanese-fonts.sh`（W7 の候補）、`YMM4M/patches/0005-*.patch`（W3/W4 の候補） | EXEC で**合格した**回避策の実装だけ | PLAN 段階でのパッチ追加 |
| **隔離 prefix のみ** | `YMM4M-mac27-work/round6-editor/prefix-e*/`（コピー） | レジストリ（`Fonts\Replacements`, `Fonts`, `Avalon.Graphics`）、フォントファイル、`FontSettings.json` / `ItemSettings.json` / `FFmpegVideoFileWriterSettings.json` | `round6-editor/prefix` 本体を破壊しない。`~/.wine` を新規作成しない |
| **隔離 prefix 内の YMM4 実行環境** | `round6-editor/editor/user/setting/4.57.0.1/*.json` | **書き出し用の設定だけ**（既存の `.bak` 必須）。`FontSettings` の `SystemFonts` は触らない | `.ymmp` の `Timers`/`Layer` など未検証フィールド |
| **Wine ソース** | **なし**（PLAN 時点では一切触らない）。EXEC で W3/W4/W8 を実装する場合のみ、`patches/` の新規パッチとして 1 本ずつ | 最小・上流可・戻す条件を README に明記 | 既存 `0001–0004` の書き換え、`runtime-store/` の再ビルド（**標準ツールチェーンで再現できない場合は作らない**） |
| **書けない場所** | `~/Library/Application Support/YMM4M`, `~/.ymm4m-dev`, 個人ホーム、システム設定、ワークスペース外 | — | すべて |
| **開かない** | `YMM4M ライセンス監査・実装判断指示.md` | — | すべて |

**PLAN の成果物**: この 1 本だけ（`YMM4M/evidence/glyph-box-plan-2026-12-02.md`）。コミットしない。

---

## 9. EXEC に渡す最初の 3 実験（要約）

1. **E2（入力経路の切り分け, ~3 分）**: `qa-h-orig.ymmp` をコピーし `Serif` だけ差し替えた 3 本（`日本語テストあいうえお`, `おえういあトステ語本日`, `日本語あいうえお`）を `--encode`。□ 位置が**文字実体**に従うなら H8 除外。
2. **E3-instrument（YMM4 を使わない最小再現の作成, ~10 分）**: `win32-dwrite-font-probe.cpp` を拡張し、`テ`（U+30C6）・`ト`（U+30C8）を含む長文で ①②③④ を 1 行ずつ出力する。**GID が正しいのに outline / alpha texture が空**なら H1/H2、**GID が別**なら H3 に確定。
3. **E1（プレビュー vs 書き出し, ~10 分/GUI セッション）**: 同じ文字列を GUI でプレビューし、窓キャプチャと MP4 の frame 150 を比べる。**両方 □ なら WPF/DWrite 共通、書き出しだけなら D2D/YMM4 出力経路**。

---

## 10. 残リスクと未検証範囲

- 本 PLAN は**実作業ゼロ**（読み取り+Web のみ）。E3/E4 の実装が WPF のビルド環境（`dotnet` 10 の SDK、`EnableWindowsTargeting`）や Wine 用の mingw で**1 試行に収まる保証はない**。
- 「□」の字形（白枠X）の**出所**は未確定。WPF の `FormattedText` の .notdef か、YMM4 の文字描画（`Vortice.D2D` の `DrawText`）の .notdef か。E1 の比較で判る。
- **後半の □（`ト`）が罫線ではなく字形**であることは MP4 デコードと目視で確認したが、`qa-k-7.png` という PNG の**素性**（どの MP4 からどう作られたか）は記録からは追えない。`qa-k-*` の PNG は**再現素材として使わず**、MP4 から再デコードして使う。
- 既存の `qa-*.mp4` は**すべて同一 prefix・同一 Wine** の結果であり、`qa-i-*` の「フォント族を替えても同じ」は**置換表の族別名**を切り替えただけの可能性がある（`Font=Yu Gothic` も結局 `Noto Sans CJK JP` の別名族になる）。**E5 の提供形式（OTF vs TTC）比較が、真の「フォントを替える」対照**になる。
- 本番の `Noto Sans CJK JP` は**2 提供形式**（CFF OTF と TTC フェイス）が 1 家族に入っている。どちらが選ばれるかは Wine の `GetFirstMatchingFont` の**重み同点での先勝ち**に依存しており、**関係が変わり得る**（prefix 再作成や Fonts 登録の順序で変わる）。これは回避策 W7 の根拠。
- WPF の `DisableHWAcceleration` の既定値・Wine 上での意味は未確認（E4b で確認する）。
- Wine パッチ（W3/W4/W8）はすべて**作成を開始していない**。Wine のソースを再ビルドする手段が実行環境にあるかの確認が前提。
- 既存の Bugzilla 59925 は**U+002D 固有**であり、本件の CJK 位置依存と**同一事象である証拠は無い**。機構（WPF の run 分割＋側面フォールバック）の**参考**としてのみ使う。
