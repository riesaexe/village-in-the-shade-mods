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

## v1.33 data verification

The two data files this mod patches were compared byte-for-byte between v1.32
(`Build 0x6AFE5774`) and v1.33 (`Build 0x6B11CD0B`):

- `data/database/construction.dat` — **identical** (50,324 bytes, same SHA-256).
  Row `100` (`CONSTRUCTION_ID_REMOVE_RUBBLE_BEHIND_RANCH`) is at the same offset,
  and vanilla prerequisite flag `16999` is present in both builds.
- `data/script/gimmick_collection_machine.lub` — **identical** (2,335 bytes).
- All 939 scripts under `data/script/` are unchanged in v1.33.
- `data/database/gameflag.dat` — **identical**; flags `16999` and `12017` exist in both.

`canopy validate --game <v1.33 folder> --mods <mod folder>` reports
`0 errors, 0 warnings` against the v1.33 tables. (The checker was confirmed to be
active by feeding it a non-existent row and a non-existent field, both of which
were rejected.)

No code or address changes were needed for this mod.

---

## 1.33 数据校验

本模组仅修改游戏数据表，不含任何硬编码地址。已对 v1.32（`Build 0x6AFE5774`）
与 v1.33（`Build 0x6B11CD0B`）逐字节对比相关文件：

- `data/database/construction.dat` — **完全一致**（50,324 字节，SHA-256 相同）。
  第 `100` 行（`CONSTRUCTION_ID_REMOVE_RUBBLE_BEHIND_RANCH`）位置不变，
  原版前置 Flag `16999` 两个版本都存在。
- `data/script/gimmick_collection_machine.lub` — **完全一致**（2,335 字节）。
- `data/script/` 下全部 939 个脚本在 1.33 中均未改动。
- `data/database/gameflag.dat` — **完全一致**；Flag `16999` 与 `12017` 均存在。

使用 `canopy validate --game <1.33 目录> --mods <模组目录>` 校验结果为
`0 errors, 0 warnings`；该校验器已通过"不存在的行/字段会被报错"的对照实验确认有效。

本模组无需任何代码或地址改动。
