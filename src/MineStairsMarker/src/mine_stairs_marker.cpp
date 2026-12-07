#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <random>
#include <vector>

#include "canopy_api.h"

namespace {

// Verified RVAs for Village in the Shade v1.32 (Build 0x6AFE5774)
constexpr uintptr_t RVA_G_GAME_MANAGER      = 0x11210A0;
constexpr uintptr_t RVA_FN_ROCK_BREAK_A     = 0x01AD1F0;
constexpr uintptr_t RVA_FN_ROCK_BREAK_B     = 0x01AE2E0;
constexpr uintptr_t RVA_MAPDRAW_VT_ACTIVATE = 0xE510D8 + 13 * 8; // CCom_MapDrawResource::OnActivate
constexpr uintptr_t RVA_RENDER_VT_ACTIVATE  = 0xE9AEF8 + 13 * 8; // Ngf::CCom_Render::OnActivate
constexpr uintptr_t RVA_FN_SET_COLOR_DIRTY  = 0x761730;          // void(__fastcall*)(void* obj)

constexpr float TILE_SIZE = 45.0f;

const CanopyApi* g_api = nullptr;
CanopyMod g_mod = CANOPY_NO_MOD;
CanopySetting g_setting_enabled = CANOPY_NO_SETTING;
uintptr_t g_base = 0;

// State protected by g_state_mutex
std::mutex g_state_mutex;
int32_t g_tracked_floor = -1;
uint64_t g_target_grid_id = 0;
float g_target_world_x = 0.0f;
float g_target_world_y = 0.0f;
int32_t g_logged_dungeon_floor = -999;

// Component capture & tinting state
constexpr size_t MAX_RECENT_COMPS = 512;
void* g_recent_comps[MAX_RECENT_COMPS] = {};
size_t g_comp_write_idx = 0;
size_t g_comp_total_count = 0;
uint64_t g_tinted_target_id = 0;
bool g_logged_tint_miss = false;

std::mt19937_64 g_rng{ std::random_device{}() };

// Rock-break hooks (preserve all 4 register args & return value)
using RockBreakFn = uintptr_t(__fastcall*)(uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4);
RockBreakFn g_orig_rock_break_a = nullptr;
RockBreakFn g_orig_rock_break_b = nullptr;

// Component OnActivate hooks
using CompActivateFn = void(__fastcall*)(void* comp);
CompActivateFn g_orig_mapdraw_activate = nullptr;
CompActivateFn g_orig_render_activate = nullptr;

bool IsEnabled() {
    if (!g_api || g_setting_enabled == CANOPY_NO_SETTING) return true;
    return g_api->GetSetting(g_setting_enabled, 1) != 0;
}

template <typename T>
bool SafeRead(uintptr_t addr, T& out) {
    if (!addr || addr < 0x10000) return false;
    __try {
        out = *reinterpret_cast<const T*>(addr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template <typename T>
bool SafeWrite(uintptr_t addr, T val) {
    if (!addr || addr < 0x10000) return false;
    __try {
        *reinterpret_cast<T*>(addr) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeCallSetColorDirty(uintptr_t fn_addr, void* obj) {
    if (!fn_addr || !obj) return false;
    __try {
        reinterpret_cast<void(__fastcall*)(void*)>(fn_addr)(obj);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

uintptr_t GetDungeonStatus() {
    uintptr_t gm_ptr = 0;
    if (!SafeRead(g_base + RVA_G_GAME_MANAGER, gm_ptr) || !gm_ptr) return 0;
    uintptr_t game_data = 0;
    if (!SafeRead(gm_ptr + 0x208, game_data) || !game_data) return 0;
    uintptr_t dungeon_status = 0;
    if (!SafeRead(game_data + 0x34E8, dungeon_status) || !dungeon_status) return 0;
    return dungeon_status;
}

void GridIdToWorld(uint64_t grid_id, float& out_x, float& out_y) {
    uint64_t tile_y = grid_id / 1000000ULL;
    uint64_t rem = grid_id % 1000000ULL;
    uint64_t tile_x = (rem > 0) ? (rem - 1) : 0;
    out_x = static_cast<float>(tile_x) * TILE_SIZE;
    out_y = static_cast<float>(tile_y) * TILE_SIZE;
}

void UpdateTargetRock(uintptr_t ds) {
    uint8_t is_in_dungeon = 0;
    int32_t floor = -1;
    uint8_t pop_flag = 0;
    if (!SafeRead(ds + 0x30, is_in_dungeon) ||
        !SafeRead(ds + 0x34, floor) ||
        !SafeRead(ds + 0x38, pop_flag)) {
        return;
    }

    std::lock_guard<std::mutex> lock(g_state_mutex);

    if (is_in_dungeon != 1 || pop_flag != 0) {
        g_tracked_floor = -1;
        g_target_grid_id = 0;
        g_tinted_target_id = 0;
        g_logged_tint_miss = false;
        if (is_in_dungeon != 1) g_logged_dungeon_floor = -999;
        return;
    }

    if (g_logged_dungeon_floor != floor) {
        g_logged_dungeon_floor = floor;
        int32_t rem_rocks = 0;
        SafeRead(ds + 0x3C, rem_rocks);
        uintptr_t b40 = 0, e40 = 0, b58 = 0, e58 = 0, b70 = 0, e70 = 0, b88 = 0, e88 = 0;
        SafeRead(ds + 0x40, b40); SafeRead(ds + 0x48, e40);
        SafeRead(ds + 0x58, b58); SafeRead(ds + 0x60, e58);
        SafeRead(ds + 0x70, b70); SafeRead(ds + 0x78, e70);
        SafeRead(ds + 0x88, b88); SafeRead(ds + 0x90, e88);
        auto vec_count = [](uintptr_t b, uintptr_t e) -> size_t {
            return (b && e > b && (e - b) < 0x10000) ? ((e - b) / 8) : 0;
        };
        uint64_t v58_0 = 0, v58_1 = 0;
        if (vec_count(b58, e58) >= 1) SafeRead(b58, v58_0);
        if (vec_count(b58, e58) >= 2) SafeRead(b58 + 8, v58_1);
        if (g_api && g_api->Log) {
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                          "[MineStairsMarker] Dungeon floor=%d pop=%u rem=%d vecs=(%zu,%zu,%zu,%zu) v58=[%llu,%llu]",
                          floor, pop_flag, rem_rocks,
                          vec_count(b40, e40), vec_count(b58, e58), vec_count(b70, e70), vec_count(b88, e88),
                          static_cast<unsigned long long>(v58_0), static_cast<unsigned long long>(v58_1));
            g_api->Log(g_mod, buf);
        }
    }

    if (g_tracked_floor == floor && g_target_grid_id != 0) {
        return;
    }

    uintptr_t vec_begin = 0;
    uintptr_t vec_end = 0;
    if (!SafeRead(ds + 0x58, vec_begin) || !SafeRead(ds + 0x60, vec_end) ||
        !vec_begin || vec_end <= vec_begin) {
        return;
    }

    size_t count = static_cast<size_t>((vec_end - vec_begin) / sizeof(uint64_t));
    if (count == 0 || count > 4096) return;

    int32_t rem_rocks = 0;
    SafeRead(ds + 0x3C, rem_rocks);
    size_t normal_count = (rem_rocks > 0 && static_cast<size_t>(rem_rocks) <= count)
                              ? static_cast<size_t>(rem_rocks)
                              : count;

    std::vector<uint64_t> candidates;
    candidates.reserve(normal_count);
    for (size_t i = 0; i < normal_count; ++i) {
        uint64_t gid = 0;
        if (SafeRead(vec_begin + i * sizeof(uint64_t), gid) && gid != 0) {
            candidates.push_back(gid);
        }
    }
    if (candidates.empty()) return;

    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
    g_target_grid_id = candidates[dist(g_rng)];
    g_tracked_floor = floor;
    g_tinted_target_id = 0;
    g_logged_tint_miss = false;
    GridIdToWorld(g_target_grid_id, g_target_world_x, g_target_world_y);

    if (g_api && g_api->Log) {
        char buf[192];
        std::snprintf(buf, sizeof(buf),
                      "[MineStairsMarker] Floor %d: locked target gridId=%llu (world %.1f, %.1f) from %zu normal rocks (total %zu)",
                      floor, static_cast<unsigned long long>(g_target_grid_id),
                      g_target_world_x, g_target_world_y, candidates.size(), count);
        g_api->Log(g_mod, buf);
    }
}

uint64_t GetBrokenRockGridId(void* rock_task) {
    if (!rock_task) return 0;
    uintptr_t entity = 0;
    if (!SafeRead(reinterpret_cast<uintptr_t>(rock_task) + 0x250, entity) || !entity) return 0;
    uint64_t grid_id = 0;
    if (!SafeRead(entity + 0x18, grid_id)) return 0;
    return grid_id;
}

uintptr_t HandleRockBreak(uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4, RockBreakFn orig) {
    if (!orig) return 0;
    if (!IsEnabled()) {
        return orig(a1, a2, a3, a4);
    }

    uintptr_t ds = GetDungeonStatus();
    if (!ds) {
        return orig(a1, a2, a3, a4);
    }

    uint8_t is_in_dungeon = 0;
    uint8_t pop_flag = 0;
    if (!SafeRead(ds + 0x30, is_in_dungeon) || is_in_dungeon != 1 ||
        !SafeRead(ds + 0x38, pop_flag) || pop_flag != 0) {
        return orig(a1, a2, a3, a4);
    }

    UpdateTargetRock(ds);

    uint64_t target_id = 0;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        target_id = g_target_grid_id;
    }
    if (target_id == 0) {
        return orig(a1, a2, a3, a4);
    }

    uint64_t broken_id = GetBrokenRockGridId(reinterpret_cast<void*>(a1));
    if (g_api && g_api->Log) {
        char buf[160];
        std::snprintf(buf, sizeof(buf),
                      "[MineStairsMarker] RockBreak: broken_id=%llu target_id=%llu",
                      static_cast<unsigned long long>(broken_id),
                      static_cast<unsigned long long>(target_id));
        g_api->Log(g_mod, buf);
    }
    if (broken_id == 0) {
        return orig(a1, a2, a3, a4);
    }

    if (broken_id != target_id) {
        int32_t rem = 0;
        SafeRead(ds + 0x3C, rem);
        if (rem <= 1) {
            return orig(a1, a2, a3, a4);
        }
        SafeWrite<uint8_t>(ds + 0x38, 1);
        uintptr_t ret = orig(a1, a2, a3, a4);
        SafeWrite<uint8_t>(ds + 0x38, 0);
        return ret;
    } else {
        int32_t saved_remaining = 0;
        SafeRead(ds + 0x3C, saved_remaining);
        SafeWrite<int32_t>(ds + 0x3C, 1);
        uintptr_t ret = orig(a1, a2, a3, a4);

        uint8_t pop_after = 0;
        SafeRead(ds + 0x38, pop_after);
        if (pop_after != 0) {
            int32_t restored = (saved_remaining > 1) ? (saved_remaining - 1) : 0;
            SafeWrite<int32_t>(ds + 0x3C, restored);
            std::lock_guard<std::mutex> lock(g_state_mutex);
            g_target_grid_id = 0;
            g_tinted_target_id = 0;
        } else {
            SafeWrite<int32_t>(ds + 0x3C, saved_remaining);
        }
        return ret;
    }
}

uintptr_t __fastcall HookRockBreakA(uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4) {
    return HandleRockBreak(a1, a2, a3, a4, g_orig_rock_break_a);
}

uintptr_t __fastcall HookRockBreakB(uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4) {
    return HandleRockBreak(a1, a2, a3, a4, g_orig_rock_break_b);
}

bool TryTintObjectCandidate(void* comp, uintptr_t comp_off, uintptr_t obj, uint64_t tid, float tx, float ty) {
    if (obj <= 0x10000000ULL || obj >= 0x00007FFFFFFFFFFFULL || (obj & 7ULL) != 0) {
        return false;
    }

    uint32_t orig_color = 0;
    uint8_t dirty = 0;
    if (!SafeRead(obj + 0x200, orig_color) || !SafeRead(obj + 0x300, dirty)) {
        return false;
    }

    float ox = 0.0f, oy = 0.0f;
    if (!SafeRead(obj + 0x1D0, ox) || !SafeRead(obj + 0x1D4, oy)) {
        return false;
    }
    if (std::isfinite(ox) && std::isfinite(oy) &&
        std::fabs(ox - tx) <= 1.0f && std::fabs(oy - ty) <= 1.0f) {
        SafeWrite<uint32_t>(obj + 0x200, 0xFF3030FFu);
        SafeCallSetColorDirty(g_base + RVA_FN_SET_COLOR_DIRTY, reinterpret_cast<void*>(obj));

        {
            std::lock_guard<std::mutex> lock(g_state_mutex);
            g_tinted_target_id = tid;
        }

        if (g_api && g_api->Log) {
            char buf[256];
            std::snprintf(buf, sizeof(buf),
                          "[MineStairsMarker] Tinted target rock! gridId=%llu comp=%p obj=%p (comp_off=0x%X pos_off=0x1D0 pos=%.1f,%.1f) origColor=0x%08X",
                          static_cast<unsigned long long>(tid), comp, reinterpret_cast<void*>(obj),
                          static_cast<unsigned int>(comp_off),
                          ox, oy, orig_color);
            g_api->Log(g_mod, buf);
        }
        return true;
    }
    return false;
}

bool TryTintComponent(void* comp, uint64_t tid, float tx, float ty) {
    if (!comp) return false;
    uintptr_t comp_addr = reinterpret_cast<uintptr_t>(comp);
    uintptr_t obj = 0;
    if (SafeRead(comp_addr + 0x08, obj)) {
        if (TryTintObjectCandidate(comp, 0x08, obj, tid, tx, ty)) {
            return true;
        }
    }
    return false;
}

void OnRenderComponentActivated(void* comp) {
    if (!comp) return;

    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        bool dup = false;
        size_t check_count = (g_comp_total_count < 64) ? g_comp_total_count : 64;
        for (size_t i = 0; i < check_count; ++i) {
            size_t idx = (g_comp_write_idx + MAX_RECENT_COMPS - 1 - i) % MAX_RECENT_COMPS;
            if (g_recent_comps[idx] == comp) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            g_recent_comps[g_comp_write_idx] = comp;
            g_comp_write_idx = (g_comp_write_idx + 1) % MAX_RECENT_COMPS;
            ++g_comp_total_count;
        }
    }

    uintptr_t ds = GetDungeonStatus();
    if (ds) {
        UpdateTargetRock(ds);
    }

    uint64_t tid = 0;
    uint64_t tinted = 0;
    float tx = 0.0f, ty = 0.0f;
    size_t total_seen = 0;
    bool should_log_miss = false;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        tid = g_target_grid_id;
        tinted = g_tinted_target_id;
        tx = g_target_world_x;
        ty = g_target_world_y;
        total_seen = g_comp_total_count;
    }

    if (tid == 0 || tinted == tid) return;

    if (TryTintComponent(comp, tid, tx, ty)) return;

    void* snapshot[MAX_RECENT_COMPS] = {};
    size_t snap_count = 0;
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        snap_count = (g_comp_total_count < MAX_RECENT_COMPS) ? g_comp_total_count : MAX_RECENT_COMPS;
        for (size_t i = 0; i < snap_count; ++i) {
            size_t idx = (g_comp_write_idx + MAX_RECENT_COMPS - 1 - i) % MAX_RECENT_COMPS;
            snapshot[i] = g_recent_comps[idx];
        }
    }

    for (size_t i = 0; i < snap_count; ++i) {
        if (snapshot[i] && snapshot[i] != comp) {
            if (TryTintComponent(snapshot[i], tid, tx, ty)) return;
        }
    }

    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        if (g_target_grid_id == tid && g_tinted_target_id != tid &&
            g_comp_total_count >= 30 && !g_logged_tint_miss) {
            g_logged_tint_miss = true;
            should_log_miss = true;
            total_seen = g_comp_total_count;
        }
    }

    if (should_log_miss && g_api && g_api->Log) {
        char buf[192];
        std::snprintf(buf, sizeof(buf),
                      "[MineStairsMarker] Tint pending: target=(%.1f,%.1f) comps_seen=%zu",
                      tx, ty, total_seen);
        g_api->Log(g_mod, buf);
    }
}

void __fastcall HookMapDrawActivate(void* comp) {
    if (g_orig_mapdraw_activate) {
        g_orig_mapdraw_activate(comp);
    }
    if (IsEnabled()) {
        OnRenderComponentActivated(comp);
    }
}

void __fastcall HookRenderActivate(void* comp) {
    if (g_orig_render_activate) {
        g_orig_render_activate(comp);
    }
    if (IsEnabled()) {
        OnRenderComponentActivated(comp);
    }
}

void OnFrameCallback(void*) {
    if (!IsEnabled()) return;
    uintptr_t ds = GetDungeonStatus();
    if (ds) {
        UpdateTargetRock(ds);
    }
}

bool InstallDetour(uintptr_t target, void* detour, void** orig_out, size_t stolen_bytes) {
    if (!target || !detour || !orig_out || stolen_bytes < 14) return false;

    uint8_t* tramp = static_cast<uint8_t*>(
        VirtualAlloc(nullptr, stolen_bytes + 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!tramp) return false;

    std::memcpy(tramp, reinterpret_cast<const void*>(target), stolen_bytes);
    tramp[stolen_bytes] = 0xFF;
    tramp[stolen_bytes + 1] = 0x25;
    *reinterpret_cast<uint32_t*>(tramp + stolen_bytes + 2) = 0;
    *reinterpret_cast<uintptr_t*>(tramp + stolen_bytes + 6) = target + stolen_bytes;

    DWORD old_prot = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(target), stolen_bytes, PAGE_EXECUTE_READWRITE, &old_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }

    uint8_t* dst = reinterpret_cast<uint8_t*>(target);
    dst[0] = 0xFF;
    dst[1] = 0x25;
    *reinterpret_cast<uint32_t*>(dst + 2) = 0;
    *reinterpret_cast<uintptr_t*>(dst + 6) = reinterpret_cast<uintptr_t>(detour);
    for (size_t i = 14; i < stolen_bytes; ++i) dst[i] = 0x90;

    VirtualProtect(reinterpret_cast<void*>(target), stolen_bytes, old_prot, &old_prot);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(target), stolen_bytes);
    *orig_out = tramp;
    return true;
}

bool PatchVtableSlot(uintptr_t slot_addr, void* hook_fn, CompActivateFn* orig_out) {
    if (!slot_addr || !hook_fn || !orig_out) return false;
    DWORD old_prot = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(slot_addr), sizeof(void*), PAGE_READWRITE, &old_prot)) {
        return false;
    }
    *orig_out = *reinterpret_cast<CompActivateFn*>(slot_addr);
    *reinterpret_cast<void**>(slot_addr) = hook_fn;
    VirtualProtect(reinterpret_cast<void*>(slot_addr), sizeof(void*), old_prot, &old_prot);
    return true;
}

} // namespace

