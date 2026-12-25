# NASVIdeo

Windows x64 向けの軽量動画プレイヤーです。キーボードでコマ送りとコマ戻しができ、区間リピートやブックマークで同じ場面を繰り返し確認できます。

A lightweight Windows x64 video player with frame stepping, A–B looping, bookmarks and external SRT subtitles.

![NASVIdeo 0.2.4 RC9 の起動画面](docs/player.png)

**0.2.4 RC9 · ソースコード公開版 / Source only**

このリポジトリにはネイティブ版 NASVIdeo.exe のソース、アイコン、ビルド手順を収録しています。インストーラー、ポータブル版、内蔵コーデック、旧互換版は含みません。GitHub の「Download ZIP」はソースコードです。

[ビルド手順 / Build](#build) · [操作ガイド / Controls](docs/controls.md) · [プライバシー / Privacy](PRIVACY.md) · [License](LICENSE)

## Build

Windows 10 / 11 x64、PowerShell、[LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases) の Windows x86_64 UCRT 版を使用します。展開したツールチェーンの bin を PATH に追加し、リポジトリ直下で以下を実行します。

Use PowerShell on Windows x64 with the bin directory of LLVM-MinGW (x86_64 UCRT) on PATH. Alternatively, pass its full path with -ToolchainBin.

```powershell
.\build.ps1
.\build\NASVIdeo.exe --ja
# English UI
.\build\NASVIdeo.exe --en
```

例 / Example
```powershell
.\build.ps1 -ToolchainBin 'C:\Tools\llvm-mingw\bin'
```

ビルドには clang++.exe と windres.exe が必要です。動作確認に使ったツールチェーンは LLVM-MinGW 20261215 UCRT x86_64 です。出力先は build フォルダーです。F1で利用条件を表示するため、Terms-ja.txt と Terms-en.txt を実行ファイルと一緒に置いてください。

## Playback

Windows 標準のメディア機能を使用します。まずローカルの H.264 / AAC MP4 をお試しください。再生できる形式やコマ精度は動画と環境によって異なります。内蔵優先、内蔵への切り替え、回転や省負荷モードなど、libVLC が必要な機能はこの構成では利用できません。以前の評価版から設定を引き継ぐ場合は、内蔵優先と省負荷モードをオフにしてください。

The native player uses Windows Media Foundation. Start with a local H.264/AAC MP4. Format support and frame accuracy vary. This source release excludes libVLC, its plug-ins, the installer and the legacy compatibility player. Features requiring the optional backend, including rotation and low-load modes, are unavailable without it. No prebuilt application is distributed here.

## License

© 2026 Neo Axis Systems. [GNU GPL version 3 only](LICENSE) (GPL-3.0-only). No warranty to the extent permitted by law. This license covers the published source tree. Earlier evaluation packages retain their own notices.

公開したソースには GNU GPL バージョン3のみを適用します。過去の評価パッケージには各版の利用条件が適用されます。第三者のソフトウェアにはそれぞれのライセンスが適用されます。
