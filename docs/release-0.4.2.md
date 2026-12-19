# EDUI-Plus v0.4.2 Hotfix

**[Download EDUI-Plus.dll / 直接下载 DLL](https://github.com/aie1123/EDUI-Plus/releases/download/v0.4.2/EDUI-Plus.dll)**

**Windows x64 · [edloader required / 必须先安装 edloader](https://github.com/arturbac/edloader/releases)**

[English guide and screenshots](https://github.com/aie1123/EDUI-Plus/blob/v0.4.2/README.md#panel-4--radio-and-music) · [中文指南与效果图](https://github.com/aie1123/EDUI-Plus/blob/v0.4.2/README.zh-CN.md#4-号面板--电台与音乐) · [Example INI / 配置示例](https://github.com/aie1123/EDUI-Plus/blob/v0.4.2/EDUI-Plus.ini.example)

## Panel 4 → Playlist

- **Focus navigation** · Press Down once to move from **RESTART** to **GalNet News**, or from **LOCAL MUSIC** to **Volume −**.
- **Playback modes** · The **MODE** button now shows a distinct icon for In Order, Shuffle, Repeat All and Repeat One. The In Order icon is vertically aligned with the other three.
- **Play on foot** · By default, walking away from your ship or SRV pauses local tracks and disconnects live radio. Boarding a ship or SRV resumes the track or reconnects to the live broadcast. Manual pauses and stops are respected. Taking a taxi won’t restart playback. Switching directly to an SRV or ship-launched fighter keeps playback running.
- To keep listening on foot, enable **PLAY ON FOOT** in either **INTERNET RADIO** or **LOCAL MUSIC**. The two tabs share this preference and save it automatically.

## 4 号面板 → 播放列表

- **修复焦点移动**。从“从头播放”到“GalNet 新闻”、从“本地音乐”到音量减号，现在都只需按一次下方向键或 S。
- **播放模式图标**。顺序播放、随机播放、列表循环和单曲循环各有对应图标，并修正了顺序播放图标偏低的问题。
- **步行时的播放行为**。默认从飞船或 SRV 下到地面步行时暂停本地音乐、断开网络电台。重新登船或进入 SRV 后，歌曲从暂停处继续，电台重新接入直播。手动暂停或停止后不会自动播放，搭乘出租船也不会触发恢复。直接换乘 SRV 或舰载机时保持播放。
- 想在步行时继续收听，可在**网络电台**或**本地音乐**页勾选**步行时继续播放**。两页共用此设置，自动保存。

## Install or upgrade / 安装与升级

Close the game. Download **EDUI-Plus.dll** from Assets and place it in `%USERPROFILE%\edloader\plugins`. List `EDUI-Plus.dll` once in `edloader.txt`, after edworld if present. To upgrade, replace only the DLL and keep your configuration and playback history.

退出游戏，从 Assets 下载 **EDUI-Plus.dll**，放入 `%USERPROFILE%\edloader\plugins`。在 `edloader.txt` 中单独添加一行 `EDUI-Plus.dll`。若使用 edworld，请把它排在前面。升级只需替换 DLL，保留原配置和播放记录。

## Verification / 验证范围

**Odyssey 4.5.0.2 (r337764/r0) · edloader 1.4.0 · Windows x64**

The playlist screenshots and in-game playback checks come from the development build. The v0.4.2 release DLL passed offline checks for 21 localized panels, search, playback, travel events and edloader. VR is untested.

播放列表截图和实机播放验证来自开发版。v0.4.2 发布 DLL 已通过七语共 21 组面板、搜索、播放、上下船事件和 edloader 离线测试。VR 尚未验证。

**SHA-256 · EDUI-Plus.dll**

```text
fce26e12775206d52539648e29659056032133a05044294a13eed0ae9d0db80d
```
