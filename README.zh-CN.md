# EDUI-Plus

**EDUI-Plus 是一款开发中的《Elite Dangerous》界面自定义与增强模组。**

首个功能是奥德赛驾驶舱导航面板的原生 SEARCH 搜索框。输入地点名称的一部分即可实时筛选当前列表，游戏原有的类别筛选仍然生效。

> [!IMPORTANT]
> **必须先安装 [edloader](https://github.com/arturbac/edloader)。** EDUI-Plus 通过 edloader 的插件加载链运行。没有 edloader 时会跳过游戏界面修改。ED-UP、edworld、EDBF 和 ReShade 都不是必要依赖。

## 玩家下载与安装

目标环境为 Windows x64，《奥德赛》**4.5.0.0（r337337/r0）**和 **4.5.0.1（r337574/r0）**平面(屏幕)模式。两个程序版本均有独立校验档案，原始驾驶舱面板也会单独校验。4.5.0.1 已完成本地接口检查和游戏内验证，实测 SEARCH 面板及键盘输入筛选正常。使用 **edloader v1.4.0** 完成隔离加载测试。VR 尚未验证。

1. **先安装 edloader。** 从 [edloader Releases](https://github.com/arturbac/edloader/releases) 下载，并参照 [edloader 安装指南](https://github.com/arturbac/edloader/blob/main/doc/users.md#install) 配置。若已有正常工作的 edloader，请保留现有设置。不要覆盖其他模组正在使用的 `d3d11.dll`。
2. 进入本仓库的 **Releases**，选择适合游戏构建的预发布版。在 **Assets** 中下载 **`EDUI-Plus.dll`**。如果预发布页面尚未提供 DLL，就还没有可供玩家测试的包。玩家无需下载 Source code 压缩包。
3. 退出游戏。打开 `%USERPROFILE%\edloader`（或自定义 edloader 目录）。把以前的插件和 `edloader.txt` 备份到 `plugins` 目录之外。**只把 `EDUI-Plus.dll` 一个文件放到 `plugins` 目录。** 不需要 CFX、INI、开发工具或额外压缩库。
4. 在 edloader 根目录编辑 `edloader.txt`，确保 `EDUI-Plus.dll` 单独占一行且只出现一次。保留其他插件并维持原有顺序。保存后重启游戏。

如果已有 edworld，请把 EDUI-Plus 加到 edworld 后面：

```text
edworld.dll
EDUI-Plus.dll
```

**从旧版 EDUI+ 升级**时，将清单里的 `EDUI+.dll` 原位置替换为 `EDUI-Plus.dll`。把旧版 DLL 和 `EDUI+_cockpit.cfx` 移到 `plugins` 之外。若曾自定义 `config\edui.ini`，将设置迁移到 `config\EDUI-Plus.ini` 的 `[EDUI-Plus]` 节。edloader 会按加载清单串联插件。

## 游戏内测试

1. 建议先停靠时打开 **1 号面板 → NAVIGATION**。找到一个可见地点并记住名称中的几个字母。
2. 将黄色焦点移到 **SEARCH**，按一次空格，然后输入这些字母。列表应立即筛选并保留 **DISTANCE**。匹配不区分大小写，只搜索当前列表。
3. 按 **Backspace** 删除一个字符，空框时返回 SEARCH。**Esc** 立即返回 SEARCH。**Enter** 在有匹配项时进入结果列表。离开搜索后检查游戏常用按键正常。
4. 打开 **SET FILTERS** 选择类别后再搜索。清除筛选用的 **×** 应仍在筛选按钮旁。清空搜索词时类别筛选继续有效。重新打开面板并检查 SEARCH 只出现一次。

**XInput 手柄**：使用游戏的界面方向键和确认绑定操作。编辑时按手柄上方向打开选字行，左右移动、上方向翻页、确认键输入字符、下方向进入结果列表。

## 反馈问题

在本仓库打开 **Issues → New issue**。请附上 EDUI-Plus、edloader 和游戏版本，屏幕分辨率、FOV、键鼠或手柄，以及同时运行的其他 UI 插件。描述操作步骤、预期结果和实际结果。不同分辨率、FOV 和控制器的实测尤其有帮助。

若 SEARCH 未出现，先在 edloader 目录的 `logs\edloader.log` 中确认加载链含有 `EDUI-Plus.dll`，然后检查本次启动的 `logs\EDUI-Plus.log`。分享相关几行即可。请遮盖个人目录和指挥官姓名。不要公开完整日志、Journal、崩溃转储或游戏资源。

| 日志片段 | 表示内容 |
| --- | --- |
| `replaced CockpitExternalPanel:gfx` | 游戏内存中已替换驾驶舱面板资源 |
| `editor confirmed nonempty native text after filtering` | 搜索文本已输入并执行筛选，插件不会记录具体查询词 |
| `game executable is not a reviewed Odyssey build` | 游戏可执行文件与已知构建不匹配，请一并提供游戏构建号 |

## 暂时停用或卸载

关闭游戏后，在 edloader 目录的 `config\EDUI-Plus.ini` 中设置：

```ini
[EDUI-Plus]
enabled = 0
```

设为 `1` 可重新启用。彻底卸载时，仅从 `edloader.txt` 删除 `EDUI-Plus.dll` 这一行，并删除 `plugins\EDUI-Plus.dll`。可选设置文件也可一并删除，然后重启游戏。

## 发布形式

0.3.12 采用单 DLL 发布。DLL 包含面板差分，在玩家游戏运行时根据已校验的原始资源重建修改版，不包含完整面板文件，也不会修改硬盘上的游戏文件。此技术安排本身不代表已取得发行游戏资源的分发许可。项目目前是非官方模组，与 Frontier Developments 无关联。公开发布前应一并确认仓库许可及适用条款。

English developer build instructions are in [README.md](README.md). See [the native UI implementation guide](docs/native-ui.md) for source-level details.
