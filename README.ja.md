# EndfieldHUD

<a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/hero.ja.png" alt="EndfieldHUD" width="100%"></a>

<p align="center">
  <a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/button-release.png" alt="最新リリース v1.3.1" height="36"></a>
  <a href="LICENSE"><img src="docs/media/readme/panels/button-license.png" alt="ライセンス：MIT" height="36"></a>
  <a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/button-feedback.ja.png" alt="不具合の報告・ご意見" height="36"></a>
</p>

<p align="center">
  <a href="README.md"><img src="docs/media/readme/panels/lang-en.png" alt="English" height="36"></a>
  <a href="README.zh-CN.md"><img src="docs/media/readme/panels/lang-zh-cn.png" alt="简体中文" height="36"></a>
  <a href="README.zh-TW.md"><img src="docs/media/readme/panels/lang-zh-tw.png" alt="繁體中文" height="36"></a>
  <a href="README.ja.md"><img src="docs/media/readme/panels/lang-ja-active.png" alt="日本語" height="36"></a>
  <a href="README.ko.md"><img src="docs/media/readme/panels/lang-ko.png" alt="한국어" height="36"></a>
</p>

EndfieldHUD は『アークナイツ：エンドフィールド』をモチーフにしたデスクトップ HUD です。Windows スタートメニュー版では、左側に検索とランチャー、右側にメモ、ファイル、音楽、システム情報などのツールを配置しています。

- **ホーム検索**では、インストール済みアプリ、インデックス済みのローカルファイル、Windows 設定、HUD モジュール、タスクを探せます。ピンインの頭文字検索と簡易計算にも対応しています。
- **タスク**には優先度とリマインダーを設定できます。`.ics` として書き出して Windows カレンダーに取り込めます。インストーラー版では Windows の通知も利用できます。
- **Clash パネル**では、対応コントローラーに接続してプロキシの切り替えやルール、接続、ログの確認ができます。
- **対応言語**は日本語、English、简体中文、繁體中文、한국어です。

<a name="installation"></a>

## Windows 版のインストール

