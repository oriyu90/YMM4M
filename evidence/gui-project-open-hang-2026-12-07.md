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

**判定: YMM4・WPF の managed レベル挙動 — File > Open 読込の継続が UI 側へスケジュールされない。Wine 側の観測可能な欠陥は全レイヤーで否定され、修正は不要・不使用**（0005 級の upstream 可能修正候補なし。再現 8/8）。

根拠（5 レイヤーの実測）:

1. **ハング状態の全スレッドスタック**: lldb は Rosetta プロセスへの attach で 2 回失敗（`hang-lldb-1.log`: `attach failed: lost connection`、2 回目は bt 不完）したため、代替の macOS `sample`（mach 側全 24 スレッド・X86-64 translated）＋ `winedbg attach → bt all`（Windows 側全 21 スレッド、builtin PE dll と coreclr.dll のエクスポート表で関数名解決）で取得。**UI スレッド**（tid 0x24/0x2c）は `win32u!NtUserGetMessage+0x14` のモーダルポンプで正常待ち（WM_ENTERIDLE ループ継続・probe 応答あり）。**ローダー系 .NET TP Worker**（0x16c/0x160/0x17c）は `kernelbase!WaitForMultipleObjectsEx+0x11c`（coreclr TP dispatch フレーム群の上）＝ワークアイテム実行後の TP park 待ちに駐車。プロジェクトを読み切った 0x17c はイベント生成＋ThreadIsIoPending 照会の後に沈黙。
2. **+file,+sync**（44.6 MB trace）: プロジェクトは同期 ReadFile 4KB ループで **EOF まで完全読了** → 以後 200s+、ファイル/パイプ/ソケット I/O・新規 dll ロード・CPU 作業ゼロ。`returning` 行が無い＝ファストパスの即 return であり、wine 11.0 ソース照合で lost wakeup 説は棄却。
3. **+message**: Dispatcher 起床の Post が一度も無い（WM_NULL 240 回は runner の gui-state ポーリングと断定）→ **UI 更新用の managed 継続が Dispatcher に投入されていない**。
4. **+server**（先行起動済み wineserver の問題を、prefix の APFS clone 複製 `isolation-srv` で新規 wineserver を起動して解決・155 MB trace）: load 相は `queue_apc` 0 件・`new_thread` 0 件・欠落した起床/未応答要求 0 件。
5. **idle 対照ラン**（プロジェクト未開・同チャネル）: Timer 160µs スピン・TP park/wake・IOCP ポーリングの churn がハング時と同一 → churn は正常動作。ハング固有の差分は「読込継続を実行するスレッドが存在しない」ことのみ。**`C:\temp\qa-h-orig.ymmp` でも同一ハング** → M: マッピング/非 ASCII パス起因も排除。

次の一手: managed 内部（どの Task/待ちが継続を妨げるか）の特定には dotnet SDK + SOS（本ホスト未導入）か、YMM4 4.55.1.1 との挙動比較。YMM4 側 managed 実装は非公開のため逆コンパイルは行わない。H3 最小 WPF reproducer は未実施（SDK 導入が前提の任意項目）。

## 再現手順（自動化済み）

`YMM4M-mac27-work/ym27-fix4/round28-preview.sh <M:上の.ymmp> <shotbase> <plog> <wlog>`（env で timeout/LOADWAIT/WINEDEBUG 調整可）。Open ダイアログ自動化: メイン窓 `click 17 9`（File メニュー）→ popup は別トップレベル窓のため macOS 側 `cliclick c:150,270`（Open project 行）→ `gui-input <pid> '' openfile 'M:\…'`。**注意**: display スリープ中は cliclick が届かない（`caffeinate -u` + 全画面 capture の黒判定で対策済み。wine SendInput はスリープ中も届く）。

生ログ: `YMM4M-mac27-work/ym27-fix4/isolation/gui-preview-round28-*.log` と `*-wine.log`、`gui-preview-round28-wine-debug.log`、追補分 `isolation/gui-hang{5b,6,7c,8}*`。スタック解析 `ym27-fix4/hang-sample-1.txt`・`hang-winedbg-1.log`、probe 拡張 `ym27-fix4/round28-hang-probe.sh`（IDLE/OPENFILE/BASE 対応、原 round28-preview.sh は未変更）。
