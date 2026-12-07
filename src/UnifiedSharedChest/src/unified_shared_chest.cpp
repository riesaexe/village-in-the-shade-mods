#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <d3d11_1.h>
#include <dxgi.h>
#include <windows.h>
#include <xinput.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "canopy_api.h"

namespace {

// Verified RVAs for Village in the Shade v1.32 (Build 0x6AFE5774)
constexpr uintptr_t RVA_G_GAME_MANAGER       = 0x11210A0;
constexpr uintptr_t RVA_FN_GIMMICK_GET_DATA_ID = 0x108190;
constexpr uintptr_t RVA_FN_POP_GIMMICK       = 0x0348590;
constexpr uintptr_t RVA_FN_CHEST_SET_GIMMICK = 0x036D270;

constexpr uint64_t GIMMICK_ID_SHARED_BOX     = 0x1D3AC1F0ULL; // 490390000
constexpr size_t   MAX_GIMMICK_LIST_NODES    = 100000;

constexpr int32_t kChestSlots                = 30;
constexpr int32_t kInventorySlots            = 30;
constexpr size_t  kSaveDataInventory         = 12992;
constexpr size_t  kGimmickItemListOffset     = 0x2B8;

constexpr size_t  kItemStatusSize            = 704;
constexpr size_t  kItemStatusData            = 576;
constexpr size_t  kItemStatusCount           = 608;
constexpr size_t  kItemStatusRank            = 640;
constexpr size_t  kItemStatusState           = 660;
constexpr size_t  kItemRecordId              = 0;

constexpr size_t  kSlotEntrySize             = 0x18;
constexpr size_t  kSlotEntryDirtyOffset      = 0x14;

// Patterns from ExtraBackpack / Canopy
constexpr const char* kPatPrepareForSaveCode =
    "40 53 41 56 48 83 EC 28 C7 41 10 83 00 00 00 48 8D 15 ?? ?? ?? ?? 48 8B 41 58";
constexpr const char* kPatPrepareForSaveRef =
    "E8 ?? ?? ?? ?? BA 20 00 00 00 41 B8 D8 02 00 00 48 8B 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D8 80 3D ?? ?? ?? ?? 00";
constexpr const char* kPatSerializeSave =
    "40 53 48 81 EC 80 01 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 84 24 70 01 00 00 48 8B D9 48 8B 41 08";
constexpr const char* kPatItemStatusCtorCode =
    "48 89 5C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 8B EC 48 83 EC 50 4D 8B E0";
constexpr const char* kPatItemStatusCtorRef =
    "E8 ?? ?? ?? ?? 48 8B F8 48 89 7C 24 20 48 85 FF 74 04 F0 FF 47 08 48 8B 13";
constexpr const char* kPatGenericInvInitRef =
    "4C 8D 87 30 02 00 00 48 8D 97 A8 01 00 00 4C 8D 4C 24 50 48 8B C8 E8 ?? ?? ?? ??";
constexpr const char* kPatGenericInvRefresh =
    "48 89 5C 24 10 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 F0 48 81 EC";
constexpr const char* kPatGenericInvSlotFocus =
    "48 89 5C 24 18 48 89 74 24 20 57 48 81 EC 80 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24";

using ChestSetGimmickFn     = void(__fastcall*)(void* task, void* lua_arg);
using GimmickGetDataIdFn    = uint64_t(__fastcall*)(void* gimmick);
using PrepareForSaveFn      = void(__fastcall*)(void* task);
using SerializeSaveFn       = bool(__fastcall*)(void* task);
using ItemStatusCtorFn      = uint8_t*(__fastcall*)(uint8_t* status, uint8_t* saveData, uint64_t id);
using GenericInvInitFn      = void*(__fastcall*)(void* ui, void* layout, void* vec, void* cfg);
using GenericInvRefreshFn   = void(__fastcall*)(void* ui, void* layout, void* callback);
using GenericInvSlotFocusFn = void(__fastcall*)(void* a1, void* a2, void* a3, void* a4);
using SlotDataCtorFn        = void*(__fastcall*)(void* self, void* a2, void* a3, void* a4);
using PresentFn             = HRESULT(__stdcall*)(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags);
using Present1Fn            = HRESULT(__stdcall*)(IDXGISwapChain1* swapChain, UINT syncInterval, UINT presentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters);

const CanopyApi* g_api = nullptr;
CanopyMod g_mod = CANOPY_NO_MOD;
CanopySetting g_setting_enabled = CANOPY_NO_SETTING;
CanopySetting g_setting_free_upgrade = CANOPY_NO_SETTING;
uintptr_t g_base = 0;

ChestSetGimmickFn     g_orig_chest_set_gimmick = nullptr;
GimmickGetDataIdFn    g_orig_get_data_id       = nullptr;
PrepareForSaveFn      g_orig_prepare_for_save  = nullptr;
SerializeSaveFn       g_orig_serialize_save    = nullptr;
ItemStatusCtorFn      g_item_status_ctor       = nullptr;
GenericInvInitFn      g_orig_generic_inv_init  = nullptr;
GenericInvRefreshFn   g_generic_inv_refresh    = nullptr;
GenericInvSlotFocusFn g_orig_generic_slot_focus = nullptr;
SlotDataCtorFn        g_orig_slot_data_ctor     = nullptr;
PresentFn             g_orig_present            = nullptr;
Present1Fn            g_orig_present1           = nullptr;

uint64_t g_custom_shared_chest_id = 0;
uint64_t g_upgrade1_item_id       = 0;
uint64_t g_upgrade2_item_id       = 0;
int32_t  g_flag_page2             = -1;
int32_t  g_flag_page3             = -1;

// Multi-page chest state
bool     g_in_game                 = false;
bool     g_in_save                 = false;
int32_t  g_chest_unlock_level      = 0; // 0 = 1 page, 1 = 2 pages, 2 = 3 pages
int32_t  g_chest_page              = 0; // 0..2
int32_t  g_restore_page_after_save = 0;
uint8_t* g_hidden_pages[2][kChestSlots] = {};

// Active chest UI state
uintptr_t g_active_shared_chest  = 0;
void*     g_active_chest_ui      = nullptr;
void*     g_active_chest_layout  = nullptr;
void*     g_active_chest_vec     = nullptr;
bool      g_suppress_slot_focus  = false;
bool      g_chest_focus_active   = false;
bool      g_unfocused_this_frame = false;
bool      g_recording_chest_slots = false;
std::vector<void*> g_chest_slot_data_list;
int32_t   g_cursor_slot          = -1;
bool      g_prev_left            = false;
bool      g_prev_right           = false;
ULONGLONG g_last_flip_ms         = 0;

template <typename T>
T ReadAt(const void* base, size_t offset) {
    T val{};
    if (base) std::memcpy(&val, static_cast<const uint8_t*>(base) + offset, sizeof(T));
    return val;
}

template <typename T>
void WriteAt(void* base, size_t offset, T val) {
    if (base) std::memcpy(static_cast<uint8_t*>(base) + offset, &val, sizeof(T));
}

uintptr_t ResolveRipDisp32(uintptr_t addr, size_t dispOffset, size_t nextOffset) {
    if (!addr) return 0;
    const int32_t disp = *reinterpret_cast<const int32_t*>(addr + dispOffset);
    return addr + nextOffset + disp;
}

bool IsEnabled() {
    if (!g_api || g_setting_enabled == CANOPY_NO_SETTING) return true;
    return g_api->GetSetting(g_setting_enabled, 1) != 0;
}

using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
XInputGetStateFn GetXInputGetState() {
    static XInputGetStateFn s_fn = []() -> XInputGetStateFn {
        const wchar_t* libs[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
        for (const wchar_t* lib : libs) {
            if (HMODULE m = LoadLibraryW(lib)) {
                if (auto fn = reinterpret_cast<XInputGetStateFn>(GetProcAddress(m, "XInputGetState"))) {
                    return fn;
                }
            }
        }
        return nullptr;
    }();
    return s_fn;
}

void PollControllerLeftRight(bool& outLeft, bool& outRight) {
    outLeft = false;
    outRight = false;
    auto xinput = GetXInputGetState();
    if (!xinput) return;
    constexpr SHORT kStickDeadzone = 16000;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE st{};
        if (xinput(i, &st) == ERROR_SUCCESS) {
            if ((st.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) != 0 || st.Gamepad.sThumbLX <= -kStickDeadzone) {
                outLeft = true;
            }
            if ((st.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) != 0 || st.Gamepad.sThumbLX >= kStickDeadzone) {
                outRight = true;
            }
        }
    }
}

int32_t GetEffectiveUnlockLevel() {
    if (g_api && g_setting_free_upgrade != CANOPY_NO_SETTING && g_api->GetSetting(g_setting_free_upgrade, 0) != 0) {
        return 2;
    }
    return g_chest_unlock_level;
}

uint8_t* LiveSaveData() {
    if (!g_base) return nullptr;
    uintptr_t mgr = *reinterpret_cast<uintptr_t*>(g_base + RVA_G_GAME_MANAGER);
    if (!mgr) return nullptr;
    return *reinterpret_cast<uint8_t**>(mgr + 0x208);
}

uint64_t GetGimmickDataId(uintptr_t gimmick) {
    if (!gimmick) return 0;
    uintptr_t wrapper = *reinterpret_cast<uintptr_t*>(gimmick + 0x240);
    if (!wrapper) return 0;
    uintptr_t pdata = *reinterpret_cast<uintptr_t*>(wrapper);
    if (!pdata) return 0;
    return *reinterpret_cast<uint64_t*>(pdata);
}

uintptr_t FindCanonicalSharedChest() {
    uint8_t* game_data = LiveSaveData();
    if (!game_data) return 0;

    uintptr_t head = *reinterpret_cast<uintptr_t*>(game_data + 0x3448);
    if (!head) return 0;

    uintptr_t node = *reinterpret_cast<uintptr_t*>(head);
    for (size_t i = 0; i < MAX_GIMMICK_LIST_NODES && node && node != head; ++i) {
        uintptr_t gimmick = *reinterpret_cast<uintptr_t*>(node + 0x10);
        if (gimmick && GetGimmickDataId(gimmick) == GIMMICK_ID_SHARED_BOX) {
            return gimmick;
        }
        node = *reinterpret_cast<uintptr_t*>(node);
    }
    return 0;
}

uint8_t** GetGimmickSlotBegin(uintptr_t gimmick, size_t* out_count = nullptr) {
    if (!gimmick) return nullptr;
    uint8_t** begin = *reinterpret_cast<uint8_t***>(gimmick + kGimmickItemListOffset);
    uint8_t** end   = *reinterpret_cast<uint8_t***>(gimmick + kGimmickItemListOffset + 8);
    if (!begin || !end || end < begin) return nullptr;
    if (out_count) *out_count = static_cast<size_t>(end - begin);
    return begin;
}

void ReleaseGimmickRef(uintptr_t gimmick) {
    if (!gimmick) return;
    volatile LONG* ref_ptr = reinterpret_cast<volatile LONG*>(gimmick + 0x8);
    if (*ref_ptr <= 0) return;
    if (InterlockedExchangeAdd(ref_ptr, -1) == 1) {
        uintptr_t vtable = *reinterpret_cast<uintptr_t*>(gimmick);
        if (vtable) {
            using DtorFn = void(__fastcall*)(void*, int);
            auto dtor = *reinterpret_cast<DtorFn*>(vtable);
            if (dtor) dtor(reinterpret_cast<void*>(gimmick), 1);
        }
    }
}

uint64_t LookupCanopyDataId(const wchar_t* rel_path, const char* key_lower, uint64_t base_id) {
    wchar_t exe_path[MAX_PATH] = {};
    if (!GetModuleFileNameW(nullptr, exe_path, MAX_PATH)) return 0;
    wchar_t* slash = wcsrchr(exe_path, L'\\');
    if (!slash) return 0;
    *(slash + 1) = L'\0';

    std::wstring ini_path = std::wstring(exe_path) + rel_path;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, ini_path.c_str(), L"rb") != 0 || !fp) return 0;

    uint64_t found = 0;
    char line[512];
    while (std::fgets(line, sizeof(line), fp)) {
        std::string s(line);
        size_t eq = s.find('=');
        if (eq == std::string::npos) continue;

        std::string lhs = s.substr(0, eq);
        while (!lhs.empty() && (lhs.back() == ' ' || lhs.back() == '\t')) lhs.pop_back();
        while (!lhs.empty() && (lhs.front() == ' ' || lhs.front() == '\t')) lhs.erase(lhs.begin());
        for (char& c : lhs) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (lhs != key_lower) continue;

        const char* rhs = s.c_str() + eq + 1;
        while (*rhs == ' ' || *rhs == '\t') ++rhs;
        uint64_t val = std::strtoull(rhs, nullptr, 10);
        if (val > 0) {
            found = (val >= base_id) ? val : (base_id + val);
            break;
        }
    }
    std::fclose(fp);
    return found;
}

