# EDUI-Plus

**EDUI-Plus 是一款开发中的《Elite Dangerous》界面自定义与增强模组。**

EDUI-Plus 为奥德赛驾驶舱 **NAVIGATION** 面板和空间站 **COMMODITIES MARKET** 添加原生搜索。在市场中，搜索会筛选当前 **BUY** 或 **SELL** 商品列表，也适用于 **BLACK MARKET**。控件和输入均使用 Elite 游戏内的原生界面机制。

## 游戏内效果图

以下截图来自 Odyssey 4.5.0.1 的实机运行，展示 BUY、SELL、BLACK MARKET 和驾驶舱 NAVIGATION 中的搜索功能。

| 商品市场 · BUY | 商品市场 · SELL |
| --- | --- |
| ![商品市场 BUY 页面输入 BIO 并显示匹配商品](docs/images/commodity-market-buy-search.png) | ![商品市场 SELL 页面输入 HEL 并显示匹配商品](docs/images/commodity-market-sell-search.png) |

| 黑市 | 驾驶舱导航 |
| --- | --- |
| ![黑市中的搜索框和原生紫色界面](docs/images/black-market-search.png) | ![驾驶舱导航面板中 SET FILTERS 下方的搜索按钮](docs/images/navigation-search.png) |

## 后续路线

- **自定义电台**：探索可配置电台和播放控制的游戏内电台功能。
- **恒星系统地图 Orrery View 重构**：以概念图为视觉方向，探索改造游戏现有 Orrery View，同时保留它在恒星系统地图中的操作场景。

以上属于开发规划，具体实现范围和发布日期尚未确定。

