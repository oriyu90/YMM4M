# silentAudioNotice のバンドル GStreamer 検出 — 2026-12-07 JST

対象: `app/YMM4M/Diagnostics/HostCompatibility.swift` の `silentAudioNotice`。背景は [音声 A/B 証跡](audio-gstreamer-ab-2026-12-06.md)（`/Library/Frameworks/GStreamer.framework` 不在ホストで WAV 書き出しが −91 dB 無音、MP3 は有音）と [patchset6 統合証跡](runtime-patchset6-integration-2026-12-07.md)（GStreamer をランタイム同梱へ移行）。実装・検証は runtime-integration Worker。フレームワーク検出のテストは [YMM4MContractsTests.swift](../tests/contracts/YMM4MContractsTests.swift) `testSilentAudioNotice`。

## 変更前（v1.0.8、フレームワーク存在のみ）

```swift
public static func silentAudioNotice(
    frameworkAvailable: Bool = FileManager.default.fileExists(atPath: gstreamerFrameworkPath),
    language: CoreLanguage = .current
) -> String? {
    guard !frameworkAvailable else { return nil }
    // 既定メッセージ: 標準の場所に GStreamer が無い → WAV 無音の恐れを告知
}
```

判定は `/Library/Frameworks/GStreamer.framework` の存在のみ。patchset6 のように GStreamer をランタイム同梱した場合、framework が無くても WAV は有音なのに**誤報警**になる（patchset6 ストア + framework 不在の実機で常に警告が出る状態だった）。

## 変更後（ランタイム同梱を第2の成立条件に追加）

1. **新検出関数**:
   ```swift
   public static func bundledGStreamerAvailable(runtimeRoot: String) -> Bool
   ```
   `<root>/lib/wine/x86_64-unix/qa-gstreamer-libs/` が実ディレクトリとして存在し、必須集合 `bundledGStreamerRequiredLibraries` の 9 dylib（`libgstreamer-1.0.0.dylib`・`libglib-2.0.0.dylib`・`libgobject-2.0.0.dylib`・`libgstbase-1.0.0.dylib`・`libgstaudio-1.0.0.dylib`・`libgstvideo-1.0.0.dylib`・`libgsttag-1.0.0.dylib`・`libintl.8.dylib` のコア + WAV デマルチプレクサの `libgstwavparse.dylib`）が**実在**するかを見る。実統合で配置した必須集合と一致（[統合証跡 §2(b)](runtime-patchset6-integration-2026-12-07.md)）。空文字列・未存在は false（fail-closed）。
2. **`silentAudioNotice` に注入パラメータ**:
   ```swift
   public static func silentAudioNotice(
       frameworkAvailable: Bool = FileManager.default.fileExists(atPath: gstreamerFrameworkPath),
       bundledGStreamerAvailable: Bool = false,
       language: CoreLanguage = .current
   ) -> String?
   ```
   - `frameworkAvailable == true` → これまでどおり nil。
   - framework が無くても `bundledGStreamerAvailable == true` → nil（誤報警の解消）。
   - framework も bundled も無い → 従来どおりの通知（文面不変）。
   - 既定引数 `bundledGStreamerAvailable = false` により、既存シグネチャで呼ぶ呼び出し元の挙動は**完全に不変**。
3. **呼び出し元**: `app/YMM4M/App/YMM4MApp.swift` の 3 箇所（状態チェックの settings ゲート、launch 後の project open 経路、launch 後の通常経路）で `HostCompatibility.bundledGStreamerAvailable(runtimeRoot: effectiveRuntimeRootPath)` を渡す。`effectiveRuntimeRootPath` は既存の導出（`YMM4M_RUNTIME` → `YMM4M_WINE` の親親 → 設定値）をそのまま使用。
4. **テスト**: `tests/contracts/YMM4MContractsTests.swift` `testSilentAudioNotice` に temp fixture ケースを追加（**実在パスに依存しない**）: 空ルートで false / ディレクトリ無しで false / 部分的な dylib 配置で false / 必須 9 dylib を配置すると true / bundled 検出時に通知が nil / 既定引数のままだと通知が出る。

## テスト結果（2026-12-07 実測）

| 確認 | 結果 |
|---|---|
| `swift build -c release`（全ターゲット） | Build complete |
| `swift run -c release YMM4MContractTests` | passed（拡張した `testSilentAudioNotice` を含む契約一式） |
| `python3 -m unittest discover -s tests/unit` | 36 tests OK |
| 実機での誤報警解消の根拠 | patchset6 ストアは `qa-gstreamer-libs/` に必須 9 dylib を同梱（[統合証跡 §2(b)](runtime-patchset6-integration-2026-12-07.md)）→ `bundledGStreamerAvailable(runtimeRoot: <patchset6>)` は true。framework は本ホストに不在（`/Library/Frameworks/GStreamer.framework` 無し、A/B 証跡どおり）→ 変更後は通知なし。旧ロジックなら「framework 無し」で通知だった。headless 実測として同ランタイムでの WAV 書き出しが mean −17.8 / max −14.5 dB の有音（統合証跡 §4(b)） |

## 範囲と限界

- 必須集合は「winegstreamer のリンク依存コア + WAV デマルチプレクサ」の固定 9 ファイルの存在確認であり、デコーダの健全性（実際にデコードが成功するか）は検証しない。従来の framework 検出と同じ強度。
- 通知文言は変えていない。bundled が有効な場合は通知自体が出ないため、文言内の framework パス表示が実態とずれるケースは無い。
- `bundledGStreamerRequiredLibraries` の集合は実統合の閉包（25 dylib）から winegstreamer 直依存 + wavparse を選んだもの。将来 winegstreamer の直依存が増えた場合は更新が必要（fail-closed ではなく誤検出方向には倒さない設計: 過不足時は bundled=false とみなし、framework 不在なら通知が出る）。
