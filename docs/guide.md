[ホーム](../README.md) · [使い方](guide.md) · [ショートカット](shortcuts.md) · [FAQ](faq.md) · [動作確認](beta.md)

# 使い方

同じ Windows セッションで別の動画を開くと、起動中のウィンドウで再生します。ファイルを指定せずに再度起動すると、再生を続けたままウィンドウを前面に戻します。

F1 で対応形式と利用条件、F2 で再生情報を確認できます。内蔵再生専用の省負荷モード、自動切替、回転には対応していません。

| やりたいこと | 操作 |
| --- | --- |
| 動きの細部を確認する | 左右キーで10秒ずつ移動し、Shift を押しながら左右キーで1コマずつ調整 |
| 同じ区間を繰り返し見る | R キーで開始点と終了点を指定。再生速度は0.5～2倍に調整可能 |
| あとで同じ場面に戻る | B キーで位置を登録し、Ctrl＋B で一覧から選択 |
| 気になる場面を画像に残す | Ctrl＋C でコピー、Ctrl＋S で PNG 保存 |
| 字幕のタイミングを合わせる | 外部 SRT を読み込み、Ctrl＋← / → で0.1秒ずつ調整 |
| 複数の動画を続けて見る | 動画をまとめてドロップし、P キーで再生リストを表示 |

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

## ビルド

### 1. ソースとツールを用意する

1. [0.3.0 Open Beta 1 のソース ZIP](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Source.zip?icon=65d4feb) をダウンロードして展開します。開発中の最新版を試す場合は、GitHub の **Code → Download ZIP** を選びます。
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

配布ファイルも作る場合は NSIS 3.13 を用意し、PowerShell 7 で次のように実行します。

~~~powershell
.\package.ps1 -ToolchainBin C:\llvm-mingw\bin -MakeNSIS C:\NSIS\makensis.exe
~~~
