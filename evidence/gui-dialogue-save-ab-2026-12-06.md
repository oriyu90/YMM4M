# 台詞欄の入力とプロジェクト保存の対照 — 2026-12-06 JST

対象: YMM4 4.57.0.1 Standard / macOS 27.2.1 / Wine 11.0 DXMT patchset5。検証用コピーの editor / prefix と `M:` にマップした分離 media を使用。試験前に確認ダイアログを識別し、更新・システム関連付けは許可しなかった。Win32 helper は対象 PID と実際の前景ウィンドウを照合してから入力する。`WM_NULL` の応答、owner、enabled、foreground を別々に記録した。

| 条件 | 結果 |
|---|---|
| 起動後、台詞欄に触れない | Ctrl+S で Save/Cancel のファイルダイアログが前景に出た。起動時の関連付け確認（No を選択）とは別物 |
| 新規起動後、台詞欄をクリックし `こんにちは` の Unicode キーイベントを送信、Add を押す前に Ctrl+S | Ctrl+S で owner 付きファイルダイアログが出て保存に成功。`qa-dialogue-only-round10.ymmp` は 20,553 bytes、timeline 1件・アイテム0件、SHA-256 `0718f72709fc4a5a0bf2d94e66cba8063d6491fb549f745752f0a39635540b57`。この条件では台詞欄の文字をアイテムとして保存したわけではない |

入力前対照では、保存ダイアログを Escape で閉じた後にエディタが前景を失う別挙動を観測した。アプリの main window 自体は enabled で応答していた。入力あり対照を新規起動で実施し、その前景問題とは分離した。

生記録: `YMM4M-mac27-work/ym27-fix4/round10-dialogue-result.log` の185–193行。Unicode キー送信の成功と保存コマンドの成功を確認した。

## Add 後の対照

新規起動し、既定の `Yukkuri Reimu` を選択した状態で `こんにちは` の表示を確認（`shots/ym27-r10-before-add.png`）。Add を押すと欄は空になったが、2秒後の画面に timeline item は表示されなかった（`shots/ym27-r10-after-add.png`）。その後 Ctrl+S を送っても、3回の短い観測内に Save ダイアログは現れず、ファイルは作られなかった。観測中の主窓はいずれも `enabled=1` / `foreground=1` / `WM_NULL` 応答ありで、可視 owner modal はなかった。入力前や起動時の状態とは異なり、主窓の全面ハングでもない。

`round10-added-result.log` 25–35行、job exit 22（QA harness の「短時間内に Save 未観測」）。同じ起動の `isolation/gui-added-round10.log` に `YukkuriMovieMaker.Win32Service.exe` のロードが2回見える（666/999行）。観測期間内に `AquesTalk.dll` のロードは記録されていないが、ログの有無だけで内部原因を確定しない。次は Add 後の長めの観測で非同期処理を除外し、Win32Service の起動成否と合成・追加完了の対応を測る。音声生成、台詞の再読込、長時間後の回復はいずれも未確認。