void EnsureModIdsLoaded() {
    if (g_custom_shared_chest_id == 0) {
        g_custom_shared_chest_id = LookupCanopyDataId(L"mods\\CanopyData\\objects.ini", "unifiedsharedchest.sharedchest", 1650000000ULL);
    }
    if (g_upgrade1_item_id == 0) {
        g_upgrade1_item_id = LookupCanopyDataId(L"mods\\CanopyData\\items.ini", "unifiedsharedchest.sharedchestupgrade1", 1500000000ULL);
    }
    if (g_upgrade2_item_id == 0) {
        g_upgrade2_item_id = LookupCanopyDataId(L"mods\\CanopyData\\items.ini", "unifiedsharedchest.sharedchestupgrade2", 1500000000ULL);
    }
    if (g_flag_page2 < 0) {
        uint64_t f2 = LookupCanopyDataId(L"mods\\CanopyData\\flags.ini", "unifiedsharedchest.sharedchestpage2", 95000ULL);
        if (f2 > 0) g_flag_page2 = static_cast<int32_t>(f2);
    }
    if (g_flag_page3 < 0) {
        uint64_t f3 = LookupCanopyDataId(L"mods\\CanopyData\\flags.ini", "unifiedsharedchest.sharedchestpage3", 95000ULL);
        if (f3 > 0) g_flag_page3 = static_cast<int32_t>(f3);
    }
}

