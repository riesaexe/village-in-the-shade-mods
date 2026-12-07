# ExtraBackpack v1.3.3 Changelog

- **Upper/Lower Pane Focus Decoupling**: In container/chest UIs, `ExtraBackpack` now records the exact 30 lower-pane player inventory `slotData` pointers via `SlotDataCtor`. Moving or flipping pages in the upper container pane no longer triggers lower-pane backpack page switching.
- **DXGI `Present1` Support**: Added `IDXGISwapChain1::Present1` (`vtable[22]`) hook alongside `Present` for better overlay compatibility.
- **Multi-Mod Hook Bridge (`ExtraBackpack_RegisterBridge`)**: Exported a C ABI hook bridge so companion mods (such as `UnifiedSharedChest`) can share `Present`, `SlotDataCtor`, `GenericInvInit`, `GenericInvSlotFocus`, `PrepareForSave`, `SerializeSave`, and `OnFrame` without MinHook collisions.

---

# 更多背包 ExtraBackpack v1.3.3 更新说明

- **容器界面上下栏焦点解耦**：在打开箱子/容器界面时，通过 `SlotDataCtor` 精确记录下栏玩家背包的 30 个槽位指针；光标在上栏箱子内翻页或滚动滚轮时，不再误触发下栏背包切页。
- **新增 `IDXGISwapChain1::Present1` 兼容**：补充 Hook `Present1`（`vtable[22]`），提升覆盖层绘制兼容性。
- **导出多模组 Hook 桥接接口（`ExtraBackpack_RegisterBridge`）**：支持与《全场景共享箱互通（UnifiedSharedChest）》等模组共享底层 Hook 与帧回调，彻底消除多模组同地址 Hook 冲突。
