[Home](../README.en.md) · [Guide](guide.en.md) · [Shortcuts](shortcuts.en.md) · [FAQ](faq.en.md) · [Testing](beta.en.md)

# Guide

Drop a file or press **O**. Opening a second file reuses the active window. Launching without a file brings the player to the front without interrupting playback.

## Review a scene

Press **R** at 00:12 and again at 00:18. Leave more than 0.15 seconds between the points. Press **Space** if paused. Press **R** again to clear the loop. Adjust speed from 0.5× to 2× with **Ctrl + ↑ / ↓**.

Pause with **Space**. Use **Shift + ← / →** or the buttons on either side of Play to step. Accuracy depends on compression and timestamps. Press **Space** again to resume.

## Subtitles

Place sample.srt next to sample.mp4. Press **S** to remove an active subtitle and again to select another SRT.

## Build

1. Extract the [0.3.0 Open Beta 1 source archive](https://github.com/neoaxissystems-prog/NASVIdeo/releases/download/v0.3.0-beta.1/NASVIdeo-030-beta1-Source.zip?icon=65d4feb) and the Windows x86_64 UCRT build of [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases).
2. Open PowerShell in the directory containing `build.ps1`. Replace the example path with the directory containing `clang++.exe` and `windres.exe`. Omit `-ToolchainBin` and its argument if both tools are on PATH.

```powershell
.\build.ps1 -ToolchainBin 'C:\Tools\llvm-mingw\bin'
.\build\NASVIdeo.exe --en
```
