# 1.2.0

**Nexus file category:** Main Files

## File description

Adds an optional No Trash Catches toggle (off by default), and includes the 30-second no-bite retry for Auto Recast from 1.1.1-beta. Requires Canopy.

## Changelog

- **New: No Trash Catches** (off by default). When enabled, trash items (water weeds, twigs, empty cans, plastic bags) are removed from the catch roll. Regular fish, white rare fish, and cursed (ghost) fish keep their original relative odds.
- The filter is applied inside the game's own catch roll, so catches, rewards, and fishing records are still handled by the game.
- If a spot only offers trash at the current season and time, enabling this toggle may result in no catch there. Turn it off or fish elsewhere.
- Before enabling the filter, the mod checks the game's catch-roll code. If the check fails, the toggle does not appear and `Canopy.log` reports `No Trash Catches unavailable`.
- Includes the 1.1.1-beta change: with Auto Recast enabled, the mod withdraws the line after 30 seconds without a bite and recasts if the spot still allows fishing. This has been observed working in game.
- To install or upgrade, close the game, overwrite `mods\FishingQteProbe.dll` with the DLL from this ZIP, and relaunch. Existing settings are kept. No Canopy reinstall is needed.

---

# 1.2.0

**Nexus 文件分类：** Main Files（主文件）

## 文件简介

新增可选的「不钓起垃圾（只钓鱼）」开关（默认关闭），并收录 1.1.1-beta 中自动续抛的 30 秒无咬钩重试。需要 Canopy。

## 更新日志

- **新增：不钓起垃圾（只钓鱼）**，默认关闭。开启后，水草、树枝、空罐、塑料袋这类垃圾会从钓获抽取中剔除；普通鱼、白色稀有鱼和怪异鱼之间的相对概率保持原样。
- 过滤发生在游戏原生的钓获抽取里，鱼获、奖励和图鉴记录仍由游戏正常结算。
- 如果某个钓点在当前季节和时段只有垃圾可钓，开启后那里可能钓不到东西。关闭开关或换个钓点即可。
- 启用前模组会核对游戏钓获抽取代码；核对不通过时不显示该开关，`Canopy.log` 会记录 `No Trash Catches unavailable`。
- 收录 1.1.1-beta 改动：开启「钓获后自动续抛」后，连续 30 秒无咬钩会按原版流程收线，原地仍可钓鱼时再重新抛竿。游戏内已观察到该流程正常运行。
- 安装或升级：退出游戏，用本 ZIP 中的 DLL 覆盖 `mods\FishingQteProbe.dll`，再启动游戏。原有设置保留，不必重装 Canopy。
