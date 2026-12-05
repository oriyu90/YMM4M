# WAV / MP3 ファイル音声の隔離 A/B — 2026-12-06 JST

対象: Mac Studio M3 Ultra / macOS 27.2.1 (26B131) / Wine 11.0 DXMT patchset5 / 公式 YMM4 4.57.0.1 Standard（exe SHA-256 `9459c62b54eab07d320c5484a86998a5bf6387f52ae84f524f34474e28904f91`）。既存の v1.0.8 の警告と [従来の原因記録](w1-stop-conditions-2026-12-03.md) は、WAV の観測を他のファイル形式へ一般化していた。以下が現時点の実測。

| 1回ずつ、同一の音源 | AAC 平均 / 最大 | 0.5〜1.5 秒の 8 kHz・mono PCM | 判定 |
|---|---:|---:|---|
| WAV、従来ランタイム・GStreamer なし | −91.0 / −91.0 dB | RMS 0、正方向ゼロ交差 0 | 無音 |
| WAV と同じ音源を MP3 に変換、従来ランタイム・GStreamer なし | −17.8 / −14.7 dB | RMS 0.129454、同 440 | 有音・入力トーン一致 |
| WAV、作業用ランタイム＋GStreamer 1.28.2 | −17.8 / −14.5 dB | RMS 0.129273、同 439 | 有音・入力トーン一致 |

入力の正方向ゼロ交差は 439、RMS 0.258937。全出力 H.264 + AAC 48 kHz stereo、`--encode` exit 0。音声入力以外は同一の AudioItem だけのテスト。音声合成、GUI 再生、その他のコーデックはこの表の対象外。MP3 はこの WAVの実用的な回避策だが、非可逆変換なので原本を残す。

## 再現範囲と根拠

- ワークスペース内の `YMM4M-mac27-work/ym27-fix4/isolation/` に専用 editor、Wine prefix、home、temp、media を準備（`M:` はこのテスト media のみ）。FFmpeg writer 設定は 1920×1080 / 60fps / 48kHz。`only-wav.ymmp` と `only-mp3.ymmp` は同じ AudioItem、元 WAV を `ffmpeg -c:a libmp3lame -q:a 2` で変換。`YMM4M/tools/run-ymm4.sh --encode 'M:\only-wav.ymmp' --output 'M:\baseline-wav.mp4'` と対応する MP3 コマンドにより対照を測定。
- [公式 universal runtime 1.28.2](https://gstreamer.freedesktop.org/data/pkg/osx/1.28.2/) を [公開 SHA-256](https://gstreamer.freedesktop.org/data/pkg/osx/1.28.2/gstreamer-1.0-1.28.2-universal.pkg.sha256sum) `964ff693002aaa69b2908f79967609b424ddc61210849e1afe5e8d8810f68b91` と照合。Apple Installer 署名なし（`pkgutil --check-signature` exit 1）、独立した detached signature の検証は未実施。`pkgutil --expand-full` のみ。インストーラーと同梱スクリプトは未実行。
- Wine ランタイムのコピー上だけで、`winegstreamer.so` に SDK ライブラリへの `@loader_path` 相対 rpath を追加し、ad-hoc 署名。x86_64 slice を確認。隔離した registry と `GST_PLUGIN_SYSTEM_PATH_1_0` を使用。全プラグインの初回読み込みは100秒で打ち切り。coreelements/typefindfunctions/audioparsers/audioconvert/audioresample/wavparse/playback/mpg123 の8種に絞り、同じ WAV と同じ editor/prefix で有音出力。ホストの Frameworks・元のランタイム・元の Wine prefix は変更していない。
- `isolation/{baseline-wav,baseline-mp3,gst-min-wav}{,-volume}.log` が生記録。重要な反証: `wav_byte_stream_plugin_factory_CreateInstance Unsupported demuxer, status 0xc000007a` は **WAV が有音になった条件でも出た**。この警告単体では失敗の判定に使えない。GStreamer 1.28.2 と `libgstwavparse.dylib` のロード、および入力と一致する AAC の PCM が陽性の根拠。
- 出力 SHA-256: 従来 WAV `ea0b6843cee7a8aa893570f7bef0ce793b51a0c2780b56d403c5222d8826e22c`、MP3 `34c2c43052275ff84414a9d73070812de7c07a359a905505cba02a539083476b`、GStreamer 付き WAV `99b48b6c576119fb4cdc1d7c7c2c1f4603368580edd621451efc40230e9b4540`。

この結果は開発用 A/B。公式インストーラーを使ったシステム導入、検証済み製品ランタイムへの統合、従来 DMG への反映、一般配布の合格を示さない。
