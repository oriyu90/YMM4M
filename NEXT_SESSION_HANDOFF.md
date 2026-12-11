# 次セッション完全引き継ぎ書

**再開時はここから:** [保守索引](docs/INDEX.md) → [最新状況](STATUS.md) → [作業環境の復元手順](../YMM4M-mac27-work/ARCHIVE-PLAN.md)。以下のラウンド記録は履歴であり、旧パスは目録で読み替える。開発用 DMG は公開版ではない。次に実機検証を再開する場合は、隔離環境でプレビューの音声出力と時間進行を別々に測定し、読込停止と音声合成の再現条件を維持する。公開・上流投稿は未実施。

## 0-S. 音声合成を使わない再生の実測（2026-12-09）

- [GUI メディア再生の証跡](evidence/gui-media-preview-2026-12-09.md): 4.57 Standard + patchset6。WAV のみの12秒プロジェクトは ▶ を押して一時停止アイコンに変わった後も15秒間 `0 / 720` で、音声 API トレースにストリーム開始が1回も無い。同じ音源の MP3 は15秒後に `692 / 720` まで進み、ストリーム開始・送出179回を記録。既定再生デバイスで公開 API の小さいコントロールは共有モード初期化・開始・無音19回送出・クロック2秒以上進行が成功したため、出力装置側は動作する。MP4 は File > Open と起動時のどちらも Esc 後まで読込画面が残り、再生未到達。
- WAV の PCM 形式差の実測値: ステレオ (int16・48/44.1kHz) は通常に再生して 720/720。モノラル int16 は2回ともストリーム未開始・0/720。モノラル float32 は61/720で停止。モノラル経路が次の絞り込み対象。
- 次の一手: モノラル MP3 との比較で経路差を見る。MP4 は同じ読込試験を繰り返さず、空の編集画面からの動画取り込みを確認する。WAV 書き出しの有音は別途検証済み。素材とハーネス: `YMM4M-mac27-work/ym27-fix4/preview-media-run.sh`、`isolation/media-preview-*-*-p.log`。

## 0-T. 完成に向けた残作業の結果（2026-12-10・PM ym27-final-pm＋Worker 2体・oMLX Qwen4-35B-A3B）

- **PM/Worker**: PM `ym27-final-pm`（軽量構成）が Track A `audio-path` と Track B `release-verify` を oMLX `Qwen4-35B-A3B-Uncensored-oQ4e-mtp` で指揮。GUI は `.gui-lock` で直列化（A のラン → B の Tier A ラン）。証跡: `.agent-state/ym27-fix4/{pm-do-to-complete,audio-path-findings,tier-a-untested-findings,release-verify-findings,pm-final}.md`・`release-verify-logs/`。
- **Tier A 実測**（`tier-a-untested-findings.md`）: 台詞欄への入力と**コンテキストメニュー Paste（ホスト→YMM4）は pass**。Ctrl/Cmd ショートカットは無応答（known symptom 整合）で pbpaste 同期せず。画像/item/effect の paste と DND-a/b は**タイムライン item 帯が描画されず観察チャネル欠如**で判定保留。DND-c（プロジェクト取り込み）は status bar が既存プロジェクトのまま = **fail**。`open`（LaunchServices）起動の host app probe は 4/4 + 「直近の設定確認が成功しました」capture（direct exec では窓が出ない）。
- **リリース前検証**（`release-verify-findings.md`）: release build・ContractTests・単体36・validator 3種すべて pass。development DMG 再構築は build 9 と**実質同一**（差分は runtime store の `bin/e1-dbg-wine.sh` 745B 1ファイル・app バイナリ SHA 一致・hdiutil verify VALID）。新 DMG: `release/YMM4M-1.0.9-development-arm64-rebuild.dmg`（466,991,118 B / `9cbe4eed…3851`）。旧 DMG は併置。
- **音声プレビューの絞り込み**（`audio-path-findings.md`）: モノラル MP3 は 720/720 完走（WASAPI 開始1・取得196・放出196）→ 「モノラル固有」ではなく「**WAV コンテナ + int16 + モノラル**の組合せ」に狭窄。波形表示は非関与。YMM4 の user/log が editor クローン内に出ることを発見（WAV 読込で `FFmpegAudioFileSource` が `NotSupportedException`・MP3 は新ログなし）。
- **次の一手**: (1) mono s16 WAV の1変数対照（fact chunk の有無・アップミックス probe）で YMM4 側の読み出し設定を割る、(2) タイムライン item 帯が qa-e2 で描画されない理由（layout/zoom か色か）を切り分け、CLIP-f/g/h・DND-a/b を判定へ、(3) runtime store の `e1-dbg-wine.sh` 削除判断（事前確認制）、(4) DMG は旧 build9 を正式文書の参照値として維持（併置）、(5) Bug 58197 投稿・外部送信は承認待ち。

- ラウンド2追記: item 帯は**窓高さ**依存（tall 1124x827 でのみ描画・zoom は非支配・corner drag で拡大）。Edit>Item の Paste/Duplicate は vision 確認で**項目追加を確認**（Layer 01/02・Item pane populated）。Cmd+V 画像 paste・Ctrl 系・Edit>Item Copy は無応答/非同期。Finder DnD（band 行・プレビュー・Item パネル）は**追加・切替ともになし（fail）**。
- 音声は**セッション依存**と判明: 同一バイト列の mono int16 WAV は午前は 0/720 停止3観測、夕方は5変種（fact±・u8・s24・44100）すべて約1秒で 720/720（ただし音声ストリーム未開始・clock ポーリング無し＝末尾への跳ね上がり）。fact/量子化/Hz は非相関。実時間の可聴再生は未実証。YMM4 の user/log は editor クローン内に出る（WAV 読込で `FFmpegAudioFileSource` が NotSupportedException・MP3 は新ログなし）。


## 0-R. 製品ランタイム統合の履歴（2026-12-07）

 ユーザー指示（2026-12-07）により、欠字修正・WAV 対応の製品統合と GUI プレビュー検証を重量級（軽量構成・Worker 直接委任、PM `prod-int-pm`）で実施。上流報告（Bug 58197）は引き続き保留。

