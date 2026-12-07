canopy.items.on_use("BagUpgrade4", function()
  canopy.flags.set("Row4Unlocked", true)
  canopy.toast("已解锁背包第4行！按 F8 切换背包页。")
end)

canopy.items.on_use("BagUpgrade5", function()
  canopy.flags.set("Row5Unlocked", true)
  canopy.toast("已解锁背包第5行！第二页背包已扩展至 20 格。")
end)

canopy.items.on_use("BagUpgrade6", function()
  canopy.flags.set("Row6Unlocked", true)
  canopy.toast("已解锁背包第6行！第二页背包已扩展至完整 30 格。")
end)