> [!IMPORTANT]
> **必须先安装 [edloader](https://github.com/arturbac/edloader)。** EDUI-Plus 通过 edloader 的插件加载链运行。没有 edloader 时会跳过游戏界面修改。ED-UP、edworld、EDBF 和 ReShade 都不是必要依赖。

## 玩家下载与安装

目标环境为 Windows x64 平面(屏幕)模式。请通过启动器将游戏更新到最新版本。EDUI-Plus 0.3.16 的实测版本为《奥德赛》**4.5.0.2（r337764/r0）**。后续 4.5 系列更新会自动检查兼容性。VR 尚未验证。

1. **先安装 edloader。** 从 [edloader Releases](https://github.com/arturbac/edloader/releases) 下载，并参照 [edloader 安装指南](https://github.com/arturbac/edloader/blob/main/doc/users.md#install) 配置。若已有正常工作的 edloader，请保留现有设置。不要覆盖其他模组正在使用的 `d3d11.dll`。
2. 打开 [Releases](https://github.com/aie1123/EDUI-Plus/releases)，找到最新提供 DLL 的版本，在 **Assets** 中下载 **`EDUI-Plus.dll`**。玩家无需下载 Source code 压缩包。
3. 退出游戏。打开 `%USERPROFILE%\edloader`（或自定义 edloader 目录）。把以前的插件和 `edloader.txt` 备份到 `plugins` 目录之外。**只把 `EDUI-Plus.dll` 一个文件放到 `plugins` 目录。** 不需要 CFX、INI、开发工具或额外压缩库。
4. 在 edloader 根目录编辑 `edloader.txt`，确保 `EDUI-Plus.dll` 单独占一行且只出现一次。保留其他插件并维持原有顺序。保存后重启游戏。

如果只用 EDUI-Plus，`edloader.txt` 中只需一行。

```text
EDUI-Plus.dll
```

如果已有 edworld，保留它原来的位置，在它后面加上 EDUI-Plus。

```text
edworld.dll
EDUI-Plus.dll
```

**从旧版 EDUI+ 升级**时，将清单里的 `EDUI+.dll` 原位置替换为 `EDUI-Plus.dll`。把旧版 DLL 和 `EDUI+_cockpit.cfx` 移到 `plugins` 之外。若曾自定义 `config\edui.ini`，将设置迁移到 `config\EDUI-Plus.ini` 的 `[EDUI-Plus]` 节。edloader 会按加载清单串联插件。

## 界面语言与兼容性

搜索按钮、输入提示和手柄操作支持英语、法语、德语、俄语、西班牙语、巴西葡萄牙语和简体中文。**所有界面都使用英文搜索**，保留英文字母、数字、空格和可打印的 ASCII 符号。搜索结果保持原有语言和选择动作。简中需游戏字体支持。

默认无需配置。需要指定语言时，编辑 edloader 目录中的 `config\EDUI-Plus.ini`，修改后重启游戏。

```ini
[EDUI-Plus]
language = auto
```

- `language = auto` 依次检查本次启动的 EDChs 汉化、启动参数和本次 Journal 文件头，无法确认时使用英语。需要强制中文时填 `zh-CN`，其他可选值为 `en-GB`、`fr-FR`、`de-DE`、`ru-RU`、`es-ES` 和 `pt-BR`。[参与翻译](l10n/README.md)。
- **兼容性检查自动运行。**《奥德赛》4.5 系列更新后，只要界面接口和面板仍通过校验，就能继续使用搜索，无需等待插件发版。共用接口无法确认时保留游戏原界面。导航与市场分别校验，仅跳过不匹配的面板。市场与黑市共用同一资源。已通过隐藏 4.5.0.2 档案和模拟地址变动的离线测试，后续版本仍需实测。

开发者可以在日常游玩时[同时使用 EDUI-Probe](src/probe/README.md)。玩家只需安装 EDUI-Plus。

## 游戏内测试

1. 建议先停靠时打开 **1 号面板 → NAVIGATION**。找到一个可见地点并记住名称中的几个字母。
2. 将黄色焦点移到 **SEARCH**，按一次空格，然后输入这些字母。列表应立即筛选并保留 **DISTANCE**。匹配不区分大小写，只搜索当前列表。
3. 按 **Backspace** 删除一个字符，空框时返回 SEARCH。**Esc** 立即返回 SEARCH。**Enter** 在有匹配项时进入结果列表。离开搜索后检查游戏常用按键正常。
4. 打开 **SET FILTERS** 选择类别后再搜索。清除筛选用的 **×** 应仍在筛选按钮旁。清空搜索词时类别筛选继续有效。重新打开面板并检查 SEARCH 只出现一次。

**XInput 手柄**：使用游戏的界面方向键和确认绑定操作。编辑时按手柄上方向打开选字行，左右移动、上方向翻页、确认键输入字符、下方向进入结果列表。

## 商品市场搜索

打开空间站的 **COMMODITIES MARKET** 或 **BLACK MARKET**，选择 **FILTERS** 下方的 **SEARCH**。输入商品名称即可筛选当前 **BUY** 或 **SELL** 列表。切换 BUY 和 SELL 时会将当前搜索词用于另一侧列表。选中结果仍会调用游戏原本的商品详情和市场操作。再次按搜索按钮可清空搜索。航母管理列表当前不在支持范围内。

在**汉化市场**中输入 `POWER GEN` 搜“发电机组”，或输入 `HYDROGEN` 搜“氢燃料”。插件打开搜索框时读取本机 `Market.json` 中的商品名称对，配合英文商品标识在内存中匹配。结果只来自当前列表。部分商品的英文名与内部标识不同，别名可能不全。

## 与 EDIHS 共用

两个模组都可能替换驾驶舱面板。要保留 EDUI-Plus 的导航搜索，请退出游戏，备份游戏目录下的 `mods/edihs_config.json`，将 `inject_panel_buttons` 改为 `false`，并保持 `standalone_host_enabled` 为 `true`。这样会移除 1 号和 4 号面板上的 EDIHS 按钮。重启后用快捷键打开 EDIHS 独立窗口，F9 对应的 `toggle_hotkey_vk` 为 `120`。EDDN 上报由 EDIHS 的其他设置单独控制。

## 反馈问题

在本仓库打开 **Issues → New issue**。请附上 EDUI-Plus、edloader 和游戏版本，屏幕分辨率、FOV、键鼠或手柄，以及同时运行的其他 UI 插件。描述操作步骤、预期结果和实际结果。不同分辨率、FOV 和控制器的实测尤其有帮助。

若 SEARCH 未出现，先在 edloader 目录的 `logs\edloader.log` 中确认加载链含有 `EDUI-Plus.dll`，然后检查本次启动的 `logs\EDUI-Plus.log`。分享相关几行即可。请遮盖个人目录和指挥官姓名。不要公开完整日志、Journal、崩溃转储或游戏资源。

| 日志片段 | 表示内容 |
| --- | --- |
| `replaced CockpitExternalPanel:gfx` | 游戏内存中已替换驾驶舱面板资源 |
| `replaced TradeCargoMenu2:gfx` | 游戏内存中已替换商品市场与黑市面板资源 |
| `editor confirmed nonempty native text after filtering` | 搜索文本已输入并执行筛选，插件不会记录具体查询词 |
| `English commodity alias matched` | 至少一行商品通过英文标识或别名匹配成功 |
| `language: zh-CN (EDChs)` | 已根据本次汉化状态选用简体中文 |
| `compatibility: verified Odyssey 4.5 (compatible UI)` | 未收录的客户端通过了接口校验，仍需逐个验证面板 |
| `expected Elite Dangerous Odyssey 4.5 client` | 无法确认客户端属于《奥德赛》4.5 系列，请一并提供游戏构建号 |

## 暂时停用或卸载

关闭游戏后，在 edloader 目录的 `config\EDUI-Plus.ini` 中设置：

```ini
[EDUI-Plus]
enabled = 0
```

设为 `1` 可重新启用。彻底卸载时，仅从 `edloader.txt` 删除 `EDUI-Plus.dll` 这一行，并删除 `plugins\EDUI-Plus.dll`。可选设置文件也可一并删除，然后重启游戏。

## 发布形式

EDUI-Plus 采用单 DLL 发布。DLL 包含驾驶舱导航和空间站市场的面板差分，在玩家游戏运行时根据分别校验过的原始资源重建修改版，不包含完整面板文件，也不会修改硬盘上的游戏文件。此技术安排本身不代表已取得发行游戏资源的分发许可。项目目前是非官方模组，与 Frontier Developments 无关联。公开发布前应一并确认仓库许可及适用条款。

English developer build instructions are in [README.md](README.md). See [the native UI implementation guide](docs/native-ui.md) for source-level details.
