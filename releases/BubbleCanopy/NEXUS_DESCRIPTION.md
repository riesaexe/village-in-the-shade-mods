# Bubble Canopy (Transitional Loader for v1.32 / Build 0x6AFE5774)

> **Short Summary / 一句话简介**
> - **EN**: A transitional build of Canopy adapted for *Village in the Shade* **v1.32** (`Build 0x6AFE5774`), keeping Canopy mods working while the original loader awaits an official update.
> - **ZH**: 专为《Village in the Shade》**v1.32**（`Build 0x6AFE5774`）适配编译的 Canopy 过渡版本，在原版加载器更新前保障各类模组正常运行。

---

## Why Bubble Canopy? / 为什么要发布 Bubble Canopy？

- **English**:
  The original **Canopy** mod loader by **Zorkats** has not been updated for the latest *Village in the Shade* game patch for roughly **3 weeks** (the author may be busy with other projects or real-life commitments). Because newer game builds change internal function addresses, existing Canopy mods cannot load or persist per-save data without an updated loader.
  To avoid confusion with the official release, this transitional build is named **Bubble Canopy**. It is built directly from Canopy with address adaptation for **v1.32 (`Build 0x6AFE5774`)** only—no extra bloat or breaking changes.
  **Future-proof & Reversible**: If and when the original author resumes updates and releases an official `dinput8.dll` for this patch, you can simply overwrite this file with the official DLL. All your installed mods and per-save data (`mods\CanopyData\`) will continue to work seamlessly.

- **简体中文**:
  原版 **Canopy** 模组加载器（作者：**Zorkats**）已有约 **3 周**未针对《Village in the Shade》的最新游戏版本进行维护（原作者可能正在忙于其他事务）。由于新版游戏调整了内部函数地址，未适配的旧版加载器会导致依赖它的模组无法正常加载或保存独立存档数据。
  为与原版清晰区分，本过渡版本命名为 **Bubble Canopy**。它基于原版 Canopy 源码，仅针对 **v1.32（`Build 0x6AFE5774`）** 完成了地址适配与认证编译，未引入任何破坏性改动。
  **完全可逆、无缝衔接**：如果后续原版 Canopy 作者恢复更新并发布了新版 `dinput8.dll`，你只需直接用原版 DLL 覆盖替换本文件，所有已安装的模组与存档数据（`mods\CanopyData\`）均可照常工作，无需任何额外迁移。

---

## Features / 特性说明

- **English**:
  - **100% API v4 Compatible**: Supports all Canopy v4 mods, Lua scripts, custom items, custom shops, and per-save data persistence (`mods\CanopyData\slot<N>.ini`).
  - **Drop-in Replacement**: Same file name (`dinput8.dll`) and folder structure (`mods\`) as original Canopy.
  - **Tested on v1.32 (`Build 0x6AFE5774`)**: Verified in-game with custom items, shop sales, per-save data, and native DLL mods (such as **Extra Backpack**).

- **简体中文**:
  - **100% 兼容 Canopy API v4**：完整支持所有 Canopy v4 模组、Lua 脚本、自定义物品、自定义商店以及独立存档数据持久化（`mods\CanopyData\slot<N>.ini`）。
  - **即插即用、零门槛替换**：沿用与原版完全一致的文件名（`dinput8.dll`）和目录结构（`mods\`）。
  - **v1.32（`Build 0x6AFE5774`）实测通过**：已在游戏内实测自定义物品、商店上架、独立存档与原生 DLL 模组（如 **Extra Backpack**）。

---

## Installation / 安装方法

- **English**:
  1. Download **Bubble Canopy** (`BubbleCanopy-v1.32.zip`).
  2. Extract `dinput8.dll` into your *Village in the Shade* root directory (the same folder as `village.exe`).
  3. If an older `dinput8.dll` already exists, overwrite it (you may back up the old one if desired).
  4. Launch the game. You will see `Canopy v1.0.0` on the title screen and logs in `Canopy.log`.

- **简体中文**:
  1. 下载 **Bubble Canopy**（`BubbleCanopy-v1.32.zip`）。
  2. 将压缩包内的 `dinput8.dll` 解压到《Village in the Shade》游戏根目录（即 `village.exe` 所在文件夹）。
  3. 若根目录已存在旧版 `dinput8.dll`，直接覆盖替换即可（如需备份可自行保留原文件）。
  4. 启动游戏，标题界面会显示 `Canopy v1.0.0`，并在根目录生成 `Canopy.log` 日志。

---

## Switching Back to Official Canopy / 后续如何切回原版

- **English**:
  When the original Canopy author releases an update for this game version:
  - Simply download the official `dinput8.dll` and overwrite the one from Bubble Canopy.
  - Your `mods\` folder and `mods\CanopyData\` save files remain completely compatible.

- **简体中文**:
  当原版 Canopy 作者针对当前游戏版本发布正式更新后：
  - 只需下载官方新版 `dinput8.dll`，直接覆盖替换 Bubble Canopy 的文件即可。
  - 你原有的 `mods\` 文件夹与 `mods\CanopyData\` 存档数据完全兼容，无需任何改动。

---

## Credits / 致谢

- **English**:
  - **Zorkats**: Creator of the original **Canopy** mod loader and SDK. All core architecture and modding APIs belong to the original Canopy project.

- **简体中文**:
  - **Zorkats**：原版 **Canopy** 模组加载器与 SDK 的作者。本过渡版本的所有核心架构与模组接口均归功于原版 Canopy 项目。
