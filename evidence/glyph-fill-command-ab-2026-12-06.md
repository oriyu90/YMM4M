# 日本語字幕の白塗りと Direct2D command list の対照 — 2026-12-06 JST

対象: Apple M3 Ultra / macOS 27.2.1 / YMM4 4.57.0.1 Standard / Wine 11.0 DXMT patchset5。以前の[切り分け](w1-stop-conditions-2026-12-03.md)にあった「テ/トが同様に欠損」「原因はWPF managed text stack」という断定は、この記録で訂正する。

## YMM4 の描画結果

過去出力と同一 SHA-256 の回帰書き出しのフレーム150（`YMM4M-mac27-work/w1-trace/frame150-regression.png`）を再確認した。字幕 `日本語テストあいうえお` の白い×付き枠は「テ」と「あ」の位置にある。一方、その後の「ス」「ト」「い」「う」「え」「お」の赤い輪郭は残る。従って、輪郭と白塗りは同じ失敗をしていない。白塗りのレイヤーでカナ・ひらがな run の先頭に枠があり、後続文字の白塗りが欠ける。

同じ設定の実アプリ trace（`YMM4M-mac27-work/w1-trace/trace.log` 290484–290580行）には `IDWriteTextLayout::Draw` から 3/3/5 glyph のアウトライン呼び出し、その後の `TranslateColorGlyphRun` と `CreateGlyphRunAnalysis` の alpha texture（幅 127/37/37）の記録がある。呼び出しのポインタは出るが、中身の GID・advance は出ない。アプリのUIがWPFでも、これだけでは障害がWPFにあると判定できない。

## 公開APIによる候補の検証

[Wineの対象コミットの実装](https://github.com/wine-mirror/wine/blob/db11d0fe6a169c457e23d007e20404643d067aa8/dlls/d2d1/command_list.c#L520)で、可変 command data を reserve し、glyph arrayのフィールドに command data 内のアドレスを[代入](https://github.com/wine-mirror/wine/blob/db11d0fe6a169c457e23d007e20404643d067aa8/dlls/d2d1/command_list.c#L905)するため、移動時に配列参照がずれる可能性を仮説にした。以下はいずれも現runtimeの独立Wine prefix、公開Windows APIのみ。

| 確認 | 結果 |
|---|---|
| `DrawTextLayout` 即時描画・command replay・記録後に4096回の identity transform を加えた replay | すべて exit 0、BMP SHA-256 同一 `4e14aba45a8cf9b38ee8be13e2f8bbd70bb3d28f6afc2df8cfcaf036d77c700c`、各5743非黒pixel |
| Worker作成の `ID2D1CommandSink` で `ID2D1CommandList::Stream` を2回 | 3/3/5 glyph、2回の GID/advance/offset 内容が一致。記録時との比較ではない |
| 同sinkに4096回の変化する transform を追加（X移動は0/1を交互）し、実際にstreamした transform 数および既知GIDと照合 | 4097 transform、3/3/5 glyph、期待GIDと一致。2回のstreamの配列内容は一致。exit 0 |

成長条件の期待GID: 漢字 `20209 20745 37829`、カナ `1589 1576 1591`、ひらがな `1459 1461 1463 1465 1467`。試験ソースおよびログはワークスペース内 `YMM4M-mac27-work/ym27-fix4/{d2d-command-growth.cpp,glyph-worker/d2d-command-sink-probe.cpp,sink-growth.cpp,sink-growth.log}`。

これらの公開API試験では**コマンド増加だけによる欠字を再現しなかった**。再確保時の実アドレス移動やYMM4固有の記録前・再生後の配列は未測定なので、パッチの根拠にはしない。次は Wine の開発ビルドで実アプリが渡した `DrawGlyphRun` のGID・advanceと、記録後に再生される同一コマンドの対応を比較する。既存製品ランタイムとYMM4本体には変更を加えていない。
