# NASVIdeo

**コマ送り、区間リピート、ブックマークで、見たい場面を繰り返し確認できる Windows 向け動画プレイヤーです。**

A lightweight Windows video player for reviewing footage frame by frame, looping a section and returning to saved moments. [English quick start](#english)

**Windows 10 / 11 x64** · **C++17** · **GPL-3.0-only** · [0.2.9 Preview](https://github.com/neoaxissystems-prog/NASVIdeo/releases/tag/v0.2.9-preview)

> [!IMPORTANT]
> **現在はソースコードのみの公開です。** GitHub の ZIP には起動用の EXE、インストーラー、内蔵コーデックは含まれません。初めての方は [ビルド手順](#build) から始めてください。

[できること](#features) · [ビルド](#build) · [操作例](#playback) · [キー一覧](docs/controls.md) · [困ったとき](#faq) · [English](#english)

![NASVIdeo 0.2.4 RC9 の起動画面。下部にシークバー、音量、コマ戻し、再生、コマ送りなどの操作ボタンが並びます。](docs/player.png)

<a id="features"></a>
## できること

**0.2.9 Preview** では、同じ Windows セッションで別の動画を開くと、起動中のウィンドウで再生します。ファイルを指定せずに再度起動すると、再生を続けたままウィンドウを前面に戻します。

別途 libVLC を使う場合のメモリ使用量と、コマ送り後の再開位置も調整しました。高速操作後のコマ飛びや音声同期は引き続き検証中です。

| やりたいこと | 操作 |
| --- | --- |
| 動きの細部を確認する | 左右キーで10秒ずつ移動し、Shift を押しながら左右キーで1コマずつ調整 |
| 同じ区間を繰り返し見る | R キーで開始点と終了点を指定。再生速度は0.5～2倍に調整可能 |
| あとで同じ場面に戻る | B キーで位置を登録し、Ctrl＋B で一覧から選択 |
| 気になる場面を画像に残す | Ctrl＋C でコピー、Ctrl＋S で PNG 保存 |
| 字幕のタイミングを合わせる | 外部 SRT を読み込み、Ctrl＋← / → で0.1秒ずつ調整 |
| 複数の動画を続けて見る | 動画をまとめてドロップし、P キーで再生リストを表示 |

<a id="build"></a>
## ビルドして起動する

### 1. ソースとツールを用意する

1. [0.2.9 Preview のソース ZIP](https://github.com/neoaxissystems-prog/NASVIdeo/archive/refs/tags/v0.2.9-preview.zip) をダウンロードして展開します。開発中の最新版を試す場合は、GitHub の **Code → Download ZIP** を選びます。
2. [LLVM-MinGW の Releases](https://github.com/mstorsjo/llvm-mingw/releases) から、Windows 用の **UCRT・x86_64** 版を取得して展開します。ビルド確認に使用した版は `20261215` です。
3. ソースの `build.ps1` があるフォルダーで PowerShell を開きます。

### 2. コンパイルする

下のパスを、実際に `clang++.exe` と `windres.exe` が入っているフォルダーに置き換えます。

```powershell
.\build.ps1 -ToolchainBin 'C:\Tools\llvm-mingw\bin'
```

両方のコマンドが PATH に登録済みなら、`.\build.ps1` だけでビルドできます。

### 3. 動画を開く

```powershell
.\build\NASVIdeo.exe --ja
```

起動画面をクリックするか、動画をドロップしてください。最初の動作確認には、PC 内にある **H.264 映像と AAC 音声の MP4** をおすすめします。動画を指定して起動する場合は、言語指定をファイル名の前に置きます。

```powershell
.\build\NASVIdeo.exe --ja "C:\Videos\sample.mp4"
```

出力先は `build` です。F1 で利用条件を表示できるよう、`Terms-ja.txt`、`Terms-en.txt`、`LICENSE` は EXE と一緒に保管してください。

<a id="playback"></a>
## 操作例

### 12秒から18秒までを繰り返す

1. シークバーで **00:12** に移動し、<kbd>R</kbd> を押して開始点 A を設定します。
2. **00:18** で再び <kbd>R</kbd> を押します。開始点 A に戻ります。一時停止中なら <kbd>Space</kbd> で再生します。
3. もう一度 <kbd>R</kbd> を押すと区間リピートを解除できます。

終了点 B は開始点 A から **0.15秒を超える間隔** を空けて設定してください。間隔が短いと指定が解除されます。

### 1コマずつ確認して再生に戻る

<kbd>Space</kbd> で一時停止し、<kbd>Shift</kbd>＋<kbd>→</kbd> でコマ送り、<kbd>Shift</kbd>＋<kbd>←</kbd> でコマ戻し。もう一度 <kbd>Space</kbd> を押すと、その位置から再生します。下部の再生ボタンの両隣でも操作できます。位置の精度は動画の圧縮方式やタイムスタンプに左右されます。

### 字幕を自動で表示する

`sample.mp4` と `sample.srt` を同じフォルダーに置いて動画を開きます。別名の字幕を選ぶには <kbd>S</kbd> を使います。すでに字幕が表示されている場合は、最初の <kbd>S</kbd> で解除し、もう一度押してファイルを選びます。

### よく使うキー

| キー | 操作 |
| --- | --- |
| Enter / F | 全画面の切り替え。Esc で解除 |
| ↑ / ↓ | 音量を5ポイントずつ調整。長押しも可能 |
| Ctrl＋↑ / ↓ | 再生速度を0.1倍ずつ調整 |
| M | 消音の切り替え |
| F3 | CPU 使用率と表示フレームレートを確認 |
| F4 | ツールとキー割り当ての変更 |

[その他のショートカットと英語表記](docs/controls.md)

<a id="faq"></a>
## 困ったとき

<details>
<summary>ZIP を展開しても NASVIdeo.exe がありません</summary>

公開中の ZIP はソースコードです。[ビルド手順](#build) を完了すると、展開したフォルダーの中に `build\NASVIdeo.exe` が作成されます。コンパイラーが見つからない場合は、`-ToolchainBin` に指定したフォルダーの直下に両方の EXE があるか確認してください。

</details>

<details>
<summary>動画を選択できるのに再生できません</summary>

公開版は Windows Media Foundation を使います。標準再生経路は MP4、AVI、WMV が対象です。同じ拡張子でも映像・音声コーデックによっては再生できません。MKV や WebM などはファイル選択画面に表示されますが、この版では別途 libVLC が必要です。

過去の評価版から設定を引き継いだ場合は、F2 で「通常再生」を選び、「GPUデコードを試す（内蔵）」をオフにします。右下の設定でも「内蔵を優先（次回から）」と「MP4 内蔵フレーム同期」をオフにしてください。特定の動画で再生方式が自動で変わる場合は、F2 の「カクつき検知・自動最適化」から「再生方式の自動最適化」をオフにして再度開きます。

</details>

<details>
<summary>省負荷モードや回転が使えません</summary>

公開ソースには libVLC とプラグインを同梱していません。内蔵再生への切り替え、回転、VDI 向けのフレームレート制限など、内蔵再生を使う操作はこの構成では利用できません。Citrix VDI 実機での性能は未検証です。

</details>

<details>
<summary>ブックマークを登録できません</summary>

「履歴オフ」では登録できません。Ctrl＋Shift＋P で状態を切り替えられます。登録上限は全体で200件です。Ctrl＋B から不要な登録を削除できます。

</details>

## 設定とフィードバック

設定は `%LOCALAPPDATA%\Neo Axis Systems\NASVIdeo\player.ini` に保存されます。再生位置やブックマークが含まれる場合があります。[プライバシーについて](PRIVACY.md)

[不具合の報告・機能の提案](https://github.com/neoaxissystems-prog/NASVIdeo/issues) には、アプリの版、Windows のバージョン、動画の形式、再現手順、期待した動作と実際の動作を添えてください。社内動画や設定ファイルは添付しないでください。セキュリティ上の問題は [非公開の連絡方法](SECURITY.md) をご覧ください。

<a id="english"></a>
## English quick start

Opening another video reuses the current window in the same Windows session. Launching without a file restores the window and keeps playback running. This preview also adjusts memory use and frame-step recovery with optional libVLC. Frame accuracy and audio sync after rapid stepping are still under evaluation.

**0.2.9 is a source-only preview for Windows 10 / 11 x64.** The repository contains the native C++ player, its icon and a PowerShell build script. No installer, prebuilt player, legacy compatibility app or codec bundle is included.

1. Extract the [0.2.9 Preview source archive](https://github.com/neoaxissystems-prog/NASVIdeo/archive/refs/tags/v0.2.9-preview.zip) and the Windows x86_64 UCRT build of [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases).
2. Open PowerShell in the directory containing `build.ps1`. Replace the example path with the directory containing `clang++.exe` and `windres.exe`. Omit `-ToolchainBin` and its argument if both tools are on PATH.

```powershell
.\build.ps1 -ToolchainBin 'C:\Tools\llvm-mingw\bin'
.\build\NASVIdeo.exe --en
```

3. Drop a local H.264/AAC MP4 onto the window. Press **Space** to pause, **Shift + Left / Right** to step and **R** three times to set the start, set the end and clear a loop. [Full keyboard guide](docs/controls.md)

The Windows playback path handles compatible MP4, AVI and WMV files. Other formats and features such as rotation and low-load modes require the optional libVLC backend. If settings were carried over from an evaluation build, select **F2 → Normal** and disable built-in playback preferences and automatic switching.

See [Privacy](PRIVACY.md) before filing an [issue](https://github.com/neoaxissystems-prog/NASVIdeo/issues). Report security problems [privately](SECURITY.md).

## License

© 2026 Neo Axis Systems. [GNU GPL version 3 only](LICENSE) (GPL-3.0-only). No warranty to the extent permitted by law. Earlier evaluation packages retain their own notices.

公開したソースには GNU GPL バージョン3のみを適用します。過去の評価パッケージには各版の利用条件が適用されます。第三者のソフトウェアにはそれぞれのライセンスが適用されます。
