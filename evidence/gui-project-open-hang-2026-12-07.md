# GUI プロジェクト読込（File > Open project）のハング — 2026-12-07 JST

対象: Mac Studio M3 Ultra / macOS 27.2.1 / 公式 YMM4 4.57.0.1 Standard（exe SHA-256 `9459c62b…`、変更なし）。自動化・計測は ym27-prod-int の GUI 担当 Worker（round26/round28）、詳細ランログは `.agent-state/ym27-fix4/gui-preview-findings.md`。

## 現象

File > Open project でプロジェクトを指定して開くと、`title=[Loading project file]` モーダル（owner=メイン窓）が表示されたまま **200 秒以上閉じず、メイン窓は `enabled=0` のまま戻らない**。モーダル下のメイン窓はタイトル `Untitled`・タイムライン空・Item pane「No item is selected!」のまま変化しない（全画面実写 `shots/ym28-r28-empty-loaded-hang-full.png`、`shots/ym28-r28-qaorig-hang3-hang-full.png`）。

## 実測（8 回の読込試行、すべて同一現象）

| ランタイム | プロジェクト | 結果 |
|---|---|---|
| 破棄可能コピー（patchset5 + fixup d2d1） | `qa-h-orig.ymmp`（VoiceItem 付） | 3 回とも同一ハング（24s/85s/290s 観測で完了せず） |
| patchset6（製品ランタイム） | `empty-roundtrip.ymmp`（アイテム 0 件） | 同一ハング（200s 待 watchdog 判定） |
| patchset6 | `qa-h-orig.ymmp` | 同一ハング 2 回 |
| patchset6（`WINEDEBUG=+process,+loaddll,+seh`） | `qa-h-orig.ymmp` | 同一ハング（下記の相関用） |

## 切り分けで確定した事実

- **プロジェクト内容に依存しない**: アイテム 0 件の空プロジェクトでも同一ハング。VoiceItem / 音声ブリッジ起因説は棄却。
- **読込中の子プロセス spawn は皆無**: 3 秒間隔の PROCS 監視で Win32Service.exe を含む新規プロセスは一度も出現しない。CPU は openfile 送信後約 11 秒のみ ~100%、以降 4–6% でアイドル。
- **wine 側の活動がほぼゼロ**: +process/+loaddll/+seh ログで、openfile（byte ~168.6K 時点）以降に新規 dll ロード・新規プロセス・SEH 例外は発生しない。単一のブロッキング待ちの様相。
- **同一ログの Mono Native Crash Reporting バナーは起動時の既知クラッシュと確定**: Win32Service.exe の spawn は起動時 1 回のみ（byte ~63.9K）、同 tid が c0000005 → バナー（byte ~103.7K）→ raise(22)。openfile より前。読込ハングとは別事象（`core.voice.aquestalk1` の既知 WoW64 問題）。
- **読込は完了していない**: プロセス停止時に書かれる異常終了バックアップ（`editor/user/backup/2026-12-07 16-26-25-5 Untitled.ymmp`、20,553 bytes = 既知の空プロジェクトと同サイズ）は `Timeline.Items: 0` の `Untitled`。
- **headless は正常**: 同一ファイルの `--encode` は fixup 込みで正常完了（evidence/d2d1-command-list-fixup-2026-12-06.md、runtime-patchset6-integration-2026-12-07.md）。故障は GUI 読込経路に固有。
- **YMM4 アプリログは当該 GUI セッションで書かれない**: encode 実行は `editor/user/log/` にセッションログを書くが、GUI 起動（ハングした読込含む）では 1 ファイルも生成されない（2026-12-07 分の実測）。

## 影響

- プレビュー領域での字幕字形確認（本ラウンドの AC3）は読込完了が前提のため取得不能。エクスポート経路の字形描画は [patchset6 統合証跡](runtime-patchset6-integration-2026-12-07.md) で検証済み。
- 根本原因の切り分けは 2026-12-07 夜の追補で完了（下節）。

## 根因切り分け（2026-12-07 追補・Phase H）

