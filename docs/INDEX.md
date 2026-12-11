# ドキュメント索引（INDEX）

YMM4M の保守文書・設計資料・記録の入口です。
最終更新: 2026-12-11（保守ラウンド・commit `8a716d1` 以降の整理を含む）

## 1. まず読む3つ（状態の正本）

| 読みたいこと | ファイル |
|---|---|
| いま何が動いて何が動かないか（人間向け現況） | [STATUS.md](../STATUS.md) |
| 機械可読の判定（22項目の正本） | [compatibility/features.yaml](../compatibility/features.yaml) |
| 変更の履歴 | [CHANGELOG.md](../CHANGELOG.md) |

## 2. 開発者向けの必読

| ファイル | 内容 |
|---|---|
| [AGENTS.md](../AGENTS.md) | リポジトリの規則（順守必須） |
| [COMMON_RULES.md](../COMMON_RULES.md) | 共有する判断・確認済み事実・現在の構成 |
| [NEXT_SESSION_HANDOFF.md](../NEXT_SESSION_HANDOFF.md) | 次セッションへの引き継ぎ（**新着が上**） |
| [NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md](../NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md) | 全面監査・release-ready の手順書 |
| [README.md](../README.md) | プロジェクト概要・導入の入口 |
| [docs/MAC_SETUP.md](MAC_SETUP.md) | Mac での導入・起動・`.ymmp` を開く手順（利用者向け） |
| [COMPATIBILITY.md](../COMPATIBILITY.md) | 互換性のまとめ |
| `YMM4M 開発仕様・検証・実装手順書 完全版.md` | 仕様と検証手順の完全版 |

## 3. 設計資料（docs/）

| ファイル | 内容 |
|---|---|
| [docs/ARCHITECTURE_MAINTENANCE.md](ARCHITECTURE_MAINTENANCE.md) | ownership・pin 更新・UI・回帰・release 運用 |
| [docs/RUNTIME_BOOTSTRAP_DESIGN.md](RUNTIME_BOOTSTRAP_DESIGN.md) | 自動取得・hash 検証・build・stage・prefix の設計 |
| [docs/UPDATE_COMPATIBILITY_AUDIT.md](UPDATE_COMPATIBILITY_AUDIT.md) | runtime/prefix/YMM4 更新耐性・残る制約 |
| [docs/GPU_EXPECTATIONS.md](GPU_EXPECTATIONS.md) | GPU の役割分担（ソフトウェア描画と Metal） |
| [docs/WIN32SERVICE_INVESTIGATION.md](WIN32SERVICE_INVESTIGATION.md) | 音声合成ブリッジの調査 |

## 4. 証跡（evidence/・追記のみ・日付で並ぶ）

主要なもの（最新順）:

| 証跡 | 内容 |
|---|---|
| [evidence/gui-media-preview-2026-12-09.md](../evidence/gui-media-preview-2026-12-09.md) | **GUI プレビュー（音声・動画）**。形式比較・セッション依存・Tier A の実測・効果/クリップボード |
| [evidence/gui-project-open-hang-2026-12-07.md](../evidence/gui-project-open-hang-2026-12-07.md) | **File > Open の停滞**。5層切り分け・Esc 回避策・単発/無入力対照・ダンプ解析 |
| [evidence/runtime-patchset6-integration-2026-12-07.md](../evidence/runtime-patchset6-integration-2026-12-07.md) | patchset6 ランタイム統合（欠字修正・GStreamer 同梱） |
| [evidence/d2d1-command-list-fixup-2026-12-06.md](../evidence/d2d1-command-list-fixup-2026-12-06.md) | 欠字の根本原因と修正パッチ |
| [evidence/audio-gstreamer-ab-2026-12-06.md](../evidence/audio-gstreamer-ab-2026-12-06.md) | WAV 無音と GStreamer による回復 |
| [evidence/gui-dialogue-save-ab-2026-12-06.md](../evidence/gui-dialogue-save-ab-2026-12-06.md) | ダイアログ・保存・WoW64 境界 |
| [evidence/win32service-aquestalk-2026-12-06.md](../evidence/win32service-aquestalk-2026-12-06.md) | 音声合成ブリッジの crash（`wow64cpu+0x1139`） |
| [evidence/ymm4-4.57-macos272-2026-11-28.md](../evidence/ymm4-4.57-macos272-2026-11-28.md) | 4.57 / macOS 27.2.1 の監査 |

全文は `evidence/`（121本・Git 管理）。

## 5. 法務・ライセンス

| ファイル | 内容 |
|---|---|
| [LEGAL-AUDIT-v1.0.8.md](../LEGAL-AUDIT-v1.0.8.md) | 最新の公開レベル判定 |
| [LICENSE_MATRIX.md](../LICENSE_MATRIX.md) / [licenses/](../licenses) | 同梱物の license |
| [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md) | 第三者 notices |
| `YMM4M ライセンス監査・実装判断指示.md` | **リリース直前まで開かない**（ユーザー指示で保留） |

## 6. 作業領域（Git 管理外・作業マシンの中だけ）

| 場所 | 内容 |
|---|---|
| [作業フォルダの整理と復元手順](../../YMM4M-mac27-work/ARCHIVE-PLAN.md) | ローカル資産・復元時の注意 |
| [アーカイブ目録](../../YMM4M-mac27-work/ARCHIVE-MANIFEST.txt) | 主要資産の SHA-256・サイズと退避先対応 |
| `../YMM4M-mac27-work/ym27-fix4/` | 試験ハーネス（`round28-hang-probe.sh`・`preview-media-run.sh`・`gui-flock.sh` 等） |
| `../YMM4M-mac27-work/ym27-fix4/isolation/` | 基準の隔離環境（prefix・editor・home・メディア・一次ログ） |
| `../YMM4M-mac27-work/ym27-fix4/archive/` | 移した実行クローンとビルド（ローカル原本・復元用） |
| `../YMM4M-mac27-work/runtime-store/` | build した Wine/DXMT（current→patchset6） |
| `../shots/` | 画面証跡（Git 不入） |
| `../.agent-state/ym27-fix4/` | 調査の一次記録（`*-findings.md`・`pm-final.md`・`main.md`） |

## 7. 記録の書き方（変えないこと）

- 状態は `STATUS.md`（人間向け）と `compatibility/features.yaml`（機械向け）の**両方**を更新する。
- 互換性の主張には**再現条件・入力・出力・ハッシュ・回数**を書く。推測は「推測」と明記する。
- 過去の成功で現在の失敗を上書きしない。新しい失敗は現状を失敗へ更新する。
- 証跡は `evidence/` に**追記**（日付入りファイル名）。画面は `shots/` に保存し Git には入れない。