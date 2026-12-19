# Fishing QTE Assist

**Main File:** 1.2.1  
**Category:** Miscellaneous  
**Tag:** Quality of Life

## Short description

Automatic fishing QTE, reeling, repeat casting, and an optional no-trash filter. Requires Canopy.

## Description

**Cast as usual and let the mod handle the fishing QTE.** The mod can also reel in on a bite, cast again after a catch, and keep trash out of your catches. You cast the first line manually, and the game still determines and awards each catch.

**Installation**
1. Close the game. Install [Canopy](https://github.com/Zorkats/Canopy/releases) first and place its `dinput8.dll` next to `village.exe`. Skip this step if Canopy is already installed.
2. Extract this mod's ZIP into the game folder. The DLL should end up at `mods\FishingQteProbe.dll`, not in the game folder itself or in a nested `mods\mods` folder.
3. To upgrade or roll back, close the game and overwrite the existing DLL. Settings are kept.
4. Start the game and open **Options → Mod Settings → Fishing QTE Assist**.

**How to use**
- Turn on **Auto Fishing QTE**. It is off by default.
- To reel in automatically, turn on **Auto Reel on Bite**. It is a separate setting and is off by default.
- For repeat casting, turn on **Auto Recast** (off by default). Keep the game focused and cast once manually. If nothing bites for 30 seconds, the mod withdraws the line through the normal game action and recasts if the spot still allows fishing. Turn it off to prevent the next automatic cast.
- **New in 1.2.0:** turn on **No Trash Catches** (off by default) to remove trash (water weeds, twigs, empty cans, plastic bags) from the catch roll. Regular fish, white rare fish, and cursed fish keep their original relative odds. At a spot that only offers trash at the current season and time, you may catch nothing while this is on.
- Turn any setting off in the same menu to return that action to manual control. No restart is needed.

**Compatibility and troubleshooting**
- Tested on Windows game build **`0x6B11CD0B`** with **Canopy 1.0.2**. VillageQoL is not required.
- Each feature checks the game code it needs instead of relying on a single build ID. A feature stays off if its check fails. Other game builds have not been tested.
- If a setting is missing, include the lines mentioning `FishingQteProbe` from the latest startup in `Canopy.log` in the game folder, especially the `Auto-detect build` and `No Trash Catches` lines. If there are no matching entries, mention that in your report.
- To uninstall, close the game and remove `mods\FishingQteProbe.dll`. Optionally remove `mods\FishingQteProbe.ini` if present to clear the settings. Keep Canopy if other mods use it.

**Credits:** Zorkats — [Canopy](https://github.com/Zorkats/Canopy).

---

# 自动钓鱼 QTE（Fishing QTE Assist）

**主文件：** 1.2.1  
**分类：** Miscellaneous  
**标签：** Quality of Life

## 简介

自动完成钓鱼 QTE，可选自动收竿、自动续抛和不钓起垃圾。需要 Canopy。

## 正文

**照常抛竿，钓鱼 QTE 交给模组。** 也可自动收竿、钓获后续抛，并把垃圾挡在鱼获之外。第一竿由你手动抛出，鱼获和奖励仍由游戏正常结算。

**安装**
1. 退出游戏。先安装 [Canopy](https://github.com/Zorkats/Canopy/releases)，将它的 `dinput8.dll` 放在 `village.exe` 旁边。已安装 Canopy 可跳过这一步。
2. 将本模组的 ZIP 解压到游戏根目录。确认文件位于 `mods\FishingQteProbe.dll`，而不是游戏根目录或两层 `mods` 里。
3. 升级或回退时，退出游戏后覆盖同名 DLL，原有设置保留。
4. 启动游戏，进入 **选项 → Mod Settings → Fishing QTE Assist**。

**使用**
- 打开 **自动完成钓鱼 QTE**（英文界面为 **Auto Fishing QTE**）。此选项默认关闭。
- 想自动收竿，再打开 **咬钩时自动收竿（Auto Reel on Bite）**。这个开关独立设置，默认关闭。
- 想连续钓鱼，再打开 **钓获后自动续抛（Auto Recast）**（默认关闭）。保持游戏在前台，手动抛第一竿。连续 30 秒无咬钩时，模组会按原版流程收线，原地仍可钓鱼时再重抛。关闭续抛后不会再自动抛下一竿。
- **1.2.0 新增：** 打开 **不钓起垃圾（只钓鱼）（No Trash Catches）**（默认关闭），水草、树枝、空罐、塑料袋这类垃圾会从钓获抽取中剔除；普通鱼、白色稀有鱼和怪异鱼之间的相对概率保持原样。若某钓点在当前季节和时段只有垃圾，开启后那里可能钓不到东西。
- 想恢复手动操作，在同一处关闭相应开关即可，无需重启。

**兼容性和排错**
- Windows 实测构建为 **`0x6B11CD0B`**，已用 **Canopy 1.0.2** 实测。VillageQoL 不是必需项。
- 每个功能分别检查自己所需的游戏代码，而不是只认一个构建号。检查未通过的功能不会启用；尚未在其他游戏构建上验证。
- 设置中没有对应开关时，请附上游戏根目录 `Canopy.log` 最近一次启动里包含 `FishingQteProbe` 的行，特别是 `Auto-detect build` 和 `No Trash Catches` 两行；如果完全没有相关日志，也请说明。
- 卸载：退出游戏，删除 `mods\FishingQteProbe.dll`。如需清除设置，再删除 `mods\FishingQteProbe.ini`（若存在）。其他模组仍在使用时，请保留 Canopy。

**致谢：** Zorkats — [Canopy](https://github.com/Zorkats/Canopy)。
