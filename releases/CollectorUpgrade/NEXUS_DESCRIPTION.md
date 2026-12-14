# Livestock Collector Upgrade (CollectorUpgrade v1.0.0)

Upgrades the vanilla **Livestock Collector** in *Village in the Shade* (v1.32) from a 1-day single-drop machine into a 30-slot automated storage chest.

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

为《ほの暮しの庭 / Village in the Shade》（v1.32）的**畜产品回收机**提供容量与机制升级，将其从只能回收 1 天产物的机器升级为 30 格自动化收纳箱。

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