void SetGameFlag(uint8_t* saveData, int32_t flagId, bool value) {
    if (!saveData || flagId < 0) return;
    uint8_t* flags = saveData + 144;
    if (value) flags[flagId >> 3] |= static_cast<uint8_t>(1u << (flagId & 7));
    else       flags[flagId >> 3] &= static_cast<uint8_t>(~(1u << (flagId & 7)));
}

bool StatusItemId(const uint8_t* status, uint64_t& id) {
    if (!status) return false;
    const uint8_t* data = ReadAt<const uint8_t*>(status, kItemStatusData);
    const uint8_t* record = data ? ReadAt<const uint8_t*>(data, 0) : nullptr;
    if (!record) return false;
    id = ReadAt<uint64_t>(record, kItemRecordId);
    return id != 0;
}

// ---- Sidecar persistence for hidden chest pages 1 & 2 ----
void SaveHiddenChestToSidecar() {
    if (!g_api) return;
    g_api->SetSaveInt(g_mod, "chest_unlock_level", g_chest_unlock_level);
    char key[48];
    for (int p = 0; p < 2; ++p) {
        for (int s = 0; s < kChestSlots; ++s) {
            uint8_t* item = g_hidden_pages[p][s];
            uint64_t id = 0;
            int32_t count = 0, rank = 0, state = 0;
            if (item && StatusItemId(item, id)) {
                count = ReadAt<int32_t>(item, kItemStatusCount);
                rank  = ReadAt<int32_t>(item, kItemStatusRank);
                state = ReadAt<int32_t>(item, kItemStatusState);
            }
            std::snprintf(key, sizeof(key), "p%d_s%d_id", p + 1, s);
            g_api->SetSaveInt(g_mod, key, static_cast<int64_t>(id));
            if (id != 0) {
                std::snprintf(key, sizeof(key), "p%d_s%d_cnt", p + 1, s);
                g_api->SetSaveInt(g_mod, key, count);
                std::snprintf(key, sizeof(key), "p%d_s%d_rnk", p + 1, s);
                g_api->SetSaveInt(g_mod, key, rank);
                std::snprintf(key, sizeof(key), "p%d_s%d_st", p + 1, s);
                g_api->SetSaveInt(g_mod, key, state);
            }
        }
    }
}

void LoadHiddenChestFromSidecar(uint8_t* saveData) {
    std::memset(g_hidden_pages, 0, sizeof(g_hidden_pages));
    g_chest_page = 0;
    g_chest_unlock_level = 0;
    if (!g_api) return;

    g_chest_unlock_level = std::clamp(static_cast<int32_t>(g_api->GetSaveInt(g_mod, "chest_unlock_level", 0)), 0, 2);
    if (!saveData || !g_item_status_ctor) return;

    char key[48];
    for (int p = 0; p < 2; ++p) {
        for (int s = 0; s < kChestSlots; ++s) {
            std::snprintf(key, sizeof(key), "p%d_s%d_id", p + 1, s);
            uint64_t id = static_cast<uint64_t>(g_api->GetSaveInt(g_mod, key, 0));
            if (id == 0) continue;

            std::snprintf(key, sizeof(key), "p%d_s%d_cnt", p + 1, s);
            int32_t count = static_cast<int32_t>(g_api->GetSaveInt(g_mod, key, 1));
            std::snprintf(key, sizeof(key), "p%d_s%d_rnk", p + 1, s);
            int32_t rank = static_cast<int32_t>(g_api->GetSaveInt(g_mod, key, 0));
            std::snprintf(key, sizeof(key), "p%d_s%d_st", p + 1, s);
            int32_t state = static_cast<int32_t>(g_api->GetSaveInt(g_mod, key, 0));

            uint8_t* status = static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, kItemStatusSize));
            if (!status) continue;
            g_item_status_ctor(status, saveData, id);
            WriteAt<int32_t>(status, kItemStatusCount, count);
            WriteAt<int32_t>(status, kItemStatusRank, rank);
            WriteAt<int32_t>(status, kItemStatusState, state);
            g_hidden_pages[p][s] = status;
        }
    }
}

