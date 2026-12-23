# EDUI-Plus 原生界面开发指南

本指南涵盖导航、商品市场和 4 号面板的原生控件。导航搜索的注册发生在游戏创建 `LocationPanelNew` 时。 EDUI-Plus 在该面板的 ActionScript 3（AS3）构造流程中创建独立的 `Button`，加入现有 `VBox` 并绑定选择事件。游戏的 Scaleform GFx 负责绘制、黄色焦点和布局。edloader 负责加载 DLL，DLL 负责在游戏读取面板时提供修改后的资源。

## Reviewed game builds

The executable profiles live in [game_builds.h](../src/compatibility/game_builds.h). Both plugins check compatibility automatically. An exact profile match still requires a unique resource lookup at the expected location. An unlisted Odyssey 4.5 client must pass [independent interface checks](../src/compatibility/ui_compatibility.h). The read-only `test_resource.exe --check-compatibility` diagnostic withholds known profiles. A pass covers the common interfaces only. The table records historical builds for development and regression testing.

| Odyssey build | Executable SHA-256 | Resource lookup RVA | GetGenericParam dispatcher RVA | Evidence |
| --- | --- | --- | --- | --- |
| 4.5.0.0 (r337337/r0) | `acfbf3b2e497bb93390756dbb8c8e763982a22b14e790574a0f249bb1cbb18fd` | `0x6F71E0` | `0x45BF460` | Previously tested in game |
| 4.5.0.1 (r337574/r0) | `ab682e9ac14c595729e260b7ee952b396672b0865a4a841f6782c51ed26d229e` | `0x6F7280` | `0x45BF740` | Executable, interface, and live SEARCH panel checks passed |
| 4.5.0.2 (r337764/r0) | `b1e9c86ca6c3d7ea693cc86972562cedd6251702b19d1e1565b37108378ae8ae` | `0x6F7240` | `0x45BFB00` | Navigation, localized BUY search, live radio, local music, music muting and clean exit confirmed in game. SELL control visible |

