# Livestock Collector Upgrade (CollectorUpgrade v1.0.0)

Upgrades the vanilla **Livestock Collector** in *Village in the Shade* (v1.33) from a 1-day single-drop machine into a 30-slot automated storage chest.

## Features
- **30-Slot Chest Capacity**: Patches the Livestock Collector (`203000000`) to hold up to 30 slots of livestock products.
- **Native Chest UI**: Interacting with the upgraded Livestock Collector opens the native 30-slot Chest menu (`CTask_Menu_Chest`), even when empty.
- **Continuous Daily Collection**: Automatically collects livestock products every day until all 30 slots are full, then pauses until you make space.
- **Immersive Progression**: Adds **Collector Upgrade** (50,000 G, stock 1, never restocks) to **Nanaki's Traveling Shop** (`shop = 1`). It activates automatically upon purchase.

## Installation
1. Install **Canopy** in your *Village in the Shade* game directory.
2. Extract this archive into your game root folder so that `mods\CollectorUpgrade\canopy.ini` is present.
3. Launch the game. If Nanaki's shop has not refreshed yet, sleep to the next day.

## Save Safety
- Uses Canopy's isolated per-save overlay flags and items (`mods\CanopyData\`), leaving your vanilla save files untouched.

---

# 畜产品回收机升级（CollectorUpgrade v1.0.0）

为《ほの暮しの庭 / Village in the Shade》（v1.33）的**畜产品回收机**提供容量与机制升级，将其从只能回收 1 天产物的机器升级为 30 格自动化收纳箱。

## 核心功能
- **30 格箱子容量**：通过 Canopy 补丁将畜产品回收机（`203000000`）的存储上限扩展至 30 格。
- **原生收纳箱界面**：升级后与畜产品回收机交互即可打开原生 30 格收纳箱界面，方便随时整理与拿取。
- **每日持续回收**：每天都会自动收集畜产品，直到 30 格全部存满后才暂停；取出物品腾出空间后自动恢复运行。
- **商店购买即生效**：在**娜娜琪商店**（`shop = 1`）上架限购 1 次的 **回收机升级**（50,000 G），购买后自动消耗并解锁。

## 安装方法
1. 确保游戏根目录已安装 **Canopy** 模组加载器。
2. 将压缩包解压到游戏根目录，确保 `mods\CollectorUpgrade\canopy.ini` 存在。
3. 启动游戏即可；若娜娜琪商店列表尚未刷新，睡一觉到次日即可看到。

## 存档安全
- 模组标志位与道具均保存在 Canopy 隔离目录（`mods\CanopyData\`）中，不会修改或污染原版存档，可随时安全卸载。

## v1.33 compatibility

This mod is declarative (`canopy.ini` + a Lua script + one `.lub` override) and
contains no hard-coded game addresses. Its dependencies were verified against
v1.33 (`Build 0x6B11CD0B`):

- `data/script/gimmick_collection_machine.lub` — **byte-identical** between v1.32
  and v1.33 (2,335 bytes, same SHA-256). The override therefore still applies
  cleanly.
- Gimmick id `203000000` still exists in `gimmick.dat`; `icon.dat` is
  **byte-identical**, so icon `1342` is unchanged.
- `storesales.dat` and `gameflag.dat` are **byte-identical**.
- All 20 engine functions the override calls (`GimmickGetInventoryItem`,
  `GimmickCreateInventoryUI`, `TaskCreate`, `Collision2DIsTargetHit`, ...) are
  still present in the v1.33 `village.exe`, and `CTask_Menu_Chest` still exists.

Note: `item.dat` did change in v1.33 (+8 bytes). The record count (3,078) and
record size (536) are unchanged and the row table still resolves by id, so
Canopy's `[patch.<table>.<id>]` and `[item.*]`/`[sale.*]` lookups are unaffected;
`canopy validate --game <v1.33 folder>` reports `0 errors, 0 warnings`.
No address changes were needed.

---

## 1.33 兼容性

本模组是声明式的（`canopy.ini` + Lua 脚本 + 一个 `.lub` 覆盖文件），不含任何硬编码
游戏地址。其依赖项已针对 v1.33（`Build 0x6B11CD0B`）核实：

- `data/script/gimmick_collection_machine.lub` — v1.32 与 v1.33 **字节完全一致**
  （2,335 字节，SHA-256 相同），覆盖文件可继续正常生效。
- Gimmick ID `203000000` 仍存在于 `gimmick.dat`；`icon.dat` **字节完全一致**，
  图标 `1342` 未变。
- `storesales.dat` 与 `gameflag.dat` **字节完全一致**。
- 覆盖脚本调用的 20 个引擎函数（`GimmickGetInventoryItem`、
  `GimmickCreateInventoryUI`、`TaskCreate`、`Collision2DIsTargetHit` 等）
  在 1.33 `village.exe` 中仍全部存在，`CTask_Menu_Chest` 也存在。

注意：1.33 的 `item.dat` 确有变化（+8 字节），但记录数（3,078）与记录大小（536）
未变，记录仍按 ID 解析，因此 Canopy 的 `[patch.<table>.<id>]` 与
`[item.*]`/`[sale.*]` 查找不受影响；`canopy validate --game <1.33 目录>` 结果为
`0 errors, 0 warnings`。本模组无需地址改动。
