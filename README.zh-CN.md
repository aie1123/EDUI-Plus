# EDUI-Plus

[English](README.md) · **[直接下载最新版 EDUI-Plus.dll](https://github.com/aie1123/EDUI-Plus/releases/latest/download/EDUI-Plus.dll)** · [v0.4.4 更新说明](https://github.com/aie1123/EDUI-Plus/releases/tag/v0.4.4) · [安装指南](#玩家下载与安装) · [电台设置](#4-号面板的电台和音乐) · [反馈问题](https://github.com/aie1123/EDUI-Plus/issues/new/choose)

**EDUI-Plus 是一款开发中的《Elite Dangerous: Odyssey》界面自定义与增强模组。** 新控件沿用游戏原生样式和焦点操作。

- **[航母市场管理](#航母市场管理)**。航母所有者可搜索商品，直接输入买卖单价和买单最大库存。
- **商品市场**。在空间站买卖商品时可[直接输入交易数量](#直接输入交易数量)。支持搜索当前 BUY 或 SELL 列表，也支持黑市出售页面的搜索。
- **4 号面板 → 播放列表**。在 GalNet 新闻、6 个预置电台、自定义 HTTPS 直播流和本地 MP3、WAV 音乐之间切换。
- **1 号面板 → 导航**。在当前地点列表中按名称搜索，保留已选的分类筛选。

> [!IMPORTANT]
> **必须先安装 [edloader](https://github.com/arturbac/edloader/releases)。** 玩家只需下载 [EDUI-Plus.dll](https://github.com/aie1123/EDUI-Plus/releases/download/v0.4.4/EDUI-Plus.dll)。ED-UP、edworld、EDBF、ReShade 和开发工具 EDUI-Probe 均为可选项。

## 游戏内效果图

### 商品市场 · 数量输入

按一次**空格**或点击数量栏，即可输入吨数。图中最多可购买 **12 吨**，刚输入的 **6 吨**还在编辑中。按 **Enter** 更新总价，核对后选择 **BUY** 完成购买。

![购买 The Waters of Shintara 时，数量栏已输入 6，右侧显示上限 12 吨](docs/images/commodity-market-quantity.png)

### 4 号面板 · 电台与音乐

截图来自《奥德赛》4.5.0.2。电台列表展示了[全部 6 个预置电台](#4-号面板的电台和音乐)。本地音乐由玩家自行提供。

| 主页 · GalNet 新闻 | 主页 · 电台直播 |
| --- | --- |
| ![4 号面板主页显示 GalNet 新闻标题和 1 分 20 秒的剩余播放时间](docs/images/panel-4-home-galnet.png) | ![4 号面板主页显示 Hutton Orbital Radio 电台名称和 LIVE 直播标记](docs/images/panel-4-home-live-radio.png) |

| 播放列表 · 银河电台（截图为旧名称） | 播放列表 · 本地音乐 |
| --- | --- |
| ![网络电台列表显示 6 个预置电台，正在收听 Hutton Orbital Radio，左侧已勾选步行时继续播放](docs/images/panel-4-playlist-internet-radio.png) | ![本地音乐以 75% 音量顺序播放第 29 首曲目，左侧显示顺序播放图标、续播上次进度和步行时继续播放](docs/images/panel-4-playlist-local-music.png) |

### 商品市场与导航搜索

以下截图来自《奥德赛》4.5.0.1 和 EDUI-Plus 0.3.13。

| 商品市场 · BUY | 商品市场 · SELL |
| --- | --- |
| ![商品市场 BUY 页面输入 BIO 并显示匹配商品](docs/images/commodity-market-buy-search.png) | ![商品市场 SELL 页面输入 HEL 并显示匹配商品](docs/images/commodity-market-sell-search.png) |

| 黑市 | 驾驶舱导航 |
| --- | --- |
| ![黑市中的搜索框和原生紫色界面](docs/images/black-market-search.png) | ![驾驶舱导航面板中 SET FILTERS 下方的搜索按钮](docs/images/navigation-search.png) |

## 玩家下载与安装

适用于 Windows x64 平面(屏幕)模式。电台功能已在《奥德赛》**4.5.0.2（r337764/r0）** 和 **edloader 1.4.0** 上实测。请通过启动器将游戏更新到最新版本。VR 尚未验证。

**已有 EDUI-Plus 的玩家**可退出游戏，替换 `plugins\EDUI-Plus.dll`，保留 `edloader.txt`、个人配置和播放历史。[查看 v0.4.4 更新说明](docs/release-0.4.4.md)。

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

搜索按钮、输入提示、手柄操作及电台界面支持英语、法语、德语、俄语、西班牙语、巴西葡萄牙语和简体中文。**所有界面都使用英文搜索**，保留英文字母、数字、空格和可打印的 ASCII 符号。搜索结果保持原有语言和选择动作。简中需游戏字体支持。

默认无需配置。需要指定语言时，编辑 edloader 目录中的 `config\EDUI-Plus.ini`，修改后重启游戏。

```ini
[EDUI-Plus]
language = auto
```

- `language = auto` 依次检查本次启动的 EDChs 汉化、启动参数和本次 Journal 文件头，无法确认时使用英语。需要强制中文时填 `zh-CN`，其他可选值为 `en-GB`、`fr-FR`、`de-DE`、`ru-RU`、`es-ES` 和 `pt-BR`。[参与翻译](l10n/README.md)。
- **兼容性检查自动运行。**《奥德赛》4.5 系列更新后，只要界面接口和面板仍通过校验，就能继续使用对应功能，无需等待插件发版。共用接口无法确认时保留游戏原界面。导航、市场与 4 号面板分别校验，仅跳过不匹配的面板。市场与黑市共用同一资源。已通过隐藏 4.5.0.2 档案和模拟地址变动的离线测试，后续版本仍需实测。

开发者可以在日常游玩时[同时使用 EDUI-Probe](src/probe/README.md)。玩家只需安装 EDUI-Plus。

## 游戏内测试

1. 建议先停靠时打开 **1 号面板 → NAVIGATION**。找到一个可见地点并记住名称中的几个字母。
2. 将黄色焦点移到 **SEARCH**，按一次空格，然后输入这些字母。列表应立即筛选并保留 **DISTANCE**。匹配不区分大小写，只搜索当前列表。
3. 按 **Backspace** 删除一个字符，空框时返回 SEARCH。**Esc** 立即返回 SEARCH。**Enter** 在有匹配项时进入结果列表。离开搜索后检查游戏常用按键正常。
4. 打开 **SET FILTERS** 选择类别后再搜索。清除筛选用的 **×** 应仍在筛选按钮旁。清空搜索词时类别筛选继续有效。重新打开面板并检查 SEARCH 只出现一次。

**XInput 手柄**：使用游戏的界面方向键和确认绑定操作。编辑时按手柄上方向打开选字行，左右移动、上方向翻页、确认键输入字符、下方向进入结果列表。

## 商品市场搜索

**粘贴搜索词** · 在导航、空间站市场、黑市和[航母市场管理](#航母市场管理)的搜索框内按 **Ctrl+V** 粘贴英文搜索词。按 **Ctrl+A** 可先全选原文。粘贴只取第一行的可打印 ASCII 字符，搜索词最长 80 个字符。价格和数量输入框不读取剪贴板。

打开空间站的 **COMMODITIES MARKET** 或 **BLACK MARKET**，选择 **FILTERS** 下方的 **SEARCH**。输入商品名称即可筛选当前 **BUY** 或 **SELL** 列表。切换 BUY 和 SELL 时会将当前搜索词用于另一侧列表。选中结果仍会调用游戏原本的商品详情和市场操作。再次按搜索按钮可清空搜索。

在**汉化市场**中输入 `POWER GEN` 搜“发电机组”，或输入 `HYDROGEN` 搜“氢燃料”。插件打开搜索框时读取本机 `Market.json` 中的商品名称对，配合英文商品标识在内存中匹配。结果只来自当前列表。部分商品的英文名与内部标识不同，别名可能不全。

### 直接输入交易数量

选中商品后，BUY 或 SELL 弹窗会默认聚焦数量栏。按一次**空格**（默认绑定）或点击左右箭头中间的数字，即可输入数量，无需先按 A/D。用主键盘或数字小键盘输入整数，第一位会替换选中的原数量。**Enter** 应用数量并返回箭头，**Esc** 放弃修改。输入为空或超出上限时，编辑框会保留，方便修正。

核对总价后，再按原有的 **BUY** 或 **SELL** 成交。左右键和手柄仍可调节数量。货物转移和市场比价保留原操作。

## 航母市场管理

在自己的航母上打开 **Fleet Carrier Market → MANAGE**。选择 **FILTERS** 下方的 **SEARCH**，输入或粘贴英文商品名，例如 `GOLD`。选中结果即可管理订单，关闭弹窗后会保留搜索词。

- **买单和卖单**均可直接输入每吨的信用点价格。
- **买单**可设置目标最大库存。假设已有 30 吨，希望总库存达到 100 吨，输入 **100**，还可收购 70 吨。
- **卖单**沿用游戏当前库存，没有单独的数量输入框。

选中价格或库存后按一次**空格**（默认绑定），也可点击箭头之间的数字。输入整数后，按 **Enter** 接受当前字段，按 **Esc** 放弃编辑。核对预览后，选择**应用（Apply）**才会提交订单设置。

仍可用左右箭头调节数值。手柄按选择键进入编辑，上下改变当前数字，右键补零，左键删除一位，选择键接受，返回键取消。详见[航母市场操作与验证](docs/fleet-carrier-market.md)。

## 4 号面板的电台和音乐

v0.4.4 将“网络电台”更名为**银河电台（GALACTIC RADIO）**。配置值 `network`、电台列表和播放记录保持不变。

打开 **4 号面板 → 播放列表（PLAYLIST，最右侧的声波图标）**，可以选择 **GalNet 新闻**、**银河电台** 或 **本地音乐**。打开页面会刷新列表，选中电台或曲目后才开始播放。开始播放 GalNet 新闻时，自定义音频会停止。

播放自定义音频时，可在**首页（HOME）**或**播放列表**用原有按钮切换上一项或下一项。中间的播放键可暂停和继续本地音乐，收听直播时按下则停止播放。播放列表里的 **− / +** 每次调整 5 个百分点，只影响自定义音频。新增控件与搜索界面共用七种语言设置。

关闭 4 号面板后，电台和本地音乐会继续播放。确认返回主菜单或退出游戏时，播放会停止。

**步行时继续播放** · 默认关闭。从飞船或 SRV 下到地面步行时，本地音乐暂停，银河电台断开。重新登船或登上 SRV 后，歌曲从暂停处继续，电台重新接入直播。搭乘出租船不会触发恢复，手动暂停或停止的音频也不会自动播放。直接换乘 SRV 或舰载机时，音频持续播放。

想在步行时继续收听，可以在**银河电台**或**本地音乐**页勾选**步行时继续播放**。两页共用一个设置，自动保存到 `[Radio]` 下的 `play_on_foot = 1`。

**本地音乐** · 选择“停止”旁的**从头播放**，可重播正在播放或暂停的歌曲。在**播放设置**中取消勾选**续播上次进度**，此后每次选歌都从头开始。暂停后按播放键仍会从暂停处继续。

选中**模式**后按空格或手柄确认键即可切换播放方式。右侧图标随模式变化，单曲循环的箭头中间标有数字 1。

| 模式 | 当前曲目播完后 |
| --- | --- |
| 顺序播放（默认） | 依次播放，最后一首播完后停止。 |
| 随机播放 | 按打乱后的顺序播放，按“上一首”可按原路返回。 |
| 列表循环 | 最后一首播完后回到第一首。 |
| 单曲循环 | 重播当前曲目，仍可手动切换上一首或下一首。 |

**只安装 DLL 就能收听 6 个预置电台。** 首次打开播放列表时，默认音源为银河电台（`network`），音量为 35%。确认播放后才会连接电台。直播服务由第三方提供，可用性取决于电台和网络。播放使用 Windows Media Foundation。

1. Radio Sidewinder
2. Hutton Orbital Radio
3. SomaFM - Deep Space One
4. SomaFM - Space Station Soma
5. SomaFM - Mission Control
6. SomaFM - Groove Salad

**游戏配乐** · 银河电台或本地音乐开始出声时，插件会请求游戏的 Wwise 音频引擎将背景音乐静音。暂停、停止、播放中断或将音量调到 0 时，插件会解除自己设置的静音。游戏保存的音量、语音和音效设置保持原样。实际静音范围取决于游戏将哪些声音归为背景音乐。

**自定义音源** · 如需添加电台或音乐目录，请参考[配置示例](EDUI-Plus.ini.example)，编辑 edloader 目录中的 `config\EDUI-Plus.ini` 并保存为 UTF-8。已有同名配置节时直接修改，避免重复添加。示例地址和路径仅作占位，使用前请替换。未指定音乐目录时，插件只扫描 Windows“音乐”目录下的 MP3 和 WAV 文件。

```ini
[Radio]
default_source = network
volume = 35
local_mode = sequential
resume_local = 1
play_on_foot = 0
include_default_stations = 1

[Radio.Station.1]
name = Example Radio
url = https://example.invalid/stream.mp3

[Radio.Folder.1]
name = Example Music
path = D:\Example\Music
```

自定义电台按编号排在前面。与预置台的直播地址相同时，保留自定义名称和顺序。只想显示自己的电台，可在 `[Radio]` 下设置 `include_default_stations = 0`。插件只在内存中合并列表，预置台不会写入个人配置。

增加音源时，依次添加编号为 `.2`、`.3` 的配置节。每个电台需提供名字和 HTTPS 音频流直链。音乐目录需填写本机绝对路径，`name` 可省略。本地列表最多支持 10,000 个文件，跳过子目录、网络共享、符号链接和未下载的云端占位文件。修改后重新打开播放列表即可刷新。电台配置格式有误时，本次游戏会保留上一次有效的列表。

**重启后**会记住音量、音源（`network`、`local` 或 `galnet`）、本地播放模式（`sequential`、`shuffle`、`repeat_all`、`repeat_one`）及续播开关（默认 `1`，关闭为 `0`）。在游戏里调整这些选项会更新 `[Radio]` 下的对应设置。焦点移到右栏后，左栏仍会标出当前浏览的音源。

插件将最近 20 个自定义播放项目的标识和进度保存在本机 `config\EDUI-Plus.radio-history.ini`。进入列表会定位到上次播放且仍可用的项目，确认后才开始播放。开启续播时，剩余不超过 3 秒的曲目仍从头播放。电台重新接入直播。本地进度约每 5 秒保存一次，暂停或停止时也会保存。要清空记录，请退出游戏后只删除这个历史文件。

## 与 EDIHS 共用

EDIHS 可能替换 1 号和 4 号面板，导致导航搜索或电台控件消失。若要改用 EDIHS 独立窗口，请退出游戏，备份游戏目录下的 `mods/edihs_config.json`，将 `inject_panel_buttons` 改为 `false`，并保持 `standalone_host_enabled` 为 `true`。这样会移除 1 号和 4 号面板上的 EDIHS 按钮。重启后用快捷键打开 EDIHS 独立窗口，F9 对应的 `toggle_hotkey_vk` 为 `120`。EDDN 上报由 EDIHS 的其他设置单独控制。

## 反馈问题

在本仓库打开 **Issues → New issue**。请附上 EDUI-Plus、edloader 和游戏版本，屏幕分辨率、FOV、键鼠或手柄，以及同时运行的其他 UI 插件。描述操作步骤、预期结果和实际结果。不同分辨率、FOV 和控制器的实测尤其有帮助。

若 SEARCH 或播放列表控件未出现，先在 edloader 目录的 `logs\edloader.log` 中确认加载链含有 `EDUI-Plus.dll`，然后检查本次启动的 `logs\EDUI-Plus.log`。分享相关几行即可。请遮盖个人目录和指挥官姓名。电台日志不记录音乐路径和电台地址。不要公开 INI、播放历史、完整日志、Journal、崩溃转储或游戏资源。

| 日志片段 | 表示内容 |
| --- | --- |
| `replaced CockpitExternalPanel:gfx` | 游戏内存中已替换驾驶舱面板资源 |
| `replaced TradeCargoMenu2:gfx` | 游戏内存中已替换空间站、黑市与航母市场共用的面板资源 |
| `replaced CockpitInternalPanel2:gfx` | 游戏内存中已替换 4 号面板资源 |
| `radio: playback request accepted` | 播放器已收到选择请求。若无声，请检查音量和音源 |
| `Wwise background music mute flag confirmed` | 游戏已确认背景音乐静音请求 |
| `stopped for Journal Shutdown` 或 `stopped for confirmed quit` | 播放器在退出时收到了停止请求 |
| `editor confirmed nonempty native text after filtering` | 搜索文本已输入并执行筛选，插件不会记录具体查询词 |
| `English commodity alias matched` | 至少一行商品通过英文标识或别名匹配成功 |
| `language: zh-CN (EDChs)` | 已根据本次汉化状态选用简体中文 |
| `compatibility: verified Odyssey 4.5 (compatible UI)` | 未收录的客户端通过了接口校验，仍需逐个验证面板 |
| `expected Elite Dangerous Odyssey 4.5 client` | 无法确认客户端属于《奥德赛》4.5 系列，请一并提供游戏构建号 |

## 暂时停用或卸载

要暂时停用 EDUI-Plus 的所有功能，请关闭游戏，在 edloader 目录的 `config\EDUI-Plus.ini` 中将 `enabled` 设为 `0`。

```ini
[EDUI-Plus]
enabled = 0
```

设为 `1` 可重新启用。彻底卸载时，仅从 `edloader.txt` 删除 `EDUI-Plus.dll` 这一行，并删除 `plugins\EDUI-Plus.dll`。如需清除设置和历史，可一并删除 `config\EDUI-Plus.ini` 与 `config\EDUI-Plus.radio-history.ini`。重新启动游戏后生效。

## 后续路线

[v0.4.4](docs/release-0.4.4.md) 新增航母市场搜索、价格与买单最大库存输入，搜索框支持 Ctrl+V 粘贴。后续计划探索改造**恒星系统地图（System Map）中的 Orrery View**，保留当前恒星系统的轨道视图和操作方式。

## 发布形式

EDUI-Plus 采用单 DLL 发布。DLL 包含导航、市场与 4 号面板的差分，以及 6 个公开电台的名称和直播地址。插件在内存中校验和重建面板，不改动硬盘上的游戏文件。DLL 不含完整游戏面板、个人播放列表或音乐文件。

本项目为非官方模组，与 Frontier Developments 无关联。使用或分发前请阅读[游戏许可协议](https://store.steampowered.com/eula/359320_eula_0)。差分打包本身不代表获得了游戏内容的分发许可。

## 开发文档

[源码结构](src/README.md) · [原生控件与故障定位](docs/native-ui.md) · [构建与验证](docs/build.md) · [翻译指南](l10n/README.md) · [项目术语](CONTEXT.md)
