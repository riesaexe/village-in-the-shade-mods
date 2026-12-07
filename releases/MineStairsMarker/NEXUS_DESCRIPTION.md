# Mine Stairs Marker

> **Short Summary**
> Highlights the exact rock hiding the next-floor mine stairs in bright red using native engine tinting—no more blind rock-breaking.

## Requirements

- **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)** (Required for *Village in the Shade* **v1.32 / Build 0x6AFE5774**).
- *Note*: If the original Canopy loader is updated for v1.32+ in the future, this mod will also work with it.

## Features & Highlights

- **Native Engine Tinting**: Directly tints the target rock object through the game's own rendering pipeline—zero external overlay, zero resolution/zoom offset, and crisp visuals.
- **Normal-Rock-Only Targeting**: Strictly selects from normal rocks on the current floor (automatically excluding ores) so breaking the highlighted rock always matches native stairs rules.
- **100% Guaranteed Stairs**: Breaking the red rock is guaranteed to reveal the next-floor entrance, while non-target rocks will not spawn stairs early (with a safety net on the last rock).
- **In-Game Toggle**: Enable or disable anytime in **Mod Settings** (`Highlight Next-Floor Rock`).
- **Save-Safe**: Pure runtime behavior with zero modification to your save files.

## Installation

1. First, install **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)** (`dinput8.dll` into your game root directory).
2. Download **Mine Stairs Marker** (`MineStairsMarker-v1.0.0.zip`).
3. Extract the `mods\` folder into your *Village in the Shade* root directory (the same folder as `village.exe`).
4. Launch the game and enter the mine—the stairs rock on each floor will be tinted bright red.

## Compatibility & Feedback

- **Game Version**: Tested on and targets *Village in the Shade* **v1.32 (`Build 0x6AFE5774`)**.
- **Bug Reports**: If you encounter any issues, please report them and attach `Canopy.log` from your game root folder.

## Changelog

- **v1.0.0**
  - Initial release: native red rock tinting for normal rocks hiding the next-floor mine stairs, guaranteed stairs spawn on target rock, and Mod Settings toggle.

---

# 矿洞入口标记（Mine Stairs Marker）

> **一句话简介**
> 通过游戏原生渲染引擎直接将隐藏下一层入口的普通石头染成醒目的红色，告别盲目砸石头找楼梯。

## 前置依赖

- **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)**（适配《Village in the Shade》**v1.32 / Build 0x6AFE5774** 的必需前置加载器）。
- *注*：若后续原版 Canopy 恢复更新并适配新版，本模组同样可以直接兼容。

## 功能与特点

- **原生引擎直接着色**：直接通过游戏原生渲染管线给目标石头本体染红，无外部覆盖层、无分辨率或缩放错位，视觉效果自然贴合。
- **仅限普通石头**：严格从当前层的普通石头中抽取目标（自动排除矿物），确保符合原版楼梯生成规则。
- **砸碎必出入口**：敲碎变红的石头 100% 出现下一层入口，其他石头不会提前刷出入口（最后一块石头保留保底安全机制）。
- **游戏内随时开关**：可在 **模组设置（Mod Settings）** 中随时开启或关闭「高亮下一层入口石头」。
- **存档安全**：纯运行时逻辑，不修改任何存档数据。

## 安装方法

1. 首先安装前置加载器 **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)**（将 `dinput8.dll` 放入游戏根目录）。
2. 下载 **Mine Stairs Marker**（`MineStairsMarker-v1.0.0.zip`）。
3. 将压缩包内的 `mods\` 文件夹解压到《Village in the Shade》游戏根目录（`village.exe` 所在文件夹）。
4. 启动游戏进入矿洞即可生效，每层藏有入口的石头会自动变红。

## 版本适配与问题反馈

- **版本适配说明**：本模组已在《Village in the Shade》**v1.32（`Build 0x6AFE5774`）** 上实测通过。
- **问题反馈**：如在使用中遇到任何异常，欢迎附带游戏根目录下的 `Canopy.log` 进行反馈。

## 更新日志

- **v1.0.0**
  - 首次发布：支持原生引擎将每层隐藏下一层入口的普通石头染红、敲碎必出入口，并提供模组设置开关。