void RefreshActiveChestUI(uint8_t** live_slots) {
    if (!g_active_chest_ui || !g_active_chest_layout || !g_active_chest_vec || !live_slots) return;
    __try {
        uint8_t* begin = ReadAt<uint8_t*>(g_active_chest_vec, 0);
        uint8_t* end   = ReadAt<uint8_t*>(g_active_chest_vec, 8);
        if (!begin || !end || end <= begin) return;
        size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
        size_t count = (std::min)(total, static_cast<size_t>(kChestSlots));
        for (size_t i = 0; i < count; ++i) {
            *reinterpret_cast<uint8_t**>(begin + i * kSlotEntrySize) = live_slots[i];
            WriteAt<int32_t>(begin + i * kSlotEntrySize, kSlotEntryDirtyOffset, 1);
        }
        if (g_generic_inv_refresh) {
            g_suppress_slot_focus = true;
            alignas(16) uint8_t emptyFn[64] = {};
            g_generic_inv_refresh(g_active_chest_ui, g_active_chest_layout, emptyFn);
            g_suppress_slot_focus = false;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_suppress_slot_focus = false;
    }
}

bool SwitchChestPage(int32_t target_page) {
    if (target_page < 0 || target_page > 2 || target_page == g_chest_page) return false;
    uintptr_t canonical = g_active_shared_chest ? g_active_shared_chest : FindCanonicalSharedChest();
    if (!canonical) return false;

    size_t slot_count = 0;
    uint8_t** live_slots = GetGimmickSlotBegin(canonical, &slot_count);
    if (!live_slots || slot_count < kChestSlots) return false;

    if (g_active_chest_vec) {
        uint8_t* begin = ReadAt<uint8_t*>(g_active_chest_vec, 0);
        uint8_t* end   = ReadAt<uint8_t*>(g_active_chest_vec, 8);
        if (begin && end > begin) {
            size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
            size_t count = (std::min)(total, static_cast<size_t>(kChestSlots));
            for (size_t i = 0; i < count; ++i) {
                live_slots[i] = *reinterpret_cast<uint8_t**>(begin + i * kSlotEntrySize);
            }
        }
    }

    // 1. Move current live_slots into hidden buffer if g_chest_page > 0, else park live_slots[i]
    // Always keep page 0 in live_slots when g_chest_page == 0; swap live_slots <-> hidden[target-1]
    if (g_chest_page == 0) {
        // target_page is 1 or 2: swap live_slots <-> g_hidden_pages[target_page - 1]
        for (int i = 0; i < kChestSlots; ++i) {
            std::swap(live_slots[i], g_hidden_pages[target_page - 1][i]);
        }
    } else if (target_page == 0) {
        // g_chest_page is 1 or 2: swap live_slots <-> g_hidden_pages[g_chest_page - 1]
        for (int i = 0; i < kChestSlots; ++i) {
            std::swap(live_slots[i], g_hidden_pages[g_chest_page - 1][i]);
        }
    } else {
        // Both g_chest_page and target_page are in {1, 2}
        for (int i = 0; i < kChestSlots; ++i) {
            uint8_t* p0 = g_hidden_pages[g_chest_page - 1][i];
            g_hidden_pages[g_chest_page - 1][i] = live_slots[i];
            live_slots[i] = g_hidden_pages[target_page - 1][i];
            g_hidden_pages[target_page - 1][i] = p0;
        }
    }

    for (int p = 0; p < 2; ++p) {
        for (int i = 0; i < kChestSlots; ++i) {
            uint8_t* st = g_hidden_pages[p][i];
            if (st && ReadAt<int32_t>(st, 8) < 2) {
                WriteAt<int32_t>(st, 8, 2);
            }
        }
    }

    g_chest_page = target_page;
    RefreshActiveChestUI(live_slots);
    return true;
}

// ---- Shop upgrade auto-consumption ----
void ProcessPurchasedUpgrades(uint8_t* saveData) {
    if (!saveData) return;
    EnsureModIdsLoaded();
    if (g_upgrade1_item_id == 0 && g_upgrade2_item_id == 0) return;

    bool changed = false;
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        uint8_t** slot = reinterpret_cast<uint8_t**>(saveData + kSaveDataInventory + sizeof(void*) * i);
        uint64_t id = 0;
        if (!*slot || !StatusItemId(*slot, id)) continue;
        if (g_upgrade1_item_id != 0 && id == g_upgrade1_item_id) {
            *slot = nullptr;
            if (g_chest_unlock_level < 1) g_chest_unlock_level = 1;
            if (g_flag_page2 >= 0) SetGameFlag(saveData, g_flag_page2, true);
            changed = true;
            if (g_api && g_api->ShowToast) g_api->ShowToast(g_mod, "已解锁共享箱第 2 页（+30 格，共 60 格）！");
            if (g_api && g_api->Log) g_api->Log(g_mod, "[UnifiedSharedChest] Unlocked Shared Chest Page 2.");
        } else if (g_upgrade2_item_id != 0 && id == g_upgrade2_item_id) {
            *slot = nullptr;
            if (g_chest_unlock_level < 2) g_chest_unlock_level = 2;
            if (g_flag_page3 >= 0) SetGameFlag(saveData, g_flag_page3, true);
            changed = true;
            if (g_api && g_api->ShowToast) g_api->ShowToast(g_mod, "已解锁共享箱第 3 页（+30 格，共 90 格）！");
            if (g_api && g_api->Log) g_api->Log(g_mod, "[UnifiedSharedChest] Unlocked Shared Chest Page 3.");
        }
    }
    if (changed) {
        SaveHiddenChestToSidecar();
    }
}

