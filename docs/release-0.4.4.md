# EDUI-Plus v0.4.4

**[Download EDUI-Plus.dll / 直接下载 DLL](https://github.com/aie1123/EDUI-Plus/releases/download/v0.4.4/EDUI-Plus.dll)**

**Windows x64 · [edloader required / 必须先安装 edloader](https://github.com/arturbac/edloader/releases)**

[English guide and screenshots](https://github.com/aie1123/EDUI-Plus/blob/v0.4.4/README.md#in-game-screenshots) · [中文指南与效果图](https://github.com/aie1123/EDUI-Plus/blob/v0.4.4/README.zh-CN.md#游戏内效果图)

## Fleet Carrier Market

In **Fleet Carrier Market → MANAGE**, open **SEARCH** below **FILTERS** to find a commodity. The search stays active when you close the order window.

- Type an exact **BUY or SELL price** in credits per tonne.
- Set the **maximum stock for a BUY order**. If you have 30 t and want 100 t in total, enter **100**. The game uses existing stock for SELL orders and has no separate SELL quantity field.
- Focus a value and press **Space** (default), or click the number between the arrows. Type a whole number. **Enter** accepts the field and **Esc** cancels the edit. Review the preview and select **Apply** to submit the order settings. The arrows and controller controls still work.

## Paste into search and tune in to Galactic Radio

- **Ctrl+V** pastes an English search term in Navigation, the Commodities Market, the Black Market and Fleet Carrier Market. **Ctrl+A** selects the current query. Paste uses the first line, accepts printable ASCII and respects the 80-character limit. It only works in search fields.
- **INTERNET RADIO** is now **GALACTIC RADIO** on panel 4. Your stations, settings and playback history carry over.

## 航母市场管理

在 **Fleet Carrier Market → MANAGE** 中，打开 **FILTERS** 下方的 **搜索** 即可查找商品。关闭订单弹窗后会保留搜索词。

- 买单和卖单均可直接输入**每吨单价**。
- 买单可直接输入**目标最大库存**。例如已有 30 吨，想补到 100 吨，请输入 **100**。卖单沿用现有库存，没有单独的数量输入框。
- 选中数值后按**空格**（默认绑定），或点击箭头之间的数字，输入整数。按 **Enter** 接受当前字段，按 **Esc** 放弃编辑。核对预览后，选择**应用（Apply）**才会提交订单设置。仍可使用箭头和手柄调节。

## 搜索粘贴与银河电台

- 导航、商品市场、黑市和航母市场的搜索框支持 **Ctrl+V** 粘贴英文搜索词。按 **Ctrl+A** 可先全选。粘贴只取首行的可打印 ASCII 字符，搜索词最长 80 个字符。价格和数量输入框不读取剪贴板。
- 4 号面板的“网络电台”更名为**银河电台**。已有电台、设置和播放记录保持不变。

## Install or upgrade / 安装与升级

Close the game. Place **EDUI-Plus.dll** in `%USERPROFILE%\edloader\plugins`. List `EDUI-Plus.dll` once in `edloader.txt`, after edworld if present. To upgrade, replace only the DLL and keep your configuration and playback history.

退出游戏，将 **EDUI-Plus.dll** 放入 `%USERPROFILE%\edloader\plugins`。在 `edloader.txt` 中单独添加一行 `EDUI-Plus.dll`。若使用 edworld，请将 EDUI-Plus 排在它后面。升级只需替换 DLL，保留原配置和播放记录。

## Verification / 验证范围

**Odyssey 4.5.0.2 (r337764/r0) · edloader 1.4.0 · Windows x64**

In-game testing confirmed Fleet Carrier search and quantity entry. The follow-up build with search paste and the radio rename also passed player testing. Offline checks covered order prices and stock limits, clipboard handling, all 21 panel variants across seven languages and five loader configurations. VR is untested.

玩家实测确认航母市场搜索和数量输入正常，加入搜索粘贴和电台改名后的版本也已通过玩家实测。离线检查覆盖订单价格与库存上限、剪贴板处理、七种语言共 21 组面板及五种加载配置。VR 尚未验证。

**SHA-256 · EDUI-Plus.dll**

```text
ea276e99eebcc31e1747e1bd5fbd0808e21cbe5e253cde00704fa208df364aca
```
