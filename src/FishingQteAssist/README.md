# Fishing QTE Assist (FishingQteProbe.dll)

Canopy C++ mod for *Village in the Shade* (Build `0x6B11CD0B`).

## Build

Requires Visual Studio 2026 (x64 tools). Run `build.cmd`; it produces `FishingQteProbe.dll`.
Install it to `<game>\mods\FishingQteProbe.dll`.

`bite_wait_test.cpp` is a standalone test for the 30-second no-bite timer:
`cl /nologo /std:c++17 /EHsc bite_wait_test.cpp && bite_wait_test.exe`.

## Features (all off by default)

- Auto Fishing QTE — hooks `CTask_Menu_Fishing` update (RVA `0x3A8C10`).
- Auto Reel on Bite / Auto Recast — hooks `CState_Player_FishingRod` update (RVA `0x21CC00`) and input queries.
- No Trash Catches — patches the catch roll (RVA `0x21F300`, site `0x21F883`) so fish.dat kind 0 (trash) gets weight 0.

Each feature verifies the game bytes it depends on (`compat_reference.inc`, `cast_reference.inc`) before installing.

---

# 自动钓鱼 QTE（FishingQteProbe.dll）

适用于《Village in the Shade》（Build `0x6B11CD0B`）的 Canopy C++ 模组。

## 构建

需要 Visual Studio 2026（x64 工具链）。运行 `build.cmd` 生成 `FishingQteProbe.dll`，放到 `<游戏目录>\mods\FishingQteProbe.dll`。

`bite_wait_test.cpp` 是 30 秒无咬钩计时器的独立测试：
`cl /nologo /std:c++17 /EHsc bite_wait_test.cpp && bite_wait_test.exe`。

## 功能（全部默认关闭）

- 自动完成钓鱼 QTE：Hook `CTask_Menu_Fishing` 更新函数（RVA `0x3A8C10`）。
- 咬钩自动收竿 / 钓获后自动续抛：Hook `CState_Player_FishingRod` 更新函数（RVA `0x21CC00`）及输入查询。
- 不钓起垃圾：修补钓获抽取（RVA `0x21F300`，补丁点 `0x21F883`），使 fish.dat 中 kind 0（垃圾）的权重为 0。

每个功能安装前都会核对其依赖的游戏代码（`compat_reference.inc`、`cast_reference.inc`）。