The plugin checks Navigation, the market and panel 4 independently. See the [panel 4 reference](#radio) for the third resource. The cockpit CFX must be 630,274 bytes with SHA-256 `aa06a5415d343fad25e876f7b341f20b5f5c90d357fb41ae4006b899d9196c3e`. The market CFX must be 369,877 bytes with SHA-256 `c372fbb12cf9cc63e9721af65366cceced1adfd9d91cdab1bd2abced05e4c088`. A new executable profile does not imply that its panel resources stayed identical. If a resource differs, the plugin leaves it unchanged and logs the skip.

<a id="native-controls"></a>

## 控件注册

日常改控件从 [patch_scaleform.py](../tools/patch_scaleform.py) 开始。脚本将源代码修改应用到 FFDec 刚导出的 AS3 上。构建后查看 `build/native-package/verified.as`，这是从最终压缩文件重新导出的面板。直接修改该文件不会进入下一次构建。

本机原始 AS3 参考目录是 `build/references/nav-source/scripts/`。对照 `components/panels/LocationPanelNew.as` 找插入点，查 `styles/CockpitExternalStyle.as` 看样式默认值，查 `core/skins/AbstractTextAreaSkin.as` 看编辑器如何锁定与释放焦点。目录属于本地缓存，游戏更新后以新原件重新导出的内容为准。

### 沿用现有面板增加同级按钮

1. **确认目标。** 用同一界面中的多个动作交叉核对。驾驶舱导航同时具有 `SelectFilters`、`LocationSelected` 和 `ShowSystemMap`。在原始 AS3 找到 `filtersbtn` 的声明、创建、父容器、样式和事件绑定，确认这五处属于同一个类。其他同名筛选功能的区分见 [事件对照](build.md#native-interface-findings)。
2. **创建一次。** 在 `LocationPanelNew` 声明独立字段，在 `createAndAddChildren()` 实例化。按下方顺序把标签和按钮插入原 `navContainer`。保留 `clearbtn` 的条件显示和原有弹性间隔。切页、重开和刷新数据都应复用已有实例。
3. **复用外观。** 在 `setupWidthsAndHeights()` 和 `setupStyles()` 跟随相邻按钮设置尺寸与样式。图标来自当前 GFx 已有的符号。检查标签在图标上方，原按钮的尺寸、点击区域与动作保持不变。
4. **接入动作。** 在 `init()` 为新按钮单独监听 `ButtonEvent.SELECT`。界面内行为由 AS3 处理。需要游戏执行的操作应先确认原面板已有的事件与参数。搜索结果沿用 `LocationSelected` 和地点原始 ID。完成时用键盘与手柄分别验证可进入、可返回、可重复打开。

下列片段按生命周期合并展示 SEARCH 的接入点，实际修改放回对应方法。原有的 `addChild` 调用只用于标明前后位置。

```actionscript
// createAndAddChildren()
this.searchLabel = new Label();
this.searchButton = new Button();
this.navContainer.addChild(this.filtersbtn);
this.navContainer.addChild(this.clearbtn); // 有筛选时显示 ×，隐藏时不占位
this.navContainer.addChild(this.searchLabel);
this.navContainer.addChild(this.searchButton);

// setupStyles()
this.searchButton.style = "locationPanelNavButtonStyle";
this.searchButton.setStyle("iconPaddingLeft",20);
this.searchButton.setStyle("iconPaddingRight",20);

// init()
this.searchLabel.text = "SEARCH";
this.searchLabel.notranslate = true;
this.searchButton.icon = "icons.Search_16px";
this.searchButton.addEventListener(ButtonEvent.SELECT,this.onSearchButtonSelect);
```

**只改图标大小时**，原样式使用等比适配。100×60 的按钮两侧各留 30 时，图标可用宽度为 40。SEARCH 单独将两侧留白减到 20，可用区域变成 60×60。实际图形还受素材内边距影响。这些数值属于面板坐标，避免按截图像素或 FOV 换算。

### 搜索框与焦点

`locationsHeader` 同时包含地点名和距离。搜索时只隐藏 `headerLocationsLabel`，原生 `InputField` 占左侧 70%。`headerDistanceLabel` 保持右对齐和本地化。键鼠打开 SEARCH 时只显示输入框。

1. `onSearchButtonSelect` 显示字段，使用 `FocusManager` 和原生 `InputFieldSkin.beginSearchEditing()` 进入编辑。
2. `onSearchInputMode` 调用 `GetGenericParam("EDUI-Plus.Search.OpenQuery")`。DLL 在本机游戏窗口的消息线程注册 `WH_GETMESSAGE`，使用当前布局将键盘消息转为字符或编辑命令。只在搜索编辑和游戏前台时入队。DLL 将匹配的消息交给搜索框消费，日志记录打开请求、捕获结果、首次读取，以及首个字符是否到达和交给文本框。
3. `onSearchFrame` 读取队列，`processSearchCharacter` 将字符插入当前选区。查询转大写，最多 80 个字符。Backspace 删除光标前的字符，空框时返回 SEARCH。Enter 进入有匹配项的结果列表。Esc 返回 SEARCH。
4. `endSearchCapture` 结束会话并清空队列。字段失焦、界面关闭或 DLL 停止收到帧更新也会结束捕获。DLL 核验游戏可执行文件摘要、资源查找函数指令签名，并验证内存中原件及重建结果的摘要。
5. XInput 手柄在编辑时触发游戏的上方向动作可打开原生选字按钮。选字行沿用 `HBox` 的焦点规则和 `ButtonEvent.SELECT`。左右移动、上换页、下进入结果。

导航和市场共用 Ctrl+V 处理。窗口回调仅将首次按键入队，搜索框获得焦点并轮询 `Read` 后才读取 Windows 的 `CF_UNICODETEXT`。只取首行，制表符转空格，保留最多 80 个可打印 ASCII 字符。读取前后核对会话和前台窗口。返回值为 512 加字符数，随后按顺序读取这些字符，一次性替换选区并筛选。空剪贴板或没有可用字符时保留选区。数字编辑器沿用 `EDUI-Plus.Search.Open`，不启用粘贴。日志不记录粘贴内容。

搜索的打开、输入、筛选和关闭逻辑位于 [search_panel.as.inc](../src/features/navigation_search/search_panel.as.inc)，窗口消息与队列位于 [search_keyboard.cpp](../src/features/navigation_search/search_keyboard.cpp)。编辑期间成对发送 `TextInputBegin` 与 `TextInputEnd`，让游戏进入和退出打字状态。只有 DLL 未接通时才监听 `SetInputText` 和字段按键回调。Odyssey 4.5.0.0 的驾驶舱 `TextInputBegin` 读取 `[当前文本,false,false]` 三项。0.3.3 传入地图的双参数形式时在第三项崩溃，回读测试会核对数量和类型。

### 地点数据与选择

在 `updateLocationList()` 把当前 `destinationData.destinationList` 传给 `filteredDestinations()`。查询去除首尾空白，按 `label` 忽略大小写匹配子串。每次使用游戏最新列表，保留已有筛选与原始行对象。空查询恢复当前集合，零结果显示原生空状态。

选中时先保存行的 `id`，关闭搜索并在恢复后的列表中按 ID 找回焦点，再按原事件协议通知游戏。用同名地点和非首行结果验证选中对象。Journal 与 HTML 预览只用于离线参考。

### 迁移到其他界面

先确认目标 GFx 资源名、控件类、父容器、已有动作和退出时机。运行库分别识别并校验 `CockpitExternalPanel:gfx` 和 Odyssey 4.5.0.1 的 `TradeCargoMenu2:gfx`。市场补丁改动 `components.Content`、`components.MarketItemsContainer` 和原生 `InputFieldSkin`，为 FILTERS 下方注册搜索控件，并按当前 BUY 或 SELL 状态筛选对应的原始数据提供器。点选结果仍由原列表发送商品 ID。黑市复用该面板和同一控件。

[航母市场管理](fleet-carrier-market.md)在 MANAGE 模式下按商品过滤合并列表，保留标题与行 ID。价格和买单最大库存共用数字编辑器。卖单沿用游戏显示的库存，酒保管理不接入搜索或数字编辑。

### 汉化市场的英文检索

[market_list.as.inc](../src/features/market_search/market_list.as.inc) 通过 `EDUI-Plus.Search.MarketMatch.` 把原始标签和英文搜索词交给 [market_aliases.cpp](../src/features/market_search/market_aliases.cpp)。例如 `$powergenerators_name;` 可直接匹配 `POWER GEN`。若商品行只有“发电机组”，则通过 `Market.json` 的 `Name_Localised` 找到对应的 `Name`。返回值 1 表示英文标识或别名命中，0 表示没有匹配，2 允许对没有标识和映射的可打印 ASCII 标签做字面匹配。打开搜索框时由 `MarketRefresh` 更新对照表，键入时只查内存。文件缺失或损坏时丢弃上次的映射，同名歧义行不使用该映射。商品列表、分类、交易 ID 和动作都沿用游戏原始数据。日志不写入输入内容或商品清单。

实测时先找当前交易方向下可见的商品，确认原生筛选不会隐藏它。日志中 `market: loaded local commodity aliases` 表示已读到名称对，`market: English commodity alias matched` 表示至少一次别名匹配。列表和焦点需在游戏里核对。

### 商品市场的数量输入

[数量编辑器](../src/features/quantity_input/quantity_editor.as.inc)绑定普通商品交易弹窗的 `GeneralBuySellData.stockStepper`。弹窗锁定焦点后调用 `focusQuantity()`。商品行的 `waitForSelectAnimation` 设为 `false`，让原生输入管理器在选中动画期间也能收到空格松开事件。按住空格产生的重复事件不会启动编辑。

编辑时暂时禁用交易按钮。按 Enter 后先按当前上下限校验，再写入 `stockStepper.current`，由游戏刷新总价。Esc、失焦或切换商品时丢弃草稿并释放输入。修改后用[数量输入回放](../tests/test_quantity.mjs)检查快速松键、长按、鼠标点击和交易确认，再在游戏中验证首次打开弹窗时按一次空格即可编辑。

<a id="radio"></a>

### 4 号面板的电台和本地音乐

v0.4.0 将网络电台和本地音乐加入原有的 GalNet 播放列表。v0.4.4 将网络电台更名为银河电台，保留 `network` 配置值。参见[音源配置与操作](../README.zh-CN.md#4-号面板的电台和音乐)。

首页和播放列表共用 `CockpitInternalPanel2:gfx`。原件为 CFX v22，长度 581,675 字节，SHA-256 为 `9f5742ce1c4e8ed517ae03429736d483464f294d0dca3dada165953efe4f299c`。将原件保存在 `build/references/radio-stock/stock.cfx`。[build_radio_resource.py](../tools/build_radio_resource.py) 用 FFDec 26.6.0 一次导入两个类，检查 DoABC 之外的标签，恢复原有 2,554 字节尾部，再回读验证。每种语言的 `verified_home.as` 和 `verified_playlist.as` 位于 `build/native-package/locales/<语言>/radio/`。仅差分编入玩家 DLL。

- [播放列表](../tools/patch_radio_playlist.py)在 `components.panels.AudioPanel` 的原生 `VBox` 中添加音源按钮和音量控件。自定义列表使用独立 `VMenu`，保留 GalNet 的原始数据和事件。打开时请求 `Refresh`，选择行时以 `Play.<音源>.<行号>.<目录版本>` 提交，避免目录刷新后误播其他曲目。
- [首页](../tools/patch_radio_home.py)复用 `components.audio.AudioPlayer` 的上一项、播放和下一项按钮。自定义音频活跃时转交播放器，空闲时沿用原事件。GalNet 开始播放时停止自定义音频。
- [播放列表交互](../src/features/radio/radio_playlist.as.inc)通过 `_showEffect.addIgnore` 排除随音源切换的控件。原生入场动画在结束和被中断时都会将目标设为可见，可能让 GalNet 空列表提示和自动移除选项重叠到其他音源上。[回放测试](../tests/test_radio_playlist.mjs)覆盖动画结束前切换音源的情况。
- 本地音乐的 `Restart` 只重播已确认播放或已暂停的本地曲目。`NextMode` 和 `ToggleResume` 分别切换播放模式和续播偏好。[播放器](../src/features/radio/player.cpp)负责曲终切歌和手动切歌，单曲循环只影响曲终动作，随机顺序在本地列表变化或切换模式时重建。
- [通信层](../src/features/radio/bridge.cpp)识别 `EDUI-Plus.Radio.*`。后台线程读取 UTF-8 配置、扫描目录并通过 Windows Media Foundation 播放。界面通过状态值和分段显示名更新列表与进度，不接收电台地址或音乐路径。日志同样省略这些信息。
- [电台目录](../src/features/radio/catalog.cpp)先读取个人配置，再按直播地址补齐 6 个预置台。`include_default_stations = 0` 可关闭预置台。保存音量和音源时不把预置台写回 INI。
- [游戏配乐控制](../src/features/radio/game_music.cpp)在播放线程通过游戏导出的 Wwise 接口请求背景音乐静音。仅在自定义音频确认播放且音量大于零时请求。原本已静音或接口缺失时不接管。暂停、停止、播完、音量归零和线程退出时释放自己的静音请求。切台失败且旧音频继续播放时保持静音。
- 本地音乐的 `radioMode` 沿用原生 `Button`，`LocalMode` 同时决定文字和图标。四个[矢量图标](../tools/radio_mode_icons.py)与 `AudioPanel` 编译到同一脚本中，按钮皮肤通过 `Asset.linkage` 加载对应的 `Sprite`，处理缩放和焦点变色。构建时从压缩后的面板回读图标类并核对路径。实机切换四种模式时，检查单曲循环的数字 1 和高亮时的对比度。
- 银河电台和本地音乐共用原生复选框“步行时继续播放”。`PlayOnFoot` 读取开关，`ToggleOnFoot` 切换并保存 `[Radio]` 下的 `play_on_foot`，默认关闭。收到 `Disembark` 时暂停本地音乐或断开直播，释放配乐静音。只有插件主动暂停的音频才会在非出租船的 `Embark` 时恢复。直接切换 SRV 或舰载机不影响播放。手动停止、死亡或重新加载游戏会取消待恢复的播放。
- 退出时检查日志中的 `stopped for confirmed quit` 或 `stopped for Journal Shutdown`。前者来自暂停菜单的确认事件，后者由[后台检查](../src/features/radio/playback_journal.h)逐行识别本次启动的 Journal 新增记录。两条路径都先停止播放并取消切歌和重连，音频线程将输出归零后再释放资源。关闭面板、打开退出选项和取消退出都应保持播放。不要在 `DllMain` 中等待线程或调用音频接口。

### EDIHS 共存验证

Odyssey 4.5.0.2 搭配 EDChs、edworld v1.3.0 和 EDUI-Plus 0.3.15 实测，EDIHS 的 `inject_panel_buttons=false` 配合 `standalone_host_enabled=true`、`toggle_hotkey_vk=120` 可以同时使用 1 号面板 SEARCH 和 F9 独立窗口。此时 1 号和 4 号面板都没有 EDIHS 按钮。本机配置只有一个面板开关。测试时 EDDN 上报已关，其开关独立于界面配置。

在同一次启动里核对 `edmodlib.log` 中的 `Applied external override`、`Opening standalone EDIHS overlay` 和 `Closing standalone EDIHS overlay`，以及 EDUI-Plus 日志里的 `replaced CockpitExternalPanel:gfx`。若 EDIHS 再次出现 `OpenFile(CockpitExternalPanel) -> SERVED_VIRTUAL`，应先确认共用开关是否被重置。仅凭一次 SEARCH 消失无法认定是汉化引起的。

#### EDIHS 1.0.0 对照结果

开启面板按钮后，EDIHS 的 `virtual_gfx` 从 2 变成 4。它通过 `OpenFile` 提供了 `CockpitExternalPanel`（632,398 字节）和 `CockpitInternalPanel2`（583,583 字节）。同一次启动中，导航切页和筛选事件均可见，但 EDUI-Plus 没有收到 1 号面板的资源查找请求。截图确认 1 号面板的 EDIHS 位于星系地图下方，4 号面板的 EDIHS 位于首页右下角。两者都打开独立窗口并回正驾驶舱视角。未确认可从外部调用的按钮事件名。放宽资源摘要校验无法解决未收到查找请求的问题。

使用 `py -3.13 -B tools/check_edihs.py <EDUI-Plus.log> <edmodlib.log>` 核对同次启动的两份日志。EDModHost 日志没有逐行时间戳，需先确认文件未混用。输出仅说明观察到的加载路径，无法证明按钮可见或可用。

#### 合并试验（未在 EDIHS 实机验证）

仅供持有可编辑面板的维护者使用。运行 `py -3.13 -B tools/compose_edihs.py --scripts <scripts目录> --button <已有的按钮字段名> --output <新目录>`，复核生成的两个类并使用自己的打包流程编译。脚本要求原生 VBox 和独立 SELECT 回调符合已审阅结构，遇到冲突会停止。无需提供 EDIHS 源码或分发面板。没有匹配的 DLL 时，设计上隐藏 SEARCH 并保留原输入处理器。`GetGenericParam("EDUI-Plus.Search.PanelVersion")` 值为 1 时启用共享面板搜索。只装预览 DLL 无法改动 EDIHS 当前提供的面板。

`py -3.13 -B tests/test_edihs_panel.py` 在本地原始导航面板中加入独立的测试按钮并重新编译、回读，验证控件顺序、焦点释放、原回调及缺失接口时的行为。测试按钮使用本地事件，不包含 EDIHS 的实现。仍需用实际合并版验证 1 号面板、4 号面板、F9、启用行星地图和清除筛选时的布局，以及卸载 EDUI-Plus 后的行为。

## 多语言界面与只读观察

在 [l10n](../l10n/) 维护七语文案，电台文案位于 [l10n/radio](../l10n/radio/)。[build_localized_panels.py](../tools/build_localized_panels.py) 生成导航和市场差分并自动调用 `build_radio_resource.py --all`，共生成 21 份差分。手柄的前 13 个键输入字符，索引 13 到 17 分别执行空格、删除、换页、结果和返回。键盘和手柄都使用英文搜索，字符限于可打印 ASCII。运行 [test_panel_locales.py](../tests/test_panel_locales.py) 检查导航和市场回读脚本。

[locale.cpp](../src/localization/locale.cpp) 在首次处理目标面板时确定本次语言。手动设置优先，自动模式检查本次启动的 EDChs 成功记录、启动参数和 Journal 文件头。手动指定简中仍需要游戏提供中文字形。语言在同一次进程内固定，三个面板复用选择结果。

[EDUI-Probe](../src/probe/README.md) 可独立观察，也可在 edloader 清单用 `+EDUI-Probe.dll` 与玩家版一起使用。联合模式由玩家版发送摘要。开发工具单独构建，玩家包只附 EDUI-Plus.dll。

## 资源如何进入游戏

1. [build_panel_resource.py](../tools/build_panel_resource.py)、`build_market_resource.py` 和 `build_radio_resource.py` 分别校验本机原始面板摘要。市场资源只接受经审阅的 Odyssey 4.5.0.1 CFX。每处 AS3 源码锚点必须恰好命中一次。
2. FFDec 导入修改后的脚本。构建器核对 DoABC 字节码块以外的标签，保留原版尾部数据和 CFX 版本，只压缩文件头之后的正文。重新解压回读后，在本地构建目录输出参考 CFX 和各自的差分头文件。只有二进制差分编入 DLL。
3. [proxy.cpp](../src/plugin/proxy.cpp) 转发设备创建，[runtime.cpp](../src/runtime/runtime.cpp) 执行初始化。启用时，[scaleform_resource_patch.cpp](../src/scaleform/scaleform_resource_patch.cpp) 先校验客户端和公共接口，输入通信准备成功后才允许替换资源。任一入口初始化失败则撤回本次更改。
4. `hook_find_resource` 先调用原函数，再匹配目标资源全名。通过对应资源的检查后，`replace_movie` 在内存中用本机原件重建修改后的面板，确认可写范围和容量后，放入游戏拥有的缓冲区并更新长度。原指针仍由游戏管理，已替换的内容可重复识别。若校验或重建失败，原界面保持不变。游戏磁盘文件不会被修改。

产物使用静态链接的 libdeflate 在进程内重建资源，不向玩家附带完整 CFX。玩家安装时只需要 `EDUI-Plus.dll`，并须预先安装 edloader。差分仍源自本机游戏资源。差分打包本身不代表获得了游戏内容的分发许可。

<a id="deployment"></a>

## 验证与部署

在仓库根目录用 PowerShell 执行。先检查 [构建依赖与命令](build.md#build-and-checks)。本机可用以下设置补齐路径，作用域为当前 PowerShell 会话。

```powershell
$gameDir = 'D:\SteamLibrary\steamapps\common\Elite Dangerous\Products\elite-dangerous-odyssey-64'
$loader = Join-Path $env:USERPROFILE 'edloader'
$cmakeBin = 'D:\Program Files\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin'
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    $env:Path = "$cmakeBin;$env:Path"
}
Get-Command py, java, node, cmake
Get-FileHash -Algorithm SHA256 -LiteralPath '.\build\stock.cfx', "$gameDir\EliteDangerous64.exe"
```

**本地目录**。保留 `build/stock.cfx`、`build/ffdec/` 和 `build/ui-check-deps/`。离线提取的资料在 `build/references/`，加载测试的隔离目录在 `build/test-runs/loader/`。只清理可重建的目录。

**新工作区注意**，`build/` 被 Git 忽略。构建器从已提取的原始 CFX 开始，仓库未包含自动提取步骤。缺少原件时，从同版本本机工作区恢复并核对 `STOCK`。保持原件与生成物分离。CMake 默认从 `build/native-package` 读取摘要和资源，使用自定义输出目录做实验时，正式编译前需重新生成默认目录。

| 变更 | 通过条件 |
| --- | --- |
| AS3 或资源打包 | 先运行资源构建，看到 `Verified CFX`，再运行 [test_search.mjs](../tests/test_search.mjs)。测试从回读脚本提取部分回调，在模拟宿主中执行。增加功能时为相应分支增加断言 |
| 4 号面板或音频 | 按[构建指南](build.md)运行[首页](../tests/test_radio_home.mjs)和[播放列表](../tests/test_radio_playlist.mjs)回读测试，再运行 `test_radio_history`、`test_radio_catalog`、`test_radio_audio`、`test_radio_player` 和 `test_radio_travel`。用 `test_localized_panels` 核对三个面板的七语重建结果 |
| 生成可安装版本 | 按[构建指南](build.md)构建 `EDUI-Plus` 和 `test_resource`。运行 [资源测试](../tests/test_resource.cpp) 检查版本与模拟资源替换，[打包测试](../tests/test_release.py) 确认仅包含 DLL，再运行 [加载测试](../tests/test_loader.py) 的启用、禁用和未安装 edloader 的模式。每条命令退出码均为 0 才部署 |
| 只改文档 | 核对相对链接、源码符号和命令所需工作目录。无需部署 |

**安装与回退**。玩家安装和卸载步骤见 [README](../README.md#installation)。构建测试时用隔离目录。部署实机版本前备份插件、清单和设置，关闭游戏。发布物只有 `EDUI-Plus.dll`，将它放入 `$loader\plugins`，清单添加 `EDUI-Plus.dll` 一行并保留其他模组顺序。旧版 EDUI+ 迁移时同步迁移 `config\edui.ini` 为 `config\EDUI-Plus.ini`，节名用 `[EDUI-Plus]`。切勿复制本机 CFX、捕获画面或备份进玩家包。重启后按下节核对日志。只需停用时可在配置中设 `enabled = 0`，重启后插件保留转发。

**实机验收**。打开 1 号面板，确认 SEARCH 只出现一次，原筛选和地图仍可用。输入 `KALI 2` 和含 WASD 的文本，检查空格、退格、切页键与飞船快捷键。覆盖有结果、空结果、确认、取消、重开和切换标签。退出后确认快捷键恢复。用手柄双向移动焦点，改变 FOV 和宽高比再核对图标、DISTANCE 和列表对齐。记录实际测试过的组合。

测试电台时，先确认打开 4 号面板播放列表不会自动播放。依次切换 GalNet、直播与本地音乐，核对焦点、音量、首页标题与进度、直播停止和本地暂停恢复。重新打开列表检查配置刷新，最后回到导航和市场复测搜索。

本地音乐还要核对“从头播放”、四种模式、续播开关与重启后的定位。播放途中关闭面板，确认声音继续。分别用歌曲和电台核对下船步行、重新登船、SRV 与舰载机切换，再勾选“步行时继续播放”重复测试。手动暂停后上下船应继续保持暂停。随后正常退出游戏，确认无卡顿声，并检查同次日志中停止和解除静音的记录。

选一处能听到游戏配乐的位置，播放电台或本地音乐，检查配乐是否消失、语音和飞船音效是否仍在。暂停本地音乐或停止电台，检查配乐是否恢复。日志 `Wwise background music mute flag confirmed` 只证明引擎的标志已经生效，还需听辨当前场景的声音是否归属背景音乐。

<a id="troubleshooting"></a>

## 故障定位

先按启动时间区分日志。只在同一次启动内串联证据。

```powershell
Get-Content -LiteralPath "$loader\logs\edloader.log" | Select-String 'chain\['
Get-Content -LiteralPath "$loader\logs\EDUI-Plus.log" -Tail 60
```

| 现象或最后一条证据 | 下一步 |
| --- | --- |
| `Expected one source anchor` | 对照同一版原件重新导出的类和 FFDec 版本，缩小到唯一上下文。保留单次命中断言 |
| 加载清单有 EDUI-Plus，没有本次启动记录 | 检查实际 loader 根目录、设备创建转发及配置。仅清单条目无法证明初始化完成 |
| `requires edloader, forwarding only` | 确认通过 edloader 加载。如果清单里已写插件名，核对当前进程实际使用的加载器根目录 |
| `expected Elite Dangerous Odyssey 4.5 client` 或资源查找签名校验失败 | 核对游戏构建与客户端标识，使用 `test_resource.exe --check-compatibility` 复查共用接口。更新适配时一起复核 [game_builds.h](../src/compatibility/game_builds.h)、Python 的 `STOCK`、资源函数特征码和测试样本 |
| `resource lookup hook is active` 或 `observed GFx lookup` | 进入驾驶舱查看是否出现 `CockpitExternalPanel:gfx requested`。前两条只能证明查找入口可用 |
| `entry not ready`、`invalid or unwritable header` 或 `buffer not writable` | 检查同次启动后续查询是否成功。插件不会修改资源的内存权限 |
| `no matching buffer length` 或 `buffer content mismatch` | 核对同名面板的其他模组和原始资源的长度、摘要。0.3.14 的笼统日志 `panel not ready or stock buffer mismatch` 无法单独确认原因 |
| `local panel reconstruction failed` | 重新运行资源重建测试，确认差分、回读结果与压缩容量 |
| `replaced CockpitExternalPanel:gfx` 但界面异常 | 已确认字节替换。回读面板检查子控件顺序、可见性、事件及皮肤入口，再用游戏截图和按键复现验证 |
| `replaced CockpitInternalPanel2:gfx` 但电台无声 | 打开播放列表后查看 `radio: native panel requested a catalog refresh`，选中曲目后查看 `radio: playback request accepted`。后者只代表接收了请求，仍要检查音量、音源可用性和实际播放结果 |
| SEARCH 有焦点，打字为空 | 查本次启动的 `open request reached`、`keyboard capture active`、`editor is polling`、`first foreground keyboard character received` 和 `first character returned`。`editor confirmed nonempty native text after filtering` 表示筛选已执行，皮肤文本与非空查询一致。日志只记录阶段和状态。 |
| 有光标仍触发动作 | 分开记录焦点移动、面板切页和游戏全局动作。核对编辑通知是否成对、哪个按钮事件仍被分发，以及失焦后是否释放监听。离线测试无法证明全局输入路由 |

**现有证据**。玩家在 0.3.0 实测看到 SEARCH 并能用空格激活。0.3.2 的日志已记录面板资源替换，玩家反馈输入仍无反应。0.3.3 在激活 SEARCH 时崩溃，禁止回退到该版。0.3.4 恢复三参数调用，玩家能打开输入框但打字无反应。0.3.5 实机按上方向能显示选字行，实体键盘文字仍无反应。0.3.6 实测仍收不到实体键盘字符。0.3.7 实机加载了界面和键盘接入入口，日志没有出现捕获启动记录。0.3.8 实机按 K 后没有进入会话。0.3.9 的实机日志已确认字符到达原生文本框，玩家确认单次 K 输入和 KALI 筛选正常。0.3.10 将 SEARCH 插到清除筛选按钮之后，避免启用筛选时将 × 与 SET FILTERS 分开。

### 核对通信方法编号

在 Odyssey 4.5.0.0 的通信对象构造中，先按编号创建函数，再为它绑定名称。查看名称前的创建调用。名称后面的编号属于下一个方法。0.3.8 把 `GetGenericParam` 当成了 28，把 `SendEventToGame` 当成了 0。实际编号分别是 27 和 4。28 负责字体查询，0 负责 `HandleMessage`。旧测试手工填入插件自己定义的编号，无法发现错配。

在已核对的版本中，通信分发入口只接管第 27 号方法中明确识别的 `EDUI-Plus.Search.*` 和 `EDUI-Plus.Radio.*` 请求。第 4 号方法中的退出确认事件用于停止自定义音频，事件仍按原样转发一次。其他请求交回原函数。先运行 `test_resource`，它会在只读映射中核对创建调用、名称、分支与返回值写法。然后用解析得到的编号、隐藏测试窗口和真实的 Windows 消息循环，检验 CapsLock 开关两种状态下单次 K 的读取和关闭后放行。测试替代了前台窗口查询，不会激活游戏。再用 `node tests/test_search.mjs` 核对回读脚本的单字符、筛选、退格、手柄与焦点行为。两项测试都不能代替实机确认。
