# Early Quarry Shortcut（提前解锁庭院通往采石场捷径）

本模组通过 Canopy 的表补丁功能，将木助（树木建设）处的工程 **「开通庭院的小路」**（`CONSTRUCTION_ID_REMOVE_RUBBLE_BEHIND_RANCH`，`construction.dat` 第 `100` 行）的解锁前置条件从 **第 6 章结束** 提前到 **第 2 章扫墓剧情结束后**。

## 修改内容

- **原版解锁条件**：`16999`（`GAME_FLAG_STORY_06_END`，第 6 章结束）
- **修改后解锁条件**：`12017`（`GAME_FLAG_STORY_02_051_END`，第 2 章扫墓结束）
- 费用（`50000`）与工期（`3` 天）保持原版不变。

## 安装方法

1. 确保游戏根目录（`village.exe` 所在目录）已安装 [Canopy](https://github.com/Zorkats/Canopy/releases)（`dinput8.dll`）。
2. 将整个 `EarlyQuarryShortcut` 文件夹复制到游戏目录的 `mods\` 下，最终路径为：
   `<游戏目录>\mods\EarlyQuarryShortcut\canopy.ini`
3. 启动游戏即可生效（不修改游戏原文件，也不污染存档，移除模组后即恢复原版条件）。

## 验证是否生效

启动游戏到标题界面后，打开游戏根目录下的 `Canopy.log`，如果看到类似以下日志即表示补丁已成功加载：

```text
Patches: construction.dat gets 1 fields on 1 rows.
```

## 自定义调整

打开 [canopy.ini](canopy.ini) 可按需调整：
- 若想提前到其他剧情节点，可修改 `condOnFlag.0` 的 Flag ID。
- 若想顺便调整费用或施工天数，可取消 `price = 50000` 与 `days = 3` 前的分号 `;` 并修改数值。