extern "C" __declspec(dllexport) bool CanopyModInit(const CanopyApi* api) {
    g_api = api;
    g_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));

    CanopyText mod_name{};
    mod_name.english = "Mine Stairs Marker";
    mod_name.chinese_simplified = "矿洞入口标记";
    mod_name.chinese_traditional = "礦洞入口標記";

    g_mod = api->RegisterMod("mine_stairs_marker", &mod_name);
    if (g_mod == CANOPY_NO_MOD) return false;

    CanopyText toggle_label{};
    toggle_label.english = "Highlight Next-Floor Rock";
    toggle_label.chinese_simplified = "高亮下一层入口石头";
    toggle_label.chinese_traditional = "高亮下一層入口石頭";

    CanopyText toggle_desc{};
    toggle_desc.english = "Tint the rock hiding the next-floor stairs bright red.";
    toggle_desc.chinese_simplified = "将隐藏下一层入口的石头直接染成醒目的红色。";
    toggle_desc.chinese_traditional = "將隱藏下一層入口的石頭直接染成醒目的紅色。";

    g_setting_enabled = api->AddToggle(g_mod, "enabled", &toggle_label, &toggle_desc, true);

    bool ok_a = InstallDetour(g_base + RVA_FN_ROCK_BREAK_A,
                              reinterpret_cast<void*>(&HookRockBreakA),
                              reinterpret_cast<void**>(&g_orig_rock_break_a), 15);
    bool ok_b = InstallDetour(g_base + RVA_FN_ROCK_BREAK_B,
                              reinterpret_cast<void*>(&HookRockBreakB),
                              reinterpret_cast<void**>(&g_orig_rock_break_b), 15);
    bool ok_md = PatchVtableSlot(g_base + RVA_MAPDRAW_VT_ACTIVATE,
                                 reinterpret_cast<void*>(&HookMapDrawActivate),
                                 &g_orig_mapdraw_activate);
    bool ok_rd = PatchVtableSlot(g_base + RVA_RENDER_VT_ACTIVATE,
                                 reinterpret_cast<void*>(&HookRenderActivate),
                                 &g_orig_render_activate);

    if (api->OnFrame) {
        api->OnFrame(g_mod, OnFrameCallback, nullptr);
    }

    if (api->Log) {
        char buf[160];
        std::snprintf(buf, sizeof(buf),
                      "[MineStairsMarker] Init: hookA=%d hookB=%d hookMapDraw=%d hookRender=%d",
                      ok_a ? 1 : 0, ok_b ? 1 : 0, ok_md ? 1 : 0, ok_rd ? 1 : 0);
        api->Log(g_mod, buf);
    }

    return ok_a && ok_b && (ok_md || ok_rd);
}