void SafeProcessPurchasedUpgrades(uint8_t* saveData) {
    __try {
        ProcessPurchasedUpgrades(saveData);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// ---- D3D11 Cyan-Green Top Page Indicator ----
void DrawCyanGreenPageIndicator(IDXGISwapChain* swapChain, int32_t page, int32_t totalPages) {
    if (!swapChain || totalPages <= 1) return;
    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer))) || !backBuffer) {
        return;
    }

    D3D11_TEXTURE2D_DESC desc{};
    backBuffer->GetDesc(&desc);
    ID3D11Device* device = nullptr;
    backBuffer->GetDevice(&device);
    ID3D11DeviceContext* ctx = nullptr;
    if (device) device->GetImmediateContext(&ctx);

    if (device && ctx) {
        ID3D11DeviceContext1* ctx1 = nullptr;
        ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1));
        const LONG w = static_cast<LONG>(desc.Width);
        const LONG h = static_cast<LONG>(desc.Height);
        // Centered above the upper shared chest grid
        const LONG cx = w / 2;
        const LONG cy = static_cast<LONG>(h * 0.135f);
        const LONG pillW = 148;
        const LONG pillH = 26;

        ID3D11RenderTargetView* rtv = nullptr;
        if (ctx1 && SUCCEEDED(device->CreateRenderTargetView(backBuffer, nullptr, &rtv)) && rtv) {
            const float scale = (desc.Height > 0) ? (static_cast<float>(desc.Height) / 1080.0f) : 1.0f;
            const LONG px = (std::max)(5L, static_cast<LONG>(5.5f * scale + 0.5f));
            const LONG cy = static_cast<LONG>(static_cast<float>(desc.Height) * 0.335f);
            const LONG lx = static_cast<LONG>(static_cast<float>(desc.Width) * 0.140f);
            const LONG rx = static_cast<LONG>(static_cast<float>(desc.Width) * 0.655f);

            const float shadowColor[4] = {0.06f, 0.12f, 0.12f, 1.0f};
            const float cyanColor[4]   = {0.25f, 0.92f, 0.88f, 1.0f};
            const float dimColor[4]    = {0.42f, 0.58f, 0.56f, 1.0f};

            static constexpr uint8_t kArrowLeft[9][6] = {
                {0, 0, 0, 0, 1, 1},
                {0, 0, 0, 1, 1, 0},
                {0, 0, 1, 1, 0, 0},
                {0, 1, 1, 0, 0, 0},
                {1, 1, 0, 0, 0, 0},
                {0, 1, 1, 0, 0, 0},
                {0, 0, 1, 1, 0, 0},
                {0, 0, 0, 1, 1, 0},
                {0, 0, 0, 0, 1, 1},
            };
            static constexpr uint8_t kArrowRight[9][6] = {
                {1, 1, 0, 0, 0, 0},
                {0, 1, 1, 0, 0, 0},
                {0, 0, 1, 1, 0, 0},
                {0, 0, 0, 1, 1, 0},
                {0, 0, 0, 0, 1, 1},
                {0, 0, 0, 1, 1, 0},
                {0, 0, 1, 1, 0, 0},
                {0, 1, 1, 0, 0, 0},
                {1, 1, 0, 0, 0, 0},
            };

            D3D11_RECT shadowRects[64] = {};
            D3D11_RECT fgRects[64] = {};
            UINT shadowCount = 0;
            UINT fgCount = 0;

            auto emitArrow = [&](LONG ox, LONG oy, const uint8_t (&bmp)[9][6]) {
                for (int r = 0; r < 9; ++r) {
                    for (int c = 0; c < 6; ++c) {
                        if (bmp[r][c]) {
                            if (shadowCount < 64) {
                                shadowRects[shadowCount++] = {ox + c * px + 3, oy + r * px + 3, ox + (c + 1) * px + 3, oy + (r + 1) * px + 3};
                            }
                            if (fgCount < 64) {
                                fgRects[fgCount++] = {ox + c * px, oy + r * px, ox + (c + 1) * px, oy + (r + 1) * px};
                            }
                        }
                    }
                }
            };

            const LONG halfH = (9 * px) / 2;
            emitArrow(lx - 3 * px, cy - halfH, kArrowLeft);
            emitArrow(rx - 3 * px, cy - halfH, kArrowRight);

            if (shadowCount > 0) ctx1->ClearView(rtv, shadowColor, shadowRects, shadowCount);
            if (fgCount > 0) ctx1->ClearView(rtv, cyanColor, fgRects, fgCount);

            const LONG ppx = (std::max)(4L, static_cast<LONG>(4.0f * scale + 0.5f));
            const LONG gx0 = rx - ppx * 8;
            const LONG gy0 = cy - halfH - ppx * 9;
            static constexpr uint8_t kGlyph1[7] = {0b0010, 0b0110, 0b0010, 0b0010, 0b0010, 0b0010, 0b0111};
            static constexpr uint8_t kGlyph2[7] = {0b0110, 0b1001, 0b0001, 0b0010, 0b0100, 0b1000, 0b1111};
            static constexpr uint8_t kGlyph3[7] = {0b0110, 0b1001, 0b0001, 0b0110, 0b0001, 0b1001, 0b0110};
            static constexpr uint8_t kGlyphSlash[7] = {0b0001, 0b0001, 0b0010, 0b0010, 0b0100, 0b1000, 0b1000};
            auto glyphFor = [&](int32_t n) -> const uint8_t* {
                if (n == 2) return kGlyph2;
                if (n == 3) return kGlyph3;
                return kGlyph1;
            };
            const uint8_t* glyphs[3] = {glyphFor(page + 1), kGlyphSlash, glyphFor(totalPages)};
            D3D11_RECT pShadow[128] = {};
            D3D11_RECT pLight[64] = {};
            D3D11_RECT pDim[64] = {};
            UINT pShadowCount = 0;
            UINT pLightCount = 0;
            UINT pDimCount = 0;
            for (int g = 0; g < 3; ++g) {
                const LONG ox = gx0 + g * ppx * 6;
                const bool isLight = (g == 0);
                for (int r = 0; r < 7; ++r) {
                    for (int c = 0; c < 4; ++c) {
                        if (glyphs[g][r] & (1 << (3 - c))) {
                            if (pShadowCount < 128) {
                                pShadow[pShadowCount++] = {ox + c * ppx + 2, gy0 + r * ppx + 2, ox + (c + 1) * ppx + 2, gy0 + (r + 1) * ppx + 2};
                            }
                            D3D11_RECT rc = {ox + c * ppx, gy0 + r * ppx, ox + (c + 1) * ppx, gy0 + (r + 1) * ppx};
                            if (isLight && pLightCount < 64) pLight[pLightCount++] = rc;
                            else if (!isLight && pDimCount < 64) pDim[pDimCount++] = rc;
                        }
                    }
                }
            }
            if (pShadowCount > 0) ctx1->ClearView(rtv, shadowColor, pShadow, pShadowCount);
            if (pLightCount > 0) ctx1->ClearView(rtv, cyanColor, pLight, pLightCount);
            if (pDimCount > 0) ctx1->ClearView(rtv, dimColor, pDim, pDimCount);
            rtv->Release();
        }
        if (ctx1) ctx1->Release();
    }

    if (ctx) ctx->Release();
    if (device) device->Release();
    backBuffer->Release();
}

struct ExtraBackpackBridge {
    void (*on_present)(IDXGISwapChain* swapChain);
    void (*on_slot_data_ctor)(void* self);
    void (*on_generic_inv_init_pre)(void* ui, void* layout, void* vec, void* cfg);
    void (*on_generic_inv_init_post)(void* ui, void* layout, void* vec, void* cfg);
    void (*on_generic_inv_slot_focus)(void* slotData);
    void (*on_prepare_for_save)(void* task);
    void (*on_serialize_save_post)(void* task, bool ok);
    void (*on_frame)();
};
using RegisterBridgeFn = void (*)(const ExtraBackpackBridge*);

static bool g_matches_chest_pre = false;
static int32_t g_chest_open_grace = 0;

static void Bridge_OnPresent(IDXGISwapChain* swapChain) {
    const int32_t unlock_level = GetEffectiveUnlockLevel();
    if (g_in_game && g_active_chest_ui != nullptr && unlock_level > 0) {
        DrawCyanGreenPageIndicator(swapChain, g_chest_page, unlock_level + 1);
    }
}

HRESULT __stdcall Detour_Present(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
    Bridge_OnPresent(swapChain);
    return g_orig_present ? g_orig_present(swapChain, syncInterval, flags) : S_OK;
}

HRESULT __stdcall Detour_Present1(IDXGISwapChain1* swapChain, UINT syncInterval, UINT presentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters) {
    Bridge_OnPresent(swapChain);
    return g_orig_present1 ? g_orig_present1(swapChain, syncInterval, presentFlags, pPresentParameters) : S_OK;
}

bool InstallPresentHook() {
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "USC_DummyD3D";
    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(0, wc.lpszClassName, "", WS_OVERLAPPEDWINDOW,
                                0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) return false;

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* sc = nullptr;
    ID3D11Device* dev = nullptr;
    D3D_FEATURE_LEVEL fl{};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
        D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, nullptr);

    bool ok = false;
    if (SUCCEEDED(hr) && sc) {
        void** vtable = *reinterpret_cast<void***>(sc);
        ok = g_api->CreateHook(g_mod, vtable[8], reinterpret_cast<void*>(&Detour_Present),
                               reinterpret_cast<void**>(&g_orig_present));
        IDXGISwapChain1* sc1 = nullptr;
        if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
            void** vtable1 = *reinterpret_cast<void***>(sc1);
            if (vtable1 && vtable1[22]) {
                g_api->CreateHook(g_mod, vtable1[22], reinterpret_cast<void*>(&Detour_Present1),
                                  reinterpret_cast<void**>(&g_orig_present1));
            }
            sc1->Release();
        }
    }
    if (sc) sc->Release();
    if (dev) dev->Release();
    DestroyWindow(hwnd);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return ok;
}

