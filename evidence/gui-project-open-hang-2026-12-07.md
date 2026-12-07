# GUI プロジェクト読込（File > Open project）のハング — 2026-12-07 JST

対象: Mac Studio M3 Ultra / macOS 27.2.1 / 公式 YMM4 4.57.0.1 Standard（exe SHA-256 `9459c62b…`、変更なし）。自動化・計測は ym27-prod-int の GUI 担当 Worker（round26/round28）、詳細ランログは `.agent-state/ym27-fix4/gui-preview-findings.md`。

## 現象

File > Open project でプロジェクトを指定して開くと、`title=[Loading project file]` モーダル（owner=メイン窓）が表示されたまま **200 秒以上閉じず、メイン窓は `enabled=0` のまま戻らない**。モーダル下のメイン窓はタイトル `Untitled`・タイムライン空・Item pane「No item is selected!」のまま変化しない（全画面実写 `shots/ym28-r28-empty-loaded-hang-full.png`、`shots/ym28-r28-qaorig-hang3-hang-full.png`）。

## 実測（7 回の読込試行、すべて同一現象）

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
- 根本原因（どの呼び出しが待っているか）は未特定。次の調査手段候補: ハング状態への winedbg attach によるスレッドバックトレース、DXMT/Metal trace、読込経路の最小 WPF reproducer。

## 再現手順（自動化済み）

`YMM4M-mac27-work/ym27-fix4/round28-preview.sh <M:上の.ymmp> <shotbase> <plog> <wlog>`（env で timeout/LOADWAIT/WINEDEBUG 調整可）。Open ダイアログ自動化: メイン窓 `click 17 9`（File メニュー）→ popup は別トップレベル窓のため macOS 側 `cliclick c:150,270`（Open project 行）→ `gui-input <pid> '' openfile 'M:\…'`。**注意**: display スリープ中は cliclick が届かない（`caffeinate -u` + 全画面 capture の黒判定で対策済み。wine SendInput はスリープ中も届く）。

生ログ: `YMM4M-mac27-work/ym27-fix4/isolation/gui-preview-round28-*.log` と `*-wine.log`、`gui-preview-round28-wine-debug.log`。