**判定: YMM4・WPF の managed レベル挙動 — 読込継続の UI 側到達が異常に遅延する。Wine 側の観測可能な欠陥は全レイヤーで否定され、修正は不要・不使用**（0005 級の upstream 可能修正候補なし。再現 8/8）。**重要な反転（同夜の長時間観測）: 800 秒の観測ランでモーダルが `LOAD COMPLETED @697s` で完了** — 恒久デッドロックではなく**約 700 秒の極端な遅延**。下記の無活動分析は遅延窗口内の観測として有効で、問いは「managed 側が何を・何秒待っているか」に更新される（特定には dotnet SOS か 4.55.1.1 比較が必要）。

根拠（5 レイヤーの実測）:

1. **ハング状態の全スレッドスタック**: lldb は Rosetta プロセスへの attach で 2 回失敗（`hang-lldb-1.log`: `attach failed: lost connection`、2 回目は bt 不完）したため、代替の macOS `sample`（mach 側全 24 スレッド・X86-64 translated）＋ `winedbg attach → bt all`（Windows 側全 21 スレッド、builtin PE dll と coreclr.dll のエクスポート表で関数名解決）で取得。**UI スレッド**（tid 0x24/0x2c）は `win32u!NtUserGetMessage+0x14` のモーダルポンプで正常待ち（WM_ENTERIDLE ループ継続・probe 応答あり）。**ローダー系 .NET TP Worker**（0x16c/0x160/0x17c）は `kernelbase!WaitForMultipleObjectsEx+0x11c`（coreclr TP dispatch フレーム群の上）＝ワークアイテム実行後の TP park 待ちに駐車。プロジェクトを読み切った 0x17c はイベント生成＋ThreadIsIoPending 照会の後に沈黙。
2. **+file,+sync**（44.6 MB trace）: プロジェクトは同期 ReadFile 4KB ループで **EOF まで完全読了** → 以後 200s+、ファイル/パイプ/ソケット I/O・新規 dll ロード・CPU 作業ゼロ。`returning` 行が無い＝ファストパスの即 return であり、wine 11.0 ソース照合で lost wakeup 説は棄却。
3. **+message**: Dispatcher 起床の Post が一度も無い（WM_NULL 240 回は runner の gui-state ポーリングと断定）→ **UI 更新用の managed 継続が Dispatcher に投入されていない**。
4. **+server**（先行起動済み wineserver の問題を、prefix の APFS clone 複製 `isolation-srv` で新規 wineserver を起動して解決・155 MB trace）: load 相は `queue_apc` 0 件・`new_thread` 0 件・欠落した起床/未応答要求 0 件。
5. **idle 対照ラン**（プロジェクト未開・同チャネル）: Timer 160µs スピン・TP park/wake・IOCP ポーリングの churn がハング時と同一 → churn は正常動作。ハング固有の差分は「読込継続を実行するスレッドが存在しない」ことのみ。**`C:\temp\qa-h-orig.ymmp` でも同一ハング** → M: マッピング/非 ASCII パス起因も排除。

次の一手: managed 内部（どの Task/待ちが継続を妨げるか）の特定には dotnet SDK + SOS（本ホスト未導入）か、YMM4 4.55.1.1 との挙動比較。YMM4 側 managed 実装は非公開のため逆コンパイルは行わない。H3 最小 WPF reproducer は未実施（SDK 導入が前提の任意項目）。

## 影響の境界と回避策（2026-12-07 夜・Phase P 追補）

**モーダルが閉じないだけで、ロード処理自体は完了している**ことが実測された:

