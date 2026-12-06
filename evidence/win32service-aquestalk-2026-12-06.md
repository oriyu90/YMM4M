# Win32Service / AquesTalk 構成の実測 — 2026-12-06 JST

対象: 公式 YMM4 4.57.0.1 Standard（隔離コピー `YMM4M-mac27-work/ym27-fix4/isolation/editor/`、exe SHA-256 `9459c62b…`。改変なし・ハッシュ照会のみ）。`.NET` の実行要件は PE の CLR ヘッダー flags で判定した。

## 構成の実測

| ファイル | PE 機種 | CLR flags | 実行形態 |
|---|---|---|---|
| `YukkuriMovieMaker.exe` | x64 | CLR ヘッダーなし | ネイティブ apphost。ホスト側 .NET 10 (x64) で動作し WoW64 を通らない |
| `Resources/bin/YukkuriMovieMaker.Win32Service.exe` | i386 | `0x600000a`（`32BITREQUIRED` 含む） | **必ず 32 ビット**。x86 Wine Mono で動く |
| `Resources/bin/Win64Service/YukkuriMovieMaker.Win64Service.exe` | i386 | `0x6000009`（ILONLY のみ） | AnyCPU。64 ビットとして動く（CeVIO AI ブリッジ。`AI.Talk.Editor.Api.dll` 同梱） |
| `Resources/bin/Updater/YukkuriMovieMaker.Updater.exe` | i386 | PE32 .NET | 更新用子プロセス |
| `Resources/AquesTalk/*/AquesTalk.dll`（f1 等）・`aq2/AquesTalk2.dll`・`aq10/AquesTalk.dll` | i386 | — | **音声エンジンは全て 32 ビット PE** |

`Win32Service.exe` のメタデータ文字列には `AquesTalk`×6、`AquesTalk2`×1、`音声`×14 がある（UTF-16 出現数の実測）。`Win64Service.exe` に AquesTalk 参照はない。つまり **Win32Service.exe は AquesTalk 合成の 32 ビットブリッジ**であり、x64 エディタ本体はこの子プロセス経由でのみゆっくり音声を合成できる。

## 観測済みの障害との接続

隔離 GUI 試験で本ブリッジプロセス（32 ビット .NET → Wine Mono x86）は、起動時 / 追加時に `wow64cpu.dll+0x1139` / read `0x4ecd` で異常終了した（[WoW64 実測](gui-dialogue-save-ab-2026-12-06.md)）。原因境界は **32→64 ビット ljmp が 32 ビットモード（CS=0x0107）のまま Wine の 64 ビット移行コードを実行する** ことで、Wine Mono x86 の初期化でのみ成立する（自作ネイティブ x86 対照 9 種は全部成功、libmono をネイティブホストから直接ロードしても再現、winedbg では呼び出し元 `libmono-2.0-x86+0x2640d2` を確認）。

## 合成トリガの実測（2026-12-06 続き）

隔離 GUI（`gui-synthesis-round18.log`）で、Character settings ダイアログ（Voice = `AquesTalk1 / 女性1`）の音声確認ボタン（▶）を押した結果を観測した:

1. ▶ クリック直後に **`YukkuriMovieMaker.Win32Service.exe` が新規起動**（`NtCreateUserProcess` pid 02b4/02b8、`handles 0x938/0x940`）。
2. そのプロセス（thread 02b8）が Wine Mono 初期化中に `c0000005` → Mono の `Native Crash Reporting` → `raise (22)` で終了。
3. `AquesTalk` のロードは 0 件（Mono 初期化が完了せずエンジンに届かない）。

つまり **合成トリガが 32 ビットブリッジを都度起動し、都度この障害で落ちる** ことが GUI 上で因果ごと実測された。起動時の 2 crash に加えて、合成のたびに再現する。

## 台詞追加（Add）への波及（2026-12-06 続き）

隔離 GUI（`gui-synthesis-round19.log`）で、台詞入力 → **Add クリック** の観測を追加した:

1. 起動時のブリッジ spawn は 1 回（crash 済み、`AquesTalk` ロード 0）。
2. **Add クリックの 3 秒以内にブリッジが再起動**（`NtCreateUserProcess` pid 02ac/02b0、▶ と同一のハンドルパターン）。
3. 再起動したプロセス（thread 02b0）が同じ `wow64cpu+0x1139`（本実行ではベース `0x7BE00000`）で crash → `Native Crash Reporting` → `raise (22)`。
4. 異常終了バックアップは、台詞送信 + Add を行った **3 つの別セッション（19:23/20:58/21:01）のいずれも items: 0**（各 20,553 bytes、入力のみの対照と同サイズ）。

つまり **Add（台詞アイテム追加）も音声合成を伴う処理であり、crash するブリッジに依存してアイテム追加が完了しない**。これが「台詞入力後の Ctrl+S 無応答」「タイムラインに項目が出ない」の実体で、3 つの症状（追加後の保存無応答・項目なし・合成無音）が **同一根（WoW64 Wine Mono x86 crash）** に収束する。保存が block される正確な機構はまだ推定のまま分離できていない。

したがって **GUI 音声合成（AquesTalk）は、本 WoW64/Mono 障害が未修復の間は成立しない**。エディタ本体（x64）や headless `--encode` は影響を受けない（合成を呼ばないため出力は無音）。

## 判定

- `core.voice.aquestalk1` の現状判定を `unsupported` → `fail` に更新する。根拠は上記のブリッジクラッシュ実測と依存分析で、GUI 合成の全経路通過は未実施のまま明記する。
- WoW64/Mono 障害の修復または回避は、音声合成ゲート（GUI トリガ）の必須前提になる。エディタ本体の保存・書き出しには直接影響しない。
- YMM4 バイナリ・ランタイム・DMG は変更していない。本分析はハッシュ照会とメタデータ読み取りのみ（逆コンパイルなし）。