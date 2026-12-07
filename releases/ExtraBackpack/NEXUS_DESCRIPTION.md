# Extra Backpack (60-Slot Dual-Page Expansion) / 额外背包（60 格双页扩展）

> **Short Summary / 一句话简介**
> - **EN**: Expands your backpack from 30 slots to **60 slots (2 pages × 3 rows)** with seamless UI/HUD cycling, cross-page sorting, item overflow, and a balanced in-game shop upgrade.
> - **ZH**: 将背包从原版 30 格扩展至 **60 格（2 页 × 3 行）**，支持无缝翻页、跨页整理、满包自动溢出存入第 2 页、下方 HUD 快捷栏 6 行循环及商店解锁。

---

## Requirements / 前置依赖

- **English**:
  - **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)** (Required for *Village in the Shade* **v1.32 / Build 0x6AFE5774**).
  - *Note*: If the original Canopy loader is updated for v1.32+ in the future, this mod will also work with it.

- **简体中文**:
  - **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)**（适配《Village in the Shade》**v1.32 / Build 0x6AFE5774** 的必需前置加载器）。
  - *注*：若后续原版 Canopy 恢复更新并适配新版，本模组同样可以直接兼容。

---

## Features & Highlights / 功能与特点

- **English**:
  - **60 Slots (2 Pages × 3 Rows)**: Adds a full second 30-slot backpack page without altering or breaking vanilla save structures.
  - **Minimalist Page Indicator**: Displays a clean `1/2` or `2/2` indicator in the top-right corner of the backpack panel so you always know which page you are on.
  - **Seamless Page Cycling**: Press **Up / Down** (or **W / S**, **F8**, or **Controller D-Pad / Stick**) at the top/bottom row of the backpack menu to loop smoothly between Page 1 and Page 2—even while holding an item.
  - **Multi-Panel Container Support**: In Storage Boxes, Fish Ponds, Shipping Bins, and similar dual-panel UIs, `<` / `>` arrows appear on both sides of your backpack. Press **Left** at the leftmost column, **Right** at the rightmost column, or scroll the **Mouse Wheel** to switch pages while keeping Up/Down native.
  - **Auto Overflow on Full Page 1**: When Page 1 is full, picking up items or buying items from shops automatically overflows and stores them into Page 2.
  - **Cross-Page Bag Sort**: Press **B** (or **Controller Start**) in the backpack menu to sort all 60 slots together, filling Page 1 first and then Page 2 (configurable in Mod Settings).
  - **6-Row HUD Hotbar Cycling + Skip Empty Rows**: Scroll your bottom HUD hotbar across all 6 rows seamlessly, automatically skipping empty rows (configurable in Mod Settings).
  - **Per-Save Persistence**: Page 2 items and unlock state are stored cleanly per save slot via Canopy v4 (`mods\CanopyData\slot<N>.ini`), preventing item duplication on reload/rollback.

- **简体中文**:
  - **60 格双页容量（2 页 × 3 行）**：完整新增第二页 30 格背包，不破坏原版存档结构。
  - **极简水墨风页码指示器**：在背包面板右上角显示精致的 `1/2` / `2/2` 指示器，当前页码一目了然。
  - **无缝循环翻页**：在背包界面上下边界按 **↑ / ↓**（或 **W / S**、**F8**、**手柄十字键/摇杆**）即可在两页间无缝循环，支持抓着物品跨页移动。
  - **多栏位容器界面支持**：在收纳箱、养鱼池、出货台等双栏界面下，玩家背包左右两侧会显示 `<` / `>` 提示箭头。光标在最左列继续按 **← / A / 手柄左**，或在最右列继续按 **→ / D / 手柄右**（或滚动鼠标滚轮）即可翻页，上下方向键完全保留原生操作。
  - **第 1 页满包自动溢出**：第 1 页装满时，捡取物品或商店购买物品会自动存入第 2 页空位或同类堆叠，不再提示背包已满。
  - **跨页一键整理**：在背包界面按 **B**（或 **手柄 Start**）可将两页共 60 格物品合并排序，优先填满第 1 页再放入第 2 页（可在模组设置中开关）。
  - **下方 HUD 快捷栏 6 行无缝循环 + 跳过空行**：滚动下方 HUD 快捷栏可无缝跨越 6 行，并自动跳过空白行（可在模组设置中开关）。
  - **独立存档持久化**：第 2 页物品与解锁状态通过 Canopy v4 独立保存至对应存档位（`mods\CanopyData\slot<N>.ini`），读档/回档绝不串档或刷物品。

