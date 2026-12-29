# コード署名とファイルの照合 / Code signing

0.3.0 Open Beta 1 は未署名です。[SHA256SUMS.txt](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/SHA256SUMS.txt?icon=65d4feb) を開き、ダウンロード先の PowerShell で該当するファイルのハッシュを確認します。同じファイル名の値と一致しない場合は使用しないでください。

Open Beta 1 is unsigned. Run the matching command in your download folder and compare the result with the entry for the same filename in [SHA256SUMS.txt](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/SHA256SUMS.txt?icon=65d4feb). Do not use a file if the values differ.

```powershell
Get-FileHash .\NASVIdeo-030-beta1-Setup-x64.exe -Algorithm SHA256
Get-FileHash .\NASVIdeo-030-beta1-Portable-x64.zip -Algorithm SHA256
```

[日本語](README.md) · [English](README.en.md) · [Security](SECURITY.md)
