# Early Quarry Shortcut - 提前解锁庭院通往采石场捷径

Version / 版本：1.0.0

## Short description / 简介

Unlocks Kisuke's "Clear the Farm's Back Road" shortcut to the quarry after Chapter 2's grave-visiting event instead of after Chapter 6. Requires Canopy. / 将木助「开通庭院的小路」（庭院直达采石场捷径）的解锁时机从第 6 章结束提前到第 2 章扫墓剧情结束后。需要 Canopy。

## 中文

**将玩家庭院后方通往采石场的捷径工程提前到第 2 章扫墓剧情结束后解锁。**

原版游戏中，木助（树木建设）的 **「开通庭院的小路」** 工程需要主线推进至 **第 6 章结束** 才会开放。本模组通过 Canopy 的表补丁功能，仅将该工程的前置解锁标志位调整为 **第 2 章扫墓剧情结束**，费用（50,000）与工期（3 天）均保持原版不变。

**安装与使用**
1. 退出游戏。先安装 [Canopy](https://github.com/Zorkats/Canopy/releases)，将 `dinput8.dll` 放到 `village.exe` 旁边。
2. 将本 ZIP 解压到游戏根目录，确认文件路径为 `mods\EarlyQuarryShortcut\canopy.ini`。
3. 启动游戏即可生效。完成第 2 章扫墓剧情后，前往树木建设找木助即可看到并订购「开通庭院的小路」。
4. 卸载时直接删除 `mods\EarlyQuarryShortcut` 文件夹即可；本模组不修改游戏原文件，也不会对存档产生额外副作用。

**验证与自定义**
- 启动游戏到标题界面后，查看游戏根目录下的 `Canopy.log`，出现 `Patches: construction.dat gets 1 fields on 1 rows.` 即表示补丁已生效。
- 如需顺便修改工程费用或施工天数，可打开 `mods\EarlyQuarryShortcut\canopy.ini`，取消 `price = 50000` 和 `days = 3` 前的 `;` 注释并自行调整。

**兼容性**
- 仅修改 `construction.dat` 第 `100` 行（`CONSTRUCTION_ID_REMOVE_RUBBLE_BEHIND_RANCH`）的 `condOnFlag.0` 字段（从 `16999` 改为 `12017`）。
- 与其他不修改同一行 `condOnFlag.0` 的模组完全兼容。
- 工程名称与说明继续使用游戏内置的多语言文本。

## English

**Unlocks the shortcut behind your farm to the quarry after Chapter 2's grave-visiting event instead of waiting until the end of Chapter 6.**

In the vanilla game, Kisuke's **"Clear the Farm's Back Road"** construction at Kiki Construction only unlocks after **Chapter 6 ends**. This mod uses Canopy's table patch system to change only its unlock flag requirement to **the end of Chapter 2's grave-visiting event**, keeping the vanilla cost (50,000) and build time (3 days) unchanged.

**Installation and use**
1. Close the game. Install [Canopy](https://github.com/Zorkats/Canopy/releases) first, with `dinput8.dll` next to `village.exe`.
2. Extract this ZIP to the game folder so the config sits at `mods\EarlyQuarryShortcut\canopy.ini`.
3. Start the game. Once Chapter 2's grave-visiting event is completed, visit Kisuke at Kiki Construction to order **Clear the Farm's Back Road**.
4. To uninstall, delete the `mods\EarlyQuarryShortcut` folder. Game files are never modified and no custom data is written to your save.

**Verification and customization**
- After reaching the title screen, check `Canopy.log` in the game folder for `Patches: construction.dat gets 1 fields on 1 rows.`.
- To also adjust the cost or build duration, open `mods\EarlyQuarryShortcut\canopy.ini` and uncomment `price = 50000` / `days = 3`.

**Compatibility**
- Patches only `condOnFlag.0` on row `100` (`CONSTRUCTION_ID_REMOVE_RUBBLE_BEHIND_RANCH`) of `construction.dat` (from `16999` to `12017`).
- Compatible with all mods that do not patch the same field on the same row.
- Uses the game's built-in localized names and descriptions in all supported languages.
