# 製品ランタイム wine-11.0-dxmt-e55ad281-patchset6 の統合 — 2026-12-07 JST

対象: Mac Studio M3 Ultra / macOS 27.2.1。Wine ソース正本は pin `db11d0fe6a169c457e23d007e20404643d067aa8` + プロジェクトパッチ 0002/0003/0004 適用済み + 0005（`patches/0005-wine-d2d1-command-list-fixup.patch`、PM が 2026-12-07 に `patch -p1` で適用、`dlls/d2d1/command_list.c` に `d2d_command_list_fixup_pointers` が存在することを確認）。YMM4 本体・ライセンス対象物は未変更。実装・検証は runtime-integration Worker、git commit/push は未実施（PM 担当）。

## 1. d2d1.dll の再ビルド（再現手順）

- スクリプト: `YMM4M-mac27-work/ym27-fix4/patchset6-build/build-d2d1-patchset6.sh`、ログ `build-d2d1-patchset6.log`、ハッシュ表 `SHA256SUMS-d2d1.txt`。
- 手順: round21 の `build-d2d1-fixup-only.log` のコマンドを正本ツリー由来に置き換えて再実行。正本ツリーの `dlls/d2d1/*.c` **15/17 全 .c ファイル**（tests を除く 15 ファイル）を `x86_64-w64-mingw32-gcc`（Homebrew GCC 16.2.0）で再コンパイルし、同じ winegcc リンクコマンド（静的インポートライブラリと `dlls/d2d1/version.res` は再利用）で `d2d1.dll` を再リンク。ツリー全体の `make` は意図的に実行していない（wow64 実験オブジェクトの混入回避・時間短縮）。
- `-I` 方針: 正本ツリーの `include/` は `.idl` と非生成ヘッダのみで、`d2d1.h`/`config.h` 等はビルドツリーの widl/configure 生成物。このため、round21 コマンドのうち wow64 実験ソースコピー（`wow64-thunk-ab/source`）を指していた `-I` とソースパスを正本ツリーへ向き直し、生成ヘッダ用のビルドツリー `-Iinclude` は先頭に温存。コンパイル済み .c はすべて正本ツリー。

| 産物 | 値 |
|---|---|
| 新 d2d1.dll サイズ | 6,079,278 B（旧 round21 dll と同一サイズ） |
| 新 d2d1.dll SHA-256 | `64efc5cc6166955caf590848abffd43c3025edee356609da6802227d0739e6e3` |
| 旧 round21 dll SHA-256 | `74b0bb0c267a5bcc3caa2279a8a1ec7213f2a4a60cb82fa6ff382ace88b4b2bd`（`patchset6-build/round21-d2d1.dll` に比較用保存） |
| 差異 | 非バイト一致。`-gdwarf-4 -g` のデバッグ情報に埋め込まれるソースパスが wow64 コピー→正本ツリーに変わったことに由来（コードは同一ソース・同一コンパイラ）。バイト一致は要求していない |
| command_list.o | `0defb8ce538d19cfa02a8433246431a927bde17ce60473660142b1dfa466551d`（他 14 個の .o は `SHA256SUMS-d2d1.txt`） |

## 2. ランタイムストア構築

- `runtime-store/versions/wine-11.0-dxmt-e55ad281-patchset6/` を patchset5 の完全コピーとして作成（`cp -Rc`、APFS clone）。**patchset5 は削除していない**。
- 統合スクリプト `patchset6-build/integrate-patchset6.py`（冪等、再実行可）、ログ `integrate-patchset6.log`。

### (a) d2d1.dll 差し替え — x64 専用の明記

`lib/wine/x86_64-windows/d2d1.dll` を新ビルドに差し替え。**このランタイムは x64 専用であり、ストアには i386-windows 側の d2d1（および全 DLL）は元から存在しない**: `ymm4m-runtime.json` の files は 9 キー（`bin/wine`、`lib/wine/x86_64-unix/winemac.so`、`lib/wine/x86_64-unix/winemetal.so`、x86_64-windows の d2d1/d3d10core/d3d11/dxgi/winemetal/dwrite）。i386 側は「現状維持」ではなく「構成対象外」。

### (b) GStreamer 同梱（実ディレクトリ・依存閉包）

`lib/wine/x86_64-unix/qa-gstreamer-libs/` を **実ディレクトリ**（A/B の symlink ではない）として作成。gstreamer 公式 1.28.2 universal pkg（展開済み `ym27-fix4/gstreamer/sdk`、pkg SHA-256 は [audio A/B 証跡](audio-gstreamer-ab-2026-12-06.md) 参照）から:

