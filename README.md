# Village in the Shade — Canopy Mods

A collection of C++ and declarative Canopy mods for *Village in the Shade* (v1.33, Build `0x6B11CD0B`).

## Included Mods
- **CollectorUpgrade (v1.0.0)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/CollectorUpgrade/CollectorUpgrade-v1.0.0.zip): Adds a 50,000 G Collector Upgrade at Nanaki's shop that expands the Livestock Collector to a 30-slot chest UI and keeps collecting daily until full.
- **UnifiedSharedChest (v1.2.1)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/UnifiedSharedChest/UnifiedSharedChest-v1.2.1.zip): Unifies all shared chests across every scene, adds a craftable home Shared Chest with custom icon & cyan-white skin, and expands capacity up to 3 pages (90 slots) with shop upgrades and a "Free Upgrade" toggle.
- **ExtraBackpack (v1.3.5)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/ExtraBackpack/ExtraBackpack-v1.3.5.zip): Expands the player backpack with multi-page switching, unified cross-page core inventory support (furnace, multi-craft cooking, construction, full-bag check), delivery/bundle submission page-flip fix, upper/lower pane focus decoupling, `Present1` support, and the `ExtraBackpack_RegisterBridge` multi-mod hook bridge. [Changelog](releases/ExtraBackpack/CHANGELOG_v1.3.5.md)
- **FarmlandKeeper (v1.0.1)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/FarmlandKeeper/FarmlandKeeper-v1.0.1.zip): Keeps farmland watered/preserved according to mod settings.
- **MineStairsMarker (v1.0.1)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/MineStairsMarker/MineStairsMarker-v1.0.1.zip): Marks mine stairs for easier navigation.
- **StandaloneQuickSave (v1.0.2)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/StandaloneQuickSave/StandaloneQuickSave-v1.0.2.zip): Adds standalone quick save / quick load support.
- **EarlyQuarryShortcut** — [View Files](releases/EarlyQuarryShortcut/): Unlocks the quarry shortcut earlier.
- **BubbleCanopy (v1.33)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/BubbleCanopy/BubbleCanopy-v1.33.zip): Bubble Canopy utility mod.
- **Fishing QTE Assist (v1.2.1)** — [Download ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/FishingQteAssist/Fishing-QTE-Assist-1.2.1.zip): Automatic fishing QTE, optional auto reel on bite, auto recast with a 30-second no-bite retry, and a new No Trash Catches toggle (all off by default). [Changelog](releases/FishingQteAssist/Nexus-Changelog-1.2.1.md)

## Repository Structure
- `src/` — Mod source code (`CMakeLists.txt`, C++ sources, `canopy.ini`, textures).
- `releases/` — Ready-to-install release ZIP packages and bilingual Nexus/README docs.

## v1.33 migration (Build `0x6B11CD0B`)

All mods above were re-adapted for the v1.33 update. The new build moved game code
as a whole (most functions shifted by −0x3C0/−0x3B0, data by +0xF0), so every
hard-coded RVA was re-resolved against the v1.33 `village.exe` by disassembly
matching and byte-signature verification.

- **BubbleCanopy** — added a checked build section for `0x6B11CD0B` to Canopy's
  `game_builds.txt`. `canopy addresses --check` finds 366 of 366 addresses with
  0 conflicts.
- **C++ mods** (ExtraBackpack, UnifiedSharedChest, MineStairsMarker,
  FarmlandKeeper, Fishing QTE Assist, StandaloneQuickSave) — RVAs updated and all
  byte-pattern hooks confirmed to still match uniquely.
- **Declarative mods** (CollectorUpgrade, EarlyQuarryShortcut) — no addresses to
  change. Their data dependencies were verified byte-for-byte: `construction.dat`,
  `gameflag.dat`, `icon.dat`, `storesales.dat` and all 939 files under
  `data/script/` are unchanged in v1.33. `canopy validate --game <v1.33 folder>`
  reports `0 errors, 0 warnings`.

**Verification scope:** all of the above is static verification — address
resolution, byte-signature matching, data comparison and Canopy's own validator.
The mods have **not** been run in a full v1.33 game installation, so in-game
behavior has not been observed. Please report anything that misbehaves.

---

## v1.33 适配（Build `0x6B11CD0B`）

以上模组均已针对 1.33 更新重新适配。新版本整体挪动了游戏代码（多数函数位移
−0x3C0/−0x3B0，数据段 +0xF0），因此所有硬编码 RVA 都通过反汇编匹配与字节特征码
核对，重新解析到了 1.33 的 `village.exe`。

