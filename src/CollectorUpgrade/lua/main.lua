local frame_counter = 0

local function activate_lv3()
  if not canopy.flags.get("CollectorLv3") then
    canopy.flags.set("CollectorLv3", true)
    canopy.log("已解锁畜产品回收机升级！交互可打开 30 格收纳箱界面，每日持续回收直至存满。")
  end
end

local function check_and_consume_upgrades()
  if canopy.items.count("CollectorUpgrade3") > 0 then
    activate_lv3()
    if GameSubInventoryItemByID then
      pcall(GameSubInventoryItemByID, canopy.items.id("CollectorUpgrade3"), 1)
    end
  end
end

canopy.on("control", function()
  check_and_consume_upgrades()
end)

canopy.on("frame", function()
  frame_counter = frame_counter + 1
  if frame_counter >= 30 then
    frame_counter = 0
    check_and_consume_upgrades()
  end
end)

canopy.items.on_use("CollectorUpgrade3", activate_lv3)
