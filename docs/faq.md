[ホーム](../README.md) · [使い方](guide.md) · [ショートカット](shortcuts.md) · [FAQ](faq.md) · [動作確認](beta.md)

# よくある質問



<details>
<summary>ZIP を展開しても NASVIdeo.exe がありません</summary>

GitHub の「Source code」は開発用です。起動用にはページ上部のポータブル版を選びます。

</details>

<details>
<summary>動画を選択できるのに再生できません</summary>

追加の特許許諾が必要となり得る H.264、HEVC（H.265）、AAC などのデコーダーを含め、コーデックは同梱していません。Windows Media Foundation を使うため、MP4 などの再生可否は Windows の構成と動画の圧縮形式によります。HEVC は拡張機能が必要な場合があります。

MKV や WebM でも、Windows が映像・音声のいずれかに対応していない場合は再生できないことがあります。

</details>

<details>
<summary>省負荷モードや回転が使えません</summary>

公開ソースには libVLC とプラグインを同梱していません。内蔵再生への切り替え、回転、VDI 向けのフレームレート制限など、内蔵再生を使う操作はこの構成では利用できません。Citrix VDI 実機での性能は未検証です。

</details>

<details>
<summary>ブックマークを登録できません</summary>

「履歴オフ」では登録できません。Ctrl＋Shift＋P で状態を切り替えられます。登録上限は全体で200件です。Ctrl＋B から不要な登録を削除できます。

</details>
