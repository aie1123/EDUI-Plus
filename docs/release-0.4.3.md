# EDUI-Plus v0.4.3

**[Download EDUI-Plus.dll / 直接下载 DLL](https://github.com/aie1123/EDUI-Plus/releases/download/v0.4.3/EDUI-Plus.dll)**

**Windows x64 · [edloader required / 必须先安装 edloader](https://github.com/arturbac/edloader/releases)**

[English guide and screenshots](https://github.com/aie1123/EDUI-Plus/blob/v0.4.3/README.md#in-game-screenshots) · [中文指南与效果图](https://github.com/aie1123/EDUI-Plus/blob/v0.4.3/README.zh-CN.md#游戏内效果图)

## Type an exact quantity in the Commodities Market

1. Open a commodity’s **BUY** or **SELL** dialog at a station. The quantity is already selected. Press **Space** once with default bindings or click the number between the arrows.
2. Type the number of tonnes using your keyboard or numpad. Press **Enter** to apply the amount or **Esc** to cancel. If the field is empty or the amount is out of range, you can correct it in place.
3. Check the total, then select **BUY** or **SELL** to confirm the trade.

You can still adjust the amount with the arrows or a controller. Carrier management and cargo transfers keep their original controls.

## 在商品市场直接输入买卖数量

1. 在空间站打开商品的 **BUY** 或 **SELL** 弹窗。数量栏已自动选中，按一次**空格**（默认绑定）或点击箭头之间的数字即可编辑。
2. 用主键盘或数字小键盘输入吨数。按 **Enter** 应用数量，按 **Esc** 取消。输入为空或超出范围时，可以直接修正。
3. 核对总价后，选择 **BUY** 或 **SELL** 确认交易。

仍可用左右方向键或手柄调节数量。航母管理和货物转移保留原有操作。

## Install or upgrade / 安装与升级

Close the game. Place **EDUI-Plus.dll** in `%USERPROFILE%\edloader\plugins`. List `EDUI-Plus.dll` once in `edloader.txt`, after edworld if present. To upgrade, replace only the DLL and keep your configuration and playback history.

退出游戏，将 **EDUI-Plus.dll** 放入 `%USERPROFILE%\edloader\plugins`。在 `edloader.txt` 中单独添加一行 `EDUI-Plus.dll`。若使用 edworld，请将 EDUI-Plus 排在它后面。升级只需替换 DLL，保留原配置和播放记录。

## Verification / 验证范围

**Odyssey 4.5.0.2 (r337764/r0) · edloader 1.4.0 · Windows x64**

The in-game screenshot shows quantity entry in the BUY dialog. Offline tests covered BUY and SELL input, all 21 panel variants across seven languages and five loader configurations. VR is untested.

实机截图展示了 BUY 弹窗中的数量输入。离线测试覆盖 BUY 和 SELL 的输入操作、七种语言共 21 组面板以及五种加载配置。VR 尚未验证。

**SHA-256 · EDUI-Plus.dll**

```text
867b7c53e539625b69378ea971ee35b9e96ceb6b1d31ca178efd4e6cf05f31b6
```
