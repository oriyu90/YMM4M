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

### 上流報告との照合（2026-12-06）

[WineHQ Bug 58197](https://bugs.winehq.org/show_bug.cgi?id=58197#c1) は Wine 10.7 の 32-bit Wine Mono で `Wow64SystemServiceEx` のインポート thunk に例外が出たと報告しており、同じ呼出し境界を疑う独立根拠になる。報告者の環境でも同じタイマー呼出しが以前に成功しており、常時壊れる経路ではない。この実機のロードログでは `wow64cpu` のベースは `0x7bf20000` で、二つのメモリオペランドの正しいアドレスはどちらもそのモジュール内（RVA `0x600c` / `0x9120`）。変位の到達範囲外や LDT 非対応を直接原因とは判定できない。

### 固定ソース再ビルドと命令モードの対照

Wine `db11d0fe6a169c457e23d007e20404643d067aa8` の新規ソース展開から `wow64cpu.dll` のみをビルド。未変更ソース版と、selector / dispatcher / syscall IAT の RIP 相対アクセスを PE 再配置付き絶対アドレスに置換した診断版を、それぞれ専用ランタイム・専用 prefix で実行した。値の固定埋め込みは行っていない（作業ディレクトリ `YMM4M-mac27-work/ym27-fix4/wow64-thunk-ab/` の `absolute-asm-variant.py` と `run-source-variant.sh`）。

| 自作対照 | 無変更再ビルド | 絶対アドレス診断版 |
|---|---|---|
| x64 | exit 0、`pointer_bytes=8` | exit 0、`pointer_bytes=8` |
| x86 | exit 3、RVA `0x1139`、読取先 `0x4ecd` | exit 3、RVA `0x113f`、読取先 `0x30` |

診断版の RVA `0x1139` は 64-bit では `movabs $cs32_sel,%rdx` の10バイト命令で、例外位置 `0x113f` はその即値の途中。一方、32-bit として解釈すると `dec %eax`、`mov $0x7bf1600c,%edx`、続いて RVA `0x113f` の `add %al,(%eax)` になる。例外コンテキストの `EDX=0x7bf1600c`、`EAX=0x30`、読取先 `0x30` はこの解釈と一致する。従って RIP 相対参照だけの書換えは不採用。**故障した箇所の 32-bit 解釈を強く支持するが、切替が崩れる条件や責任コンポーネントは未確定**。本試験では GUI を実行していない。既存モジュールの SHA-256 は前節の値から不変。

再ビルド DLL SHA-256: 未変更 `1e8d3cb1159b28883bdee01bace698e57eb1b47e783e87b991d54639ecfda31f`、絶対版 `242015646b369f900951b6438ca346d47a8c017287f12da800d2d65c22602cbc`。生ログは作業ディレクトリの `source-run-{baseline,absolute}/run-{x86,x64}.log`。

### モード切替の実測（2026-12-06 続き）

`BTCpuResetToConsistentState` に診断ログを入れた再ビルド版（DLL SHA-256 `eae52cd569267d8eb284423789aaf3fef7ec3887b80b315ce13069fd63ed8e9b`）を専用ランタイム・専用 prefix で実行し、フォルト直後の機械状態を直接取得した（`source-run-reset-trace/run-x86.log`、`WINEDEBUG=+wow`）。

```
sels cs64=002b cs32=0107 ss32=0023
reset32 cs=0107 rip=000000007bf11139 rsp=000000007a9939d8 rbp=000000000022f0c4
        eax=00000031 ebx=00000000 ecx=00c12546 edx=f4d3607a esi=0022f0b3 edi=00243fa2
```

- フォルト時の実セグメントは **CS=0x0107（32ビット用セレクタ）**。ソース上、`BTCpuResetToConsistentState` は `SegCs != cs64_sel` のときだけ 32ビット例外として rewind する（[pin済みソース](https://github.com/wine-mirror/wine/blob/db11d0fe6a169c457e23d007e20404643d067aa8/dlls/wow64cpu/cpu.c) L428-443）。つまり **CPU は 64ビット移行コードに入ったのに 32ビットモードのまま実行し、誤デコード列の最初の無効メモリアクセスで落ちた** ことになる。
- Wine はここで rip を `syscall_32to64` 先頭へ巻き戻して再試行する（L434-438）。再試行も同じ経路を通るため、二次例外 → 未処理例外に至る。観測された「別命令での二次例外」「relay 下での例外アドレス移動」はこの rewind+retry と誤デコード列のデータ依存で説明できる。

自作ネイティブ x86 対照（`YMM4M-mac27-work/ym27-fix4/wow64-boundary/`、mingw 静的リンク、各条件を独立プロセスで実行）は **全部 exit 0** で、同一段差を大量に通過した。各行は成功時の出力を確認済み。

| 対照 | 結果 |
|---|---|
| 基本出力 + QPC 数回 | exit 0 |
| VEH 登録後の QPC | exit 0 |
| RWX ページへ自作コード書込み + 実行 + FlushInstructionCache + QPC | exit 0 |
| QPC 1000回ループ | exit 0 |
| x86 DLL ロード（DllMain 内 QPC） | exit 0 |
| サブスレッドから QPC 100回 / 重い malloc・浮動小数点後の QPC / 両方の組合せ | exit 0 |
| **NULL 読み AV を VEH の CONTINUE_EXECUTION で100回継続した後の QPC** | exit 0 |
| **mscorlib.dll（2.4MB PE32）の LoadLibrary / FreeLibrary 後の QPC** | exit 0 |

一方、同じ prefix で **libmono-2.0-x86.dll を自作ネイティブ x86 ホストから直接 `LoadLibrary` し `mono_jit_init` を呼ぶだけ** の対照（mscorlib ロード直後）が同一の `wow64cpu+0x1139` / read `0x4ecd` で異常終了した（`probe3.log`、exit は Mono 側ハンドラ後の残存で timeout）。Wine の mscoree ランチャーを介さないため、**故障は Wine Mono ランタイム自体の初期化内で発生し、ランチャー非依存**。

### 判定と残る不確実性

- 確定: 故障点は wow64cpu の 32→64 移行コードを **32ビットモードで実行した** ときの誤デコード。Wine は rewind+retry で救済を試みるが成功しない。ネイティブ x86 コードからの同じ移行は大量に成功するため、**ljmp によるモード切替が条件付きで失敗する環境要因（Rosetta の変換挙動が最有力）が、Wine Mono の初期化中に成立している**。上流の即値化・GOT 系修正案はこの機構には効かない。
- 未確定: モード切替が失敗する成立条件（Wine Mono 初期化のどの操作が境界か）、責任の Wine/Rosetta 分割、一般修正。relay 下では例外位置が移動（RVA `0x123d`）しており、成立条件はタイミング依存の可能性がある。
- 本試験で GUI・YMM4 本体・製品ランタイム・DMG は変更していない。診断版は破棄可能コピーのみ。

### Mono 非依存の最小再現（2026-12-06 続き）

自作ネイティブ対照（`YMM4M-mac27-work/ym27-fix4/wow64-boundary/`）の追加計測:

| 対照 | 結果 |
|---|---|
| mscorlib (2.4MB PE32) を先にロードしてから `mono_jit_init` | 5/5 で同一障害 → **ロード順序説は不成立** |
| 同一プロセスで QPC 10 回を事前実行してから `mono_jit_init` | 5/5 で同一障害 → **ウォームアップ説は不成立** |
| 4 スレッドが同時に遷移を連発（4 秒で約 745 万回の QPC） | exit 0 → **同時実行説は不成立** |
| **RWX ページ上のコードがネイティブ関数を呼び、その中で syscall へ遷移**（probe11） | **5/5 で同一系統の障害**。例外は `syscall_32to64` 入口で、syscall 番号が格納される `rax` が `0xC704EC83` に化けて `info[0]=8`（実行 violation） |
| 同じ stub を書いた後 `PAGE_EXECUTE_READ` へ切替えてから実行（probe11b） | 5/5 で正常。二段階（RWX 実行後 RX 切替）も両方正常 |

つまり **Wine Mono を使わない 20 行規模のネイティブ x86 再現** が得られた。JIT バッファ（RWX）のフレームを呼び出し鎖に含む 32→64 遷移が壊れることがあり、Wine Mono の JIT は RWX のまま実行するためこの条件に該当する。probe11 と probe11b はバイト等価な stub を使いながら挙動が 5/5 対 5/5 で分かれた（バイナリ配置依存）。

Wine 側救済の試作（いずれも破棄可能コピー、`rescue-fix-variant.py`）:

- `BTCpuResetToConsistentState` が遷移コード内の fault で rewind すると、**32 ビット復帰先が fault 命令そのもの** になるため再 fault は構造的に避けられない（CPU ブロックの呼び出し元コンテキスト `saved32 eip=7bf4d360 esp=0022f0b8` を使っても、リプレイ開始が再び誤モードになる）。
- 呼び出し元コンテキスト復元 + `NtFlushInstructionCache` + 対象ページの `PAGE_READWRITE`↔`PAGE_EXECUTE_READ` ダンス（権限ダンス）で **初回 fault を通過して 64 ビット実行が再開する** ことまでは確認したが、今度は 64 ビット CPU スタックが枯渇（`virtual_setup_exception stack overflow`）し、実用にはならなかった。
- guest RWX ページへの `MAP_JIT` 付与（ntdll unix `virtual.c` 診断パッチ）は probe11 の障害を消さなかった。

**結論**: 障害の再現条件は「RWX フレームを含む呼び出し鎖での 32→64 遷移」まで絞れたが、Wine/Rosetta 側の一般修正には至っていない。この最小再現は上流報告（WineHQ Bug 58197 等）の材料になる。YMM4 の音声合成（32 ビット Wine Mono ブリッジ）は引き続きこの障害の直接被害者である。