- **BubbleCanopy** — 在 Canopy 的 `game_builds.txt` 中新增 `0x6B11CD0B` 已校验段；
  `canopy addresses --check` 结果为 366/366 全部找到、0 冲突。
- **C++ 模组**（ExtraBackpack、UnifiedSharedChest、MineStairsMarker、
  FarmlandKeeper、Fishing QTE Assist、StandaloneQuickSave）— 已更新 RVA，
  并确认全部字节特征码 Hook 在 1.33 中仍唯一匹配。
- **声明式模组**（CollectorUpgrade、EarlyQuarryShortcut）— 无地址可改。其依赖数据
  已逐字节核实：`construction.dat`、`gameflag.dat`、`icon.dat`、`storesales.dat`
  以及 `data/script/` 下全部 939 个文件在 1.33 中均未改动。
  `canopy validate --game <1.33 目录>` 结果为 `0 errors, 0 warnings`。

**验证范围：** 以上均为静态验证——地址解析、字节特征码匹配、数据比对与 Canopy 自带
校验器。**尚未**在完整的 1.33 游戏环境中实机运行，因此未观察到游戏内实际表现。
如遇异常请反馈。

---

# ほの暮しの庭 / Village in the Shade — Canopy 模组集合

适用于《ほの暮しの庭 / Village in the Shade》（v1.33, Build `0x6B11CD0B`）的 Canopy C++ 与声明式模组集合。

## 收录模组
- **CollectorUpgrade（畜产品回收机升级 v1.0.0）** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/CollectorUpgrade/CollectorUpgrade-v1.0.0.zip)：在娜娜琪商店新增 50,000 G「回收机升级」，购买后自动生效，将畜产品回收机扩展为 30 格原生收纳箱界面并每日持续回收直至存满。
- **UnifiedSharedChest（全场景共享箱互通 v1.2.1）** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/UnifiedSharedChest/UnifiedSharedChest-v1.2.1.zip)：打通全场景共享箱存储，新增可制作的家园共享箱（配套绿白图标与箱体贴图），支持最高 3 页（90 格）扩容、商店扩容卷自动生效与「免费升级」开关。
- **ExtraBackpack（更多背包 v1.3.5）** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/ExtraBackpack/ExtraBackpack-v1.3.5.zip)：扩展玩家背包页数，支持底层背包核心接口统一跨页（熔炉、复数烹饪、树木建设、容器取出满包检测）、交付委托目录翻页可提交修复、箱子界面上下栏焦点解耦、`Present1` 覆盖层兼容以及 `ExtraBackpack_RegisterBridge` 多模组 Hook 桥接。[更新日志](releases/ExtraBackpack/CHANGELOG_v1.3.5.md)
- **FarmlandKeeper (v1.0.1)** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/FarmlandKeeper/FarmlandKeeper-v1.0.1.zip)：农田状态保持模组。
- **MineStairsMarker (v1.0.1)** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/MineStairsMarker/MineStairsMarker-v1.0.1.zip)：矿洞楼梯标记模组。
- **StandaloneQuickSave (v1.0.2)** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/StandaloneQuickSave/StandaloneQuickSave-v1.0.2.zip)：独立快速存档/读档模组。
- **EarlyQuarryShortcut** — [查看目录](releases/EarlyQuarryShortcut/)：提前开启采石场捷径。
- **BubbleCanopy (v1.33)** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/BubbleCanopy/BubbleCanopy-v1.33.zip)：Bubble Canopy 功能模组。
- **Fishing QTE Assist（自动钓鱼 QTE v1.2.1）** — [点击下载 ZIP](https://github.com/riesaexe/village-in-the-shade-mods/raw/main/releases/FishingQteAssist/Fishing-QTE-Assist-1.2.1.zip)：自动完成钓鱼 QTE，可选咬钩自动收竿、钓获后自动续抛（含 30 秒无咬钩重试），新增「不钓起垃圾（只钓鱼）」开关，全部默认关闭。[更新日志](releases/FishingQteAssist/Nexus-Changelog-1.2.1.md)

## 目录结构
- `src/` — 各模组最新源码（`CMakeLists.txt`、C++ 源码、`canopy.ini`、贴图资源）。
- `releases/` — 可直接解压使用的最新版发布包（`.zip`）与双语发布说明。
