# EDUI-Plus v0.4.0 · Cockpit radio and local music

**Windows x64 · [edloader required / 必须先安装 edloader](https://github.com/arturbac/edloader/releases)**

[English guide](https://github.com/aie1123/EDUI-Plus/blob/v0.4.0/README.md#panel-4-radio-and-music) · [简体中文指南](https://github.com/aie1123/EDUI-Plus/blob/v0.4.0/README.zh-CN.md#4-号面板的电台和音乐) · [Example INI / 配置示例](https://github.com/aie1123/EDUI-Plus/blob/v0.4.0/EDUI-Plus.ini.example)

## What changed

Open **panel 4 → PLAYLIST** using the waveform tab. Choose **Internet Radio** for Radio Sidewinder, Hutton Orbital Radio and four SomaFM stations, or **Local Music** for MP3 and WAV files in your Windows Music folder. Select an item to start. You can add direct HTTPS streams and local folders in `config\EDUI-Plus.ini`.

- Use the native HOME and PLAYLIST controls for previous, play/pause and next. The display shows a live station or the current track and time remaining. Starting GalNet News stops custom audio.
- Choose In Order, Shuffle, Repeat All or Repeat One. **RESTART** plays the current track from the beginning. **RESUME LAST POSITION** controls future selections.
- Your volume, source, local playback preferences and recent items stay on this PC. Playback starts only when requested.
- Custom playback mutes game background music when the game supports it. Closing the panel keeps playback going. Quitting stops it cleanly.

## 更新内容

打开 **4 号面板 → 最右侧声波图标 → 播放列表**。选择**网络电台**，即可收听 Radio Sidewinder、Hutton Orbital Radio 和 4 个 SomaFM 频道。选择**本地音乐**，即可播放 Windows“音乐”目录下的 MP3 和 WAV 文件。在 `config\EDUI-Plus.ini` 中可添加 HTTPS 直播直链和本地目录。

- 主页与播放列表共用原生播放控件，显示电台名称或曲名与剩余时间。播放 GalNet 新闻会停止自定义音频。
- 支持顺序、随机、列表循环和单曲循环。**从头播放**立即重播当前曲目，**续播上次进度**决定下次选歌时从哪里开始。
- 音量、音源、播放偏好和最近播放记录保存在本机。重启游戏后不会自动播放。
- 游戏支持时，播放自定义音频会暂时静音背景配乐。关闭面板后继续播放，正常退出游戏时停止。

## Install or upgrade / 安装与升级

Close the game. Download **EDUI-Plus.dll** from Assets and place it in `%USERPROFILE%\edloader\plugins`. List `EDUI-Plus.dll` once in `edloader.txt`, after edworld if present. Existing users can replace just the DLL. Keep your settings. No Probe or extra panel files are required.

退出游戏。从 Assets 下载 **EDUI-Plus.dll**，放入 `%USERPROFILE%\edloader\plugins`，在 `edloader.txt` 中单独添加一行 `EDUI-Plus.dll`。若使用 edworld，请将它保留在前面。升级只需替换同名 DLL，保留原配置，无需安装探测工具或额外面板文件。

## Verification / 验证范围

**Odyssey 4.5.0.2 (r337764/r0) · edloader 1.4.0 · Windows x64 · flat-screen mode / 平面(屏幕)模式**

In-game testing of the development build confirmed live radio, local playback, music muting and a clean exit. The v0.4.0 DLL passed offline checks for all 21 localized panels, search input, audio playback, history and edloader. Station availability depends on the broadcaster and your network. VR is untested.

开发版实机确认了网络电台、本地音乐、背景配乐静音和退出时无卡顿声。v0.4.0 发布 DLL 已通过七语共 21 组面板、搜索输入、播放、历史记录和 edloader 离线验证。电台可用性取决于直播服务和网络。VR 尚未验证。

**SHA-256 · EDUI-Plus.dll**

```text
2d4bf3179eaf7106bc4679ff671bfa548049f16468f60736960de385709e8d7c
```
