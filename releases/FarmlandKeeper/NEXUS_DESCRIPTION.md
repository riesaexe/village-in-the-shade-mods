# Farmland Keeper

**Farmland Keeper** is a Canopy C++ mod for *Village in the Shade* (v1.33) that protects your tilled soil from vanishing overnight or getting overwritten by weeds.

## Features
- **Configurable Empty Farmland Revert Rate**: Choose how likely empty tilled soil (or ridges) is to revert to plain ground overnight:
  - `0% (Never)` — Empty tilled soil never reverts.
  - `50% (Vanilla)` — Original game behavior.
  - `30%` *(Default)* — Gentle reduction.
  - `15%` — Minimal revert chance.
- **No Weeds on Farmland**: Forces both daily natural ground spawns and adjacent weed/debris spread to respect `farmlandMap_`, ensuring weeds only grow on untilled ground and never overwrite tilled soil or planted crops.
- **In-Game Mod Settings**: Both options can be adjusted live in the Canopy Mod Settings menu and are saved to `mods\FarmlandKeeper.ini`.

## Requirements
- *Village in the Shade* v1.33 (Build `0x6B11CD0B`)
- Canopy Mod Loader (API v4+)

## Installation
1. Install Canopy (`dinput8.dll`) in your game root directory.
2. Extract the archive into your game root directory so `FarmlandKeeper.dll` is placed in `mods\FarmlandKeeper.dll`.
3. Launch the game and configure your preferred settings under **Mod Settings -> Farmland Keeper**.

## Tips
Need to turn tilled soil back into plain ground manually? In the vanilla game, you can hit empty tilled soil with a **Pickaxe**, or place a floor tile on it and pick it back up.

## Changelog
- **v1.0.1**: Fixed an issue where adjacent weeds or debris could still spread onto tilled soil and overwrite planted crops overnight.
- **v1.0.0**: Initial release with 4-tier empty farmland revert rate (`0%`, `50%`, `30%`, `15%`) and `No Weeds on Farmland` toggle.

---

# 耕地保护 (Farmland Keeper)

**耕地保护 (Farmland Keeper)** 是一款适用于《星落之谷 / Village in the Shade》（v1.33）的 Canopy C++ Mod，用于防止空耕地过夜自动退化以及野草覆盖耕地。

## 主要功能
- **空耕地退化概率可调**：自由选择已锄过的空耕地（或田垄）过夜变回未锄地的概率：
  - `0%（永不退化）`：空耕地永远不会自动变回未锄地。
  - `50%（原版）`：还原游戏默认概率。
  - `30%` *（默认）*：适度降低退化概率。
  - `15%`：极低退化概率。
- **耕地不长野草**：强制每日自然刷新及相邻杂草/杂物蔓延均检查 `farmlandMap_`，野草只会在未锄过的地面上生长，不会在已锄地或种有作物的格子上生成或覆盖作物。
- **游戏内实时开关**：两项设置均可在 Canopy「Mod 设置」菜单中实时切换，自动保存至 `mods\FarmlandKeeper.ini`。

## 前置需求
- *Village in the Shade* v1.33（Build `0x6B11CD0B`）
- Canopy Mod 加载器（API v4+）

## 安装方法
1. 确保游戏根目录已安装 Canopy 加载器（`dinput8.dll`）。
2. 将压缩包解压到游戏根目录，使 `FarmlandKeeper.dll` 位于 `mods\FarmlandKeeper.dll`。
3. 启动游戏后，可在 **Mod 设置 → 耕地保护** 中随时调整各项开关。

## 小贴士
如果想在游戏内手动把已锄过的土地变回未锄地，可以直接用 **十字镐** 敲击空耕地，或在空耕地上铺设地板后再收回。

## 更新日志
- **v1.0.1**：修复作物旁存在杂草或木头等杂物时，过夜蔓延仍可能清除耕地并覆盖农作物的问题。
- **v1.0.0**：首次发布，提供 4 档空耕地退化概率（`0%`、`50%`、`30%`、`15%`）及「耕地不长野草」独立开关。