1. **起動時ロード経路も同一ハング**: `wine YukkuriMovieMaker.exe 'M:\qa-h-orig.ymmp'`（`--encode` なしの plain argv — ホストアプリの launchYMM4 と同じ経路）でも起動時ロードが File>Open 同型の `Loading project file` モーダルを通り、最低 8 分残存（`isolation/p1-argv.log`、`p1b-attach.log`）。→ **GUI の全読込経路が同一 managed 経路**で、headless `--encode` のみが別経路。なお長時間観測では約 700 秒で完了する（判定節の反転事実）。
2. **ESC dismiss で復帰・ロード済み**: ハング状態のモーダルに `gui-input <pid> 'Loading project file' escape` を送るとモーダルが消滅し、メイン窓が `enabled=1` で復帰。窓タイトルは無題のままだが、**ステータスバーに `qa-h-orig`・タイムライン `0 / 300`・`1920x1080 60fps 48000Hz` が表示され、プロジェクトはロード済み**（`shots/ym-p2a-after-esc.png`）。
3. **プレビューに字幕が正しく描画される**: 復帰直後のプレビュー領域に『日本語テストあいうえお』が**全 10 字とも正字形（box・欠字なし）**で描画された（`shots/ym-p1-preview.png` 全窓 + `shots/ym-p1-preview-crop.png`、PM vision 確認済み）。fixup 前に白 box だった テ/ト も正しく描かれている — **GUI プレビューでも d2d1 fixup が機能していることの直接証拠**（AC3 到達）。
4. 注意: ESC 復帰後の editor は約 2 分間 CPU ~106% が続き自壊した（21:17–21:18）。回避策の実用性は単_run 計測であり、自壊の原因は未特定。
5. 回避策の位置づけ: **モーダルを手動で閉じればプロジェクトは開けて使える**（`core.project.gui-open` を `pass_with_workaround` に更新）。モーダルが自己完結しない managed 欠陥自体は開いたまま（修正には SOS か 4.55.1.1 比較が必要）。

## Phase G 追補（2026-12-07 深夜・版比較と ESC 機構）

Phase G（hang-sos Worker）により判定がさらに精緻化された:

1. **ESC は適用を即時解放する**: Loading モーダル出現 +60s で ESC を 1 回送ると **10 秒以内にモーダルが消えてメイン窓が復帰し、ESC+~16s に CPU バースト（135%）→ プロジェクトが完全適用**。ESC ~40s 後の snapshot（`shots/ymg1esc.png`）は自然完了ランの snapshot（`shots/ymg1long.png`）と **SHA-256 一致** — ESC は読込をキャンセルせず、**モーダルが閉じられると適用継続が数秒以内に実行される**。前節 3 の回避策と同じ機構の制御実験。
2. **版比較（4.55.1.1-Lite、同一 patchset6 ランタイム・同一手順）**: 4.55.1.1-Lite（`~/Library/Application Support/YMM4M/YMM4/lite-current/`、exe と boundary requiredFiles 8種の SHA-256 がカタログ一致を確認）では openfile 後 **800 秒で完走せず**、4.57 に無い `Checking resources` フェーズで滞留（CPU バースト無し）。→ **この遅延/滞留は 4.57 固有の regression ではない**（caveat: edition 差・800s 打ち切り。1200s 再実行が次の一手）。4.55.1.1-Standard と 4.56.1.0 は実体が無く比較不可。ワークスペースの `YukkuriMovieMaker_v4.zip` と `YukkuriMovieMaker_v4.57.0.1.zip` は SHA-256 完全一致（`4e609af0…`）の同一資産複製。
3. **長時間観測の確定値**: 4.57 の File>Open は `LOAD COMPLETED @697s`（`isolation/gui-g1long-p.log`、`shots/ymg1long.png` — ステータスバー `qa-h-orig`・0/300・プレビューに字幕描画）。PROCS CPU time が ~697s まで 5-7% アイドル → 697s に 160% バースト = 遅延していた managed 継続がその瞬間に初めて実行された形跡。
4. G2: dotnet SDK は本ホストに不在（再確認済み）。導入承認があれば SOS で managed 待ちの特定が可能。

**Phase G 確定判定**: 4.57 の GUI 読込（File>Open/argv 両経路）は「モーダルが開いている間は適用継続が実行されず、閉じられる（ESC または ~697s の自然完了）と数秒以内に実行される」挙動。4.55.1.1-Lite も同手順で完走しないため版固有の回帰ではなく、Wine 側は 5 レイヤーで否定済み — **YMM4/WPF managed レベルの挙動であり、修正は Wine 側にない**。

## SOS 解析と reproducer 判定（2026-12-09 追補・Phase X）

