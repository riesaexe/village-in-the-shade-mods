# ExtraBackpack v1.3.4 Changelog

- **Unified Cross-Page Core Inventory Support**: Hooked the game's core `CSaveData` inventory APIs (`GetItemCountById`, `GetItemCountByTag`, `CanAddInventoryItem`, `RemoveInventoryItem`, `FindItemByCategory`, `FindToolByType`) along with cooking/crafting checks (`CanCook`, `CanCraftTable`) so all devices and menus see both backpack pages automatically.
- **Full-Bag False Positive Fixed**: Taking items from the animal barn hay dispenser and other containers no longer reports "inventory full" when Page 1 is full but Page 2 has available space.
- **Furnace, Multi-Craft Cooking & Construction**: Furnace fuel (charcoal), multi-quantity cooking, carpentry/construction, workbench, and other crafting/device UIs now detect and consume materials across both pages without switching pages first.
- **Mayor's Room / Delivery Bundle UI Page-Flip Fix**: Hooked `CTask_Menu_Bundle::UpdateSelectableSlots` so flipping backpack pages inside the delivery/bundle submission UI immediately recalculates each slot's selectable state (`entry + 0x08`) and allows direct submission.
- **Single-Panel Inventory Focus**: Single-panel `GenericInvInit` UIs now default focus to the player inventory so mouse-wheel and edge page switching work immediately.

---

# 更多背包 ExtraBackpack v1.3.4 更新说明

- **底层背包核心接口统一跨页支持**：Hook 游戏 `CSaveData` 底层背包读写、计数、空位检测与扣除接口（`GetItemCountById`、`GetItemCountByTag`、`CanAddInventoryItem`、`RemoveInventoryItem`、`FindItemByCategory`、`FindToolByType`）及烹饪/工作台检查，让所有设备与界面自动识别双页背包。
- **修复容器取出误报“背包已满”**：第一页已满但第二页仍有空位/可堆叠格时，从动物小屋牧草箱及其他容器取出物品不再提示“无法持有更多了……”。
- **修复熔炉、复数烹饪与树木建设跨页识别**：熔炉燃料（如木炭）、烹饪复数制作、树木建设、工作台等制作/加工设备现在可以直接跨页识别并消耗材料，无需提前切页。
- **修复村长房间 / 交付委托目录翻页后物品灰显无法提交**：Hook `CTask_Menu_Bundle::UpdateSelectableSlots`，在交付界面内翻页时同步重算每个槽位的可提交状态，翻页后可直接提交。
- **优化单面板背包默认焦点**：打开单面板通用背包界面时默认将焦点置于玩家背包，支持直接滚轮或边缘翻页。
