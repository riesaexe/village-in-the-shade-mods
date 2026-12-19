# Standalone Quick Save (F5)

**Version:** 1.0.2

Press F5 to make a temporary save and return to the title screen. Requires Canopy, not VillageQoL.

**Press F5 when you have control, then confirm to save and return to the title screen.** Select **Quick Save** in the original save group's load menu to resume at your saved position. The temporary entry is removed after a successful load. It uses a separate slot and does not overwrite the regular rotating saves.

> **Important: Loading a quick save deletes the temporary entry. Resuming is not the same as saving again.** To keep your progress before quitting, **press F5 again, confirm, and wait for the title screen**, or **trigger a normal in-game save and wait for it to finish**. If you make another quick save, quit from the title screen without loading the new temporary entry.

## Installation and use
1. Close the game. Install [Canopy](https://github.com/Zorkats/Canopy/releases) first, with `dinput8.dll` next to `village.exe`.
2. Extract this ZIP to the game folder so the DLL is at `mods\StandaloneQuickSave.dll`. Do not use it alongside VillageQoL with Quick Save active; both modify the same save and load paths. If VillageQoL's Quick Save is active, move `VillageQoL.dll` out of `mods` before installing this mod.
3. Load a game and press F5 once you have control. Rebind the key or set a controller button under **Options → Mod Settings → Standalone Quick Save**.
4. Before uninstalling, resume any temporary save you want to keep and save normally in game. Close the game and remove `mods\StandaloneQuickSave.dll`.

## Compatibility and languages
- **Quarry / Mine restriction:** Quick saving is blocked inside the quarry/mine (dungeon) and displays *"Quick save is not available right now."* because the game's native load routine does not initialize dungeon terrain layers, which would cause a black screen on reload.
- Tested on Windows game build `0x6B11CD0B` with Canopy 1.0.2, on save groups 1 and 2. The third group has not been tested.
- The mod can recognize an otherwise identical tested executable with only a different PE timestamp or checksum. It does not automatically approve builds with changed game code. If it fails to load, include the `StandaloneQuickSave` startup entries from `Canopy.log`.
- Confirmation and refusal messages, the load entry, and binding settings follow the game language: English, Japanese, French, Spanish, Traditional Chinese, Korean, and Simplified Chinese. The mod name and diagnostic logs remain in English.

## Changelog
- **v1.0.2:** Rebuilt for Village in the Shade v1.33 (Build `0x6B11CD0B`).
- **v1.0.1:** Blocked quick saving while inside the quarry/mine to prevent black-screen loads.
- **v1.0.0:** Initial standalone release.

**Credits:** This standalone adaptation uses the MIT-licensed quick-save implementation from [VillageQoL](https://github.com/Zorkats/VillageQoL) and shared code from [Canopy](https://github.com/Zorkats/Canopy), by Zorkats.

---

# 独立快速存档 (F5)

**版本：** 1.0.2

按 F5 创建临时存档并返回标题。需要 Canopy，不需要 VillageQoL。

**在可自由行动时按 F5，确认后保存并返回标题。** 从原存档组的读取菜单选择「快速存档」，可回到保存时的位置和进度。这是一次性临时档，成功读取后会被清理。它使用独立槽位，不覆盖普通轮换存档。

> **重要：读取快速存档后，临时档会被删除。读回进度不等于再次保存。** 如果之后要退出游戏并保留当前进度，退出前请**再按一次 F5、确认并等游戏返回标题**，或**触发一次游戏自带的保存并等它完成**。直接退出会失去上一次普通存档之后、没有再次保存的进度；若用 F5 重新保存，回到标题后直接退出即可，不要再读这个新临时档。

## 安装与使用
1. 退出游戏。先安装 [Canopy](https://github.com/Zorkats/Canopy/releases)，把它的 `dinput8.dll` 放到 `village.exe` 旁边。
2. 把本 ZIP 解压到游戏根目录，确认 DLL 在 `mods\StandaloneQuickSave.dll`。不要和已启用快存的 VillageQoL 同时使用；两者会修改同一保存及读档流程。若要使用本模组而 VillageQoL 的快存能正常启用，请先暂移 `VillageQoL.dll`。
3. 进入存档并取得控制后按 F5。可在 **选项 → Mod Settings → Standalone Quick Save** 改绑快捷键或手柄按键。
4. 卸载前请先读回仍需使用的临时档，并用游戏正常方式保存。退出游戏后移除 `mods\StandaloneQuickSave.dll`。

## 兼容性与语言
- **采矿场限制：** 在采矿场（矿洞）内会禁用快捷存档并提示「目前无法快速存档。」，因为游戏原生读档流程不会加载矿洞地形层，直接读档会导致黑屏。
- 实测：Windows 游戏构建 `0x6B11CD0B`、Canopy 1.0.2，第一和第二存档组。第三组尚未实测。
- 构建时间戳或 PE 校验和变化时，可识别与实测版其余内容完全相同的游戏文件；不会自动放行游戏代码已变的新构建。如无法使用，请附上 `Canopy.log` 中的 `StandaloneQuickSave` 启动日志。
- 游戏内确认、拒绝提示、读档标签及键位设置跟随游戏语言：简中、繁中、英语、日语、法语、西班牙语、韩语。模组名称及诊断日志保持英文。

## 更新日志
- **v1.0.2：** 重新适配《Village in the Shade》v1.33（Build `0x6B11CD0B`）。
- **v1.0.1：** 修复在采矿场（矿洞）内快捷存档并重载导致黑屏的问题：现在矿洞内会拦截快捷存档。
- **v1.0.0：** 首个独立发布版本。

**致谢：** 本模组基于 Zorkats 的 [VillageQoL](https://github.com/Zorkats/VillageQoL) 快存实现及 [Canopy](https://github.com/Zorkats/Canopy) 共享代码独立适配，随包附 MIT 许可证。