1. **ダンプ取得の確定**: createdump.exe は .NET 10 で pid 引数廃止、`DOTNET_DbgEnableMiniDump` は Windows/wine 経路で無効（ダンプ内 env block で変数到達を実証）→ 自作 `e1-mini.exe`（MiniDumpWriteDump + 全スレッド suspend）で **File>Open 滞留中の full dump `e1-sb7.dmp` 531,105,568 B（23 スレッド suspend・滞留 45s 安定後）を取得**。
2. **SOS/DAC 解析は本構成で構造的不成立**（3 ツール × 2 host）: `dotnet-dump analyze` は macOS/Linux host が Windows dump 解析を機能レベルで拒否（`Analyzing Windows or MacOS dumps not supported…`）、**ClrMD 4.2 は dump パース成功（CLR 10.0.1426.52326 検出）後に "Debugging a 'WINDOWS' crash is not supported on 'LINUX'"** — ClrMD の DAC 列挙は hostOS==LINUX のみ・Windows-target DAC は Windows PE のみ配布。手読み（自作 C# パーサ・OpenClaw 108 上）で **23 スレッド全員の .NET スレッド名 + native 待ち関数を機械解決**（Wine PE export table を TimeDateStamp 5/5 一致で照合）: UI 0x2c=NtUserGetMessage ポンプ生存・**最有力滞留箇所 = .NET TP Worker 0x22c が WindowsBase（Packaging/Dispatcher 系）フレームを伴う managed WaitHandle 系待ちの内部で阻塞**・.NET Timer/wine TP worker は idle。待ち対象の確定は DAC 必須 = Windows host または Wine 内 Windows dotnet-dump。
3. **経路分岐の実測**: argv ロード（ホストアプリと同一経路）は **3 ラン連続で Loading モーダル無しに完了（@68-83s）**・File>Open は **12 回連続で滞留** → 滞留は Wine 共通の primitive 欠陥ではなく **YMM4 の File>Open/モーダル経路に固有の managed 状態依存**（Phase H「モーダル=ゲート」モデルと整合）。
4. **最小 WPF reproducer による反証（Phase X2）**: モーダル Owned ShowDialog + ThreadPool 読込 + Dispatcher 継続の 3 variant（BeginInvoke 既定 / 5 優先度個別 post / 同期 Invoke 往復）を同 Wine + 同梱 WindowsDesktop 10.0.14 ランタイム上で実行 → **3/3 でモーダル open 中に継続完了**（Apply @~10s・DispatcherTimer も pump 中に発火・TP post も排水・同期往復 13ms）。**「モーダル中は継続が止まる」は Wine 一般挙動として再現せず = YMM4 の File>Open 読込実装に固有**。絞り込み候補: STA COM/ローダーロック系 native 初期化、SynchronizationContext/lock 保持の待ち合わせ、IFileDialog からの読込開始経路、重い native 呼び出し混在。証拠: `h3-repro/src/Program.cs`・app ログ `h3repro/v{1,2,3}.log`・`shots/ym-h3-v{1,2,3}-*.png`（12 枚）。
5. 残り路: Studio の既存 Wine 上で Windows x64 dotnet-dump.exe + 同梱 DAC による解析（別途試行）。

## 再現手順（自動化済み）

`YMM4M-mac27-work/ym27-fix4/round28-preview.sh <M:上の.ymmp> <shotbase> <plog> <wlog>`（env で timeout/LOADWAIT/WINEDEBUG 調整可）。Open ダイアログ自動化: メイン窓 `click 17 9`（File メニュー）→ popup は別トップレベル窓のため macOS 側 `cliclick c:150,270`（Open project 行）→ `gui-input <pid> '' openfile 'M:\…'`。**注意**: display スリープ中は cliclick が届かない（`caffeinate -u` + 全画面 capture の黒判定で対策済み。wine SendInput はスリープ中も届く）。

生ログ: `YMM4M-mac27-work/ym27-fix4/isolation/gui-preview-round28-*.log` と `*-wine.log`、`gui-preview-round28-wine-debug.log`、追補分 `isolation/gui-hang{5b,6,7c,8}*`。スタック解析 `ym27-fix4/hang-sample-1.txt`・`hang-winedbg-1.log`、probe 拡張 `ym27-fix4/round28-hang-probe.sh`（IDLE/OPENFILE/BASE 対応、原 round28-preview.sh は未変更）。