- **製品ランタイム `wine-11.0-dxmt-e55ad281-patchset6` を構築・有効化**（`YMM4M-mac27-work/runtime-store/`、patchset5 は温存）。`d2d1.dll` は正本ツリー（pin `db11d0fe` + パッチ 0002–0005）から全 `dlls/d2d1/*.c` を再コンパイルして再リンク（SHA-256 `64efc5cc…`、旧 round21 dll との差は `-g` デバッグパス由来のみ）。GStreamer 1.28.2 は 25 dylib の依存閉包（8 プラグイン含む）を実ディレクトリ `lib/wine/x86_64-unix/qa-gstreamer-libs` に同梱、`winegstreamer.so` に `@loader_path/qa-gstreamer-libs` rpath + ad-hoc 再署名、コピー dylib の rpath は `@loader_path/` へ正規化（STORE/lib 影の回避）。`tools/run-ymm4.sh` は同ディレクトリ存在時に `GST_PLUGIN_SYSTEM_PATH_1_0` と `GST_REGISTRY_FORK=no` を付与。ビルド手順・ハッシュは [統合証跡](evidence/runtime-patchset6-integration-2026-12-07.md) と `YMM4M-mac27-work/ym27-fix4/patchset6-build/`。
- **正本の更新**: `runtime.lock.json`（`commandListFixupPatch` と fixup 版 d2d1 ハッシュを追加・旧 candidate ハッシュ温存）、`compatibility/ymm4-releases.json`（`runtimeProfile` 5箇所 → patchset6）、`RosettaWineBackend.swift` の `verifiedRuntimeVariants` に第3 variant を追加（第2 variant の d2d1 のみ差し替え。winemacLoadableHash 不変）。validator 3種・unit 36・契約テスト・fixture 8/8（compute 100/100、専用 fixtures-prefix）すべて合格。
- **headless 検証（すべて patchset6）**: qa-h-orig 出力は round21 fixup とバイト一致 `0aaae189…`（フレーム vision 確認で全字形正確・box 無し）、qa-j-5char は参照とバイト一致 `79ca4f31…`、WAV は −17.8/−14.5 dB（出力 `99b48b6c…` も A/B 参照とバイト一致）、MP3 は −17.8/−14.7 dB で非退行（`34c2c430…` 参照一致）。ログと出力は `YMM4M-mac27-work/ym27-fix4/patchset6-verify/`。
- **silentAudioNotice をバンドル検出対応に更新**: `HostCompatibility.bundledGStreamerAvailable(runtimeRoot:)`（必須 9 dylib の実在確認）を追加し、`YMM4MApp` の 3 呼び出し元が effective runtime root を渡す。既定引数で旧挙動不変、契約テストに temp fixture ケース追加。実測: 本ホストは framework 無し・patchset6 は bundled true → 通知なし。詳細は [通知証跡](evidence/silent-audio-notice-2026-12-07.md)。
- **profile pin の統合漏れを修正**（dmg-build Worker が検出・PM が修正）: `RuntimeSetupPaths.currentRuntimeProfile` が patchset5 のままで、GUI の `validateRuntimeRequirement` がカタログ分類 exe を必ず拒否していた（headless に gate は無いため見逃し）。`b6a2f72` で patchset6 に更新＋UI バッジを `v1.0.9-development` に。最終 DMG バイナリで「1. 設定を確認」が**成功**することを GUI 実測（`shots/ym-f-check-after.png`）。旧 binding（patchset5）の標準ストア prefix は fail-closed の明示メッセージのまま。
- **development DMG を作成**（ユーザー指示 2026-12-07 17:55・ランタイム同梱は前例なし）: `release/YMM4M-1.0.9-development-arm64.dmg`（465,030,065 B / SHA-256 `ca0ca211…8ff9`、bundle 1.0.9 / build 22、arm64、ad-hoc・公証なし、ローカルのみ）。`tools/build-development-dmg-runtime.sh`（新規・既存スクリプト無変更）が patchset6 ストアを ditto 丸コピー（4,801 files・全ファイル SHA-256 ツリー照合で改変なしを証明）し、`RUNTIME-NOTICES.txt`（Wine/DXMT=LGPL-2.1 系・GStreamer 等。development 専用・再配布不可・完全 inventory は最終監査へ）を同梱。`hdiutil verify` VALID・禁制 payload スキャン 0 件。同梱ランタイムは app 側 probe（マニフェスト+ハッシュ+winemac loadable）と WPF prefix 検査を実測で通過。採用は手動選択（versions/<profile> を選択 or `YMM4M_RUNTIME`）。詳細は [DMG 証跡](evidence/development-dmg-build9-2026-12-07.md)。
- **新規欠陥を実測し根因を切り分け: GUI のプロジェクト読込が異常に遅い**。File > Open と**起動時 argv ロード**（`wine YukkuriMovieMaker.exe 'M:\…'` — ホストアプリと同一経路）の**両方が** `Loading project file` モーダルを 200 秒以上表示し、メイン窓 enabled=0 のまま（空プロジェクト・VoiceItem 付きの両方、両ランタイム、8/8 再現）。読込中のプロセス spawn なし。同ログの Mono クラッシュバナーは起動時 Win32Service クラッシュ（別事象）と相関済み。headless `--encode` は同一ファイルで正常 → GUI 読込経路固有。**初期切り分け**: `sample`、`winedbg`、Wine 側トレースと対照試験からは、単純なファイル I/O やサーバー応答欠落は観測されなかった。Wine の関与全般を否定するものではなく、読込のための Wine 修正は採用していない。**長時間観測で `LOAD COMPLETED @697s`** — 試験開始の時刻であり、ファイル選択送信 `@66s` との差は **約631秒**。完了した実測はあるが毎回の完了は保証できない。待ち先は下記 X3 で実測済み。
- **回避策と AC3 到達**: モーダル表示中でも**ロード自体は完了している**。`gui-input <pid> 'Loading project file' escape` でモーダルを消すとメイン窓が復帰し、ステータスバーに `qa-h-orig`・タイムライン `0/300` が表示される。**単発 ESC → 10s 内にモーダル消滅・enabled=1 復帰、ESC+~16s に CPU バースト 135%、ESC+~40s の snapshot が自然完了ランの snapshot と SHA-256 完全一致（`accb374f…`・`shots/ymg1esc.png` vs `shots/ymg1long.png`）= ESC は読込をキャンセルせず適用を即時解放する**。復帰直後のプレビューに**『日本語テストあいうえお』全 11 字形が正しく描画（.notdef box ゼロ・Main が vision 検収）** — **GUI プレビューでも d2d1 fixup が機能することの直接証拠（AC3 クローズ）**。`core.project.gui-open` は `pass_with_workaround`（単_run 検証。ESC 後 ~2 分の高 CPU ~106% を経て editor が自壊する注意つき）。
- **版比較（4.55.1.1-Lite）**: ローカル実在を発見（`~/Library/Application Support/YMM4M/YMM4/lite-current/`、exe と boundary requiredFiles 8種の SHA がカタログ一致）。同一 patchset6 ランタイム・同一手順で **openfile + 800s 未完走**（4.57 に無い `Checking resources` フェーズで滞留・poll 182 回・CPU バースト無し・loaded=no）→ **遅延は 4.57 固有の regression ではない**（判定は inconclusive-with-signal。caveat: edition 差 + 800s 打ち切り）。4.55.1.1-Standard と 4.56.1.0 は実体無し。ワークスペースの `YukkuriMovieMaker_v4.zip` と v4.57 zip は SHA 完全一致の同一資産複製（`4e609af0…`）。
- **GUI 自動化の知恵（次回必読）**: (1) **ロード完了判定に窓タイトルは使えない**（無題のまま）→ ステータスバーのファイル名表示・タイムライン 0/300・プレビュー描画で判定。(2) File>Open/起動時ロードの「モーダル閉じ待ち」設計は **ESC dismiss + 復帰確認に置換可能**。(3) display スリープ中は cliclick 不達（`caffeinate -u` + 全画面 capture の黒判定が必要・wine SendInput は届く）。(4) Open ダイアログ自動化: File メニュー click → popup は別トップレベル窓のため macOS 側 cliclick → `gui-input openfile`（Ctrl+O は 4.57 で無効）。(5) 複数 Worker が同時 GUI を使う場合は `flock ym27-fix4/.gui-lock` で排他（kill は自分の系列を ppid/起算時刻で特定してから）。スクリプト: `ym27-fix4/round28-preview.sh`・`round28-hang-probe.sh`・`p1-argv-open.sh`・`p2a-esc-modal.sh`。
- コミット: `1600010`（patchset6 統合）、`923c13f`（通知検出）、`2a981c7`（文書同期）、`b6a2f72`（profile pin + バッジ）、`ee615e1`（development DMG）、`6012075`（ハング切り分け）、Phase P/G 結果の文書同期コミット（次節）。features.yaml: `core.project.gui-open` を `pass_with_workaround` に更新、`core.media.subtitle-glyphs` / `core.media.audio` の note 更新（status は partial 維持）。
- **E2/E3/E4 実測（2026-12-08・項目1-6 総まとめ）**: (項目6) 3 アイテム fixture（VoiceItem×2 字幕 0-150/150-300 + AudioItem）で export 300/300 フレーム・字幕切替とも欠字なし、GUI seek frame229 でも正描画（vision 確認）。▶ 再生は AquesTalk1 VoiceItem の VoiceLength=00:00:00 のため <0.5s で終端（再生中フレームは物理的にほぼ不可・シーク静止フレームで代替達成）。(項目2) 保存を塞ぐ層を同定: **foreground を奪取した title=[] WPF 窓（Character settings）の残留**（gui-input の GetForegroundWindow 検証で実証）・**空保存（上書き保存）は dialog 無しで成立**・Add 後保存不成立は「変更無し扱い」（Add が空台詞で無反応・**Win32Service spawn/crash は 3 ラン全て非再現**）。(項目4) 4.57 Standard では Character settings を開くだけでは AquesTalk1 同意モーダル不出現（4.55 Lite とは edition 差）・▶ トリガの出現/Cancel は未検証（デスクトップ占有のため打ち切り）。(項目5) 自壊は非再現・sample 窓内に高 CPU 無し（sample <pid> 60 は実効 ~1s の制限を明記）。(項目1) **Wine 新 WoW64 モード（`--enable-archs=i386,x86_64`）でも同一 crash（5/5・mono x86 probe/baseline 3/3/Win32Service 単体）** — macOS では両構成とも 32bit PE は wow64cpu モードスイッチ経由で、遷移排除は起こらない → Wine 側修正の残る道は上流報告（ドラフト追記済み）と遷移を通さない設計のみ。
- **E1（遅延の managed 特定）: ダンプ取得成功・SOS 解析は本構成不成立**。createdump は .NET 10 で pid 引数廃止、`DOTNET_DbgEnableMiniDump` は Windows/wine 経路で無効（ダンプ内 env block で変数到達は実証）→ 自作 `e1-mini.exe`（MiniDumpWriteDump + 全スレッド suspend）で **File>Open 滞留中の full dump `e1-sb7.dmp` 531,105,568 B（23 スレッド suspend・滞留 45s 安定後）を取得**。解析は 3 ツール × 2 host で構造的不成立確定: `dotnet-dump` は macOS/Linux host が Windows dump 解析を機能レベルで拒否、**ClrMD 4.2 も dump パース成功後に "Debugging a 'WINDOWS' crash is not supported on 'LINUX'"**（ClrMD の DAC 列挙は hostOS==LINUX のみ・Windows-target DAC は Windows PE のみ配布）。手読み（自作 C# パーサ・host108）で **23 スレッド全員の .NET スレッド名 + native 待ち関数を機械解決**（Wine PE export table を TimeDateStamp 5/5 一致で照合）: UI 0x2c=NtUserGetMessage ポンプ生存・**最有力滞留箇所 = TP Worker 0x22c が WindowsBase（Packaging/Dispatcher 系）フレームを伴う managed WaitHandle 系待ちの内部で阻塞**・.NET Timer/wine TP worker は idle。**経路分岐の新示唆: argv ロードは 3 ラン連続で Loading モーダル無し完了（@68-83s）・File>Open は 12 回連続滞留** → 滞留は Wine 共通の primitive 欠陥ではなく **YMM4 の File>Open/モーダル経路に固有の managed 状態依存**の可能性を強化（Phase H「モーダル=ゲート」モデルと整合）。
- **X3（滞留機構の DAC レベル確定）: Wine 内 Windows x64 dotnet-dump + 同梱 DAC 10.0.1426.52326 の解析が成立**（公式 runtime 10.0.16 win-x64 zip + NuGet nupkg 直接展開・`dotnet.exe exec dotnet-dump.dll`・rc=0・24s・フルシンボル。macOS/Linux host で不成立だった SOS 路の実現）。**滞留の完全機構**: UI スレッド 0x2c は `MainViewModel.OpenProject` → `DialogBehavior.OpenDialog` → `Window.ShowDialog` の nested ポンプで待機、**TP worker 0x22c は `ProgressViewModel.<Initialize>b__50_0` → `WindowCloseControlViewModel.TryClose()` → `WindowCloseControlBehavior.Requested` → `Dispatcher.Invoke(Action)` で `DispatcherOperationEvent.WaitOne()` に阻塞** — モーダルを閉じる側の継続が UI へ同期 Invoke で戻るが、nested ポンプはその操作を実行しないため**モーダルは自力で閉じられず・OpenProject の残り（読込適用）も未実行**。dumpasync の pending 継続 4 本（ProcessCommandServer.ServerTask / MainModel.CreateBackupTask=Task.Delay / **ProgressViewModel.UpdateAsync** / AsyncAwaitStatus.IsHeavyTaskUpdateAsync）。ESC（nested フレーム解消）で滞留継続が即実行される G1 実測と機械的に整合。**自然解消のきっかけは未確定**。ダンプはファイル選択後約105秒に採取された一時点の記録であり、約631秒の完了直前のイベントや、4.55 Lite の挙動は説明できない。
- 計画書と所見: `YMM4M-mac27-work/PLAN-items1-6-2026-12-08.md`・`.agent-state/ym27-fix4/{gui-tasks-findings,wow64-newbuild-findings,sos-dump-findings,x64-dump-findings,h3-repro-findings,dump-win2-findings}.md`。
- 次の一手: (1) **自然解消のきっかけの特定**（ファイル選択後に WM_NULL も ESC も送らない対照では +801秒でも同じ Loading 窓が残存。単発の確認メッセージは +90秒で正常応答したが、+142秒まで同じ窓が残った。Esc を1回送った後は約6秒でメイン窓が復帰し、プロジェクトの表示を確認。一般手順は [Mac セットアップ](docs/MAC_SETUP.md#5-既存のymmpを開く) に追記。次に調べるならメイン窓への送信や連続送信を分け、対象窓のメッセージと遷移を比較する。観測手順とログは [GUI 読込の証跡](evidence/gui-project-open-hang-2026-12-07.md)）、(2) ユーザー向け回避策の正式化（File>Open 後に Loading モーダル上で ESC — 機構的に裏付け済み・手動検証と周知文）、(3) 上流報告（Bug 58197 draft・新 WoW64 反証追記済み）は引き続きユーザー承認待ち、(4) ランタイム同梱 development DMG の配布可否は最終リリース監査（DXMT 配布判断・対応ソース開示義務）まで保留、(5) 複数 Worker の GUI 併行時は `gui-flock.sh` の徹底（lock 経由でないランが他 Worker の pre-flight を阻害した実測あり）、(6) Wine 内 dotnet-dump 手順の再利用メモ（nupkg 直接展開 + `dotnet.exe exec dotnet-dump.dll`・argv は非 ASCII に脆弱で cd+相対パス）は `dump-win2-findings.md` 参照。
- **最小実験の範囲**: 同一 Wine と WindowsDesktop の小さな検証アプリでは、通常・優先度指定・同期のいずれでもダイアログ表示中に処理が進んだ。一般的なダイアログ処理では再現しなかったが、YMM4 でこの依頼が処理されない理由や Wine の関与までは確定していない。版比較の次の一手として、4.55 Lite で ESC 後に現れる AquesTalk1 同意画面を Cancel した後の挙動も未検証。

- ラウンド3追記: 同一セッションで st48→mono→mp3 の3種はいずれも約1秒で末尾（Main が WASAPI 再集計・OCR・device diff 空を確認）。午前の実時間形は夜間に再現せず、素材 SHA・デバイス列挙・既定出力は不変 → **セッションゲート**。YMM4 ログに `MFAudioFileSource.Read` の NullReferenceException（MP3 読込時・単一出現）を追加記録。
- ラウンド3 の Tier A: 効果 copy/paste **pass**（Item pane の Audio effects「+」→ Compressor → 行コンテキスト Copy→Paste で2行目・Main 画像確認）。YMM4→ホスト clipboard **pass**（`ミラージュR3_sync9` を field ctx Copy → pbpaste 一致）。残る gap は Cmd+V 画像 paste・Ctrl/Cmd ショートカット・「ファイル欄」（Item pane と推測・Layout に pane 名なし）。

## 0-U. 保守ラウンド: ドキュメント一元化と作業フォルダの整理（2026-12-11）

- **ドキュメント索引を作成**: [docs/INDEX.md](docs/INDEX.md) が全記録の入口（状態の正本・必読・設計・証跡・法務・作業領域・書き方）。README と COMMON_RULES からここへ辿れるようにした。
- **作業フォルダの整理**: 一回限りの実行クローン（37ディレクトリ）と使い捨てビルド（5個、別に解析用 prefix 1個）を `YMM4M-mac27-work/ym27-fix4/archive/` へ移動（内容は不変・同じvolumeのrename）。YMM4 自身のログ17本は `ym27-fix4/isolation/user-logs/<ラン名>/` に保存してから移動。対応表: `YMM4M-mac27-work/ARCHIVE-PLAN.md`・機械可読目録 `ARCHIVE-MANIFEST.txt`。
- **残した現役**: `ym27-fix4/isolation/`（基準環境）・`isolation-lite/`・`runtime-store/`・`dump-win2/tools`・`gstreamer/`・`shots/`（886ファイル・記録がファイル名を参照するため名前不変）・`release/*.dmg`。
- **判断待ち**（あなたの承認が必要）: `archive/`（76GB）の削除、patchset5 の温存、公式ZIPは作業領域の source-assets に保存済み、rebuild DMG と旧 DMG の併置、`bin/e1-dbg-wine.sh` の削除。
- **未解決のまま**: 音声合成 fail・File>Open 停滞・GUI 音声の実時間/可聴未実証・Cmd+V 画像 paste・Ctrl 無応答・Bug 58197 送信・DMG 再配布監査・push。

## 0-Q. v1.0.8 以降の再検証（2026-12-06）

- 同一音源の [WAV/MP3 比較](evidence/audio-gstreamer-ab-2026-12-06.md)で、標準構成のMP3は有音、WAVは無音。GStreamer を作業用ランタイムだけに追加した陽性対照では WAV が有音へ回復。ソースの日英警告を訂正済み（`2fc1688`）。既存DMGの変更・システム導入なし。
- [混在字幕の白塗り試験](evidence/glyph-fill-command-ab-2026-12-06.md)で過去のWPF原因断定を撤回した（`877a3e3`）。**その後、欠字の根を Wine d2d1 command list で確定**: 記録時に保存される in-data ポインタ（glyph 配列・run description・矩形）が buffer realloc 後に無効化され、再生側が 2 番目以降の run で gid=0 を読む（診断入り d2d1.dll で実測、記録側 GID は常に正しい）。fixup パッチ `patches/0005-wine-d2d1-command-list-fixup.patch` を破棄可能ランタイムで検証し、**全文字が正しく描画される出力を得た**（288/288 run、診断の有無でバイト一致）。製品ランタイム統合（runtime 再ビルド・hash 更新・DMG 再作成）と複数アイテム回帰は未検証（[証跡](evidence/d2d1-command-list-fixup-2026-12-06.md)）。
- [隔離GUIの保存 A/B](evidence/gui-dialogue-save-ab-2026-12-06.md)では入力なし・入力のみ（未追加）で Ctrl+S が開いた。追加後は未達。別の x86 Wine Mono 対照でも WoW64 例外が再現するが、これが GUI 保存失敗の必要十分な原因とは未確定。追加後の保存・再読込と GUI 合成有音は別々に判定する。
- **WoW64 障害の根が Mono 非依存まで確定**: fault 時の実セグメントは CS=0x0107（32ビットモードのまま Wine の 64 ビット移行コードを実行）。`probe11`（RWX フレームを含む呼び出し鎖の遷移）で 5/5 再現、同一 stub の probe11b は 5/5 正常。mscorlib 先ロード・ウォームアップ・同時実行・MAP_JIT・既存 rewind 救済はすべて実測で棄却。最小再現は [gui-dialogue-save-ab](evidence/gui-dialogue-save-ab-2026-12-06.md) と `.agent-state/ym27-fix4/upstream-bug-58197-draft.md`（提出はユーザー承認制）。
- **音声合成は 32 ビットブリッジ経由で不通**: AquesTalk エンジンは全て PE32、合成は x86 必須の `YukkuriMovieMaker.Win32Service.exe` 経由。▶（音声確認）**と台詞の Add** を押すとブリッジが再起動し、毎回 Wine Mono 初期化中に crash して AquesTalk ロード 0。Add の後にはタイムライン項目が生成されない（異常終了バックアップ 3 セッション連続 items: 0）ため、**「台詞入力後の Ctrl+S 無応答」はこの合成ブリッジ crash と同一根の可能性が高い**（保存 block の機構は未分離）（[実測](evidence/win32service-aquestalk-2026-12-06.md)）。`core.voice.aquestalk1` は fail。エディタ本体は x64 アプリホストなので保存・書き出しの他の経路は影響を受けない。

## 0-P. v1.0.8 リリース済み（2026-12-05）

`release/YMM4M-1.0.8-arm64.dmg`（873,064 B、SHA-256 `21049fca…5308`、ARM64、ad-hoc 署名・公証なし、bundle 1.0.8 / build 21）をローカルでビルド・検証済み（公開・push なし）。内容はホストの音声前提条件チェック（GStreamer 不在時に警告）1 点のみで、ランタイム・Wine パッチ・prefix・カタログ・fixture は無変更。検証表は [evidence/release-v1.0.8-2026-12-05.md](evidence/release-v1.0.8-2026-12-05.md)。既知の未解決事項（長文日本語の欠字、音声の GStreamer 前提、台詞入力後の Ctrl+S 無応答）はイメージ上と `STATUS.md` / `features.yaml` に開示済み。

## 0-O. 2026-12-05 原因境界の確定（欠字と音声）

**履歴（現行判定は 0-Q）。** 当時の実測表は [evidence/w1-stop-conditions-2026-12-03.md](evidence/w1-stop-conditions-2026-12-03.md)。次の行の WPF 帰属と全ファイル音声への一般化は、その後の A/B 結果により撤回済み。

- **欠字（テ/ト）は Wine の欠陥ではない。** Wine の DirectWrite 全層（cmap、`MapCharacters`、`GetGlyphs`、`IDWriteTextLayout::Draw`、`IDWriteGlyphRunAnalysis`、`GetGlyphRunOutline`）が正しい GID（テ=1589 / ス=1576 / ト=1591）と字形を返すことを 7 本の fixture で実測。prefix のフォントを差し替えても書き出しフレームはバイト一致。原因は WPF マネージドテキスト層にあり、YMM4 改変禁止のため未修正。上流報告の材料は `tests/fixtures/dwrite-*.cpp`。
- **音声は無音。** YMM4 は音声取り込みを Media Foundation に委譲し、Wine の MF デマルチプレクサは `winegstreamer` 経由。`/Library/Frameworks/GStreamer.framework` が無いため `Unsupported demuxer 0xc000007a` となり、AAC が −91 dB で書き出される（多重化自体は正常）。`mfplat` を無効化すると `Unable to load DLL 'Mfplat.dll'` で YMM4 に代替経路は無い。**修復はホスト側**: 公式 GStreamer ランタイム（universal 版）を導入し AUDIO001 を再実行。YMM4M 側は起動時診断で GStreamer 不在を検出して警告する改善を推奨。
- 検証用プロジェクト `round6-editor/projects/w3-audio.ymmp` は `AudioItem` に `$type` を補ったもの。手書き `.ymmp` では `$type` 欠落が多態デシリアライズ失敗の原因（`IItem` 抽象型エラー）。
- 本番 prefix `round6-editor/prefix` は未変更。実験は複製 prefix `YMM4M-mac27-work/w1-trace/prefix` のみ。

## 0-N. v1.0.7 リリース済み（2026-12-03）

ブランチ `codex/ymm4m-macos27-complete` に v1.0.7（bundle 1.0.7 / build 20、ad-hoc 署名・公証なし、EXTERNAL_ONLY）をコミット済み。`tools/build-release-dmg.sh` の既定 version は 1.0.7、既定 audit は `LEGAL-AUDIT-v1.0.7.md`。DMG は `release/YMM4M-1.0.7-arm64.dmg`（ローカルのみ、公開・push なし）。2026-12-02/03 の監査で確定した既知問題（長文日本語の欠字 = WPF/DWrite フォールバック層、Wine bug 59925 型。台詞入力後の Ctrl+S 無応答）は `features.yaml` / `STATUS.md` / `CHANGELOG.md` 1.0.7節に開示済み。次回の優先事項はこの2件の原因分離と回避策評価（`evidence/glyph-box-plan-2026-12-02.md` の計画に従う）。

## 0-K. macOS 27.2.1 / 4.57.0.1 Standard 監査中（2026-11-30）

ワークスペースの公式 Standard ZIP は新しい .NET 10.0.14 境界で、暫定導入・receipt 再検証、CLI help、YMM4 メインウィンドウまで確認済み。4.57 Lite は未検証で対象外。既存 Wine/DXMT と専用 prefix で 8 fixture / compute 100 回が通過した。成果と再現方法は [実機検証記録](evidence/ymm4-4.57-macos272-2026-11-28.md)。

分離した日英ネイティブホストの初期画面を確認し、入力補助の対象版表記と入力欄のアクセシビリティ名を修正・再検証済み。次は一括セットアップの画面遷移、最終版入力ヘルパーの実機再確認、保存された `.ymmp` と export 実ファイルを用いた編集・再読込・出力の検証。未検証の版やレイアウトに座標操作を広げない。公開・push は行わない。

## 0-M. 2026-12-02 追加試行（内容あり書き出しと文字欠字）

- 台詞欄（`VoiceItem.Serif`）を設定すると字幕付き書き出しが成立する（`qa-serif.mp4`、1920×1080/60fps、300 フレーム、exit 0）。
- 長い日本語行で一部文字が豆腐になる。`日本語テスト` は正常、`日本語テストあ` 以降で `テ`・`ト` が□。単一書字系・2 文字混在は正常。フォント族・サイズ 40〜60・折り返し・字間・文字分割・縁取りのどれでも変わらない（この prefix は全 CJK フォントを Noto Sans CJK JP に置換している）。
- 手書きの `.ymmp` アイテム追加は多態デシリアライズで失敗する。UI の「Text item」は VoiceItem を作る。
- 次回はこの欠字の原因（DirectWrite のグリフ取得/フォールバック、Wine 側フォント置換表、YMM4 の行レイアウト）を分離し、回避策の有無を判定する。

## 0-L. 2026-12-02 追記: 試行結果と再開手順

**この節を最初に読む。** 詳細は `evidence/ymm4-4.57-macos272-2026-11-28.md` と `.agent-state/` にある。ブランチ `codex/ymm4m-macos27-complete`、push なし。

### 成果
- 4.57.0.1 Standard を暫定 maintenance candidate として登録（`compatibility/ymm4-releases.json`、Lite は除外）。実 ZIP 契約の正負テストを追加（`YMM4M_ARCHIVE_EXPECT_MAINTENANCE` / `_REFUSED`）。
- 日本語入力ヘルパー: タイトルを 4.55.1.1 Lite / 4.57.0.1 に限定、曖昧・無効窓を拒否、前景確認。ホスト側は送信後に台詞欄の確認を促し原文を保持。
- ホスト GUI: 進捗を有効選択のみ計算、入力欄の AX 名、補助見出しの対象版、日英。
- **動画書き出しは成功**: YMM4 ログで原因特定（`FFmpegVideoFileWriterSettings` が全0 → 0Hz/framerate0 → `ReadbackToBuffer` 例外）。設定をプロジェクトに一致させると `--encode` が exit 0、5 秒 H.264 1920×1080/60 + AAC 48kHz、300 フレーム、デコード正常（`qa-write4.mp4`）。

### 未達・既知の挙動
- 台詞欄への入力後は `Ctrl+S`・メニュー・Space が無反応。入力なしの対照では保存ダイアログが出る。原因未特定（YMM4 内部へのパッチは禁止）。
- 書き出し内容は空白タイムライン（VoiceItem の Serif 空、音声エンジン無し）のため黒・無音。**内容ありの描画は未検証**。手書き `.ymmp` のアイテムは多態デシリアライズ（`IItem`）で失敗し、UI の「Text item」は VoiceItem を作る。
- 一括セットアップ完走は未実施（書き込み先のユーザー判断が必要）。

### 再開手順（GUI 検証をする場合）
1. `WINEPREFIX` を必ず渡す（誤って `~/.wine` を作らないため）。`YMM4M-mac27-work/round6-editor/{editor,prefix,projects}` を使い、M: → `projects`。
2. 起動ダイアログ: `round6-editor/click-update.exe`（Cancel）、`round6-editor/click-no.exe`（Confirm の No）。
3. 窓特定は `YMM4M-mac27-work/tmp/round25-winlist.py` か `tmp/winlist2.swift`（`window-audit` は本環境で不安定）。対象 PID は `ps -axo pid=,comm=` で editor パスを照合。
4. 座標: `screencapture -l <id>` の窓画像は 892x598 で Win32 クライアントと 1:1（原点 (4,31) 加算のみ）。
5. 保存は `round6-editor/save-audit-round17.exe save|submit`（round17-jp.ymmp 固定）。ファイル名を変えるときは `.c` を複製してコンパイル。
6. 書き出し: `YMM4M/tools/run-ymm4.sh --encode 'M:\x.ymmp' --output 'M:\x.mp4'`。**書き出し設定が全0なら失敗する**ので、先に `FFmpegVideoFileWriterSettings.json` の Width/Height/FPS/Hz/Length をプロジェクトに合わせる（元値は同ディレクトリの `.bak`、テスト用 prefix 内のみ）。
7. 後始末: 今回起動したジョブ/セッションPIDのみ停止し、round6-editor 系の残置 0 件を確認。PID 36169/36176（ymm4-store 系）は触らない。

最終更新: 2026-09-21（v1.0.5 リリース）

## 0-J. v1.0.5 リリース済み（2026-09-21）

**`v1.0.5` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。簡単セットアップGUI監査の修正リリース。
runtime・patch・fixture・カタログ・macOSホストの挙動変更なし。

- リリースコミット: `main` のHEAD（tag `v1.0.5`）。
- 資産: `YMM4M-1.0.5-arm64.dmg`（865,043 bytes / SHA-256
  `dae594d961877f0375a4dec6db913a6a7c226aabca9d6ca21a14c714889b28db`）、
  `YMM4M-1.0.5-checksums.txt`、`YMM4M-1.0.5-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.5.md`（v1.0.4を参照継承、新規同梱
  ファイルなし、`UNKNOWN`なし）。
- 変更点は `CHANGELOG.md` の1.0.5節、`STATUS.md` の「v1.0.5 release」節、
  `release-drafts/v1.0.5.md`、証跡
  `evidence/simple-setup-gui-audit-2026-09-21.md` を参照。
- 検証実機: Apple M1 Max / macOS 27.0。フレッシュ状態の日英GUI、
  preflight対処文の実走、`swift build`（warnings-as-errors含む）・契約
  テスト（日英両locale）・Python 32件・3 validator・DMG監査一式・
  日英GUI起動＋終了を確認。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0-I. 簡単セットアップGUI監査（v1.0.5に収録）

「GUIの簡単な操作だけでYMM4が開けるか」の精査。フレッシュ状態（保存設定
クリア）のv1.0.4ホストを日英で目視し、停止メッセージを実走・目録化した。
結論: 同意→ZIP→フォルダ→設定確認→起動の5手で完結する。見つけた摩擦4件は
小規模修正済み（使い方手順4の初回ダイアログ注意、パネル前のRosetta判定、
終了禁止の明示、所要時間の明記）。証跡:
`evidence/simple-setup-gui-audit-2026-09-21.md`。
Openのまま: 同時セットアップ実行の排他ロック（全工程fail-closedのため破壊は
起きないが時間の無駄になる。次回以降に設計）。
本節の修正はv1.0.5としてリリース済み（§0-J）。

## 0-H. v1.0.4 リリース済み（2026-09-21）

**`v1.0.4` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。YMM4 v4.56保守系列対応リリース。runtime・patch・
fixture・macOSホストの挙動変更なし。

- リリースコミット: `main` のHEAD（tag `v1.0.4`）。
- 資産: `YMM4M-1.0.4-arm64.dmg`（863,989 bytes / SHA-256
  `b9703d17dba4c36067943a7abed9564c23735b68eba1a0c011cc81e96b5a6b8a`）、
  `YMM4M-1.0.4-checksums.txt`、`YMM4M-1.0.4-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.4.md`（v1.0.3を参照継承、新規同梱
  ファイルなし、`UNKNOWN`なし）。
- 変更点は `CHANGELOG.md` の1.0.4節、`STATUS.md` の「v1.0.4 release」節、
  `release-drafts/v1.0.4.md`、証跡
  `evidence/ymm4-4.56-maintenance-2026-09-21.md` を参照。
- 検証実機: Apple M1 Max / macOS 27.0。公式4.56.1.0 asset検証・候補導入・
  再分類（両版）、CLI（両版）、Standard GUIメインウィンドウ、
  Standard→Lite rollback（分離ストア）。日英契約テスト・Python 32件・
  3 validator・DMG監査一式・日英GUI起動＋終了を確認。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0-G. 4.56 maintenance train（v1.0.4に収録）

オーナーがYMM4 v4.56.1.0のZIP（通常版／Lite）を用意し、「バージョンアップに
ある程度耐えられるように」との依頼。`main` 先頭に実装・検証済みだが、
DMG/releaseは未作成（要オーナー判断）。

- カタログに新family `4.56-runtime-boundary-1`
 （prefix `4.56.1`／testedThrough `4.56.1.0`／両edition／.NET 10.0.11境界9本）を
  追加。同一境界の4.56.1.x microは暫定候補として自動対応、系列外・境界変化は
  従来どおり拒否。4.56.1.0自体も暫定導入できるよう `accepts()` を `>=` 化
  （exact-hashのknownパスが常に優先）。
- install receiptのmacOS 27ファイル保護問題を修正（writeは`.atomic`のみ、
  読み失敗はnilでfail-closed）。v1.0.3時点の旧receiptは読めないまま残るが
  無害（known流はexe hashパスのため影響なし）。
- 証拠: `evidence/ymm4-4.56-maintenance-2026-09-21.md`（公式receipt・導入・
  再分類・両版CLI・Standard GUIメインウィンドウ・Standard→Lite rollback）。
  Lite GUIは未実施（両版exe同一hashのためStandardでカバー）。
- 契約テストにfamily横断のaccept/deny testとreceipt再読回帰assertを追加。
  JA/EN両locale・Python 32件・3 validatorがpass。
- 注意: オーナー所持ZIPはリネーム済み（`YukkuriMovieMaker_v4.zip`）。
  導入には公式ファイル名が必須（仕様。`docs/MAC_SETUP.md`に追記済み）。
- リリースする場合: Info.plist・badge bump → CHANGELOG/STATUS/HANDOFFの
  release節 → DMG build＋監査 → LEGAL-AUDIT addendum（新規同梱なしのはず）→
  tag＋publish → 紹介サイト＋保守メモ。カタログはDMG同梱のため、
  ユーザーへ届けるにはDMGの再作成が必須。

## 0-0. v1.0.3 リリース済み（2026-09-21）

**`v1.0.3` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。「セットアップを完了しても開くことができない」との
報告に対応し、macOS 27.0実機で原因特定→修正→フルセットアップ→起動検証まで
行ったmacOS 27対応リリース。runtime・patch・fixture・カタログの挙動変更なし。

- リリースコミット: `main` のHEAD（`7ca7898`、tag `v1.0.3`）。
- 資産: `YMM4M-1.0.3-arm64.dmg`（863,288 bytes / SHA-256
  `c2480acf7eb2dd507bfbaedea2845a787301822539906e325ed1fe2daba809d6`）、
  `YMM4M-1.0.3-checksums.txt`、`YMM4M-1.0.3-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.3.md`（v1.0.2を参照継承、新規同梱
  ファイルなし、`UNKNOWN`なし）。
- 変更点は `CHANGELOG.md` の1.0.3節、`STATUS.md` の「v1.0.3 release」節、
  `release-drafts/v1.0.3.md`、証跡
  `evidence/v1.0.3-macos27-setup-launch-2026-09-21.md` を参照。
- 検証実機: Apple M1 Max / macOS 27.0（CLT＋Xcode.app 26.4.1）。
  フルbootstrap（Wine/DXMT build・stage・prefix・8-fixture＋compute100 gate
  通過）＋本番セットアップパス（公式4.55.1.1 Lite新規導入・M:割当）＋
  起動→Liteメインウィンドウ可視確認。日英GUI起動＋終了を確認。
- 副次的発見: ローカルの2026-09-07取得ZIPは4.55.1.1ではなくv4.56.1.0。
  YMM4本体のupdate確認もv4.56.1.0を提示。カタログ未登録のため未導入。
  4.56.xの互換扱いは別途証拠ベースのカタログ判断とする。
- M2/M3/M4/Ultra と他バージョンのclean-machine計測は未了のまま open。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0-A. v1.0.2 リリース済み（2026-09-11）

**`v1.0.2` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。一括セットアップの堅牢化のみで、runtime・patch・
fixture・カタログの挙動変更なし。

- リリースコミット: `claude/ymm4m-v1.0.2-release` を `main` にマージした HEAD
 （`7f96b30`、tag `v1.0.2`）。
- 資産: `YMM4M-1.0.2-arm64.dmg`（865,865 bytes / SHA-256
  `3a5ad7ac12cc4eecfee512a60c9887fab292edf327950292af11332bc0f3ca99`）、
  `YMM4M-1.0.2-checksums.txt`、`YMM4M-1.0.2-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.2.md`（v1.0.1 を参照継承、DMG 内容について
  `UNKNOWN` なし。追加同梱はMITのBrewfileのみ）。
- 変更点は `CHANGELOG.md` の 1.0.2 節、`STATUS.md` の「v1.0.2 release」節、
  `release-drafts/v1.0.2.md`、証跡
  `evidence/v1.0.2-setup-hardening-2026-09-11.md` を参照。
- 検証実機: Apple M1 Max / macOS 26.5（CLTのみ）。日英GUI起動＋終了を確認。
  ASan計装テストは当該hostのtoolchain起因で不可（最小再現でYMM4M無関係を確定）。
  M2/M3/M4/Ultra とフルbootstrap実機計測は未了のまま open。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0-B. v1.0.1 リリース済み（2026-09-11）

**`v1.0.1` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。v1.0.0 からの差分は移植性・診断の堅牢化のみで、
runtime・patch・fixture・カタログの挙動変更なし。

- リリースコミット: `claude/ymm4m-v1.0.1` を `main` にマージした HEAD。
- タグ: `v1.0.1`（`main` 上）。
- 資産: `YMM4M-1.0.1-arm64.dmg`（862,901 bytes / SHA-256
  `0585499d8099dcdbc8d2502204a34ea39d25a9ee1730abb901a572f6af71c101`）、
  `YMM4M-1.0.1-checksums.txt`、`YMM4M-1.0.1-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.1.md`（v1.0.0 を参照継承、DMG 内容について
  `UNKNOWN` なし）。
- 変更点は `CHANGELOG.md` の 1.0.1 節、`STATUS.md` の「v1.0.1 release」節、
  `release-drafts/v1.0.1.md`、証跡 `evidence/v1.0.1-audit-fixes-2026-09-11.md`
  を参照。
- 検証実機: Apple M1 Max / macOS 26.5（CLTのみ）。M2/M3/M4/Ultra と他の 26.x
  は未計測のまま open。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0-B. v1.0.0 リリース済み（2026-09-07）

**`v1.0.0` を publish 済み**（EXTERNAL_ONLY、ad-hoc署名・未公証）。ユーザーの
明示承認のもとで実施。以下は §2 以降の旧 draft 情報を置き換える。

- 既定ブランチ: `main`（`codex/automatic-runtime-setup` から作成、C8）。
- リリースコミット: `claude/ymm4m-v1.0.0` を `main` にマージした HEAD。
- タグ: `v1.0.0`（`main` 上）。旧 `v0.1.0` draft release は削除済み。
- 資産: `YMM4M-1.0.0-arm64.dmg`（843,886 bytes / SHA-256
  `59681cd12826381fbe56fe701c13fbbdc04251576e9653d25dfd3810529f9331`）、
  `YMM4M-1.0.0-checksums.txt`、`YMM4M-1.0.0-manifest.json`。
- ライセンス判定: `LEGAL-AUDIT-v1.0.0.md`（DMG 内容について `UNKNOWN` なし）。
- 変更点は `CHANGELOG.md` の 1.0.0 節、`STATUS.md` の「v1.0.0 release」節、
  `release-drafts/v1.0.0.md` を参照。
- Wine/DXMT を **同梱する** 将来のリリースを出す場合のみ、§14 と
  `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md` の全 gate が必須になる。今回の
  EXTERNAL_ONLY 配布ではそれらは「開示済みの制限」であって blocker ではない。

## 0. この文書の目的

次回セッションは調査だけで終わらせず、残課題を証拠に基づいて修正し、回帰試験、文書更新、commit/pushまで完了する。この文書は現在の作業地点、変更してよい範囲、ローカル資産、再現コマンド、優先順位、完了条件を一つにまとめた実行用備忘録である。

## 1. 開始時に必ず読む順番

1. `AGENTS.md`
2. `COMMON_RULES.md`
3. この文書を最後まで
4. `STATUS.md`
5. `compatibility/features.yaml`
6. `docs/UPDATE_COMPATIBILITY_AUDIT.md`
7. `docs/ARCHITECTURE_MAINTENANCE.md`
8. `docs/RUNTIME_BOOTSTRAP_DESIGN.md`
9. `NEXT_SESSION_FULL_AUDIT_RELEASE_RUNBOOK.md`
10. 修正対象に対応する`evidence/`文書

`YMM4M ライセンス監査・実装判断指示.md`（`common-rules-document/YMM4M/`）はライセンス監査ブリーフ。v1.0.0 の EXTERNAL_ONLY 配布については `LEGAL-AUDIT-v1.0.0.md` として実施済み。Wine/DXMT を同梱する配布を検討する場合は、このブリーフに従って再監査する。

## 2. Git・GitHub・Releaseの現在値

- Repository: `https://github.com/oriyu90/YMM4M`（public、v1.0.0 で公開化済み）
- Branch: `main`（既定）。作業ブランチ `claude/ymm4m-v1.0.1` は `main` へ
  マージ済み（2026-09-11）。旧 `codex/automatic-runtime-setup` 系の記述は
  v1.0.0 以前の履歴。
- current実装HEADはこの引き継ぎ書と同じcommitで確定する。次回は`git rev-parse HEAD`とupstream一致を確認する。
- Complete setup/recovery implementation commit: `1cf072ef9fce58e3e42ee7ab59e7704a8feb4a34`
- Portable bootstrap prerequisites (build 11) implementation commit: `637cd407cb375a674295a70aecb6b562f8eea946`
- Developer-selected setup folders (build 12) implementation commit: `4fa15aea6281aa9cf2add55b37f34ee9cdbe8f0b`
- Upstream: `origin/codex/automatic-runtime-setup`
- build 10実装CI: run `33366232476`、native/bridge-protocolともpass
- build 10 CI URL: `https://github.com/oriyu90/YMM4M/actions/runs/33366232476`
- build 11実装CI: run `33458435181`、native/bridge-protocolともpass
- build 11 CI URL: `https://github.com/oriyu90/YMM4M/actions/runs/33458435181`
- build 12実装CI: run `33464588588`、native/bridge-protocolともpass
- build 12 CI URL: `https://github.com/oriyu90/YMM4M/actions/runs/33464588588`
- GitHub draft release ID: `379098975`
- Draft API tag: `untagged-f83cea1a4b1269305f14`（draftのため暫定。公開前に要確認）
- Draft title: `YMM4M v0.1.0 development candidate`
- Draft state: `draft=true`, `prerelease=true`、未公開
- 現在のdraft preview URL: `https://github.com/oriyu90/YMM4M/releases/tag/untagged-f83cea1a4b1269305f14`
- Draft URLの`untagged-*`部分はmetadata編集で変わるため、正本はrelease IDと`gh api repos/oriyu90/YMM4M/releases/379098975`で確認する。
- Draft target: `4fa15aea6281aa9cf2add55b37f34ee9cdbe8f0b`
- Draft asset: `YMM4M-0.1.0-build12-development-adhoc.dmg`、738,724 bytes、SHA-256 `2891f917ded6710909ced501c4c0f88f6f8a5bc5ecf1f3952a980189a18ded4c`
- Draftは`draft=true`、`prerelease=true`のまま、本文・target・assetをbuild 12へ同期済み。旧build 11 assetはdraftから除去済み。

worktreeで意図的に未追跡のファイルは、延期中の監査書だけである。追加・commit・内容確認をしてはならない。

```text
YMM4M ライセンス監査・実装判断指示.md
```

作業開始時に`git status --short`を確認する。上記以外の差分があれば、ユーザーの変更かを判断し、勝手に破棄しない。

## 3. v0.1.0 development成果物

2026-09-01 build 12がcurrent artifact:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build12-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build12-development-adhoc.dmg`
- DMG size: `738724` bytes
- DMG SHA-256: `2891f917ded6710909ced501c4c0f88f6f8a5bc5ecf1f3952a980189a18ded4c`
- 署名済みhost binary SHA-256: `a875c835e37dc976734e7d5a17fc932107a8f8cb487b45fe65ef2bb01812ce9a`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=12`, ARM64
- 開発者向け詳細設定で選んだフォルダへ一括セットアップが一式を作成できるよう変更（`RuntimeSetupPaths.custom`）。Swift build/contracts（新規 custom-store test 追加）、Python 21/21、20 feature検証、runtime-lock検証、shell構文、DMG監査、catalog一致、GUI smokeがpass。カスタムフォルダへの実クリーンブートストラップは本環境で未実行。
- 詳細: `evidence/development-dmg-build12-2026-09-01.md`。

2026-09-01 build 11:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build11-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-09-01/YMM4M-0.1.0-build11-development-adhoc.dmg`
- DMG size: `736476` bytes
- DMG SHA-256: `734dca85817449312e9083b6f43a13a41bb9a3a91f35337cffd2700c077f4f7d`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=11`, ARM64
- 固定LLVM 15.0.7の自動取得、Rosetta preflight、brew/MinGW案内メッセージ改善。

2026-08-31 build 10:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build10-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build10-development-adhoc.dmg`
- DMG size: `734530` bytes
- DMG SHA-256: `45c11ce14839d3839976d0cad4d38c35834eb38f057a46135cf6513be01a8308`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=10`, ARM64
- 不完全な標準保存先からの実runtime/prefix再生成、通常版YMM4コピー、M:割当、2回目再利用、Lite ZIP導入、DMG監査、GUI smokeがpass。

以下のbuild 9は過去成果物として保持する。

2026-08-31 build 9:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build9-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-31/YMM4M-0.1.0-build9-development-adhoc.dmg`
- DMG size: `716434` bytes
- DMG SHA-256: `e09ceaf0152c3f7e71ac4a7b561b7d2d6f8abf6dc444d0496e4c70333d6db302`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=9`, ARM64
- 自動セットアップの実download/build/stage/prefix/activation、runtime fixtures 8/8、D3D11 compute 100/100、DMG監査、GUI smokeがpass。

以下のbuild 8は過去成果物として保持する。

2026-08-30 build 8:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build8-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build8-development-adhoc.dmg`
- DMG size: `709530` bytes
- DMG SHA-256: `6577e5be1aa053d5829827e9033715f7a993ec00b83765d5f59082e2237b8a40`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=8`, ARM64
- 最終review済みsourceから再生成し、DMG監査とGUI smokeはpass。

以下のbuild 7は過去成果物として保持する。

2026-08-30 build 7:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build7-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build7-development-adhoc.dmg`
- DMG size: `709532` bytes
- DMG SHA-256: `50e845fb94bf3b16a04f31ccfd8e4cc3fe8eea0540618b85f44a04995931a458`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=7`, ARM64
- build 6後の最終reviewでcandidate metadata/runtime再検証、known版切替時の
  previous保持、rollbackのstore containmentを強化。DMG監査とGUI smokeはpass。

以下のbuild 6は過去成果物として保持する。

2026-08-30 build 6追加:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build6-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build6-development-adhoc.dmg`
- DMG size: `708268` bytes
- DMG SHA-256: `dffe518a0a56dd96844154c37cdd66759ce3c4dc3484b1c96f8955172bf91e70`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=6`, ARM64
- 同一4.55.1.x stable assetの公式receipt/runtime境界検証、暫定classification、
  Standard/Lite別shared user-data、previous rollback UIとtamper refusalを追加。

以下のbuild 5は過去成果物として保持する。

2026-08-30 build 5追加:

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build5-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-build5-development-adhoc.dmg`
- DMG size: `621124` bytes
- DMG SHA-256: `54211cd6b908dfe9d694ba4d118a9b749419372e1ac2cf2f24d3a8f50dfd0bf6`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=5`, ARM64
- 通常版4.55.1.1 ZIP/CLI/GUI起動、通常版再起動の初回設定保持、YMM4Mの5設定保持・旧managed path migrationを追加検証。

以下のbuild 4は過去成果物として保持する。

- App: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-development.app`
- DMG: `/Users/user/.ymm4m-dev/audit-artifacts-2026-08-30/YMM4M-0.1.0-development-adhoc.dmg`
- DMG size: `607858` bytes
- DMG SHA-256: `9bc7987d87f967fa967382f110a1dfe0064a2a634d1130a03ee4e2e57df3e2de`
- Bundle: `CFBundleShortVersionString=0.1.0`, `CFBundleVersion=4`, ARM64
- Signature: explicit ad-hoc、`TeamIdentifier=not set`
- Developer ID: 利用不可（ユーザー確認済み）
- Notarization/stapling: 未実施・実施不可
- Gatekeeper通常配布: 不合格を前提とする

DMGにはYMM4、Wine/DXMT binary、CrossOver、Microsoft runtime/font、voice engine、test mediaを含めていない。GitHub assetのdigestとsizeはローカルDMGに一致している。これはdevelopment評価用でありrelease-readyではない。

同じ出力pathへ再buildするとき、build scriptは上書きを拒否する。既存成果物を黙って削除せず、新しいbuild番号/pathを使うか、保持先へ明示的に退避する。

## 4. 今回までに完成した更新耐性

### Runtimeとprefix

- Runtime profile: `wine-11.0-dxmt-e55ad281-patchset5`
- Prefix schema: `2`
- 標準active runtime: `~/Library/Application Support/YMM4M/Runtimes/current`
- version runtime: `~/Library/Application Support/YMM4M/Runtimes/versions/wine-11.0-dxmt-e55ad281-patchset5`
- 標準active prefix: `~/Library/Application Support/YMM4M/Prefixes/current`
- version prefix: `~/Library/Application Support/YMM4M/Prefixes/versions/wine-11.0-dxmt-e55ad281-patchset5-prefix-v2`
- prefixの`ymm4m-runtime-binding.json`へruntime profileとschemaを記録する。
- runtimeとprefixを完成・検証してから`current` symlinkをatomicに切り替える。
- 片側だけ切り替わった場合はbinding不一致で起動を拒否し、次回setupで修復する。
- 旧単一配置`Runtimes/ymm4m-wine-11.0-dxmt`と`Prefixes/YMM4`は、明示setup時に検証後version storeへ移行する。
- 手動・開発者向けcustom pathはversion bindingを要求しないが、runtime hash、prefix安全性、WPF profile検証は迂回しない。

build 9で自動セットアップを実行して以下を確定した。

- 処理中の`Runtimes`が空なのは、不完全なruntimeを見せないための仕様。download/build/validation完了後に初めてstageする。UIにこれを明記し、phase/progressを逐次表示する。
- 従来は`Application Support`の空白をWineのcompile flagが正しく扱えず、MinGW cross-compiler誤検出でbuildが停止していた。破棄可能なsource/build作業領域を`~/Library/Caches/YMM4M`へ分離した。custom rootの空白はpreflightで明示的に拒否する。
- DXMT archiveの空submodule directoryにpinned sourceが入れ子になる不具合を修正し、中断後の再実行でも修復可能にした。
- Homebrew MinGW GCC 15.2/16.2それぞれの「完全な検証済みhash set」だけを受け入れる。variant混在は拒否する。
- 完全ログは`~/Library/Application Support/YMM4M/Logs/automatic-setup.log`。失敗画面にもこのpathを表示する。
- 実セットアップ後、`Runtimes/current -> versions/wine-11.0-dxmt-e55ad281-patchset5`、`Prefixes/current -> versions/wine-11.0-dxmt-e55ad281-patchset5-prefix-v2`のactivationを確認済み。

build 10では通常利用者向けを一括セットアップへ変更した。同意後にユーザーが選ぶのは公式YMM4 ZIP（Standard/Lite）とメディア・プロジェクトフォルダだけ。runtime、prefix、YMM4の検証済みコピー、M:割当、最終検証、設定保存は自動で行う。

- 不完全なruntime/prefix/YMM4 version先と壊れた内部`current`は削除せず各storeの`Recovery`へ退避し、再構築する。有効なactive/old versionは保持する。
- store外へのchannel/Recovery symlinkは変更せず拒否する。
- 一式が全て検証に合格するまでAppStorageを更新しない。
- fresh `wineboot`の任意device初期化例外で対話`winedbg`がpipeを保持する待機を防ぎ、成否にかかわらずprefix専用Wine processを終了する。完了marker検証は維持する。
- 実隔離homeでpartial runtime/prefix/currentから再生成し、通常版YMM4コピー、M:割当、2回目の完全再利用を確認済み。Lite ZIP導入もpass。

主要実装:

- `app/YMM4M/Runtime/RuntimeBootstrapper.swift`
- `app/YMM4M/Integration/VersionedDirectoryChannel.swift`
- `app/YMM4M/Runtime/RosettaWineBackend.swift`
- `runtime/bootstrap.lock.json`
- `runtime.lock.json`

### YMM4 ZIP

- 対応カタログ: `compatibility/ymm4-releases.json`
- 現在known-compatible: `4.55.1.1-Lite`
- 追加known-compatible: `4.55.1.1-Standard`（ZIP導入、CLI、GUI起動まで。詳細Tier AはLiteから推測しない）
- Standard official ZIP SHA-256: `dd5a8db1d929aec72fde39d300d0de15bdfac53e9bd55bc6262942e2bcee5efe`
- Standard EXE SHA-256: `53153b7098d40ad41d3495a57757754f1681731f2c0eaeeee7e821a92a0c33bd`
- Official ZIP SHA-256: `125860147cc33b831fc1a6d6ea996958001c2ead3b0d37f7d900251d5617db9b`
- EXE SHA-256: `96d80e18c52f00f16b7568e96346e5f8dfa99b57b5a531e60ca0c645dda0a822`
- Required runtime profile: `wine-11.0-dxmt-e55ad281-patchset5`
- 標準store: `~/Library/Application Support/YMM4M/YMM4`
- version install: `YMM4/versions/4.55.1.1-Lite`
- active channel: `YMM4/current`

`YMM4ArchiveInstaller`は次を検査する。

- ZIP全体と展開後exeのSHA-256
- 最大archive 2 GiB、展開後4 GiB、最大20,000 entries
- absolute path、`..`、control character、重複名、暗号化entry
- local/central filename不一致、symlink、許可されない展開後file type
- ZIP64は現時点で未対応として拒否

schema 2のmaintenance familyは、4.55.1.1より新しい同一4.55.1.x stable版について、
固定公式GitHub repositoryのasset name/size/SHA-256、AMD64 Windows GUI PE、
Standard/Lite両方で一致を確認した9個の.NET/WPF host-boundary hashを検証する。
合格しても`maintenanceCandidate`であり`knownCompatible`ではない。明示確認後だけ
`current`を切り替え、旧版を`previous`へ保持する。`前のYMM4へ戻す`はpreviousの
catalog/hashを切替前に再検証する。

managed YMM4の`user`は`YMM4/user-data/standard`と`YMM4/user-data/lite`へ分離共有する。
旧`lite-current/user`は初回だけcopyし、sourceを削除しない。競合したdata rootは
自動mergeしない。YMM4固有のversion別設定JSONは書き換えない。

系列外ZIP、official receipt不一致、runtime境界変更、unknown/known-broken classification、managed install内でhashが変わったexeは起動しない。公式asset identityと動作互換を混同しない。

主要実装:

- `app/YMM4M/Launcher/YMM4ArchiveInstaller.swift`
- `app/YMM4M/Launcher/YMM4CompatibilityPolicy.swift`
- `app/YMM4M/App/YMM4MApp.swift`
- `compatibility/ymm4-releases.json`

### UI

通常利用者の操作順は次のとおり。

1. 第三者software取得・buildへの説明を確認して同意
2. `互換環境を一括インストール`
3. 公式YMM4 ZIPを選ぶ
4. YMM4のメディア・プロジェクトフォルダを選ぶ
5. 完了後に`2. YMM4をMacで開く`

最後のボタンはWine上のYMM4をmacOS windowとして開く。展開済みexe、runtime、prefixの手動選択は詳細設定・開発者向けに残している。projectを開く場合は専用media rootを先に選び、contained `.ymmp`だけを`M:`経由で渡す。

## 5. ローカル専用資産と禁止事項

次はローカル試験専用でありcommit禁止。

- Official ZIP: `/Users/user/places/Project/YMM4移植/YukkuriMovieMaker_v4_Lite.zip`
- Existing YMM4 exe: `/Users/user/Library/Application Support/YMM4M/YMM4/lite-current/YukkuriMovieMaker.exe`
- Clean runtime: `/Users/user/.ymm4m-dev/upstream-wine-dxmt-root-managed-surface`
- Dedicated prefix: `/Users/user/.ymm4m-dev/upstream-wine-dxmt-prefix`
- Wine source: `/Users/user/Library/Application Support/YMM4M/Sources/wine-11.0`
- Wine source base: `db11d0fe6a169c457e23d007e20404643d067aa8`
- Wine build: `/Users/user/.ymm4m-dev/wine-build-x86_64`
- DXMT source: `/Users/user/Library/Application Support/YMM4M/Sources/dxmt`
- DXMT source base: `e55ad281c60be97f8815b5848e57cfd9f967d759`
- DXMT build: `/Users/user/.ymm4m-dev/dxmt-build`
- Isolated projects: `/Users/user/.ymm4m-dev/test-projects`
- Xcode: `/Applications/Xcode.app/Contents/Developer`（Xcode 26.6）

禁止事項:

- YMM4 binary/ZIP、Microsoft proprietary runtime/font、CrossOverをcommit/DMGへ入れない。
- DXMTをMITとして扱わない。
- proprietary YMM4を逆コンパイルしない。
- SIP/Gatekeeperを全体無効化しない。
- 既存project/prefix/runtimeを黙って変更・初期化・上書きしない。
- 未検証hashを通すためにvalidationを弱めない。
- WPF、D3D11、D3D12、WebView2、Win32Serviceの問題を一つにまとめない。

## 6. 現在確認済みの機能

- `PROJECT001`: Lite-supported Text/Image/Audio setで3/3 reopen pass
- Finder `.ymmp` open: pass。source project hash不変、contained `M:` mapping
- YMM4 UI: menu、item pane、preview、timeline、dialogue field表示
- WPF: `DisableHWAcceleration=1`をprefix profileとして検証
- 日本語font: Noto Sans CJK JP fallback、preview/exportで欠字なし
- Import: PNG/JPEG、WAV/MP3、animated GIF、H.264/AAC
- Export: FFmpeg software H.264/AAC、非無音audio、画像/日本語描画
- Runtime fixtures: 8/8、compute 100/100、top-level/child HWND、D2D/DWrite
- Native IME overlay: `日本語`の確定文字転送、Add/saveまで
- IMEの正確な判定: `pass_with_workaround`。YMM4 fieldへの直接IME成功ではない
- Official YMM4 ZIP実物を使ったhash、安全展開、version install/current switch contract: pass
- v0.1.0 app GUI起動・clean quit、DMG read-only mount、署名、禁止payload scan: pass

現在の機械可読判定は必ず`compatibility/features.yaml`を正とする。過去のpassより新しいfailureを優先する。

## 7. 既知問題と原因を誤認しないためのメモ

### AquesTalk1

旧reopen失敗controlはvanilla Liteに含まれないAquesTalk1を選択し、owner-modalへ進んでいた。一般project loader failureではない。現component setでは`unsupported`。購入、plugin導入、license判断を無断で行わない。

対象:

- `/Users/user/.ymm4m-dev/test-projects/ime-overlay-core-2026-08-27.ymmp`
- `/Users/user/.ymm4m-dev/test-projects/core-text.ymmp`

正常対照:

- `/Users/user/.ymm4m-dev/test-projects/core-japanese-noto.ymmp`

### Direct IME

同じWine/prefixのNotepadとruntime-matched standalone WPF TextBoxは日本語IMEに成功する。YMM4 Wine content viewまでは確定文字が届くがdialogue fieldが更新されない。YMM4 input-control path内まで切り分け済み。推測Wine patchを作らず、native overlayをversion限定workaroundとして維持する。

### Win32Service/WMI

`YukkuriMovieMaker.Win32Service.exe`のMono native crash bannerとWMI初期化失敗がある。main windowや成功workflowでも出るため、他の失敗原因と断定しない。serviceの役割と機能影響は未特定。

### Community Explorer

`ExplorerViewModel.Refresh`の`ObjectDisposedException`は成功対照でも観測され、project reopen失敗との因果関係はない。

### GIF native stop

DXMT pure-virtual/illegal-instructionを一度だけ観測したが、統制4回で非再現、追加3 exportはbyte-identical。再現可能になるまでpatch原因にしない。

### Save As picker

video splitのin-memory変更は確認できたが、custom WPF Save As pickerがblank surfaceでpersisted split/reopenは未完。WPF一般表示passと同一問題にしない。

## 8. 次回の修正優先順位

### P0: 更新・回復UIを完成させる

2026-08-30更新: YMM4については直前active版の`previous`保持、確認dialog、切替前
catalog/hash検証、tamper拒否、atomic rollback、shared settings contractを実装済み。
runtime/prefixを含む任意version一覧と組合せrollback、interrupted-switch fault injectionは未完。

目的: 今回実装したversion保持を、利用者が安全に回復へ使えるようにする。

実装候補:

1. installed runtime/prefix/YMM4 version一覧を読み取り専用で表示する。
2. binding/catalog/hashが合う旧組合せだけをrollback候補にする。
3. `current`が壊れている、store外を指す、non-symlinkの場合は自動上書きせず明確に停止する。
4. rollbackは確認ダイアログ後にatomic switchし、切替後に全validationを再実行する。
5. interrupted switch、missing target、tampered executable、mismatched runtime/prefixをcontract testへ追加する。
6. 既存version directoryは削除しない。cleanup機能は別設計にする。

完了条件:

- 正常rollback、改変version拒否、store外拒否、片側切替のself-repairを自動testで再現。
- UI文言が何を選び何が変わるか説明する。
- `docs/UPDATE_COMPATIBILITY_AUDIT.md`、`STATUS.md`、evidenceを同時更新。

### P0: AppStorageと旧layout migrationを強化する

2026-08-30更新: 5つの保存値の再起動contract、旧managed pathから実在する`current`への安全な正規化、再実行の冪等性、missing current拒否、custom path保持を実装済み。環境変数が有効な起動ではmigration自体を行わない。

目的: v0.1.0以前に保存された実体pathがupdate後も旧versionを指し続けないようにする。

確認・修正候補:

1. 起動時に保存済み標準旧pathを識別する。ただし任意custom pathと誤認しない。
2. 自動migrationは実体を動かさず、まずsetupを促す表示にするか、明示同意後だけ行う。
3. automatic setup成功後はAppStorageを必ず`current` channelへ正規化する。
4. environment overrideは永続設定を書き換えない。
5. migrationの再実行・途中失敗をidempotent testする。

完了条件:

- build 3以前の保存設定をfixture化し、旧path→新channelの安全な導線が自動testでpass。

### P1: catalog更新設計

schema 2を実装済み。互換familyとruntime hashはbundle内catalogだけを信頼し、remoteの互換classificationは受け取らない。固定公式GitHub APIは未知ZIPの公式asset identity（stable tag、name、size、SHA-256）確認にだけ使う。系列外やoffline失敗はcurrentを変えず停止し、known版はofflineでも使える。将来YMM4M独自remote catalogを行うなら、署名、key rotation、rollback/freeze protection、schema version、atomic cache、offline fallback、失効方針を先に設計する。

完了条件:

- trust modelが文書化され、署名検証を迂回する経路がない。
- 署名方式を確定できなければ実装せず、現状を明示する。

### P1: Win32Service crashの機能影響を分離する

1. 公開log、process exit、window stateだけから、serviceが担当する公開機能を一つずつ対照試験する。
2. WMI、WebView2、media、voice、project処理を別軸で記録する。
3. 公開reproducerなしにWine/WPF patchを追加しない。
4. 原因不明なら未解決として残す。

### P1: Tier A編集・メディア残件

1. Liteで利用可能なsupported voice engineの有無を公式情報とローカル構成から確認。追加license/account/purchaseは無断で行わない。
2. TextItemでduplicate、move、trim/split、delete、undo/redo、日本語変更。
3. video thumbnail、split、save/reopen。
4. speakerからの可聴playback。
5. effects、残りformats。
6. Windows reference export比較。
7. drag-and-drop `DND001`、clipboard `CLIP001`。

各項目は一つずつ再現条件、入力hash、出力、反復回数を証拠化する。

### P2: Direct IME

native overlayは動作しているため、推測修正を優先しない。公開API再現条件またはYMM4公式入力経路の情報が得られた場合だけ再開する。直接IMEを直せていない状態を`pass`へ変更しない。

## 9. 安全な起動・試験コマンド

通常のYMM4診断起動:

```sh
YMM4M_WINE='/Users/user/.ymm4m-dev/upstream-wine-dxmt-root-managed-surface/bin/wine' \
YMM4M_PREFIX='/Users/user/.ymm4m-dev/upstream-wine-dxmt-prefix' \
YMM4M_EXE='/Users/user/Library/Application Support/YMM4M/YMM4/lite-current/YukkuriMovieMaker.exe' \
YMM4M_WINEDEBUG='-all' \
tools/run-ymm4.sh
```

raw Wine起動は同じallowlistを明示できる診断時に限る。host credentials、agent sockets、`DYLD_*`などloader injectionを継承させない。`pgrep -fal`のようにcommand line/environmentを表示し得る確認を使わず、`pgrep -x YMM4M >/dev/null`のような存在確認に留める。

Runtime fixtures:

```sh
YMM4M_WINE='/Users/user/.ymm4m-dev/upstream-wine-dxmt-root-managed-surface/bin/wine' \
YMM4M_PREFIX='/Users/user/.ymm4m-dev/upstream-wine-dxmt-prefix' \
tools/run-runtime-fixtures.sh
```

実公式ZIP contract:

```sh
YMM4M_ARCHIVE_TEST="$PWD/YukkuriMovieMaker_v4_Lite.zip" \
YMM4M_YMM4_CATALOG="$PWD/compatibility/ymm4-releases.json" \
swift run YMM4MContractTests
```

この試験は一時storeを使う。YMM4 ZIPを編集・commitしない。

## 10. 最低限の回帰gate

コード変更後:

```sh
swift build -Xswiftc -warnings-as-errors
swift run YMM4MContractTests
python3 -m unittest discover -s tests/unit -p 'test_*.py'
python3 tools/validate-runtime-lock.py
python3 tools/validate-compatibility.py
sh -n tools/build-app.sh tools/build-development-dmg.sh \
  tools/bootstrap-wine-dxmt-runtime.sh tools/create-prefix.sh \
  tools/configure-japanese-fonts.sh tools/setup-prefix-from-runtime.sh \
  tools/stage-clean-wine-dxmt-runtime.sh
plutil -lint app/YMM4M/Resources/Info.plist
git diff --check
```

現baseline:

- Swift warnings-as-errors: pass
- Swift contracts: pass
- Python unit: 16/16
- compatibility registry: 20 features validate
- 実公式ZIP contract: pass
- runtime fixtures: 8/8、compute 100/100
- GitHub CI: nativeとbridge protocol pass

Runtime/patch/prefixを変更したら8 fixtureとcompute 100回を必ず再実行する。YMM4 workflowに関わる変更なら実YMM4の対象workflowも分離projectで再実行する。DMGを作る場合は、read-only mount、strict codesign、ARM64、catalog同梱hash、禁止payload scan、GUI launch/clean quitまで行う。

終了時:

- 専用prefixのYMM4/Wine processが残っていないこと。
- macOS input sourceがABCであること。
- tracked credential pattern scanが0件であること。
- `compatibility/features.yaml`、`STATUS.md`、evidenceが同じcandidateを示すこと。

## 11. 文書更新ルール

修正時は最低でも次を同期する。

- 機械可読な現在結果: `compatibility/features.yaml`
- 人間向け状態: `STATUS.md`
- 恒久判断・証拠索引: `COMMON_RULES.md`
- 次回作業地点: この文書
- 変更履歴: `CHANGELOG.md`
- 再現条件・hash・結果: 新しい`evidence/*.md`
- 更新設計を変えた場合: `docs/UPDATE_COMPATIBILITY_AUDIT.md`
- runtime取得/buildを変えた場合: `docs/RUNTIME_BOOTSTRAP_DESIGN.md`とlock files
- UI手順を変えた場合: `docs/MAC_SETUP.md`と`README.md`

互換性claimはevidenceなしに更新しない。過去成功を理由にcurrent failureをpassのままにしない。

## 12. Commit・push・draft Release運用

- Branch prefixは`codex/`を維持する。
- 延期中監査書をstageしない。YMM4 ZIP/binaryもstageしない。
- commit前に`git status --short`と`git diff --cached --check`を確認する。
- push後は対象HEADのGitHub Actionsが完了するまで待つ。
- `v0.1.0` draft releaseを更新するときはrelease ID `379098975`を先にAPIで確認する。
- 新しいdraftを重複作成しない。
- assetを差し替えたらlocal/hosted SHA-256とsizeを再照合する。
- draftのtarget commitを更新し、`draft=true`、`prerelease=true`を再確認する。
- ユーザーの別承認なしにpublishしない。
- Developer IDがないため、development DMGを署名・公証済みまたはrelease-readyと呼ばない。

確認例:

```sh
gh api repos/oriyu90/YMM4M/releases/379098975 \
  --jq '{tag_name,target_commitish,draft,prerelease,assets:[.assets[]|{name,size,digest}]}'
```

## 13. 完了済み作業を繰り返さない

- PROJECT001一般loader診断とAquesTalk1分離は完了済み。
- 未修正WineD3D/D3DMetal/DXMT baseline採取は完了済み。
- managed Metal view、D2D/DWrite、font fallback patchの根拠採取は完了済み。
- Finder `.ymmp` open、M: containmentは完了済み。
- Official YMM4 Lite 4.55.1.1 ZIP/exe hashの確定は完了済み。
- versioned install、atomic channel primitive、real ZIP contractは完了済み。
- v0.1.0 development build 10のlocal DMG監査、draft本文、target、asset同期は完了済み。公開していない。

新しい失敗・変更軸がない限り、上記を最初からやり直さない。既存evidenceを読み、変更範囲に必要な回帰だけを追加する。

## 14. Release-readyへ進むための未完gate

- Lite-supported voice workflowとTier A編集・メディア・再生の完了
- DND/clipboard、Windows reference、OS/hardware matrix
- Win32Service crashの機能影響
- long-duration soak、fault injection、crash recovery
- runtime/prefixを含む完全なversion一覧rollback、automatic crash-loop recovery、clean-machine recovery
- runtime source/component inventoryと配布方針
- Developer ID、必要entitlement、署名、公証、stapling、Gatekeeper評価
- 全gate完了後の最終license audit

Developer IDが利用不可の間は、最後の5項目のうち署名・公証系は明示的blockerである。それでも通常開発、修正、回帰、development DMG、draft Release更新は可能だが、公開releaseへ昇格してはならない。

## 15. 次回セッションの推奨開始アクション

1. 必須文書を読む。
2. `git status --short`、branch、HEAD、draft release API、最新CIを確認する。
3. `compatibility/features.yaml`と`STATUS.md`のcurrent failure/partial/untestedだけを抽出する。
4. 残るP0のruntime/prefix組合せrollbackまたはinterrupted-update fault injectionから一つを選び、失敗contractを先に追加する。
5. 最小修正を実装し、該当contract→全host gate→必要ならruntime/YMM4回帰の順で通す。
6. evidenceと全正本を同期する。
7. 延期監査書を除外してcommit/pushし、CI成功まで確認する。

判断に迷った場合は、互換性を広く推測するより、既存versionを壊さず明確に停止する方を選ぶ。