// ---- Hooks ----
void PatchCustomSharedChestModel() {
}

void RedirectSharedChestIfNeeded(void* task) {
    if (!IsEnabled() || !task) return;
    uintptr_t task_addr = reinterpret_cast<uintptr_t>(task);

    uintptr_t current = *reinterpret_cast<uintptr_t*>(task_addr + 0x218);
    bool is_shared = (*reinterpret_cast<uint8_t*>(task_addr + 0x2C8) == 1);
    if (!is_shared && current) {
        EnsureModIdsLoaded();
        if (g_custom_shared_chest_id != 0 && GetGimmickDataId(current) == g_custom_shared_chest_id) {
            *reinterpret_cast<uint8_t*>(task_addr + 0x2C8) = 1;
            is_shared = true;
            PatchCustomSharedChestModel();
        }
    }
    if (!is_shared) {
        g_active_shared_chest = 0;
        return;
    }

    uintptr_t canonical = FindCanonicalSharedChest();
    if (!canonical) {
        g_active_shared_chest = current;
        return;
    }

    g_active_shared_chest = canonical;
    if (canonical != current) {
        InterlockedIncrement(reinterpret_cast<volatile LONG*>(canonical + 0x8));
        *reinterpret_cast<uintptr_t*>(task_addr + 0x218) = canonical;
        ReleaseGimmickRef(current);
    }
}