- `winegstreamer.so` の `otool -arch x86_64 -L` 依存の再帰閉包 + `plugin-min` の動作確認済み 8 プラグイン（coreelements / typefindfunctions / audioparsers / audioconvert / audioresample / wavparse / playback / mpg123。plugin-min は sdk とバイト一致を確認）。
- 閉包計算は各 dylib の `@rpath` 依存を sdk/lib で基底名解決して再帰（全 dylib の依存も閉包）。**25 dylib**（8 プラグイン + 17 コア/依存: libgstreamer/libglib/libgobject/libgstbase/libgstaudio/libgstvideo/libgsttag/libintl.8/libz.1/libgio/libgmodule/libpcre2-8.0/libffi.7/liborc-0.4.0/libgstpbutils/libgstriff/libmpg123.1）、**合計 31,879,712 B**。一覧（バイト数・SHA-256 先頭16・rpath 要否）は `patchset6-build/qa-gstreamer-libs-table.md`。
- 外部依存は `winegstreamer.so` の `@rpath/ntdll.so` のみ（既存 rpath `@loader_path/` で x86_64-unix 直に解決。gst 閉包外として記録）。
- **STORE/lib 影の回避（実測）**: ランタイム自身の `lib/` に `libintl.8.dylib` / `libz.1.dylib` が存在する。sdk 由来 dylib が持つ元 rpath `@executable_path/../lib` は製品配置では STORE/lib を指し、sdk 版ではなくランタイム版を拾う影が発生し得た（検証で実検出）。対策としてコピー dylib の既存 rpath を全削除し `@loader_path/` のみへ正規化した（19 本が rpath 追加/正規化 + ad-hoc 再署名、残り 6 本は @rpath 依存なし）。A/B では sdk 相対 rpath が先に解決していたため顕在化しなかった差異。
- 閉包検証: qa-gstreamer-libs 内 25 ファイルの `@rpath` 依存 100 件を dyld 方式の first-match 解決で検査し、**すべて qa-gstreamer-libs 内で解決**。winegstreamer.so の gst 閉包メンバーも同様。

### (c) rpath と署名

- `install_name_tool -add_rpath '@loader_path/qa-gstreamer-libs'` を `lib/wine/x86_64-unix/winegstreamer.so` へ適用（既存 rpath `@loader_path/` と `/Library/Frameworks/GStreamer.framework/Libraries` は温存。framework 不在ホストでは第3 rpath が使われる）→ `codesign --force --sign -` で ad-hoc 再署名。
- 再署名対象は winegstreamer.so と rpath を変更した 19 dylib のみ。`codesign --verify` を全変更ファイルに実行し通過。`codesign -dv` で ad-hoc 署名を確認。

### (d) ymm4m-runtime.json

- `lib/wine/x86_64-windows/d2d1.dll` の値のみ `bd413f45…` → `64efc5cc…` に更新。**schema 1 のまま、キー集合は 9 キーから変更なし**。統合後、9 ファイルすべての実物 SHA-256 が manifest と一致することを確認。

## 3. ランチャーとリポジトリ正本

- `tools/run-ymm4.sh`: `<runtime>/lib/wine/x86_64-unix/qa-gstreamer-libs` が存在するランタイムのときだけ `GST_PLUGIN_SYSTEM_PATH_1_0=<同dir>` と `GST_REGISTRY_FORK=no` を env -i に追加。既存の allowlist（HOME/USER/…/WINEPREFIX/WINEDEBUG/WINEDLLPATH/WINEDLLOVERRIDES）と `arch -x86_64` 起動構成は不変。`sh -n` 合格。
- `runtime.lock.json`: `wine.commandListFixupPatch: patches/0005-wine-d2d1-command-list-fixup.patch` を追加、`graphics.candidateD2d1CommandListFixupSha256: 64efc5cc…` と注記を追加。既存 `candidateD2d1Sha256: bfd7d57f…`（variant 1 の記録）は温存し variant 構成と矛盾しない形。
- `compatibility/ymm4-releases.json`: `runtimeProfile` を 5 箇所とも `wine-11.0-dxmt-e55ad281-patchset6` に更新（patchset5 残存 0 件）。
- `app/YMM4M/Runtime/RosettaWineBackend.swift`: `verifiedRuntimeVariants` に第3 variant を追加 = 第2 variant のハッシュセットのうち `d2d1.dll` のみ `64efc5cc…` に差し替え。`winemacLoadableHash 265c7ec2…` は不変。schema 1 の `validateCleanRuntime` はこの第3 variant で patchset6 ストアを受理（contract tests と fixtures 実行で実証）。

## 4. headless 検証（AC2、すべて patchset6 ランタイム）

