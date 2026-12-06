# d2d1 command list の in-data ポインタ fixup による欠字修正 — 2026-12-06 JST

対象: Mac Studio M3 Ultra / macOS 27.2.1 / Wine 11.0 (db11d0fe) + DXMT patchset5 / 公式 YMM4 4.57.0.1 Standard（exe SHA-256 `9459c62b…`）。検証は破棄可能ランタイムコピー（`YMM4M-mac27-work/ym27-fix4/d2d1-trace-run/`）のみ。製品ランタイム・DMG・YMM4 バイナリは未変更。

## 原因の実測

`日本語テストあいうえお` の字幕（`qa-h-orig.ymmp`）の headless `--encode` で、d2d1 command list の記録側と再生側を診断ログ入り `d2d1.dll`（`WINEDEBUG=+d2d1`）で比較した:

| 経路 | 観測（glyph run ごと） |
|---|---|
| 記録（`d2d_command_list_draw_glyph_run`） | `gc=3 gid=20209,20745,37829`（日本語）/ `gc=3 gid=1589,1576,1591`（テスト）/ `gc=5 gid=1459,1461,1463,1465`（あいうえお）— **全 GID 正しい** |
| 再生（direct command-list replay） | **最初の run のみ正しく、2 番目以降は `gid=0,0,0,0`**（288 フレームすべてで同じパターン） |

gid 0 = .notdef → 出力の テ/ト が白塗り box になる。輪郭（赤）が残るのは輪郭が glyph indices に依存しない別経路のため。

機構: command list は可変長データ（glyph 配列、run description 文字列、draw_bitmap/draw_image/fill_opacity_mask の矩形）を、**確保時の絶対アドレス**として `d2d_command_list_write_field` が保存する。`d2d_array_reserve()` が buffer を移動すると保存済みの in-data ポインタが無効になり、再生側が壊れたデータを読む。Wine 本体の欠陥で、WPF や YMM4 側の帰属ではない（以前の WPF 帰属は本実測で完全撤回）。

## 修正と検証

修正: `d2d_command_list_require_space` で buffer が移動したとき、記録済みコマンドを走査して `D2D_COMMAND_DRAW_GLYPH_RUN` / `D2D_COMMAND_DRAW_BITMAP` / `D2D_COMMAND_DRAW_IMAGE` / `D2D_COMMAND_FILL_OPACITY_MASK` の in-data ポインタを移動差分で補正する（`patches/0005-wine-d2d1-command-list-fixup.patch`）。

| 出力 | SHA-256 | 結果 |
|---|---|---|
| 修正前 `qa-h-orig.mp4`（12-02 出力） | `36ba6f98…` | テ/ト が box、以降の仮名は白塗り欠落 |
| 診断ログ入り修正版 | `0aaae189…` | **全文字が正しい字形で描画**（テ/ト/あいうえお すべて白塗り＋輪郭） |
| trace なし fixup のみ版 | `0aaae189…` | 修正版と **バイト一致**（診断ログは描画に影響しない） |

両出力とも h264 1920×1080 300 frames + AAC、デコード検証通過。再生側の glyph run は 288/288 フレームで正しい GID を観測。

## 回帰確認（同一 fixup で追加実施）

| プロジェクト | 内容 | 結果 |
|---|---|---|
| `qa-j-5char.ymmp` | VoiceItem『日本語テス』（欠字が発生しない短い 2 run 構成） | **出力がリファレンスとバイト一致**（`79ca4f31…`）— defect が発火しない場合、fixup は出力を一切変えない |
| `qa-bold.ymmp` | VoiceItem『日本語テストあいうえお』（qa-h-orig と同一台詞） | リファレンス（12-02、defect あり）と異なるが、**fixup 版 qa-h-orig-trace とバイト一致**（`0aaae189…`）— 同一台詞での修正描画が決定論的 |
| `qa-image.ymmp` / `qa-shape.ymmp` | 手書き JSON の ImageItem / ShapeItem | プロジェクトロード時の多態デシリアライズ失敗（既知の別制約、d2d1 より前の段階） |

`qa-bold-regression.mp4` と `qa-h-orig-trace.mp4` がバイト一致するのは、同一台詞・同一設定のエンコードが決定論的であることをも示す。

## 状態と残作業

- 本パッチは **破棄可能コピーでの検証完了**。製品ランタイム（hash 検証あり）への統合は runtime 再ビルド・hash 更新・DMG 再作成が要るため未実施。
- パッチは `patches/0005-wine-d2d1-command-list-fixup.patch` として追加済み。プロジェクト方針（小さく upstream 可能な Wine 変更）に合致する。
- 検証は 1 プロジェクト（1 行字幕・エッジ付き白塗り）のみ。複数アイテム・画像混在・プレビュー再生での回帰は未検証。
- 生ログ: `YMM4M-mac27-work/ym27-fix4/d2d1-trace-run/encode-trace*.log`、比較フレーム `old-frame90.png` / `new-frame90.png`。