Build 20 は **Windows 11 x64** 向けです。インストーラーを実行するか、ポータブル版を展開して `EndfieldHUD.exe` を起動してください。通知領域から、または <kbd>Ctrl</kbd> + <kbd>`</kbd> で HUD を開けます。ショートカットはアプリ内で変更できます。

[インストーラー（EXE）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-setup.exe) · [ポータブル版（ZIP）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-portable.zip) · [SHA-256 チェックサム](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-SHA256SUMS.txt) · [リリースノート](https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20)

このリポジトリには [macOS 版のソースコード](Sources) もあります。今回の配布パッケージは Windows 版です。

<img src="docs/media/readme/panels/sub-linux.ja.png" alt="Linux：Hyprland / コミュニティ移植版" width="100%">

<a href="https://github.com/OctoberPrayRain/HyprEndfield"><img src="docs/media/readme/panels/banner-linux.png" alt="Linux：Hyprland 向けの HyprEndfield" width="100%"></a>

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-download.ja.png" alt="ダウンロード" width="112"></td>
<td><a href="https://github.com/OctoberPrayRain/HyprEndfield"><b>HyprEndfield</b></a>（作者：<a href="https://github.com/OctoberPrayRain">OctoberPrayRain</a>）</td>
</tr>
</table>

> [!WARNING]
> HyprEndfield は OctoberPrayRain さんが作ったコミュニティ移植版で、私が作ったものではありません。ご利用は自己責任でお願いします。使用によって生じたいかなる損失についても責任を負いません

<br>

<img src="docs/media/readme/panels/sub-using.ja.png" alt="HUD の使い方" width="100%">

![HUD の開閉](docs/media/readme/opening.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-controls.ja.png" alt="操作" width="112"></td>
<td>左右のボタンで画面を切り替え、右側はスクロールできます。<b>Esc</b> は編集中の項目を先に閉じ、その後 HUD を閉じます。HUD を閉じてもアプリは動き続けます。終了するには赤い電源ボタンを押すか、メニューバーのアイコンを右クリックしてください</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-02-require.ja.png" alt="//動作環境" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-mac.ja.png" alt="Mac" width="112"></td>
<td>Apple M シリーズチップ：<b>macOS 11 以降</b>。Intel：<b>macOS 10.15.4 以降</b>。一部の機能には、より新しい OS や対応するハードウェアが必要です</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-windows.ja.png" alt="Windows" width="112"></td>
<td><b>Windows 11（64 ビット、x64）</b>。Windows 10 と ARM64 には対応していません。Direct3D 11 に対応したグラフィックカードと、約 64 MiB のディスク容量が必要です</td>
</tr>
</table>

<img src="docs/media/readme/panels/sub-permissions.ja.png" alt="権限：必要なときだけ" width="100%">

必要な機能を使うときに、次の権限を許可してください。

| 権限 | 用途 |
| --- | --- |
| **アクセシビリティ** | 作業モードからコントロールセンターを通じて macOS の集中モードを切り替えます。許可なしでもタイマーは使えます |
| **システムオーディオ録音** | macOS 14.2 以降の実験的なアプリ別音量調整に使います。音声は保存しません |
| **オートメーション** | 対応する音楽アプリの操作に使います。macOS に確認されたときに許可してください |
| **通知** | 更新のお知らせとカレンダーのリマインダーに使います |
| **ファイルとフォルダ** | 自分で選んだファイル、画像、動画を開くために使います |

> [!TIP]
> 権限は **システム設定 → プライバシーとセキュリティ**で確認できます。通知は専用の設定画面があります

<br>

<img src="docs/media/readme/panels/section-03-functions.ja.png" alt="//機能" width="100%">

![HUD の画面切り替え](docs/media/readme/modules.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-desk.ja.png" alt="デスクツール" width="100%">

| ツール | できること |
| --- | --- |
| [**メモ**](docs/notes-canvas.md) | 文字や絵、ToDo リスト、画像、動画を追加できます。パネルをピン留めすれば、別のモジュールに切り替えても消えません |
| [**一時ファイルシェルフ**](docs/file-shelf.md) | ファイルをドロップしてプレビューし、また取り出せます。元のファイルは元の場所に残ります |
| [**クリップボードキャッシュ**](docs/clipboard-cache.md) | 最近コピーしたテキスト、リンク、画像、ファイルを見返せます。履歴はアプリ終了時に消えます |
| [**アーカイブ**](docs/archive.md) | 文書を自分のカテゴリで整理できます。文字の装飾や画像・動画にも対応しています |
| [**アプリのショートカット**](docs/app-shortcuts.md) | 好きな名前とアイコンでアプリを追加できます |

<img src="docs/media/readme/panels/sub-media.ja.png" alt="メディア" width="100%">

| ツール | できること |
| --- | --- |
| [**電子リーダー**](docs/reader.md) | 小説や PDF を読み、しおりを付けたり拡大したりできます |
| [**メディア編集**](docs/media-assembly.md) | 画像や動画の切り抜き、色などの調整、フィルター、ステッカーを使えます |
| [**プロジェクション**](docs/projection.md) | 画面いっぱいのキャンバスに描けます。ドットの背景も選べます |
| [**再生中**](docs/now-playing.md) | アルバムアートや取得できる歌詞を表示し、再生を操作できます |

<img src="docs/media/readme/panels/sub-system.ja.png" alt="システム" width="100%">

| ツール | できること |
| --- | --- |
| [**作業モード・音量**](docs/audio-and-work-mode.md) | 集中モードへの切り替えや音声デバイスの変更、[対応する音量の調整](docs/per-app-audio.md)ができます |
| [**カレンダー**](docs/calendar.md) | タイマーやストップウォッチを使い、予定とリマインダーを登録できます |
| [**バッテリー・ストレージ・アクティビティモニタ**](docs/storage-and-activity.md) | 充電状態、ディスク容量、CPU、RAM、実行中のアプリを確認できます |

<img src="docs/media/readme/panels/sub-endfield.ja.png" alt="エンドフィールド" width="100%">

| ツール | できること |
| --- | --- |
| [**マップ**](docs/map.md) | オフラインの地形図を見て、ピンを置いたりカスタマイズしたりできます |
| [**クロージャのミニゲーム**](docs/orbipom-runtime.md) | 「バブル、合体！」で遊べます |
| [**イベントログ**](docs/event-log.md) | 管理人になった気分で、イベントログをチェックできます |
| [**個人 ID**](docs/personal-profile.md) | 自分のカードをカスタマイズできます。プロフィール情報は自由に編集できます |
| [**アカウント連携**](docs/account-linking.md) | HYPERGRYPH のゲームアカウントを連携すると、プロフィール情報や理性の回復カウントダウンを表示できます |

<sub>※ アカウント連携は任意です</sub>

![「バブル、合体！」のプレイ映像](docs/media/readme/minigame.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-settings.ja.png" alt="設定とプライバシー" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-theme.ja.png" alt="テーマ" width="112"></td>
<td><a href="docs/settings.md"><b>設定</b></a>では、テーマ、傾き、時計、アイコン、アニメーションを変更できます</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-language.ja.png" alt="言語" width="112"></td>
<td>HUD は英語、簡体字中国語、繁体字中国語、日本語、韓国語に対応しています</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-privacy.ja.png" alt="プライバシー" width="112"></td>
<td>メモや設定はこの Mac に保存されます。連携したコミュニティアカウントの認証情報は macOS のキーチェーンに保存します。更新は GitHub から届きます。メニューバーか <b>このアプリについて</b>で更新の確認や設定ができます</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-04-credits.ja.png" alt="//クレジット" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-made-by.ja.png" alt="制作" width="112"></td>
<td><a href="https://github.com/canyueY">胃疾癣</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-inspired-by.ja.png" alt="着想元" width="112"></td>
<td>『アークナイツ：エンドフィールド』、<a href="https://github.com/QinAnze/zmd-charge">QinAnze</a>、<a href="https://www.bilibili.com/video/BV1DBaP6yEHs/">llynxxx</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-license.ja.png" alt="ライセンス" width="112"></td>
<td>オリジナルのコードは <a href="LICENSE">MIT ライセンス</a>で公開しています。第三者の素材やライブラリには、それぞれの利用条件が適用されます。<a href="CREDITS.md">クレジット一覧</a></td>
</tr>
</table>

<sub>※ 非公式のファンプロジェクトです。ゲームの画像やブランドの権利は HYPERGRYPH および各権利者に帰属します</sub>

<br>

<img src="docs/media/readme/panels/signoff.png" alt="END OF TRANSMISSION. SEE YOU ON TALOS-II, ENDMINISTRATOR." width="100%">

<a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/footer.ja.png" alt="[ 不具合を報告 ]" width="100%"></a>