専用 prefix コピー `ym27-fix4/patchset6-verify/prefix`（d2d1-trace-run/prefix のコピー、`M:` は `patchset6-verify/media` に付け直し）と editor コピー（exe SHA-256 `9459c62b54eab07d320c5484a86998a5bf6387f52ae84f524f34474e28904f91` を変更なしで確認）を使用。`YMM4M_WINE=<patchset6>/bin/wine`、WINEDEBUG 既定 `-all`（trace なし）、起動は `tools/run-ymm4.sh`（GStreamer env は自動付与）。スクリプト `patchset6-verify/verify-patchset6.sh`、ログ一式 `patchset6-verify/logs/`。書き出し設定 `FFmpegVideoFileWriterSettings.json` は Width 1920 / Height 1080 / FPS 60 / Hz 48000 / Length 60（全0でない）を prefix 側 editor 設定で確認済み。

| 項目 | 出力 SHA-256 | 結果 |
|---|---|---|
| (a) `qa-h-orig.ymmp` | `0aaae189816bf75db12a33bcd2c02cc8b48d09c829e63297cb7678fffcb147f5` | **round21 fixup 出力とバイト一致**。frame 30/90/200 を `shots/ym27-p6-glyph-frame{30,90,200}.png` に抽出。frame90/200 は round21 の既知正常 frame（`d2d1-trace-run/new-frame{90,200}.png`）とバイト一致。frame90 の Worker 目視では「日本語テストあいうえお」全文字が白塗り＋赤輪郭の正字形（テ/ト の白塗り四角 box なし）。**vision による最終確認は PM 担当** |
| (b) `only-wav.ymmp` | `99b48b6c576119fb4cdc1d7c7c2c1f4603368580edd621451efc40230e9b4540`（A/B 参照とバイト一致） | volumedetect **mean −17.8 dB / max −14.5 dB**（期待 ≈ −17.8/−14.5）。−91 dB の無音ではない。ログ `logs/volume-p6-only-wav.log` |
| (c) `only-mp3.ymmp` | `34c2c43052275ff84414a9d73070812de7c07a359a905505cba02a539083476b`（A/B 参照とバイト一致） | volumedetect **mean −17.8 dB / max −14.7 dB**（期待 ≈ −17.8/−14.7）。非退行。ログ `logs/volume-p6-only-mp3.log` |
| (d) `qa-j-5char.ymmp` | `79ca4f313ad9fcfd685cc3fbab28a866e9151bfa9ab5cf679ecec1a3a390752a` | **リファレンスとバイト一致**（fixup が出力を一切変えない経路の再確認）。frame 90 を `shots/ym27-p6-j5char-frame90.png` に抽出 |

エンコードは 4 本とも exit 0。4 出力すべてが 2026-12-06 の A/B・round21 の参照とバイト一致した（決定論的再現）。

## 5. ゲート実測（すべて 2026-12-07 実行、YMM4M/ で）

| ゲート | 結果 |
|---|---|
| `python3 tools/validate-runtime-lock.py` | 合格（pinned YMM4 archive/executable hashes validated） |
| `python3 tools/validate-bootstrap-lock.py` | 合格（8 pinned sources, 8 mirrors） |
| `python3 tools/validate-compatibility.py` | 合格（21 compatibility features validated） |
| `python3 -m unittest discover -s tests/unit` | 36 tests OK |
| `swift run -c release YMM4MContractTests` | passed（bundled GStreamer 検出の新契約含む） |
| `tools/run-runtime-fixtures.sh`（`YMM4M_WINE=<patchset6>/bin/wine`、専用 prefix `patchset6-build/fixtures-prefix` を `tools/create-prefix.sh` + `tools/setup-prefix-from-runtime.sh` で作成） | **8 fixtures passed、compute iterations 100/100**（dwrite fallback は Noto Sans CJK JP mapping、japanese fixture も pass） |
| `sh -n tools/run-ymm4.sh` / `git diff --check` | いずれも合格 |

## 6. current 切替と残作業

- 全ゲート緑後、`runtime-store/current` を `versions/wine-11.0-dxmt-e55ad281-patchset6` へ切替（patchset5 は温存）。切替直後の `current/lib/wine/x86_64-windows/d2d1.dll` は `64efc5cc…` を確認。
- 残作業（PM 担当）: frame 画像の vision 確認、evidence/features.yaml/STATUS/CHANGELOG/HANDOFF の更新、git commit/push、DMG 再作成。
- 本証跡の範囲外: 音声合成（TTS）、GUI 再生、WAV 以外のデマルチプレクサ（MP4 等）、公式 GStreamer インストーラーのシステム導入。GStreamer 同梱は 8 プラグイン限定（`wav_byte_stream_plugin_factory_CreateInstance Unsupported demuxer` 警告は有音条件でも出る既知の非致命、[audio A/B 証跡](audio-gstreamer-ab-2026-12-06.md)）。
