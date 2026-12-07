# ExtraBackpack（5行分页背包 Mod）

适用于 *Village in the Shade*（Canopy API v4）的背包扩容 Mod，采用 **保留原版 1→3 行商店升级 + 新增第 4、5 行商店扩容 + 分页切换** 方案：

- **第 1 页**：原版 1~3 行（10 / 20 / 30 格），完全保留原版商店升级逻辑。
- **第 2 页**：通过商店购买「背包扩容卷（第4行）」和「背包扩容卷（第5行）」解锁，分别扩展 10 格（共 4 行）和 20 格（共 5 行）。
- **翻页操作**：在野外可自由移动时按 `F8`（可在游戏内 `Options -> Mod Settings -> 额外背包 (ExtraBackpack)` 中修改按键或开启“免费解锁模式”）在两页之间切换。
- **存档安全**：保存游戏时自动切回第 1 页并将第 2 页物品安全写入 Canopy 独立存档 `mods\CanopyData\slot<N>.ini`，不污染原版存档格式。

## 安装方法

1. 将编译好的 `ExtraBackpack.dll` 复制到游戏目录的 `mods\` 下。
2. 将 `ExtraBackpackShop\` 整个文件夹复制到游戏目录的 `mods\` 下。
3. 启动游戏，在 `Options -> Mod Settings` 中确认出现 **额外背包 (ExtraBackpack)** 即可。
