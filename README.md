<h1 align="center"><img src="docs/icon.png" width="42" alt=""> NASVIdeo</h1>

<p align="center">コマ送り、区間リピート、ブックマークに対応した軽量動画プレイヤーです。</p>

[**0.3.0 Open Beta 1**](https://github.com/neoaxissystems-prog/NASVIdeo/releases/tag/v0.3.0-beta.1) ![Windows x64](https://img.shields.io/badge/Windows-x64-2368af) [![Downloads](https://img.shields.io/github/downloads/neoaxissystems-prog/NASVIdeo/total)](https://github.com/neoaxissystems-prog/NASVIdeo/releases) [![GPL v3](https://img.shields.io/badge/license-GPL--3.0--only-6741a5)](LICENSE)

**[English](README.en.md)**

[使い方](docs/guide.md) · [ショートカット](docs/shortcuts.md) · [FAQ](docs/faq.md) · [更新履歴](CHANGELOG.md)

## ダウンロード

**アイコンを更新しました。** バージョンは 0.3.0 Open Beta 1 のままです。赤紫の新アイコンに切り替えるには、本体を終了して通常版を再インストールするか、新しいポータブル版を別フォルダーに展開してください。再生機能に変更はありません。

Windows 10 / 11 x64 · Windows Media Foundation · 日本語・英語

> **このバージョンは未署名です。** 実行・展開前に [SHA-256 一覧](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/SHA256SUMS.txt?icon=65d4feb) と[照合](SIGNING.md)してください。Windows の保護機能は無効にしないでください。

| 種類 | 使い方 |
| --- | --- |
| [通常版（インストーラー）](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Setup-x64.exe?icon=65d4feb) | 本体を終了してから実行します。現在のユーザーの「プログラムから開く」に登録されます。 |
| [ポータブル版](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Portable-x64.zip?icon=65d4feb) | ZIP をすべて展開し、NASVIdeo.exe を実行します。 |

どちらも既定のアプリを変更しません。**コーデックは同梱していません。** 追加の特許許諾が必要となり得る H.264、HEVC、AAC などのデコーダーも対象です。 再生できる形式は Windows の構成によります。

<p align="center"><a href="docs/loop-ja.gif"><img src="docs/loop-ja.gif" width="640" alt="夕暮れの山を飛ぶ鳥の映像で、区間を指定して繰り返し再生"></a></p>

_区間リピートの操作例。[静止画で見る](docs/player-ja.png)_

## 最初の1分

1. 動画をウィンドウにドロップします。**O** でも開けます。
2. **← / →** で10秒ずつ移動し、**Space** で一時停止。**Shift + ← / →** で1コマずつ確認できます。
3. **Enter** で全画面に切り替え、**↑ / ↓** で音量を調整します。

### 同じ場面を繰り返す

開始位置で **R**、終了位置でもう一度 **R** を押します。一時停止中なら **Space** で再生します。3回目の **R** で解除できます。

## 再生と整理

- **あとで見返す**　**B** で今の位置を登録し、**Ctrl + B** で一覧から選びます。
- **字幕を合わせる**　動画と同名の SRT を同じフォルダーに置き、**Ctrl + ← / →** で0.1秒ずつ調整します。
- **場面を保存する**　**Ctrl + C** でコピー、**Ctrl + S** で PNG に保存します。
- **続けて見る**　複数の動画をまとめてドロップし、**P** で再生リストを開きます。

## 対応形式

| 種類 | 対応内容 |
| --- | --- |
| MP4 | H.264 映像と AAC 音声の組み合わせで動作確認済み |
| HEVC（H.265） | Windows に拡張機能が必要な場合があります |
| MKV・WebM など | コンテナ、映像、音声のすべてに Windows が対応している場合に再生できます |
| 外部字幕 | SRT。別名のファイルは **S** で選択 |

内蔵再生専用の省負荷モード、自動切替、回転はこの版では利用できません。

## 動作確認とフィードバック

[確認手順と既知の制限](docs/beta.md)をまとめています。[不具合の報告・改善の提案](https://github.com/neoaxissystems-prog/NASVIdeo/issues/new/choose)をお寄せください。脆弱性は[非公開の窓口](SECURITY.md)へお願いします。

## NASVIdeoを応援する

NASVIdeoを気に入っていただけたら、[GitHub Sponsorsで開発を応援](https://github.com/sponsors/neoaxissystems-prog)していただけるとうれしいです。単発でも月額でもご支援いただけます。

ご支援は任意です。スポンサー限定の機能や特典はなく、どなたでもすべての機能を無料で使えます。

## プライバシーと利用条件

設定やブックマークはPC内に保存されます。[保存データ](PRIVACY.md)をご確認ください。

この版は [GNU GPL v3 のみ](LICENSE) で利用・改変・再配布できます。旧版には各版の利用条件が適用されます。

[コード署名とファイルの照合](SIGNING.md)

[セキュリティ](SECURITY.md) · [ソースからビルド](docs/guide.md#ビルド)

© 2026 Neo Axis Systems · [neoaxis.systems@gmail.com](mailto:neoaxis.systems@gmail.com)
