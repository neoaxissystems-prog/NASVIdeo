<h1 align="center"><img src="docs/icon.png" width="42" alt=""> NASVIdeo</h1>

<p align="center">Step through a video frame by frame, loop a scene and bookmark the moments you want to revisit.</p>

[**0.3.0 Open Beta 1**](https://github.com/neoaxissystems-prog/NASVIdeo/releases/tag/v0.3.0-beta.1) ![Windows x64](https://img.shields.io/badge/Windows-x64-2368af) [![Downloads](https://img.shields.io/github/downloads/neoaxissystems-prog/NASVIdeo/total)](https://github.com/neoaxissystems-prog/NASVIdeo/releases) [![GPL v3](https://img.shields.io/badge/license-GPL--3.0--only-6741a5)](LICENSE)

**[日本語](README.md)**

[Guide](docs/guide.en.md) · [Shortcuts](docs/shortcuts.en.md) · [FAQ](docs/faq.en.md) · [Changes](CHANGELOG.md)

## Download

**New icon, same version.** To get the magenta icon, close NASVIdeo and rerun Setup or extract the new Portable ZIP into a fresh folder. Playback is unchanged.

Windows 10 / 11 x64 · Windows Media Foundation · Japanese and English

> **This build is unsigned.** [Verify](SIGNING.md) the [SHA-256 checksum](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/SHA256SUMS.txt?icon=65d4feb) before running or extracting your download. Keep Windows protections enabled.

| Edition | Getting started |
| --- | --- |
| [Installer](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Setup-x64.exe?icon=65d4feb) | Close the player and run Setup. It registers NASVIdeo in Open with for the current user. |
| [Portable](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Portable-x64.zip?icon=65d4feb) | Extract the entire ZIP and run NASVIdeo.exe. |

Neither edition changes your default apps. **No codecs are bundled.** This includes H.264, HEVC and AAC decoders that may require additional patent licenses. Playback depends on the codecs available in Windows.

<p align="center"><a href="docs/loop-en.gif"><img src="docs/loop-en.gif" width="640" alt="Setting a loop as birds fly over mountains at sunset"></a></p>

_A–B repeat in action. [View still image](docs/player-en.png)_

## Your first minute

1. Drop a video onto the window or press **O** to open it.
2. Seek ten seconds with **← / →**. Pause with **Space** and step one frame at a time with **Shift + ← / →**.
3. Press **Enter** for full screen and **↑ / ↓** to adjust volume.

### Loop a scene

Press **R** at the start and again at the end. If paused, press **Space** to play the loop. Press **R** a third time to clear it.

## Playback and organization

- **Return to a scene.** Press **B** to bookmark it and **Ctrl + B** to open the list.
- **Sync subtitles.** Place a matching SRT next to the video. Adjust timing by 0.1 seconds with **Ctrl + ← / →**.
- **Save a frame.** Use **Ctrl + C** to copy or **Ctrl + S** to save a PNG.
- **Play several videos.** Drop them together and press **P** for the playlist.

## Supported formats

| Type | Support |
| --- | --- |
| MP4 | Tested with H.264 video and AAC audio |
| HEVC (H.265) | May require a Windows extension |
| MKV, WebM and others | Windows must support the container and both streams |
| External subtitles | SRT. Press **S** to select a different file |

Decoder-specific low-load mode, automatic decoder switching and rotation are unavailable in this edition.

## Testing and feedback

See the [test guide and known limitations](docs/beta.en.md). [Report a bug or suggest an improvement](https://github.com/neoaxissystems-prog/NASVIdeo/issues/new/choose). Please report [security issues privately](SECURITY.md).

## Support NASVIdeo

If you enjoy NASVIdeo, you can [support development on GitHub Sponsors](https://github.com/sponsors/neoaxissystems-prog) with a one-time or monthly contribution.

Sponsorship is entirely optional. All features are free for everyone, with no sponsor-only perks.

## Privacy and license

Preferences and bookmarks are stored locally. See [privacy and local storage](PRIVACY.en.md).

This version is available under [GNU GPL v3 only](LICENSE). Earlier releases retain their own terms.

[Code signing policy](SIGNING.md) · [Security](SECURITY.md) · [Build from source](docs/guide.en.md#build)

© 2026 Neo Axis Systems · [neoaxis.systems@gmail.com](mailto:neoaxis.systems@gmail.com)
