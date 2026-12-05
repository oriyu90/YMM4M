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

`round10-added-result.log` 25–35行、job exit 22（QA harness の「短時間内に Save 未観測」）。同じ起動の `isolation/gui-added-round10.log` に `YukkuriMovieMaker.Win32Service.exe` のロードが2回見える（666/999行）。観測期間内に `AquesTalk.dll` のロードは記録されていないが、ログの有無だけで内部原因を確定しない。次は Add 後の長めの観測で非同期処理を除外し、Win32Service の起動成否と合成・追加完了の対応を測る。音声生成、台詞の再読込は未確認。

## 60秒追試とアプリ非依存の対照

- 新規 GUI 起動で同じ Add を再試験。2 / 10 / 30 / 60秒の各時点で主窓は前景・有効・`WM_NULL` 応答あり。60秒後も項目・保存ダイアログなし。`round11-added-result.log` 185–211行、試験 exit 22。
- Wine の `+process,+loaddll,+seh` で、起動時と Add 後の別々の `Win32Service.exe`（PE32 .NET Framework）が `libmono-2.0-x86.dll` をロードした後、両方とも `wow64cpu.dll+0x1139` で `c0000005`、読み取り先 `0x4ecd` を観測。`isolation/gui-added-round11.log` 696/1058–1089、1634/1955–1986行。Add 後のサービス障害を直接観測したが、修正後のエンドツーエンドによる因果確認は残る。
- 別の scratch prefix で、`Console.WriteLine("HELLO_MANAGED pointer_bytes=" + IntPtr.Size)` だけのテストを Wine Mono 付属 `mcs` で `-platform:x64` / `-platform:x86` にビルド。x64 は `pointer_bytes=8` を出力して exit 0。x86 は出力前に同一 RVA・同一参照先で例外と Mono Native Crash Reporting、exit 3。`mono-control/run-{x64,x86}.log`。この障害はYMM4に依存せず、従来通過したネイティブPE32 `cmd.exe` と区別できる。
- 対象オープンソース Wine バイナリで RVA `0x1139` の命令は `mov 0x4ecd(%rip),%edx`。[Wineの固定ソース](https://github.com/wine-mirror/wine/blob/db11d0fe6a169c457e23d007e20404643d067aa8/dlls/wow64cpu/cpu.c#L169-L196)では32→64ビットのシステムコール経路で `cs32_sel` を読む箇所に相当する。Rosetta側の命令解釈を含む原因機構は未確定。次はアプリ非依存の対照を使い、Wine開発用コピーで切替点の修正を検証する。既存ランタイム、YMM4バイナリ、システム設定は変更していない。

## selector 読み取り命令の A/B（診断のみ）

ベースの `wow64cpu.dll` SHA-256 `cbbf4d054d5488e19d82ea24e7c280c3408ee43b00fce708d1b559acada9d21e` を照合し、破棄可能な Wine のコピーのみで、RVA `0x1139` の読み取り命令を、この環境の例外コンテキストで観測した selector `0x0107` を使う同長命令列に置き換えた。本試験の即値はホスト限定の診断で、移植性を持たず、製品採用不可。

| 自作対照 | 未変更 | 診断コピー |
|---|---|---|
| x64 | exit 0 | exit 0 |
| x86 | exit 3、RVA `0x1139`、読取先 `0x4ecd` | exit 3、**別の RVA `0x12e0`、読取先 `0x7e3a`** |

二つ目の命令も `jmp *0x7e3a(%rip)` で、例外が示す読取先は低位の変位値そのものだった。一命令の置換では元の例外を越えるだけで、x86 .NET 全体は回復しない。広い RIP 相対読み取りの問題を疑う根拠だが、Rosetta と Wine の責任分界や一般的修正方法は未確定。実験ログは `YMM4M-mac27-work/ym27-fix4/wow64-thunk-ab/run-{x64,x86}.log`。元モジュールのハッシュ不変を再確認し、GUIでの使用や配布はしていない。