void __fastcall HookChestSetGimmick(void* task, void* lua_arg) {
    if (g_orig_chest_set_gimmick) {
        g_orig_chest_set_gimmick(task, lua_arg);
    }
    __try {
        RedirectSharedChestIfNeeded(task);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

static void Bridge_OnSlotDataCtor(void* self) {
    if (g_recording_chest_slots && self != nullptr) {
        g_chest_slot_data_list.push_back(self);
    }
}

void* __fastcall Detour_SlotDataCtor(void* self, void* a2, void* a3, void* a4) {
    void* ret = g_orig_slot_data_ctor ? g_orig_slot_data_ctor(self, a2, a3, a4) : self;
    Bridge_OnSlotDataCtor(self);
    return ret;
}

static void Bridge_OnGenericInvInitPre(void* /*ui*/, void* layout, void* vec, void* /*cfg*/) {
    g_suppress_slot_focus = true;
    g_matches_chest_pre = false;
    if (g_active_shared_chest != 0 && layout && vec) {
        uint8_t* begin = ReadAt<uint8_t*>(vec, 0);
        uint8_t* end   = ReadAt<uint8_t*>(vec, 8);
        if (begin && end > begin && ((end - begin) % kSlotEntrySize) == 0) {
            const size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
            size_t chest_count = 0;
            uint8_t** chest_slots = GetGimmickSlotBegin(g_active_shared_chest, &chest_count);
            if (total == kChestSlots && chest_slots && chest_count >= kChestSlots) {
                g_matches_chest_pre = true;
                for (size_t i = 0; i < total; ++i) {
                    if (*reinterpret_cast<uint8_t**>(begin + i * kSlotEntrySize) != chest_slots[i]) {
                        g_matches_chest_pre = false;
                        break;
                    }
                }
            }
        }
    }
    if (g_matches_chest_pre) {
        g_chest_slot_data_list.clear();
        g_recording_chest_slots = true;
    }
}

static void Bridge_OnGenericInvInitPost(void* ui, void* layout, void* vec, void* /*cfg*/) {
    g_recording_chest_slots = false;
    g_suppress_slot_focus = false;

    if (g_matches_chest_pre) {
        g_in_game             = true;
        g_active_chest_ui     = ui;
        g_active_chest_layout = layout;
        g_active_chest_vec    = vec;
        g_chest_focus_active  = true;
        g_cursor_slot         = 0;
        g_chest_open_grace    = 10;
    }
}

void* __fastcall Detour_GenericInvInit(void* ui, void* layout, void* vec, void* cfg) {
    Bridge_OnGenericInvInitPre(ui, layout, vec, cfg);
    void* ret = g_orig_generic_inv_init ? g_orig_generic_inv_init(ui, layout, vec, cfg) : nullptr;
    Bridge_OnGenericInvInitPost(ui, layout, vec, cfg);
    return ret;
}

static void Bridge_OnGenericInvSlotFocus(void* slotData) {
    if (!g_suppress_slot_focus && g_active_chest_ui != nullptr && slotData != nullptr) {
        const bool is_chest = std::find(g_chest_slot_data_list.begin(), g_chest_slot_data_list.end(), slotData) != g_chest_slot_data_list.end();
        if (is_chest) {
            const int32_t idx = ReadAt<int32_t>(slotData, 0x10);
            if (idx >= 0 && idx < kChestSlots) {
                g_chest_focus_active  = true;
                g_cursor_slot         = idx;
                g_unfocused_this_frame = true;
            }
        } else {
            g_chest_focus_active  = false;
            g_unfocused_this_frame = false;
        }
    }
}

void __fastcall Detour_GenericInvSlotFocus(void* slotData, void* a2, void* a3, void* a4) {
    Bridge_OnGenericInvSlotFocus(slotData);
    if (g_orig_generic_slot_focus) {
        g_orig_generic_slot_focus(slotData, a2, a3, a4);
    }
}

static void Bridge_OnPrepareForSave(void* /*task*/) {
    g_in_save = true;
    if (g_chest_page != 0) {
        g_restore_page_after_save = g_chest_page;
        SwitchChestPage(0);
    } else {
        g_restore_page_after_save = 0;
    }
    SaveHiddenChestToSidecar();
}

void __fastcall Detour_PrepareForSave(void* task) {
    Bridge_OnPrepareForSave(task);
    if (g_orig_prepare_for_save) {
        g_orig_prepare_for_save(task);
    }
}

static void Bridge_OnSerializeSavePost(void* /*task*/, bool /*ok*/) {
    g_in_save = false;
    if (g_restore_page_after_save != 0) {
        int32_t page = g_restore_page_after_save;
        g_restore_page_after_save = 0;
        SwitchChestPage(page);
    }
}

bool __fastcall Detour_SerializeSave(void* task) {
    const bool ok = g_orig_serialize_save ? g_orig_serialize_save(task) : false;
    Bridge_OnSerializeSavePost(task, ok);
    return ok;
}

uint64_t __fastcall Hook_GimmickGetDataID(void* gimmick) {
    uint64_t id = g_orig_get_data_id ? g_orig_get_data_id(gimmick) : 0;
    if (g_in_game && !g_in_save && id != 0) {
        EnsureModIdsLoaded();
        if (g_custom_shared_chest_id != 0 && id == g_custom_shared_chest_id) {
            return GIMMICK_ID_SHARED_BOX;
        }
    }
    return id;
}

void OnFrame(void*) {
    if (!g_in_game) return;

    const int32_t unlock_level = GetEffectiveUnlockLevel();

    if (g_chest_open_grace > 0) {
        --g_chest_open_grace;
    } else if (g_active_chest_ui && g_api->PlayerInField()) {
        g_active_chest_ui     = nullptr;
        g_active_chest_layout = nullptr;
        g_active_chest_vec    = nullptr;
        if (g_chest_page != 0) {
            SwitchChestPage(0);
        }
        g_active_shared_chest = 0;
        g_chest_focus_active  = false;
        g_cursor_slot         = -1;
    }

    uint8_t* save_data = LiveSaveData();
    if (save_data) {
        SafeProcessPurchasedUpgrades(save_data);
    }

    if (!g_active_chest_ui || unlock_level <= 0 || !g_chest_focus_active) {
        g_unfocused_this_frame = false;
        g_prev_left  = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0 || (GetAsyncKeyState('A') & 0x8000) != 0;
        g_prev_right = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0 || (GetAsyncKeyState('D') & 0x8000) != 0;
        return;
    }

    bool pad_left = false;
    bool pad_right = false;
    PollControllerLeftRight(pad_left, pad_right);
    const bool left_down  = pad_left || (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0 || (GetAsyncKeyState('A') & 0x8000) != 0;
    const bool right_down = pad_right || (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0 || (GetAsyncKeyState('D') & 0x8000) != 0;
    const bool left_edge  = left_down && !g_prev_left;
    const bool right_edge = right_down && !g_prev_right;
    g_prev_left  = left_down;
    g_prev_right = right_down;

    const bool unfocused = g_unfocused_this_frame;
    g_unfocused_this_frame = false;

    int32_t dir = 0;
    const int32_t wheel = g_api->WheelSteps();
    if (wheel > 0) dir = -1;
    else if (wheel < 0) dir = 1;
    else if (unfocused && g_cursor_slot >= 0 && g_cursor_slot < kChestSlots) {
        const int32_t col = g_cursor_slot % 10;
        if (left_down && col == 0) dir = -1;
        else if (right_down && col == 9) dir = 1;
    }

    if (dir != 0) {
        const ULONGLONG now = GetTickCount64();
        if (now - g_last_flip_ms >= 140) {
            g_last_flip_ms = now;
            const int32_t total_pages = unlock_level + 1;
            const int32_t next_page = (g_chest_page + dir + total_pages) % total_pages;
            SwitchChestPage(next_page);
        }
    }
}

static void Bridge_OnFrame() {
    OnFrame(nullptr);
}

void OnEvent(CanopyEvent event, void*) {
    if (event == CANOPY_EVENT_SAVE_LOADED) {
        g_in_game = true;
        LoadHiddenChestFromSidecar(LiveSaveData());
        PatchCustomSharedChestModel();
    } else if (event == CANOPY_EVENT_FIELD_ENTER) {
        g_in_game = true;
        PatchCustomSharedChestModel();
    } else if (event == CANOPY_EVENT_TITLE_SCREEN) {
        g_in_game             = false;
        g_active_chest_ui     = nullptr;
        g_active_chest_layout = nullptr;
        g_active_chest_vec    = nullptr;
        g_active_shared_chest = 0;
        g_chest_focus_active  = false;
        std::memset(g_hidden_pages, 0, sizeof(g_hidden_pages));
        g_chest_page = 0;
        g_restore_page_after_save = 0;
    }
}

bool InstallChestSetGimmickHook() {
    uintptr_t target = g_base + RVA_FN_CHEST_SET_GIMMICK;
    uintptr_t pop_fn = g_base + RVA_FN_POP_GIMMICK;
    constexpr size_t STOLEN_BYTES = 17;

    uint8_t* tramp = static_cast<uint8_t*>(
        VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!tramp) return false;

    std::memcpy(tramp, reinterpret_cast<const void*>(target), 12);
    tramp[12] = 0x48;
    tramp[13] = 0xB8;
    *reinterpret_cast<uintptr_t*>(tramp + 14) = pop_fn;
    tramp[22] = 0xFF;
    tramp[23] = 0xD0;
    tramp[24] = 0xFF;
    tramp[25] = 0x25;
    *reinterpret_cast<uint32_t*>(tramp + 26) = 0;
    *reinterpret_cast<uintptr_t*>(tramp + 30) = target + STOLEN_BYTES;

    DWORD old_prot = 0;
    if (!VirtualProtect(reinterpret_cast<void*>(target), STOLEN_BYTES, PAGE_EXECUTE_READWRITE, &old_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return false;
    }

    uint8_t* dst = reinterpret_cast<uint8_t*>(target);
    dst[0] = 0xFF;
    dst[1] = 0x25;
    *reinterpret_cast<uint32_t*>(dst + 2) = 0;
    *reinterpret_cast<uintptr_t*>(dst + 6) = reinterpret_cast<uintptr_t>(&HookChestSetGimmick);
    for (size_t i = 14; i < STOLEN_BYTES; ++i) dst[i] = 0x90;

    VirtualProtect(reinterpret_cast<void*>(target), STOLEN_BYTES, old_prot, &old_prot);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(target), STOLEN_BYTES);

    g_orig_chest_set_gimmick = reinterpret_cast<ChestSetGimmickFn>(tramp);
    return true;
}

} // namespace

LONG WINAPI UnhandledCrashLogger(EXCEPTION_POINTERS* ep) {
    if (ep && ep->ExceptionRecord) {
        uintptr_t addr = reinterpret_cast<uintptr_t>(ep->ExceptionRecord->ExceptionAddress);
        HMODULE mod = nullptr;
        char modPath[MAX_PATH] = "unknown";
        uintptr_t rva = addr;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCSTR>(addr), &mod) && mod) {
            GetModuleFileNameA(mod, modPath, MAX_PATH);
            rva = addr - reinterpret_cast<uintptr_t>(mod);
        }
        char buf[512];
        std::snprintf(buf, sizeof(buf),
                      "[UnifiedSharedChest] CRASH code=0x%08lX addr=0x%llX mod=%s rva=0x%llX",
                      static_cast<unsigned long>(ep->ExceptionRecord->ExceptionCode),
                      static_cast<unsigned long long>(addr),
                      modPath,
                      static_cast<unsigned long long>(rva));
        if (g_api && g_api->Log) {
            g_api->Log(g_mod, buf);
        }
        if (FILE* f = std::fopen("crash_usc.txt", "a")) {
            std::fprintf(f, "%s\n", buf);
            std::fclose(f);
        }
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

extern "C" __declspec(dllexport) bool CanopyModInit(const CanopyApi* api) {
    g_api = api;
    g_base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    SetUnhandledExceptionFilter(&UnhandledCrashLogger);

    CanopyText mod_name{};
    mod_name.english = "Unified Shared Chest";
    mod_name.chinese_simplified = "全场景共享箱互通";
    mod_name.chinese_traditional = "全場景共享箱互通";

    g_mod = api->RegisterMod("unified_shared_chest", &mod_name);
    if (g_mod == CANOPY_NO_MOD) return false;

    CanopyText toggle_label{};
    toggle_label.english = "Unify All Shared Chests";
    toggle_label.chinese_simplified = "启用全场景共享箱互通";
    toggle_label.chinese_traditional = "啟用全場景共享箱互通";

    CanopyText toggle_desc{};
    toggle_desc.english = "All shared chests across every scene share one unified inventory.";
    toggle_desc.chinese_simplified = "将游戏内所有场景的共享箱存储打通为同一个箱子，跨场景存取物品。";
    toggle_desc.chinese_traditional = "將遊戲內所有場景的共享箱存儲打通為同一個箱子，跨場景存取物品。";

    g_setting_enabled = api->AddToggle(g_mod, "enabled", &toggle_label, &toggle_desc, true);

    CanopyText fu_label{};
    fu_label.english = "Free Upgrade";
    fu_label.chinese_simplified = "免费升级";
    fu_label.chinese_traditional = "免費升級";
    CanopyText fu_desc{};
    fu_desc.english = "Directly unlock all 3 shared chest pages (90 slots) without buying expansion scrolls.";
    fu_desc.chinese_simplified = "开启后直接解锁全部 3 页共享箱空间（共 90 格），无需在杂货店购买扩容卷。";
    fu_desc.chinese_traditional = "開啟後直接解鎖全部 3 頁共享箱空間（共 90 格），無需在雜貨店購買擴容卷。";
    g_setting_free_upgrade = api->AddToggle(g_mod, "free_upgrade", &fu_label, &fu_desc, false);

    bool ok_chest = InstallChestSetGimmickHook();
    api->CreateHook(g_mod, reinterpret_cast<void*>(g_base + RVA_FN_GIMMICK_GET_DATA_ID),
                    reinterpret_cast<void*>(&Hook_GimmickGetDataID),
                    reinterpret_cast<void**>(&g_orig_get_data_id));

    uintptr_t ctor_addr = api->FindPattern(kPatItemStatusCtorCode);
    if (!ctor_addr) ctor_addr = ResolveRipDisp32(api->FindPattern(kPatItemStatusCtorRef), 1, 5);
    g_item_status_ctor = reinterpret_cast<ItemStatusCtorFn>(ctor_addr);

    uintptr_t refresh_addr  = api->FindPattern(kPatGenericInvRefresh);
    g_generic_inv_refresh   = reinterpret_cast<GenericInvRefreshFn>(refresh_addr);

    bool used_bridge = false;
    HMODULE eb = GetModuleHandleW(L"ExtraBackpack.dll");
    if (eb) {
        auto reg = reinterpret_cast<RegisterBridgeFn>(GetProcAddress(eb, "ExtraBackpack_RegisterBridge"));
        if (reg) {
            ExtraBackpackBridge bridge{};
            bridge.on_present = &Bridge_OnPresent;
            bridge.on_slot_data_ctor = &Bridge_OnSlotDataCtor;
            bridge.on_generic_inv_init_pre = &Bridge_OnGenericInvInitPre;
            bridge.on_generic_inv_init_post = &Bridge_OnGenericInvInitPost;
            bridge.on_generic_inv_slot_focus = &Bridge_OnGenericInvSlotFocus;
            bridge.on_prepare_for_save = &Bridge_OnPrepareForSave;
            bridge.on_serialize_save_post = &Bridge_OnSerializeSavePost;
            bridge.on_frame = &Bridge_OnFrame;
            reg(&bridge);
            used_bridge = true;
        }
    }

    if (!used_bridge) {
        uintptr_t prep_addr = api->FindPattern(kPatPrepareForSaveCode);
        if (!prep_addr) prep_addr = ResolveRipDisp32(api->FindPattern(kPatPrepareForSaveRef), 1, 5);
        uintptr_t ser_addr  = api->FindPattern(kPatSerializeSave);
        if (prep_addr && ser_addr) {
            api->CreateHook(g_mod, reinterpret_cast<void*>(prep_addr), reinterpret_cast<void*>(&Detour_PrepareForSave),
                            reinterpret_cast<void**>(&g_orig_prepare_for_save));
            api->CreateHook(g_mod, reinterpret_cast<void*>(ser_addr), reinterpret_cast<void*>(&Detour_SerializeSave),
                            reinterpret_cast<void**>(&g_orig_serialize_save));
        }

        uintptr_t inv_init_addr = ResolveRipDisp32(api->FindPattern(kPatGenericInvInitRef), 23, 27);
        if (inv_init_addr && refresh_addr) {
            api->CreateHook(g_mod, reinterpret_cast<void*>(inv_init_addr), reinterpret_cast<void*>(&Detour_GenericInvInit),
                            reinterpret_cast<void**>(&g_orig_generic_inv_init));
        }

        uintptr_t focus_addr = api->FindPattern(kPatGenericInvSlotFocus);
        if (focus_addr) {
            api->CreateHook(g_mod, reinterpret_cast<void*>(focus_addr), reinterpret_cast<void*>(&Detour_GenericInvSlotFocus),
                            reinterpret_cast<void**>(&g_orig_generic_slot_focus));
        }

        api->CreateHook(g_mod, reinterpret_cast<void*>(g_base + 0x7C6CE0ULL),
                        reinterpret_cast<void*>(&Detour_SlotDataCtor),
                        reinterpret_cast<void**>(&g_orig_slot_data_ctor));

        InstallPresentHook();
    }

    api->OnEvent(g_mod, OnEvent, nullptr);
    if (!used_bridge) {
        api->OnFrame(g_mod, OnFrame, nullptr);
    }

    if (api->Log) {
        char buf[160];
        std::snprintf(buf, sizeof(buf), "[UnifiedSharedChest] Init: chest=%d ctor=%d bridge=%d",
                      ok_chest ? 1 : 0, ctor_addr ? 1 : 0, used_bridge ? 1 : 0);
        api->Log(g_mod, buf);
    }
    return ok_chest;
}