---

## How to Unlock in Game / 商店购买与解锁方式

- **English**:
  - **Prerequisite**: You must first complete the **two vanilla backpack upgrades** (unlocking all 30 slots on Page 1) before this item appears in the store.
  - Visit **Tanoue General Store (田上杂货店)** in town.
  - Purchase **Extra Backpack (Page 2)** for **50,000G** (Stock: 1).
  - **Instant Activation**: Activates immediately upon purchase—no need to put it on the hotbar or use it manually.

- **简体中文**:
  - **前置条件**：需先完成**原版前两次背包升级**（解锁第 1 页全部 30 格）后，该升级道具才会在商店上架。
  - 前往小镇的 **田上杂货店**。
  - 购买 **【额外背包（第二页）】**（售价 **50,000G**，限购 1 次）。
  - **购买即生效**：买入后自动生效并解锁全部第二页 30 格背包，无需放入快捷栏手动使用。

---

## Installation / 安装方法

- **English**:
  1. First, install **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)** (`dinput8.dll` into your game root directory).
  2. Download **Extra Backpack** (`ExtraBackpack-v1.3.2.zip`).
  3. Extract the `mods\` folder into your *Village in the Shade* root directory (the same folder as `village.exe`).
  4. Launch the game and check **Mod Settings** to customize keybindings or toggles (`Skip Empty HUD Rows`, `Cross-Page Bag Sort`).

- **简体中文**:
  1. 首先安装前置加载器 **[Bubble Canopy](https://www.nexusmods.com/villageintheshade/mods/14)**（将 `dinput8.dll` 放入游戏根目录）。
  2. 下载 **Extra Backpack**（`ExtraBackpack-v1.3.2.zip`）。
  3. 将压缩包内的 `mods\` 文件夹解压到《Village in the Shade》游戏根目录（`village.exe` 所在文件夹）。
  4. 启动游戏即可生效，可在游戏内 **模组设置（Mod Settings）** 中自定义翻页按键或开关「快捷栏跳过空白行」「跨页整理背包」。

---

## Compatibility & Feedback / 版本适配与问题反馈

- **English**:
  - **Game Version**: This mod has only been tested on—and primarily targets—the latest *Village in the Shade* **v1.32 (`Build 0x6AFE5774`)** as of release. Compatibility with older or future game versions cannot be guaranteed.
  - **Known Complexity & Bug Reports**: Because expanding the backpack relies on hooking multiple internal UI, HUD, and save-data routines, unexpected edge cases may still occur despite extensive testing. If you run into any bugs or crashes, please report them (attaching `Canopy.log` from your game root folder helps a lot) so I can fix them and keep improving this mod!

- **简体中文**:
  - **版本适配说明**：本模组目前**仅在截至发布的最新游戏版本 v1.32（`Build 0x6AFE5774`）上完成实测并作为首要适配目标**，无法确保在其他旧版或后续新版本游戏中正常工作。
  - **问题反馈**：由于背包扩展涉及多项游戏底层 UI、HUD 及存档逻辑的挂接与改造，实现较为复杂，个人虽已进行了大量测试，但仍无法完全保证不会出现其他边缘问题。如在使用中遇到任何异常或闪退，欢迎及时向我反馈（反馈时如能附带游戏根目录下的 `Canopy.log` 将非常有帮助），帮助我将这个模组做得更好！

---

## Changelog / 更新日志

- **v1.3.2**
  - **Fixed**: Backpack page switching now works inside multi-panel container UIs (Storage Box, Fish Pond, Shipping Bin, etc.) using Left/Right at column boundaries or Mouse Wheel, with `<` / `>` side arrows and page indicator.
  - **Fixed**: Pressing F8 or switching pages in unsupported UIs can no longer overwrite or lose items between Page 1 and Page 2.
  - **修复**：支持收纳箱、养鱼池、出货台等多栏位容器界面下的左右边界翻页与鼠标滚轮翻页，并在玩家背包两侧显示 `<` / `>` 提示箭头与页码。
  - **修复**：彻底拦截非野外/未识别背包 UI 下的底层数据交换，修复按 F8 导致两页背包内容覆盖丢失物品的严重问题。
