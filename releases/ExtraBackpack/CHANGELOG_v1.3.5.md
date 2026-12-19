# ExtraBackpack v1.3.5 Changelog

Rebuilt for **Village in the Shade v1.33 (Build `0x6B11CD0B`)**. All gameplay behavior is unchanged; only the game hook addresses were updated for the 1.33 executable.

## Changed addresses
- SlotData constructor `0x7C6CE0 → 0x7C6930`
- HasChild / GetChild `0x7D0590 / 0x7D04C0 → 0x7D01E0 / 0x7D0110`
- CanCook / CanCraftTable `0x386720 / 0x38CB60 → 0x386360 / 0x38C7A0`
- RemoveInventoryItem `0x157360 → 0x156FA0`
- GetItemCountById / GetItemCountByTag `0x157B20 / 0x157C50 → 0x157760 / 0x157890`
- CanAddInventoryItem `0x158060 → 0x157CA0`
- FindItemByCategory / FindToolByType `0x157970 / 0x157F60 → 0x1575B0 / 0x157BA0`
- BundleUpdateSelectable `0x3583D0 → 0x358010`

Byte-pattern hooks were verified to still match the 1.33 executable unchanged.

---

# 更多背包 ExtraBackpack v1.3.5 更新说明

适配《Village in the Shade》**v1.33（Build `0x6B11CD0B`）** 重新编译。功能与行为不变，仅更新了游戏 Hook 地址；所有字节特征码 Hook 已确认在 1.33 中仍能唯一匹配。
