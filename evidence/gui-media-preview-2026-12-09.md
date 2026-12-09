# 音声合成を使わないメディアのプレビュー（2026-12-09 JST）

対象: Mac Studio M3 Ultra / macOS 27.2.1、YMM4 4.57.0.1 Standard（公式 exe SHA-256 `9459c62b54eab07d320c5484a86998a5bf6387f52ae84f524f34474e28904f91`）、Wine 11.0 / DXMT `wine-11.0-dxmt-e55ad281-patchset6`。作業の基準 `7a1e147`。実行担当 Main。既存の試験用 prefix、ホーム、エディタのコピーを使い、YMM4 バイナリは変更せず、ユーザープロジェクトには触れていない。

## 目的と入力

以前の字幕プロジェクトで見えた「▶ を押すと即座に終端」と、音声合成を使わないファイルの再生を分けて測る。書き出しが有音であることと、画面の再生が進むこと、実際の出力音が聞こえることは別に判定する。

| 入力 | テスト素材 | プロジェクトの SHA-256 |
|---|---|---|
| 動画のみの配置 | 12秒の H.264 (640×360/30 fps) + AAC (48 kHz mono)、赤→緑→青が4秒ずつ。素材 `8dc1095e72b1e2aaa02f4dc6d1594e9058cba589528d2a31eff0e4beed4ffddc` | `bb6e1cd2c23c8422febbdd0c05bead7a61cbfc378edc1d4b0e9979b79d5d214c` |
| WAV のみの配置 | 12秒の 440 Hz PCM (48 kHz mono/s16le)。素材 `67b255a40047afa7b6ac320d638a10ee923eb8e24600f4b9d7688edcc91649ff` | `86f68ba561e0340c656a9d7479910fa4320739ba2b75771a5f4417da349bd49e` |

素材をローカルで生成し、テスト用の既存プロジェクトから VideoItem または AudioItem 1個だけを残して `C:\PreviewQA` に配置した。VoiceItem は置いていない。M: の既存試験素材は変更しなかった。試験ハーネスは `YMM4M-mac27-work/ym27-fix4/preview-media-run.sh`。対象ウィンドウだけを撮影し、画面を目視し、Apple Vision でも下部の時刻とフレーム位置を照合した。

## 結果

| 条件 | 実測 | 判定 |
|---|---|---|
| MP4 を File > Open | ファイル選択後約31秒で Esc を1回送信し、ヘルパーの終了コードは0。読込画面と無効なメイン窓は観測終了まで残った（読込待ち上限110秒および追加確認）。画面は `Untitled`・`0 / 1`。 | 読込を通過せず、再生は未到達。Esc の入力イベント送信成功はダイアログが処理した証拠ではない。 |
| 同じ MP4 プロジェクトを起動引数で開く | 起動後に Loading 窓が出現。約96秒で Esc を送信したが、120秒の起動待ちでメイン窓は操作可能にならなかった。 | 別経路でもこの素材の再生は未到達。動画デコーダの不具合とは断定しない。 |
| WAV プロジェクトを起動引数で開く | 読込完了。開始前は `qa-preview-wav`、`00:00:00.00 / 00:00:12.00`、`0 / 720`。▶ を1回押すとボタンが一時停止アイコンに変わったが、直後から約15秒後まで全9回の撮影で時間 `00:00:00.00` と位置 `0 / 720` のまま。6秒・15秒の画像を目視で確認。 | **この WAV プロジェクトでは再生位置が進まない。** 音声合成トラックはない。実際の出力音は測定せず、無音・無出力や根本原因は未判定。 |

一次記録（作業領域内）:

- `YMM4M-mac27-work/ym27-fix4/isolation/media-preview-video-1-p.log` L87・L190–210、`shots/media-preview-video-1-hang.png`。
- `YMM4M-mac27-work/ym27-fix4/isolation/media-preview-video-2-p.log` L192–201。
- `YMM4M-mac27-work/ym27-fix4/isolation/media-preview-wav-2-p.log` L35・L41–52、`shots/media-preview-wav-2-play-before.png`・`shots/media-preview-wav-2-play-6.png`・`shots/media-preview-wav-2-play-15.png`。
- WAV 初回はテスト生成時の文字列検査が過剰に反応し、YMM4 未起動。検査をパス値とアイテムの型に分けた。上表の WAV は修正後の独立試験。

## WAV と MP3 の比較（同じ音源から生成）

同じ 440 Hz / 48000 Hz の12秒音源から、PCM の `signal.wav` と MP3 の `signal.mp3`（48 kHz / mono）を作り、独立した prefix で起動引数から開いた。WAV の素材 SHA-256 `67b255a40047afa7b6ac320d638a10ee923eb8e24600f4b9d7688edcc91649ff`、MP3 は `a03e6b05d68bb6e7665a7509c08cbc29eff98b7f21412ccd13d3cc96efc4393a`。プロジェクトは `VideoInfo` 720フレーム / 12秒、AudioItem 1個だけ。

| 観測 | WAV | MP3 |
|---|---|---|
| プロジェクト読込 | 74秒で完了 | 69秒で完了 |
| ▶ 直後（ボタン状態） | 一時停止アイコン | 一時停止アイコン |
| 再生後の位置（Vision 9枚） | 全9枚が `00:00:00.00` / `0 / 720` | `21` → `97` → `209` → `320` → `426` → `579` → `692 / 720` と前進 |
| 15秒後の実写 | 0/720（Main が目視確認） | 11.53秒・692/720（Main が目視確認） |
| 再生中の音声 API トレース | `render_GetBuffer` 1回のみ。放出0回・ストリーム開始0回 | ストリーム開始1回、取得179回、放出178回 |
| 再生中のクロック問い合わせ | YMM4 側の問い合わせは400回（位置が進まない） | 200回 |

再生クリック直前に `WINEDEBUG` で音声チャンネルの記録を取り、クリック前後の記録範囲を分類した。記録の出力は `YMM4M-mac27-work/ym27-fix4/isolation/media-preview-wav-3-wine.log`、同 `media-preview-mp3-3-wine.log`。対象窓の撮影は `shots/media-preview-{wav,mp3}-3-play-{0,1,2.5,4,6,8,10,13,15}.png`。

**分かったこと**: 音声出力装置の経路（WASAPI 共有モード）は同じ構成で動作する。別途、既定の再生デバイスに対して、共有モード・イベント通知・48000 Hz / 32bit / 2チャンネルの初期化とストリーム開始を試す小さい Windows コントロールを作り、無音のバッファを19回送出してクロックが2秒以上進むことを確認した（`YMM4M-mac27-work/ym27-fix4/preview-wasapi-1/control.log`）。YMM4 自身の初期化も同じ 48000 Hz / 32bit float / 2チャンネルを使っていた。

MP3 はその経路でストリームが開始・送出されている。**WAV では YMM4 側がストリームを開始しておらず、位置が進まない。** output device の異常ではなく、WMMediaStream または YMM4 の WAV 固有の再生準備段階の差分が疑われる。YMM4 の実装を読んでいないため断定しない。WAV の書き出し経路は音声入りで通るため、WAV のデコードそのものは export 側で成功している。

## 次の比較

再生経路を切り分けるには、同じ長さと信号の WAV を PCM 形式（量子化・チャンネル・周波数、WAVE_FORMAT_PCM と IEEE float、`IsWaveformEnabled` の有無）で段階的に変え、開始までの有無と位置の前進を比較する。MP4 の再生確認は、同じ止まり方の再試行ではなく、空の編集画面から動画を取り込む別経路で再開する。今回の結果から Wine や YMM4 を推測で変更していない。
