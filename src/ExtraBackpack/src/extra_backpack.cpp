#include <d3d11_1.h>
#include <dxgi.h>
#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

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

// ---- Game constants (Village in the Shade) ----
constexpr int32_t kPadF8 = 130;

constexpr size_t kManagerSaveData = 520;
constexpr size_t kSaveDataFlags = 144;
constexpr size_t kSaveDataCapacity = 904;
constexpr uint64_t kCapacityMedium = 0x200000;
constexpr uint64_t kCapacityLarge = 0x400000;
constexpr size_t kSaveDataInventory = 12992;
constexpr int32_t kInventorySlots = 30;

constexpr size_t kItemStatusSize = 704;
constexpr size_t kItemStatusData = 576;
constexpr size_t kItemStatusCount = 608;
constexpr size_t kItemStatusRank = 640;
constexpr size_t kItemStatusState = 660;
constexpr size_t kItemRecordId = 0;

// ---- Patterns from Canopy common/game_addresses.txt ----
constexpr const char* kPatGameManager1 =
    "48 8B 05 ?? ?? ?? ?? 48 8B 90 08 02 00 00 48 81 C2 18 34 00 00 48 8D 8D 78 10 00 00";
constexpr const char* kPatGameManager2 =
    "48 8B 05 ?? ?? ?? ?? 48 8B 90 08 02 00 00 48 81 C2 68 32 00 00 4D 8B 80 D8 02 00 00";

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

// Inventory UI patterns (MainMenu_Inventory + CUIUnion_Generic_Inventory)
constexpr const char* kPatGenericInvInitRef =
    "4C 8D 87 30 02 00 00 48 8D 97 A8 01 00 00 4C 8D 4C 24 50 48 8B C8 E8 ?? ?? ?? ??";
constexpr const char* kPatMainMenuClose =
    "41 57 48 83 EC 70 4C 8B F1 80 B9 18 02 00 00 00 0F 85 38 02 00 00 C6 81";
constexpr const char* kPatGenericInvRefresh =
    "48 89 5C 24 10 55 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 F0 48 81 EC";
constexpr const char* kPatGenericInvShowHeldRef =
    "48 8B 88 28 02 00 00 48 8B 90 58 02 00 00 48 89 54 24 30 48 85 D2 74 04 F0 FF 42 08 48 8D 54 24 30 E8 ?? ?? ?? ??";
constexpr const char* kPatMainMenuSlotFocus =
    "48 89 5C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 81 EC B0 00 00 00";
constexpr const char* kPatGenericInvSlotFocus =
    "48 89 5C 24 18 48 89 74 24 20 57 48 81 EC 80 00 00 00 48 8B 05 ?? ?? ?? ?? 48 33 C4 48 89 44 24";
constexpr const char* kPatHudSyncSlot =
    "48 89 5C 24 18 56 57 41 56 48 83 EC 30 4C 8B F1 48 8B";
constexpr const char* kPatHudSelectSlot =
    "48 89 5C 24 08 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 8B FA 48 8B D9 48 8B 90 08 02 00 00 48 8B 82 88 03 00 00";
constexpr const char* kPatHudRefreshAll =
    "48 89 5C 24 10 48 89 6C 24 18 48 89 74 24 20 57 41 54 41 55 41 56 41 57 48 83 EC 40 0F B6 EA 4C 8B F9";
constexpr const char* kPatAddInventoryItem =
    "48 89 5C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 8B EC 48 83 EC 70 41 0F B6 D9";

constexpr size_t kSaveDataHudSlot = 0x33B0;
constexpr size_t kHudRowSizeOffset = 0x78;
constexpr size_t kHudIsScrollingOffset = 0x68;

constexpr size_t kMainMenuLayoutOffset = 0x1A8;
constexpr size_t kMainMenuVecBeginOffset = 0x230;
constexpr size_t kMainMenuVecEndOffset = 0x238;
constexpr size_t kMainMenuHeldItemOffset = 0x258;
constexpr size_t kMainMenuHeldSlotOffset = 0x260;
constexpr size_t kHudSelectedSlotOffset = 0xD8;
constexpr size_t kSlotEntrySize = 0x18;
constexpr size_t kSlotEntryChangeTypeOffset = 0x10;
constexpr size_t kSlotEntryDirtyOffset = 0x14;

using PrepareForSaveFn = void(__fastcall*)(void* task);
using SerializeSaveFn = bool(__fastcall*)(void* task);
using ItemStatusCtorFn = uint8_t*(__fastcall*)(uint8_t* status, uint8_t* saveData, uint64_t id);
using GenericInvInitFn = void*(__fastcall*)(void* ui, void* layout, void* vec, void* cfg);
using MainMenuCloseFn = void(__fastcall*)(void* menu);
using GenericInvRefreshFn = void(__fastcall*)(void* ui, void* layout, void* callback);
using GenericInvShowHeldFn = void(__fastcall*)(void* ui, uint8_t** heldItemPtr);
using MainMenuSlotFocusFn = void(__fastcall*)(void* capturePtr, void* slotWidget);
using GenericInvSlotFocusFn = void(__fastcall*)(void* a1, void* a2, void* a3, void* a4);
using SlotDataCtorFn = void*(__fastcall*)(void* self, void* a2, void* a3, void* a4);
using HudSyncSlotFn = void(__fastcall*)(void* hud, int32_t slotIndex, int32_t delta);
using HudSelectSlotFn = void(__fastcall*)(void* hud, int32_t newSlotIndex);
using HudRefreshAllFn = void(__fastcall*)(void* hud, bool force);
using HudScrollFn = void(__fastcall*)(void* hud);
using AddInventoryItemFn = int32_t(__fastcall*)(uint8_t* saveData, uint8_t** status, uint32_t* slot, uint8_t dryRun);
using CanCookOrCraftFn = bool(__fastcall*)(void* self, uint64_t recipeId);
using RemoveInventoryItemFn = bool(__fastcall*)(uint8_t* saveData, void* outList, uint32_t arg3, uint8_t arg4, int32_t count, int32_t arg6, void* arg7, void* arg8);
using GetItemCountByIdFn = int32_t(__fastcall*)(uint8_t* saveData, uint64_t itemId, void* extraStorageList);
using GetItemCountByTagFn = int32_t(__fastcall*)(uint8_t* saveData, uint64_t tagBit, void* extraStorageList);
using CanAddInventoryItemFn = bool(__fastcall*)(uint8_t* saveData, uint64_t itemId, int32_t count);
using FindItemByCategoryFn = uint8_t**(__fastcall*)(uint8_t* saveData, uint8_t** outPtr, uint64_t category);
using FindToolByTypeFn = uint8_t**(__fastcall*)(uint8_t* saveData, uint8_t** outPtr, uint32_t toolType);
using BundleUpdateSelectableFn = bool(__fastcall*)(void* self, uint8_t** targetItemPtr, bool resetOthers);

const CanopyApi* g_Api = nullptr;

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
std::vector<ExtraBackpackBridge> g_Bridges;

extern "C" __declspec(dllexport) void ExtraBackpack_RegisterBridge(const ExtraBackpackBridge* bridge) {
    if (bridge) {
        g_Bridges.push_back(*bridge);
    }
}
CanopyMod g_Mod = CANOPY_NO_MOD;
CanopySetting g_SwitchKey = CANOPY_NO_SETTING;
CanopySetting g_SwitchButton = CANOPY_NO_SETTING;
CanopySetting g_SkipEmptyHudRows = CANOPY_NO_SETTING;
CanopySetting g_CrossPageSort = CANOPY_NO_SETTING;

uintptr_t g_GameManagerPtrAddr = 0;
uintptr_t g_PrepareForSaveAddr = 0;
uintptr_t g_SerializeSaveAddr = 0;
ItemStatusCtorFn g_ItemStatusCtor = nullptr;

PrepareForSaveFn g_OrigPrepareForSave = nullptr;
SerializeSaveFn g_OrigSerializeSave = nullptr;
GenericInvInitFn g_OrigGenericInvInit = nullptr;
MainMenuCloseFn g_OrigMainMenuClose = nullptr;
GenericInvRefreshFn g_GenericInvRefresh = nullptr;
GenericInvShowHeldFn g_GenericInvShowHeld = nullptr;
MainMenuSlotFocusFn g_OrigMainMenuSlotFocus = nullptr;
GenericInvSlotFocusFn g_OrigGenericInvSlotFocus = nullptr;
HudSyncSlotFn g_OrigHudSyncSlot = nullptr;
HudSelectSlotFn g_OrigHudSelectSlot = nullptr;
HudRefreshAllFn g_OrigHudRefreshAll = nullptr;
HudScrollFn g_OrigHudScrollDown = nullptr;
HudScrollFn g_OrigHudScrollUp = nullptr;
AddInventoryItemFn g_OrigAddInventoryItem = nullptr;
CanCookOrCraftFn g_OrigCanCook = nullptr;
CanCookOrCraftFn g_OrigCanCraftTable = nullptr;
RemoveInventoryItemFn g_OrigRemoveInventoryItem = nullptr;
GetItemCountByIdFn g_OrigGetItemCountById = nullptr;
GetItemCountByTagFn g_OrigGetItemCountByTag = nullptr;
CanAddInventoryItemFn g_OrigCanAddInventoryItem = nullptr;
FindItemByCategoryFn g_OrigFindItemByCategory = nullptr;
FindToolByTypeFn g_OrigFindToolByType = nullptr;
BundleUpdateSelectableFn g_OrigBundleUpdateSelectable = nullptr;
bool g_InCrossPageCheck = false;
bool g_ActiveBundleHasFilter = false;
uint64_t g_ActiveBundleTargetId = 0;
int32_t g_ActiveBundleTargetRank = 0;
bool g_HudFlippedByScroll = false;

uint8_t* g_ActiveMainMenu = nullptr;
void* g_ActiveInvUI = nullptr;
void* g_ActiveInvLayout = nullptr;
void* g_ActiveInvVec = nullptr;
void* g_ActiveInvAncestors[4] = {};
bool g_ActiveInvIsContainer = false;
void* g_ActiveContainerUpperUI = nullptr;
bool g_ContainerFocusInPlayerInv = false;
bool g_RecordingPlayerInvSlots = false;
std::vector<void*> g_PlayerInvSlotDataList;
SlotDataCtorFn g_OrigSlotDataCtor = nullptr;
bool g_SuppressSlotFocus = false;
bool g_UnfocusedThisFrame = false;
void* g_ActiveHudUI = nullptr;
int32_t g_CurrentCursorSlot = -1;
int32_t g_PrevFrameCursorSlot = -1;
int32_t g_PrevHudRow = -1;
int32_t g_PendingSkipDir = 0;
int32_t g_PendingSkipRemaining = 0;
bool g_PendingRestoreHeldIcon = false;
bool g_PrevDownKey = false;
bool g_PrevUpKey = false;
bool g_PrevLeftKey = false;
bool g_PrevRightKey = false;
bool g_PrevSortKey = false;
ULONGLONG g_LastFlipMs = 0;

void ClearActiveInventoryUI() {
    g_ActiveMainMenu = nullptr;
    g_ActiveInvUI = nullptr;
    g_ActiveInvLayout = nullptr;
    g_ActiveInvVec = nullptr;
    std::memset(g_ActiveInvAncestors, 0, sizeof(g_ActiveInvAncestors));
    g_ActiveInvIsContainer = false;
    g_ActiveContainerUpperUI = nullptr;
    g_ContainerFocusInPlayerInv = false;
    g_CurrentCursorSlot = -1;
    g_PrevFrameCursorSlot = -1;
    g_PendingRestoreHeldIcon = false;
    g_UnfocusedThisFrame = false;
    g_ActiveBundleHasFilter = false;
    g_ActiveBundleTargetId = 0;
    g_ActiveBundleTargetRank = 0;
}

using XInputGetStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
XInputGetStateFn g_XInputGetState = nullptr;

void InitXInput() {
    const char* dlls[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    for (const char* name : dlls) {
        if (HMODULE mod = LoadLibraryA(name)) {
            g_XInputGetState = reinterpret_cast<XInputGetStateFn>(GetProcAddress(mod, "XInputGetState"));
            if (g_XInputGetState) break;
        }
    }
}

void PollControllerUpDown(bool& outDown, bool& outUp) {
    outDown = false;
    outUp = false;
    if (!g_XInputGetState) return;
    constexpr SHORT kStickDeadzone = 16000;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE st{};
        if (g_XInputGetState(i, &st) == ERROR_SUCCESS) {
            const WORD buttons = st.Gamepad.wButtons;
            if ((buttons & XINPUT_GAMEPAD_DPAD_DOWN) || st.Gamepad.sThumbLY < -kStickDeadzone || st.Gamepad.sThumbRY < -kStickDeadzone) {
                outDown = true;
            }
            if ((buttons & XINPUT_GAMEPAD_DPAD_UP) || st.Gamepad.sThumbLY > kStickDeadzone || st.Gamepad.sThumbRY > kStickDeadzone) {
                outUp = true;
            }
        }
    }
}

void PollControllerLeftRight(bool& outLeft, bool& outRight) {
    outLeft = false;
    outRight = false;
    if (!g_XInputGetState) return;
    constexpr SHORT kStickDeadzone = 16000;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE st{};
        if (g_XInputGetState(i, &st) == ERROR_SUCCESS) {
            const WORD buttons = st.Gamepad.wButtons;
            if ((buttons & XINPUT_GAMEPAD_DPAD_LEFT) || st.Gamepad.sThumbLX < -kStickDeadzone || st.Gamepad.sThumbRX < -kStickDeadzone) {
                outLeft = true;
            }
            if ((buttons & XINPUT_GAMEPAD_DPAD_RIGHT) || st.Gamepad.sThumbLX > kStickDeadzone || st.Gamepad.sThumbRX > kStickDeadzone) {
                outRight = true;
            }
        }
    }
}

bool PollControllerStart() {
    if (!g_XInputGetState) return false;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE st{};
        if (g_XInputGetState(i, &st) == ERROR_SUCCESS && (st.Gamepad.wButtons & XINPUT_GAMEPAD_START)) {
            return true;
        }
    }
    return false;
}

// Page state: 0 = Page 1 (vanilla), 1 = Page 2 (extra rows 4 & 5)
int32_t g_CurrentPage = 0;
uint8_t* g_HiddenSlots[kInventorySlots] = {};
uint64_t g_SavedPage1CapacityBits = 0;
bool g_RestorePage2AfterSave = false;

constexpr int32_t kVanillaFlagBagLv2 = 6101;
constexpr int32_t kVanillaFlagBagLv3 = 6102;
int32_t g_FlagRow4 = -1;
int32_t g_FlagRow5 = -1;
int32_t g_FlagRow6 = -1;
bool g_FlagsLoaded = false;

uint64_t g_ItemBag4 = 0;
uint64_t g_ItemBag5 = 0;
uint64_t g_ItemBag6 = 0;
bool g_ItemsLoaded = false;

bool g_SidecarRow4Unlocked = false;
bool g_SidecarRow5Unlocked = false;
bool g_SidecarRow6Unlocked = false;
bool g_InGame = false;

template <typename T>
T ReadAt(const void* base, size_t offset) {
    T val{};
    std::memcpy(&val, static_cast<const uint8_t*>(base) + offset, sizeof(T));
    return val;
}

template <typename T>
void WriteAt(void* base, size_t offset, T val) {
    std::memcpy(static_cast<uint8_t*>(base) + offset, &val, sizeof(T));
}

uintptr_t ResolveRipDisp32(uintptr_t instrAddr, size_t dispOffset, size_t nextOffset) {
    if (!instrAddr) return 0;
    const int32_t disp = ReadAt<int32_t>(reinterpret_cast<const void*>(instrAddr), dispOffset);
    return instrAddr + nextOffset + static_cast<intptr_t>(disp);
}

uint8_t* LiveSaveData() {
    if (!g_GameManagerPtrAddr) return nullptr;
    uint8_t* manager = *reinterpret_cast<uint8_t**>(g_GameManagerPtrAddr);
    return manager ? ReadAt<uint8_t*>(manager, kManagerSaveData) : nullptr;
}

uint8_t** InventorySlot(uint8_t* saveData, int32_t index) {
    return reinterpret_cast<uint8_t**>(saveData + kSaveDataInventory + sizeof(void*) * index);
}

bool StatusItemId(const uint8_t* status, uint64_t& id) {
    if (!status) return false;
    const uint8_t* data = ReadAt<const uint8_t*>(status, kItemStatusData);
    const uint8_t* record = data ? ReadAt<const uint8_t*>(data, 0) : nullptr;
    if (!record) return false;
    id = ReadAt<uint64_t>(record, kItemRecordId);
    return id != 0;
}

std::string Trim(std::string s) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

std::string GetModsDir() {
    const char* settingsPath = g_Api->SettingsFile(g_Mod);
    if (!settingsPath) return {};
    std::string path(settingsPath);
    const size_t slash = path.find_last_of("\\/");
    return slash == std::string::npos ? std::string{} : path.substr(0, slash + 1);
}

std::string GetStateFilePath() {
    const std::string dir = GetModsDir();
    return dir.empty() ? std::string{} : dir + "ExtraBackpack_state.ini";
}

void LoadShopFlagIds() {
    if (g_FlagsLoaded) return;
    g_FlagsLoaded = true;
    const std::string dir = GetModsDir();
    if (dir.empty()) return;
    std::string flagsIni = dir + "CanopyData\\flags.ini";

    FILE* f = nullptr;
    if (fopen_s(&f, flagsIni.c_str(), "rb") != 0 || !f) return;
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        std::string s = Trim(line);
        if (s.empty() || s[0] == ';' || s[0] == '[') continue;
        const size_t eq = s.find('=');
        if (eq == std::string::npos) continue;
        std::string k = Trim(s.substr(0, eq));
        std::string v = Trim(s.substr(eq + 1));
        if (_stricmp(k.c_str(), "ExtraBackpackShop.Row4Unlocked") == 0) {
            g_FlagRow4 = std::atoi(v.c_str());
        } else if (_stricmp(k.c_str(), "ExtraBackpackShop.Row5Unlocked") == 0) {
            g_FlagRow5 = std::atoi(v.c_str());
        } else if (_stricmp(k.c_str(), "ExtraBackpackShop.Row6Unlocked") == 0) {
            g_FlagRow6 = std::atoi(v.c_str());
        }
    }
    std::fclose(f);
}

bool TestGameFlag(const uint8_t* saveData, int32_t flagId) {
    if (!saveData || flagId < 0 || flagId >= 99999) return false;
    const uint64_t word = ReadAt<uint64_t>(
        saveData, kSaveDataFlags + sizeof(uint64_t) * static_cast<size_t>(flagId >> 6)
    );
    return (word & (uint64_t{1} << (flagId & 63))) != 0;
}

void SetGameFlag(uint8_t* saveData, int32_t flagId, bool value) {
    if (!saveData || flagId < 0 || flagId >= 99999) return;
    const size_t wordOff = kSaveDataFlags + sizeof(uint64_t) * static_cast<size_t>(flagId >> 6);
    uint64_t word = ReadAt<uint64_t>(saveData, wordOff);
    const uint64_t bit = uint64_t{1} << (flagId & 63);
    if (value) word |= bit;
    else word &= ~bit;
    WriteAt<uint64_t>(saveData, wordOff, word);
}

void LoadShopItemIds() {
    if (g_ItemsLoaded || !g_Api) return;
    const char* sf = g_Api->SettingsFile(g_Mod);
    if (!sf) return;
    std::string path(sf);
    const size_t slash = path.find_last_of("\\/");
    if (slash == std::string::npos) return;
    path.resize(slash + 1);
    path += "CanopyData\\items.ini";
    FILE* f = nullptr;
    fopen_s(&f, path.c_str(), "r");
    if (!f) return;
    g_ItemsLoaded = true;
    auto toModItemId = [](const std::string& val) -> uint64_t {
        constexpr uint64_t kModItemIdBase = 1500000000ULL;
        const uint64_t n = std::strtoull(val.c_str(), nullptr, 10);
        if (n == 0) return 0;
        return (n < kModItemIdBase) ? (kModItemIdBase + n) : n;
    };
    char line[512];
    while (std::fgets(line, sizeof(line), f)) {
        std::string s = Trim(line);
        if (s.empty() || s[0] == ';' || s[0] == '[') continue;
        const size_t eq = s.find('=');
        if (eq == std::string::npos) continue;
        std::string k = Trim(s.substr(0, eq));
        std::string v = Trim(s.substr(eq + 1));
        if (_stricmp(k.c_str(), "ExtraBackpackShop.BagUpgrade4") == 0) {
            g_ItemBag4 = toModItemId(v);
        } else if (_stricmp(k.c_str(), "ExtraBackpackShop.BagUpgrade5") == 0) {
            g_ItemBag5 = toModItemId(v);
        } else if (_stricmp(k.c_str(), "ExtraBackpackShop.BagUpgrade6") == 0) {
            g_ItemBag6 = toModItemId(v);
        }
    }
    std::fclose(f);
}

void SaveHiddenPageToSidecar();

void ProcessPurchasedUpgrades(uint8_t* saveData) {
    if (!saveData || !g_Api) return;
    LoadShopFlagIds();
    LoadShopItemIds();
    if (g_ItemBag4 == 0 && g_ItemBag5 == 0 && g_ItemBag6 == 0) return;

    bool changed = false;
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        uint8_t** slot = InventorySlot(saveData, i);
        uint64_t id = 0;
        if (!*slot || !StatusItemId(*slot, id)) continue;
        if (g_ItemBag4 && id == g_ItemBag4) {
            *slot = nullptr;
            g_SidecarRow4Unlocked = true;
            if (g_FlagRow4 >= 0) SetGameFlag(saveData, g_FlagRow4, true);
            g_Api->ShowToast(g_Mod, "已解锁额外背包（第二页 30 格，总计 60 格）！");
            changed = true;
        } else if (g_ItemBag5 && id == g_ItemBag5) {
            *slot = nullptr;
            g_SidecarRow5Unlocked = true;
            if (g_FlagRow5 >= 0) SetGameFlag(saveData, g_FlagRow5, true);
            g_Api->ShowToast(g_Mod, "已解锁背包第 5 行（第二页 20 格）！");
            changed = true;
        } else if (g_ItemBag6 && id == g_ItemBag6) {
            *slot = nullptr;
            g_SidecarRow6Unlocked = true;
            if (g_FlagRow6 >= 0) SetGameFlag(saveData, g_FlagRow6, true);
            g_Api->ShowToast(g_Mod, "已解锁背包第 6 行（第二页完整 30 格）！");
            changed = true;
        }
    }
    if (changed) {
        SaveHiddenPageToSidecar();
        if (g_ActiveHudUI && g_OrigHudRefreshAll) {
            g_OrigHudRefreshAll(g_ActiveHudUI, true);
        }
    }
}

// 0 = locked, 3 = full page 2 (30 slots)
int32_t GetExtraUnlockLevel(const uint8_t* saveData) {
    LoadShopFlagIds();
    const bool has4 = g_SidecarRow4Unlocked || TestGameFlag(saveData, g_FlagRow4);
    const bool has5 = g_SidecarRow5Unlocked || TestGameFlag(saveData, g_FlagRow5);
    const bool has6 = g_SidecarRow6Unlocked || TestGameFlag(saveData, g_FlagRow6);
    if (has4 || has5 || has6) return 3;
    return 0;
}

bool SwapInventoryWithHidden(uint8_t* saveData, bool forceSaveData = false) {
    if (!forceSaveData && g_ActiveInvUI && g_ActiveInvLayout && g_ActiveInvVec) {
        uint8_t* begin = ReadAt<uint8_t*>(g_ActiveInvVec, 0);
        uint8_t* end = ReadAt<uint8_t*>(g_ActiveInvVec, 8);
        if (begin && end >= begin) {
            const size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
            const int32_t count = static_cast<int32_t>((std::min)(total, static_cast<size_t>(kInventorySlots)));
            if (count <= 0) return false;
            bool anyChanged = false;
            for (int32_t i = 0; i < count; ++i) {
                uint8_t* entry = begin + static_cast<size_t>(i) * kSlotEntrySize;
                uint8_t** slotItem = reinterpret_cast<uint8_t**>(entry);
                uint8_t* oldItem = *slotItem;
                uint8_t* newItem = g_HiddenSlots[i];
                if (oldItem != newItem) {
                    *slotItem = newItem;
                    g_HiddenSlots[i] = oldItem;
                    WriteAt<int32_t>(entry, kSlotEntryChangeTypeOffset, (newItem != nullptr) ? 1 : 2);
                    WriteAt<uint8_t>(entry, kSlotEntryDirtyOffset, 1);
                    anyChanged = true;
                }
                if (g_ActiveBundleHasFilter) {
                    bool selectable = false;
                    if (newItem != nullptr) {
                        uint8_t* dataHolder = ReadAt<uint8_t*>(newItem, kItemStatusData);
                        uint8_t* rec = dataHolder ? ReadAt<uint8_t*>(dataHolder, 0) : nullptr;
                        selectable = (rec &&
                                      ReadAt<uint64_t>(rec, kItemRecordId) == g_ActiveBundleTargetId &&
                                      ReadAt<int32_t>(newItem, kItemStatusRank) >= g_ActiveBundleTargetRank);
                    }
                    WriteAt<uint8_t>(entry, 0x08, selectable ? 1 : 0);
                    WriteAt<uint8_t>(entry, kSlotEntryDirtyOffset, 1);
                    anyChanged = true;
                }
            }
            if (anyChanged && g_GenericInvRefresh) {
                alignas(8) uint8_t emptyFn[64] = {};
                g_SuppressSlotFocus = true;
                g_GenericInvRefresh(g_ActiveInvUI, g_ActiveInvLayout, emptyFn);
                g_SuppressSlotFocus = false;
            }
            if (g_ActiveMainMenu && g_GenericInvShowHeld && ReadAt<uint8_t*>(g_ActiveMainMenu, kMainMenuHeldItemOffset) != nullptr) {
                g_PendingRestoreHeldIcon = true;
            }
            return true;
        }
    }
    if (forceSaveData || (g_Api && g_Api->PlayerInField())) {
        for (int32_t i = 0; i < kInventorySlots; ++i) {
            uint8_t** slot = InventorySlot(saveData, i);
            uint8_t* tmp = *slot;
            *slot = g_HiddenSlots[i];
            g_HiddenSlots[i] = tmp;
        }
        if (!forceSaveData) {
            if (g_ActiveHudUI && g_OrigHudRefreshAll) {
                g_OrigHudRefreshAll(g_ActiveHudUI, true);
            } else if (g_Api) {
                g_Api->Log(g_Mod, "HUD refresh skipped: g_ActiveHudUI is null.");
            }
        }
        return true;
    }
    if (g_Api) {
        g_Api->Log(g_Mod, "Switch blocked: not in field and no active inventory UI.");
    }
    return false;
}

void __fastcall Detour_HudRefreshAll(void* hud, bool force) {
    if (hud) {
        g_ActiveHudUI = hud;
    }
    if (g_OrigHudRefreshAll) {
        g_OrigHudRefreshAll(hud, force);
    }
}

void __fastcall Detour_HudSyncSlot(void* hud, int32_t slotIndex, int32_t delta) {
    if (hud) {
        g_ActiveHudUI = hud;
    }
    if (g_OrigHudSyncSlot) {
        g_OrigHudSyncSlot(hud, slotIndex, delta);
    }
}

bool SwitchToPage(uint8_t* saveData, int32_t targetPage, int32_t unlockLevel, bool forceSaveData = false);

using PresentFn = HRESULT(__stdcall*)(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags);
using Present1Fn = HRESULT(__stdcall*)(IDXGISwapChain1* swapChain, UINT syncInterval, UINT presentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters);
PresentFn g_OrigPresent = nullptr;
Present1Fn g_OrigPresent1 = nullptr;

void DrawD3DPageBadge(IDXGISwapChain* swapChain, int32_t page, int32_t page2Rows) {
    if (!swapChain) return;
    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer))) || !backBuffer) {
        return;
    }
    D3D11_TEXTURE2D_DESC desc = {};
    backBuffer->GetDesc(&desc);

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11DeviceContext1* ctx1 = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;

    if (SUCCEEDED(swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) && device) {
        device->GetImmediateContext(&ctx);
        if (ctx && SUCCEEDED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))) && ctx1) {
            if (SUCCEEDED(device->CreateRenderTargetView(backBuffer, nullptr, &rtv)) && rtv) {
                const float scale = (desc.Height > 0) ? (static_cast<float>(desc.Height) / 1080.0f) : 1.0f;
                const LONG px = (std::max)(2L, static_cast<LONG>(2.0f * scale + 0.5f));
                const LONG bx = static_cast<LONG>(static_cast<float>(desc.Width) * 0.616f);
                const LONG by = static_cast<LONG>(static_cast<float>(desc.Height) * 0.348f);
                const bool p2 = (page == 1);

                const float lightColor[4] = {0.84f, 0.84f, 0.82f, 1.0f};
                const float dimColor[4] = {0.46f, 0.46f, 0.46f, 1.0f};

                // Two minimal page indicator dots on the left
                D3D11_RECT dot1 = {bx, by + px * 2, bx + px * 3, by + px * 5};
                D3D11_RECT dot2 = {bx + px * 5, by + px * 2, bx + px * 8, by + px * 5};
                ctx1->ClearView(rtv, p2 ? dimColor : lightColor, &dot1, 1);
                ctx1->ClearView(rtv, p2 ? lightColor : dimColor, &dot2, 1);

                // Slim 4x7 dot-matrix glyphs for '1', '2', '/'
                static constexpr uint8_t kGlyph1[7] = {0b0010, 0b0110, 0b0010, 0b0010, 0b0010, 0b0010, 0b0111};
                static constexpr uint8_t kGlyph2[7] = {0b0110, 0b1001, 0b0001, 0b0010, 0b0100, 0b1000, 0b1111};
                static constexpr uint8_t kGlyphSlash[7] = {0b0001, 0b0001, 0b0010, 0b0010, 0b0100, 0b1000, 0b1000};

                const uint8_t* glyphs[3] = {p2 ? kGlyph2 : kGlyph1, kGlyphSlash, kGlyph2};
                D3D11_RECT lightRects[64] = {};
                D3D11_RECT dimRects[64] = {};
                UINT lightCount = 0;
                UINT dimCount = 0;
                const LONG gx0 = bx + px * 12;
                for (int g = 0; g < 3; ++g) {
                    const LONG ox = gx0 + g * px * 6;
                    const bool isLight = (g == 0);
                    for (int r = 0; r < 7; ++r) {
                        for (int c = 0; c < 4; ++c) {
                            if (glyphs[g][r] & (1 << (3 - c))) {
                                D3D11_RECT rc = {ox + c * px, by + r * px, ox + (c + 1) * px, by + (r + 1) * px};
                                if (isLight && lightCount < 64) {
                                    lightRects[lightCount++] = rc;
                                } else if (!isLight && dimCount < 64) {
                                    dimRects[dimCount++] = rc;
                                }
                            }
                        }
                    }
                }
                if (lightCount > 0) ctx1->ClearView(rtv, lightColor, lightRects, lightCount);
                if (dimCount > 0) ctx1->ClearView(rtv, dimColor, dimRects, dimCount);
            }
        }
    }

    if (rtv) rtv->Release();
    if (ctx1) ctx1->Release();
    if (ctx) ctx->Release();
    if (device) device->Release();
    backBuffer->Release();
}

void DrawD3DContainerArrows(IDXGISwapChain* swapChain, int32_t page) {
    if (!swapChain) return;
    ID3D11Texture2D* backBuffer = nullptr;
    if (FAILED(swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&backBuffer))) || !backBuffer) {
        return;
    }
    D3D11_TEXTURE2D_DESC desc = {};
    backBuffer->GetDesc(&desc);

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11DeviceContext1* ctx1 = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;

    if (SUCCEEDED(swapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&device))) && device) {
        device->GetImmediateContext(&ctx);
        if (ctx && SUCCEEDED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))) && ctx1) {
            if (SUCCEEDED(device->CreateRenderTargetView(backBuffer, nullptr, &rtv)) && rtv) {
                const float scale = (desc.Height > 0) ? (static_cast<float>(desc.Height) / 1080.0f) : 1.0f;
                const LONG px = (std::max)(5L, static_cast<LONG>(5.5f * scale + 0.5f));
                const LONG cy = static_cast<LONG>(static_cast<float>(desc.Height) * 0.715f);
                const LONG lx = static_cast<LONG>(static_cast<float>(desc.Width) * 0.140f);
                const LONG rx = static_cast<LONG>(static_cast<float>(desc.Width) * 0.655f);

                const float shadowColor[4] = {0.10f, 0.08f, 0.06f, 1.0f};
                const float arrowColor[4] = {1.00f, 0.90f, 0.55f, 1.0f};
                const float dimColor[4] = {0.46f, 0.46f, 0.46f, 1.0f};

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
                if (fgCount > 0) ctx1->ClearView(rtv, arrowColor, fgRects, fgCount);

                // Compact page indicator (1/2 or 2/2) above the right arrow
                const LONG ppx = (std::max)(4L, static_cast<LONG>(4.0f * scale + 0.5f));
                const LONG gx0 = rx - ppx * 8;
                const LONG gy0 = cy - halfH - ppx * 9;
                static constexpr uint8_t kGlyph1[7] = {0b0010, 0b0110, 0b0010, 0b0010, 0b0010, 0b0010, 0b0111};
                static constexpr uint8_t kGlyph2[7] = {0b0110, 0b1001, 0b0001, 0b0010, 0b0100, 0b1000, 0b1111};
                static constexpr uint8_t kGlyphSlash[7] = {0b0001, 0b0001, 0b0010, 0b0010, 0b0100, 0b1000, 0b1000};
                const bool p2 = (page == 1);
                const uint8_t* glyphs[3] = {p2 ? kGlyph2 : kGlyph1, kGlyphSlash, kGlyph2};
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
                if (pLightCount > 0) ctx1->ClearView(rtv, arrowColor, pLight, pLightCount);
                if (pDimCount > 0) ctx1->ClearView(rtv, dimColor, pDim, pDimCount);
            }
        }
    }

    if (rtv) rtv->Release();
    if (ctx1) ctx1->Release();
    if (ctx) ctx->Release();
    if (device) device->Release();
    backBuffer->Release();
}

void DrawOverlayIfActive(IDXGISwapChain* swapChain) {
    if (g_InGame && g_ActiveInvUI != nullptr) {
        uint8_t* live = LiveSaveData();
        const int32_t level = live ? GetExtraUnlockLevel(live) : 0;
        if (level > 0) {
            if (g_ActiveInvIsContainer) {
                DrawD3DContainerArrows(swapChain, g_CurrentPage);
            } else if (g_ActiveMainMenu != nullptr) {
                DrawD3DPageBadge(swapChain, g_CurrentPage, (std::min)(level, 3));
            }
        }
    }
}

HRESULT __stdcall Detour_Present(IDXGISwapChain* swapChain, UINT syncInterval, UINT flags) {
    DrawOverlayIfActive(swapChain);
    for (const auto& b : g_Bridges) {
        if (b.on_present) b.on_present(swapChain);
    }
    return g_OrigPresent ? g_OrigPresent(swapChain, syncInterval, flags) : S_OK;
}

HRESULT __stdcall Detour_Present1(IDXGISwapChain1* swapChain, UINT syncInterval, UINT presentFlags, const DXGI_PRESENT_PARAMETERS* pPresentParameters) {
    DrawOverlayIfActive(swapChain);
    for (const auto& b : g_Bridges) {
        if (b.on_present) b.on_present(swapChain);
    }
    return g_OrigPresent1 ? g_OrigPresent1(swapChain, syncInterval, presentFlags, pPresentParameters) : S_OK;
}

void InstallPresentHook(const CanopyApi* api) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"ExtraBackpackDummyDX";
    RegisterClassW(&wc);
    HWND dummy = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);
    if (!dummy) return;

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 1;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = dummy;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* sc = nullptr;
    ID3D11Device* dev = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    const D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &fl, 1, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
    if (FAILED(hr)) {
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &fl, 1, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, &ctx);
    }
    if (SUCCEEDED(hr) && sc) {
        void** vtable = *reinterpret_cast<void***>(sc);
        if (vtable && vtable[8]) {
            if (api->CreateHook(g_Mod, vtable[8], reinterpret_cast<void*>(&Detour_Present), reinterpret_cast<void**>(&g_OrigPresent))) {
                api->Log(g_Mod, "DXGI Present page-badge hook installed.");
            }
        }
        IDXGISwapChain1* sc1 = nullptr;
        if (SUCCEEDED(sc->QueryInterface(__uuidof(IDXGISwapChain1), reinterpret_cast<void**>(&sc1))) && sc1) {
            void** vtable1 = *reinterpret_cast<void***>(sc1);
            if (vtable1 && vtable1[22]) {
                if (api->CreateHook(g_Mod, vtable1[22], reinterpret_cast<void*>(&Detour_Present1), reinterpret_cast<void**>(&g_OrigPresent1))) {
                    api->Log(g_Mod, "DXGI Present1 page-badge hook installed.");
                }
            }
            sc1->Release();
        }
    }
    if (ctx) ctx->Release();
    if (dev) dev->Release();
    if (sc) sc->Release();
    DestroyWindow(dummy);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
}

void __fastcall Detour_HudSelectSlot(void* hud, int32_t newSlotIndex) {
    if (hud) {
        g_ActiveHudUI = hud;
    }
    if (g_OrigHudSelectSlot) {
        g_OrigHudSelectSlot(hud, newSlotIndex);
    }
}

bool IsRowNonEmpty(uint8_t* saveData, int32_t globalRow) {
    const int32_t page = globalRow / 3;
    const int32_t localRow = globalRow % 3;
    for (int32_t c = 0; c < 10; ++c) {
        const int32_t idx = localRow * 10 + c;
        uint8_t* item = (page == g_CurrentPage) ? *InventorySlot(saveData, idx) : g_HiddenSlots[idx];
        if (item != nullptr) return true;
    }
    return false;
}

void SwapSaveDataWithHiddenRaw(uint8_t* saveData) {
    if (!saveData) return;
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        uint8_t** s = InventorySlot(saveData, i);
        uint8_t* tmp = *s;
        *s = g_HiddenSlots[i];
        g_HiddenSlots[i] = tmp;
    }
}

int32_t __fastcall Detour_AddInventoryItem(uint8_t* saveData, uint8_t** status, uint32_t* slot, uint8_t dryRun) {
    int32_t remainder = g_OrigAddInventoryItem ? g_OrigAddInventoryItem(saveData, status, slot, dryRun) : 0;
    if (remainder <= 0 || !saveData || !status || !*status || g_ActiveMainMenu != nullptr || GetExtraUnlockLevel(saveData) <= 0) {
        return remainder;
    }
    SwapSaveDataWithHiddenRaw(saveData);
    const int32_t origCount = ReadAt<int32_t>(*status, kItemStatusCount);
    if (dryRun == 0 && remainder < origCount) {
        WriteAt<int32_t>(*status, kItemStatusCount, remainder);
    }
    uint32_t dummySlot = 0;
    const int32_t rem2 = g_OrigAddInventoryItem(saveData, status, slot ? slot : &dummySlot, dryRun);
    if (dryRun == 0 && remainder < origCount && *status) {
        WriteAt<int32_t>(*status, kItemStatusCount, origCount);
    }
    SwapSaveDataWithHiddenRaw(saveData);
    return rem2;
}

bool __fastcall Detour_CanCook(void* self, uint64_t recipeId) {
    bool ok = g_OrigCanCook ? g_OrigCanCook(self, recipeId) : false;
    if (ok || g_InCrossPageCheck) return ok;
    uint8_t* live = LiveSaveData();
    if (!live || GetExtraUnlockLevel(live) <= 0) return false;
    g_InCrossPageCheck = true;
    SwapSaveDataWithHiddenRaw(live);
    ok = g_OrigCanCook(self, recipeId);
    SwapSaveDataWithHiddenRaw(live);
    g_InCrossPageCheck = false;
    return ok;
}

bool __fastcall Detour_CanCraftTable(void* self, uint64_t recipeId) {
    bool ok = g_OrigCanCraftTable ? g_OrigCanCraftTable(self, recipeId) : false;
    if (ok || g_InCrossPageCheck) return ok;
    uint8_t* live = LiveSaveData();
    if (!live || GetExtraUnlockLevel(live) <= 0) return false;
    g_InCrossPageCheck = true;
    SwapSaveDataWithHiddenRaw(live);
    ok = g_OrigCanCraftTable(self, recipeId);
    SwapSaveDataWithHiddenRaw(live);
    g_InCrossPageCheck = false;
    return ok;
}

bool __fastcall Detour_RemoveInventoryItem(uint8_t* saveData, void* outList, uint32_t arg3, uint8_t arg4, int32_t count, int32_t arg6, void* arg7, void* arg8) {
    bool ok = g_OrigRemoveInventoryItem ? g_OrigRemoveInventoryItem(saveData, outList, arg3, arg4, count, arg6, arg7, arg8) : false;
    if (ok || g_InCrossPageCheck || !saveData || g_ActiveMainMenu != nullptr || GetExtraUnlockLevel(saveData) <= 0) {
        return ok;
    }
    g_InCrossPageCheck = true;
    SwapSaveDataWithHiddenRaw(saveData);
    ok = g_OrigRemoveInventoryItem(saveData, outList, arg3, arg4, count, arg6, arg7, arg8);
    SwapSaveDataWithHiddenRaw(saveData);
    g_InCrossPageCheck = false;
    return ok;
}

int32_t __fastcall Detour_GetItemCountById(uint8_t* saveData, uint64_t itemId, void* extraStorageList) {
    int32_t total = g_OrigGetItemCountById ? g_OrigGetItemCountById(saveData, itemId, extraStorageList) : 0;
    if (!saveData || GetExtraUnlockLevel(saveData) <= 0) return total;
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        uint8_t* item = g_HiddenSlots[i];
        if (!item) continue;
        uint8_t* dataHolder = ReadAt<uint8_t*>(item, kItemStatusData);
        uint8_t* rec = dataHolder ? ReadAt<uint8_t*>(dataHolder, 0) : nullptr;
        if (rec && ReadAt<uint64_t>(rec, kItemRecordId) == itemId) {
            total += ReadAt<int32_t>(item, kItemStatusCount);
        }
    }
    return total;
}

int32_t __fastcall Detour_GetItemCountByTag(uint8_t* saveData, uint64_t tagBit, void* extraStorageList) {
    int32_t total = g_OrigGetItemCountByTag ? g_OrigGetItemCountByTag(saveData, tagBit, extraStorageList) : 0;
    if (!saveData || GetExtraUnlockLevel(saveData) <= 0) return total;
    const int64_t wordIdx = static_cast<int64_t>(static_cast<int32_t>(tagBit)) >> 6;
    const uint64_t mask = 1ULL << (tagBit & 63U);
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        uint8_t* item = g_HiddenSlots[i];
        if (item && (ReadAt<uint64_t>(item, 0x248 + static_cast<size_t>(wordIdx) * 8) & mask) != 0) {
            total += ReadAt<int32_t>(item, kItemStatusCount);
        }
    }
    return total;
}

bool __fastcall Detour_CanAddInventoryItem(uint8_t* saveData, uint64_t itemId, int32_t count) {
    bool ok = g_OrigCanAddInventoryItem ? g_OrigCanAddInventoryItem(saveData, itemId, count) : false;
    if (ok || g_InCrossPageCheck || !saveData || GetExtraUnlockLevel(saveData) <= 0) {
        return ok;
    }
    g_InCrossPageCheck = true;
    SwapSaveDataWithHiddenRaw(saveData);
    ok = g_OrigCanAddInventoryItem(saveData, itemId, count);
    SwapSaveDataWithHiddenRaw(saveData);
    g_InCrossPageCheck = false;
    return ok;
}

uint8_t** __fastcall Detour_FindItemByCategory(uint8_t* saveData, uint8_t** outPtr, uint64_t category) {
    uint8_t** ret = g_OrigFindItemByCategory ? g_OrigFindItemByCategory(saveData, outPtr, category) : outPtr;
    if (outPtr && *outPtr == nullptr && saveData && GetExtraUnlockLevel(saveData) > 0) {
        for (int32_t i = 0; i < kInventorySlots; ++i) {
            uint8_t* item = g_HiddenSlots[i];
            if (!item) continue;
            uint8_t* dataHolder = ReadAt<uint8_t*>(item, kItemStatusData);
            uint8_t* rec = dataHolder ? ReadAt<uint8_t*>(dataHolder, 0) : nullptr;
            if (rec && ReadAt<uint64_t>(rec, 0x230) == category) {
                InterlockedIncrement(reinterpret_cast<volatile LONG*>(item + 8));
                *outPtr = item;
                break;
            }
        }
    }
    return ret;
}

uint8_t** __fastcall Detour_FindToolByType(uint8_t* saveData, uint8_t** outPtr, uint32_t toolType) {
    uint8_t** ret = g_OrigFindToolByType ? g_OrigFindToolByType(saveData, outPtr, toolType) : outPtr;
    if (outPtr && *outPtr == nullptr && saveData && GetExtraUnlockLevel(saveData) > 0) {
        for (int32_t i = 0; i < kInventorySlots; ++i) {
            uint8_t* item = g_HiddenSlots[i];
            if (!item) continue;
            uint8_t* dataHolder = ReadAt<uint8_t*>(item, kItemStatusData);
            uint8_t* rec = dataHolder ? ReadAt<uint8_t*>(dataHolder, 0) : nullptr;
            if (rec && ReadAt<uint64_t>(rec, 0x230) == 0x438ULL && ReadAt<uint32_t>(rec, 0x238) == toolType) {
                InterlockedIncrement(reinterpret_cast<volatile LONG*>(item + 8));
                *outPtr = item;
                break;
            }
        }
    }
    return ret;
}

bool __fastcall Detour_BundleUpdateSelectable(void* self, uint8_t** targetItemPtr, bool resetOthers) {
    const bool ok = g_OrigBundleUpdateSelectable ? g_OrigBundleUpdateSelectable(self, targetItemPtr, resetOthers) : false;
    if (targetItemPtr && *targetItemPtr) {
        uint8_t* dataHolder = ReadAt<uint8_t*>(*targetItemPtr, kItemStatusData);
        uint8_t* rec = dataHolder ? ReadAt<uint8_t*>(dataHolder, 0) : nullptr;
        if (rec) {
            g_ActiveBundleHasFilter = true;
            g_ActiveBundleTargetId = ReadAt<uint64_t>(rec, kItemRecordId);
            g_ActiveBundleTargetRank = ReadAt<int32_t>(*targetItemPtr, kItemStatusRank);
        }
    }
    return ok;
}

void PrepareHudScrollTarget(void* hud, int32_t dir) {
    if (!hud) return;
    g_ActiveHudUI = hud;
    if (ReadAt<uint8_t>(hud, kHudIsScrollingOffset) != 0) return;
    uint8_t* live = LiveSaveData();
    if (!live || g_ActiveMainMenu) return;

    const int32_t oldSlot = ReadAt<int32_t>(live, kSaveDataHudSlot);
    if (oldSlot < 0 || oldSlot >= kInventorySlots) return;
    const int32_t oldRow = oldSlot / 10;
    const int32_t col = oldSlot % 10;
    const int32_t level = GetExtraUnlockLevel(live);
    const int32_t page2Rows = (std::min)(level, 3);
    const int32_t totalRows = 3 + page2Rows;
    const int32_t curGlobalRow = (page2Rows > 0) ? (g_CurrentPage * 3 + oldRow) : oldRow;

    int32_t targetGlobalRow = (curGlobalRow + dir + totalRows) % totalRows;
    if (g_Api && g_Api->GetSetting(g_SkipEmptyHudRows, 1) != 0) {
        for (int32_t step = 1; step < totalRows; ++step) {
            const int32_t cand = (curGlobalRow + dir * step + totalRows * 2) % totalRows;
            if (IsRowNonEmpty(live, cand)) {
                targetGlobalRow = cand;
                break;
            }
        }
    }

    const int32_t targetPage = (targetGlobalRow >= 3) ? 1 : 0;
    const int32_t targetLocalRow = (targetPage == 0) ? targetGlobalRow : (targetGlobalRow - 3);
    if (targetPage != g_CurrentPage) {
        SwitchToPage(live, targetPage, level);
    }
    const int32_t pageRows = (targetPage == 0) ? 3 : page2Rows;
    const int32_t preRow = (targetLocalRow - dir + pageRows) % pageRows;
    if (preRow != oldRow) {
        WriteAt<int32_t>(live, kSaveDataHudSlot, preRow * 10 + col);
    }
}

void __fastcall Detour_HudScrollDown(void* hud) {
    PrepareHudScrollTarget(hud, +1);
    if (g_OrigHudScrollDown) {
        g_OrigHudScrollDown(hud);
    }
}

void __fastcall Detour_HudScrollUp(void* hud) {
    PrepareHudScrollTarget(hud, -1);
    if (g_OrigHudScrollUp) {
        g_OrigHudScrollUp(hud);
    }
}

void* __fastcall Detour_SlotDataCtor(void* self, void* a2, void* a3, void* a4) {
    void* ret = g_OrigSlotDataCtor ? g_OrigSlotDataCtor(self, a2, a3, a4) : self;
    if (g_RecordingPlayerInvSlots && self != nullptr) {
        g_PlayerInvSlotDataList.push_back(self);
    }
    for (const auto& b : g_Bridges) {
        if (b.on_slot_data_ctor) b.on_slot_data_ctor(self);
    }
    return ret;
}

void* __fastcall Detour_GenericInvInit(void* ui, void* layout, void* vec, void* cfg) {
    g_SuppressSlotFocus = true;
    bool isContainerPlayerInvPre = false;
    if (layout && vec && (reinterpret_cast<uintptr_t>(vec) - reinterpret_cast<uintptr_t>(layout)) != (kMainMenuVecBeginOffset - kMainMenuLayoutOffset)) {
        uint8_t* begin = ReadAt<uint8_t*>(vec, 0);
        uint8_t* end = ReadAt<uint8_t*>(vec, 8);
        if (begin && end > begin && ((end - begin) % kSlotEntrySize) == 0) {
            const size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
            if (total == 10 || total == 20 || total == 30) {
                uint8_t* live = LiveSaveData();
                if (live) {
                    isContainerPlayerInvPre = true;
                    for (size_t i = 0; i < total; ++i) {
                        if (*reinterpret_cast<uint8_t**>(begin + i * kSlotEntrySize) != *InventorySlot(live, static_cast<int32_t>(i))) {
                            isContainerPlayerInvPre = false;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (isContainerPlayerInvPre) {
        g_PlayerInvSlotDataList.clear();
        g_RecordingPlayerInvSlots = true;
    }
    for (const auto& b : g_Bridges) {
        if (b.on_generic_inv_init_pre) b.on_generic_inv_init_pre(ui, layout, vec, cfg);
    }
    void* ret = g_OrigGenericInvInit ? g_OrigGenericInvInit(ui, layout, vec, cfg) : nullptr;
    g_RecordingPlayerInvSlots = false;
    g_SuppressSlotFocus = false;
    for (const auto& b : g_Bridges) {
        if (b.on_generic_inv_init_post) b.on_generic_inv_init_post(ui, layout, vec, cfg);
    }
    if (layout && vec) {
        if ((reinterpret_cast<uintptr_t>(vec) - reinterpret_cast<uintptr_t>(layout)) == (kMainMenuVecBeginOffset - kMainMenuLayoutOffset)) {
            g_ActiveMainMenu = static_cast<uint8_t*>(layout) - kMainMenuLayoutOffset;
            g_ActiveInvUI = ui;
            g_ActiveInvLayout = layout;
            g_ActiveInvVec = vec;
            g_ActiveInvIsContainer = false;
    g_ActiveContainerUpperUI = nullptr;
    g_ContainerFocusInPlayerInv = false;
            g_CurrentCursorSlot = -1;
            g_PrevFrameCursorSlot = -1;
            g_PendingRestoreHeldIcon = false;
        } else {
            uint8_t* begin = ReadAt<uint8_t*>(vec, 0);
            uint8_t* end = ReadAt<uint8_t*>(vec, 8);
            if (begin && end > begin && ((end - begin) % kSlotEntrySize) == 0) {
                const size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
                if (total == 10 || total == 20 || total == 30) {
                    uint8_t* live = LiveSaveData();
                    if (live) {
                        size_t mismatches = 0;
                        for (size_t i = 0; i < total; ++i) {
                            uint8_t* entryItem = *reinterpret_cast<uint8_t**>(begin + i * kSlotEntrySize);
                            uint8_t* saveItem = *InventorySlot(live, static_cast<int32_t>(i));
                            if (entryItem != saveItem) {
                                ++mismatches;
                            }
                        }
                        if (mismatches == 0) {
                            g_ActiveMainMenu = nullptr;
                            g_ActiveInvUI = ui;
                            g_ActiveInvLayout = layout;
                            g_ActiveInvVec = vec;
                            g_ActiveInvAncestors[0] = ui;
                            g_ActiveInvAncestors[1] = nullptr;
                            g_ActiveInvAncestors[2] = nullptr;
                            g_ActiveInvAncestors[3] = nullptr;
                            {
                                const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
                                using HasChildFn = bool(__fastcall*)(void* obj, int32_t key);
                                using GetChildFn = void**(__fastcall*)(void* obj, void** outPtr, int32_t key);
                                auto hasChild = reinterpret_cast<HasChildFn>(base + 0x7D01E0);
                                auto getChild = reinterpret_cast<GetChildFn>(base + 0x7D0110);
                                if (hasChild(ui, 4)) {
                                    void* tmp4 = nullptr;
                                    void** p4 = getChild(ui, &tmp4, 4);
                                    void* c4 = p4 ? *p4 : nullptr;
                                    g_ActiveInvAncestors[1] = c4;
                                    if (c4 && hasChild(c4, 7)) {
                                        void* tmp7 = nullptr;
                                        void** p7 = getChild(c4, &tmp7, 7);
                                        void* c7 = p7 ? *p7 : nullptr;
                                        g_ActiveInvAncestors[2] = c7;
                                        if (c7) {
                                            void* grid = ReadAt<void*>(c7, 0x20);
                                            g_ActiveInvAncestors[3] = grid ? ReadAt<void*>(grid, 0x10) : nullptr;
                                        }
                                    }
                                }
                            }
                            g_ActiveInvIsContainer = true;
                            g_ContainerFocusInPlayerInv = (g_ActiveContainerUpperUI == nullptr);
                            g_CurrentCursorSlot = -1;
                            g_PrevFrameCursorSlot = -1;
                            g_PendingRestoreHeldIcon = false;
                            if (g_Api) {
                                g_Api->Log(g_Mod, "Container player-inventory UI detected.");
                            }
                        } else {
                            g_ActiveContainerUpperUI = ui;
                            if (g_Api) {
                                char msg[160];
                                std::snprintf(msg, sizeof(msg), "GenericInvInit non-matching 10/20/30 panel: total=%zu mismatches=%zu ui=%p", total, mismatches, ui);
                                g_Api->Log(g_Mod, msg);
                            }
                        }
                    }
                }
            }
        }
    }
    return ret;
}

void __fastcall Detour_MainMenuClose(void* menu) {
    if (menu && menu == g_ActiveMainMenu) {
        ClearActiveInventoryUI();
    }
    if (g_OrigMainMenuClose) {
        g_OrigMainMenuClose(menu);
    }
}

void __fastcall Detour_MainMenuSlotFocus(void* capturePtr, void* slotWidget) {
    if (slotWidget) {
        uint8_t* p1 = ReadAt<uint8_t*>(slotWidget, 0x270);
        uint8_t* p2 = p1 ? ReadAt<uint8_t*>(p1, 0x10) : nullptr;
        if (p2) {
            const int32_t idx = ReadAt<int32_t>(p2, 0x10);
            if (idx >= 0 && idx < kInventorySlots) {
                g_CurrentCursorSlot = idx;
            }
        }
    }
    if (g_OrigMainMenuSlotFocus) {
        g_OrigMainMenuSlotFocus(capturePtr, slotWidget);
    }
}

bool IsInvPtr(void* p) {
    if (!p) return false;
    const uintptr_t addr = reinterpret_cast<uintptr_t>(p);
    auto inRange = [&](void* base) {
        if (!base) return false;
        const uintptr_t b = reinterpret_cast<uintptr_t>(base);
        return addr >= b && (addr - b) < 0x400ULL;
    };
    return inRange(g_ActiveInvUI) || inRange(g_ActiveInvLayout) || inRange(g_ActiveInvVec);
}

bool IsSlotOwnedByUI(void* slotData, void* /*targetUI*/) {
    if (!slotData || !g_ActiveInvUI) return false;
    uint8_t* vecBegin = ReadAt<uint8_t*>(slotData, 0x160);
    uint8_t* vecEnd = ReadAt<uint8_t*>(slotData, 0x168);
    if (!vecBegin || !vecEnd || vecEnd <= vecBegin || ((vecEnd - vecBegin) % 0x40) != 0) {
        return false;
    }
    const size_t count = (std::min)(static_cast<size_t>(vecEnd - vecBegin) / 0x40, static_cast<size_t>(16));
    for (size_t i = 0; i < count; ++i) {
        uint8_t* entry = vecBegin + i * 0x40;
        uint8_t* impl = ReadAt<uint8_t*>(entry, 0x38);
        if (impl) {
            for (size_t off = 0x08; off <= 0x38; off += 8) {
                if (IsInvPtr(ReadAt<void*>(impl, off))) return true;
            }
        }
        for (size_t off = 0x08; off <= 0x30; off += 8) {
            if (IsInvPtr(ReadAt<void*>(entry, off))) return true;
        }
    }
    return false;
}

void __fastcall Detour_GenericInvSlotFocus(void* slotData, void* a2, void* a3, void* a4) {
    if (!g_SuppressSlotFocus && g_ActiveInvIsContainer && g_ActiveInvUI != nullptr && slotData != nullptr) {
        const bool isPlayerInv = std::find(g_PlayerInvSlotDataList.begin(), g_PlayerInvSlotDataList.end(), slotData) != g_PlayerInvSlotDataList.end();
        if (!isPlayerInv) {
            g_ContainerFocusInPlayerInv = false;
            g_UnfocusedThisFrame = false;
        } else {
            const int32_t idx = ReadAt<int32_t>(slotData, 0x10);
            if (idx >= 0 && idx < kInventorySlots) {
                g_ContainerFocusInPlayerInv = true;
                g_CurrentCursorSlot = idx;
                g_UnfocusedThisFrame = true;
            }
        }
    }
    if (g_OrigGenericInvSlotFocus) {
        g_OrigGenericInvSlotFocus(slotData, a2, a3, a4);
    }
    for (const auto& b : g_Bridges) {
        if (b.on_generic_inv_slot_focus) b.on_generic_inv_slot_focus(slotData);
    }
}

bool SwitchToPage(uint8_t* saveData, int32_t targetPage, int32_t /*unlockLevel*/, bool forceSaveData) {
    if (!saveData || g_CurrentPage == targetPage) return false;
    if (!SwapInventoryWithHidden(saveData, forceSaveData)) return false;
    g_CurrentPage = (targetPage == 1) ? 1 : 0;
    return true;
}

void SaveHiddenPageToSidecar() {
    if (!g_Api) return;
    g_Api->SetSaveInt(g_Mod, "row4_unlocked", g_SidecarRow4Unlocked ? 1 : 0);
    g_Api->SetSaveInt(g_Mod, "row5_unlocked", g_SidecarRow5Unlocked ? 1 : 0);
    g_Api->SetSaveInt(g_Mod, "row6_unlocked", g_SidecarRow6Unlocked ? 1 : 0);
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        char key[32];
        std::snprintf(key, sizeof(key), "p2_%d", i);
        uint64_t id = 0;
        if (g_HiddenSlots[i] && StatusItemId(g_HiddenSlots[i], id)) {
            const int32_t count = ReadAt<int32_t>(g_HiddenSlots[i], kItemStatusCount);
            const int32_t rank = ReadAt<int32_t>(g_HiddenSlots[i], kItemStatusRank);
            char val[64];
            std::snprintf(val, sizeof(val), "%llu,%d,%d", static_cast<unsigned long long>(id), count, rank);
            g_Api->SetSaveString(g_Mod, key, val);
        } else {
            g_Api->DeleteSaveValue(g_Mod, key);
        }
    }
}

void CreateHiddenSlotFromTuple(uint8_t* saveData, int32_t index, unsigned long long id, int32_t count, int32_t rank) {
    if (!saveData || !g_ItemStatusCtor || index < 0 || index >= kInventorySlots || id == 0) return;
    uint8_t* status = static_cast<uint8_t*>(HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, kItemStatusSize));
    if (!status) return;
    g_ItemStatusCtor(status, saveData, static_cast<uint64_t>(id));
    const int32_t curRef = ReadAt<int32_t>(status, 8);
    WriteAt<int32_t>(status, 8, curRef + 2);
    WriteAt<int32_t>(status, kItemStatusCount, count > 0 ? count : 1);
    WriteAt<int32_t>(status, kItemStatusRank, rank);
    WriteAt<uint16_t>(status, kItemStatusState, 0);
    g_HiddenSlots[index] = status;
}

void LoadHiddenPageFromSidecar(uint8_t* saveData) {
    std::memset(g_HiddenSlots, 0, sizeof(g_HiddenSlots));
    g_CurrentPage = 0;
    g_SidecarRow4Unlocked = false;
    g_SidecarRow5Unlocked = false;
    g_SidecarRow6Unlocked = false;
    if (!saveData || !g_ItemStatusCtor || !g_Api) return;

    g_SidecarRow4Unlocked = (g_Api->GetSaveInt(g_Mod, "row4_unlocked", 0) != 0);
    g_SidecarRow5Unlocked = (g_Api->GetSaveInt(g_Mod, "row5_unlocked", 0) != 0);
    g_SidecarRow6Unlocked = (g_Api->GetSaveInt(g_Mod, "row6_unlocked", 0) != 0);
    for (int32_t i = 0; i < kInventorySlots; ++i) {
        char key[32];
        std::snprintf(key, sizeof(key), "p2_%d", i);
        char buf[128] = {};
        if (g_Api->GetSaveString(g_Mod, key, buf, sizeof(buf)) && buf[0] != '\0') {
            unsigned long long id = 0;
            int32_t count = 1;
            int32_t rank = 0;
            if (sscanf_s(buf, "%llu,%d,%d", &id, &count, &rank) >= 1 && id != 0) {
                CreateHiddenSlotFromTuple(saveData, i, id, count, rank);
            }
        }
    }
}

void __fastcall Detour_PrepareForSave(void* task) {
    uint8_t* live = LiveSaveData();
    if (live && g_CurrentPage == 1) {
        SwitchToPage(live, 0, 0, true);
        g_RestorePage2AfterSave = true;
    } else {
        g_RestorePage2AfterSave = false;
    }
    SaveHiddenPageToSidecar();
    for (const auto& b : g_Bridges) {
        if (b.on_prepare_for_save) b.on_prepare_for_save(task);
    }
    if (g_OrigPrepareForSave) {
        g_OrigPrepareForSave(task);
    }
}

bool __fastcall Detour_SerializeSave(void* task) {
    const bool ok = g_OrigSerializeSave ? g_OrigSerializeSave(task) : false;
    for (const auto& b : g_Bridges) {
        if (b.on_serialize_save_post) b.on_serialize_save_post(task, ok);
    }
    if (g_RestorePage2AfterSave) {
        g_RestorePage2AfterSave = false;
        uint8_t* live = LiveSaveData();
        if (live) {
            SwitchToPage(live, 1, GetExtraUnlockLevel(live), true);
        }
    }
    return ok;
}

void OnUnlockRow4Button(void*) {
    g_SidecarRow4Unlocked = true;
    SaveHiddenPageToSidecar();
    g_Api->Log(g_Mod, "Row 4 unlocked via Mod Settings.");
}

void OnUnlockRow5Button(void*) {
    g_SidecarRow4Unlocked = true;
    g_SidecarRow5Unlocked = true;
    SaveHiddenPageToSidecar();
    g_Api->Log(g_Mod, "Row 5 unlocked via Mod Settings.");
}

void OnEvent(CanopyEvent event, void*) {
    if (event == CANOPY_EVENT_SAVE_LOADED) {
        g_InGame = true;
        ClearActiveInventoryUI();
        g_ActiveHudUI = nullptr;
        g_PrevHudRow = -1;
        g_PendingSkipDir = 0;
        g_PendingSkipRemaining = 0;
        g_LastFlipMs = 0;
        LoadHiddenPageFromSidecar(LiveSaveData());
    } else if (event == CANOPY_EVENT_FIELD_ENTER) {
        g_InGame = true;
        if (g_ActiveInvIsContainer) {
            ClearActiveInventoryUI();
        }
    } else if (event == CANOPY_EVENT_FIELD_LEAVE) {
        g_ActiveHudUI = nullptr;
        g_PendingSkipDir = 0;
        g_PendingSkipRemaining = 0;
    } else if (event == CANOPY_EVENT_TITLE_SCREEN) {
        g_InGame = false;
        ClearActiveInventoryUI();
        g_ActiveHudUI = nullptr;
        g_PrevHudRow = -1;
        g_PendingSkipDir = 0;
        g_PendingSkipRemaining = 0;
        g_LastFlipMs = 0;
        std::memset(g_HiddenSlots, 0, sizeof(g_HiddenSlots));
        g_CurrentPage = 0;
        g_RestorePage2AfterSave = false;
    }
}

void SortAcrossPages(uint8_t* saveData) {
    if (!g_ActiveMainMenu || !g_ActiveInvUI || !saveData || GetExtraUnlockLevel(saveData) <= 0) return;
    if (ReadAt<uint8_t*>(g_ActiveMainMenu, kMainMenuHeldItemOffset) != nullptr) return;

    uint8_t* begin = ReadAt<uint8_t*>(g_ActiveMainMenu, kMainMenuVecBeginOffset);
    uint8_t* end = ReadAt<uint8_t*>(g_ActiveMainMenu, kMainMenuVecEndOffset);
    if (!begin || end < begin) return;

    const size_t total = static_cast<size_t>(end - begin) / kSlotEntrySize;
    const int32_t count = static_cast<int32_t>((std::min)(total, static_cast<size_t>(kInventorySlots)));

    const int32_t p2Count = (std::min)(GetExtraUnlockLevel(saveData), 3) * 10;
    std::vector<uint8_t*> items;
    items.reserve(static_cast<size_t>(count + p2Count));
    for (int32_t p = 0; p < 2; ++p) {
        const int32_t limit = (p == 0) ? count : p2Count;
        for (int32_t i = 0; i < limit; ++i) {
            uint8_t* item = (p == g_CurrentPage)
                ? *reinterpret_cast<uint8_t**>(begin + static_cast<size_t>(i) * kSlotEntrySize)
                : g_HiddenSlots[i];
            if (item != nullptr) {
                items.push_back(item);
            }
        }
    }

    std::stable_sort(items.begin(), items.end(), [](const uint8_t* a, const uint8_t* b) {
        uint64_t idA = 0, idB = 0;
        StatusItemId(a, idA);
        StatusItemId(b, idB);
        if (idA != idB) return idA < idB;
        const int32_t rankA = ReadAt<int32_t>(a, kItemStatusRank);
        const int32_t rankB = ReadAt<int32_t>(b, kItemStatusRank);
        if (rankA != rankB) return rankA > rankB;
        const int32_t cntA = ReadAt<int32_t>(a, kItemStatusCount);
        const int32_t cntB = ReadAt<int32_t>(b, kItemStatusCount);
        return cntA > cntB;
    });

    size_t sortIdx = 0;
    for (int32_t p = 0; p < 2; ++p) {
        const int32_t limit = (p == 0) ? count : p2Count;
        for (int32_t i = 0; i < limit; ++i) {
            uint8_t* item = (sortIdx < items.size()) ? items[sortIdx++] : nullptr;
            if (p == g_CurrentPage) {
                uint8_t* entry = begin + static_cast<size_t>(i) * kSlotEntrySize;
                *reinterpret_cast<uint8_t**>(entry) = item;
                WriteAt<int32_t>(entry, kSlotEntryChangeTypeOffset, (item != nullptr) ? 1 : 2);
                WriteAt<uint8_t>(entry, kSlotEntryDirtyOffset, 1);
            } else {
                g_HiddenSlots[i] = item;
            }
        }
    }

    if (g_GenericInvRefresh) {
        alignas(8) uint8_t emptyFn[64] = {};
        g_GenericInvRefresh(g_ActiveInvUI, g_ActiveInvLayout, emptyFn);
    }
    if (g_Api) {
        g_Api->Log(g_Mod, "Cross-page sort complete.");
    }
}

void OnFrame(void*) {
    if (!g_InGame) return;

    static bool s_logged_bridges = false;
    if (!s_logged_bridges && g_Api && g_Api->Log) {
        s_logged_bridges = true;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "[ExtraBackpack] OnFrame bridges=%zu on_frame=%p",
                      g_Bridges.size(), g_Bridges.empty() ? nullptr : reinterpret_cast<void*>(g_Bridges[0].on_frame));
        g_Api->Log(g_Mod, buf);
    }

    for (const auto& b : g_Bridges) {
        if (b.on_frame) b.on_frame();
    }

    if (g_ActiveInvIsContainer && g_Api->PlayerInField()) {
        ClearActiveInventoryUI();
    }

    uint8_t* frameSave = LiveSaveData();
    if (frameSave) {
        ProcessPurchasedUpgrades(frameSave);
    }

    if (g_PendingRestoreHeldIcon && g_ActiveMainMenu && g_ActiveInvUI && g_GenericInvShowHeld) {
        g_PendingRestoreHeldIcon = false;
        uint8_t* held = ReadAt<uint8_t*>(g_ActiveMainMenu, kMainMenuHeldItemOffset);
        if (held) {
            InterlockedIncrement(reinterpret_cast<volatile LONG*>(held + 8));
            g_GenericInvShowHeld(g_ActiveInvUI, &held);
        }
    }

    const bool sortHeld = PollControllerStart() || ((GetAsyncKeyState('B') & 0x8000) != 0);
    const bool sortEdge = sortHeld && !g_PrevSortKey;
    g_PrevSortKey = sortHeld;
    if (sortEdge && g_ActiveMainMenu && g_Api->GetSetting(g_CrossPageSort, 1) != 0) {
        SortAcrossPages(LiveSaveData());
    }
    const int32_t key = g_Api->GetSetting(g_SwitchKey, CANOPY_NO_PAD);
    const int32_t btn = g_Api->GetSetting(g_SwitchButton, CANOPY_NO_PAD);
    bool triggered = g_Api->Pressed(key) || g_Api->Pressed(btn);

    bool padDown = false;
    bool padUp = false;
    PollControllerUpDown(padDown, padUp);
    bool padLeft = false;
    bool padRight = false;
    PollControllerLeftRight(padLeft, padRight);

    const bool downHeld = padDown || ((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) || ((GetAsyncKeyState('S') & 0x8000) != 0);
    const bool upHeld = padUp || ((GetAsyncKeyState(VK_UP) & 0x8000) != 0) || ((GetAsyncKeyState('W') & 0x8000) != 0);
    const bool leftHeld = padLeft || ((GetAsyncKeyState(VK_LEFT) & 0x8000) != 0) || ((GetAsyncKeyState('A') & 0x8000) != 0);
    const bool rightHeld = padRight || ((GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0) || ((GetAsyncKeyState('D') & 0x8000) != 0);
    const bool leftEdge = leftHeld && !g_PrevLeftKey;
    const bool rightEdge = rightHeld && !g_PrevRightKey;
    g_PrevDownKey = downHeld;
    g_PrevUpKey = upHeld;
    g_PrevLeftKey = leftHeld;
    g_PrevRightKey = rightHeld;

    const bool unfocusedNow = g_UnfocusedThisFrame;
    g_UnfocusedThisFrame = false;

    bool wheelTriggered = false;
    if (!triggered && g_ActiveInvIsContainer && g_ContainerFocusInPlayerInv && g_ActiveInvUI != nullptr && g_Api->WheelSteps() != 0) {
        triggered = true;
        wheelTriggered = true;
    }

    if (!triggered && g_ActiveMainMenu && g_PrevFrameCursorSlot >= 0 && g_CurrentCursorSlot >= 0) {
        const int32_t prevRow = g_PrevFrameCursorSlot / 10;
        const int32_t curRow = g_CurrentCursorSlot / 10;
        if (downHeld && prevRow == 2 && curRow == 0) {
            triggered = true;
        } else if (upHeld && prevRow == 0 && curRow == 2) {
            triggered = true;
        }
    } else if (!triggered && g_ActiveInvIsContainer && g_ContainerFocusInPlayerInv && unfocusedNow && g_CurrentCursorSlot >= 0 && g_CurrentCursorSlot < kInventorySlots) {
        const int32_t leftCol = g_CurrentCursorSlot % 10;
        if (leftHeld && leftCol == 0) {
            triggered = true;
        } else if (rightHeld && leftCol == 9) {
            triggered = true;
        }
    }
    g_PrevFrameCursorSlot = g_CurrentCursorSlot;

    if (!triggered) return;

    const ULONGLONG now = GetTickCount64();
    const ULONGLONG debounceMs = wheelTriggered ? 120 : 40;
    if (now - g_LastFlipMs < debounceMs) return;
    g_LastFlipMs = now;

    uint8_t* live = LiveSaveData();
    if (!live) {
        g_Api->Log(g_Mod, "Switch pressed, but LiveSaveData() is null.");
        return;
    }

    if (g_CurrentPage == 0) {
        const int32_t level = GetExtraUnlockLevel(live);
        if (level <= 0) {
            g_Api->Log(g_Mod, "Switch pressed: locked (level 0).");
            if (g_Api->PlayerInField()) {
                g_Api->ShowToast(g_Mod, "尚未解锁额外背包，请在模组设置中解锁或开启免费解锁。");
            }
            return;
        }
        SwitchToPage(live, 1, level);
        g_Api->Log(g_Mod, level >= 2 ? "Switched to Page 2 (20 slots)." : "Switched to Page 2 (10 slots).");
        g_Api->Log(g_Mod, "Switch to Page 2 complete.");
    } else {
        SwitchToPage(live, 0, 0);
        g_Api->Log(g_Mod, "Switched to Page 1.");
        g_Api->Log(g_Mod, "Switch to Page 1 complete.");
    }
}

}  // namespace

CANOPY_MOD_MANIFEST(
    "ExtraBackpack", "Extra Backpack (6 Rows)", "RiESA", CANOPY_VERSION(1, 3, 5), 4, nullptr, 0
);

CANOPY_MOD_EXPORT bool CanopyModInit(const CanopyApi* api) {
    if (!api || api->version < 4) return false;
    g_Api = api;

    const CanopyText modName = {
        "Extra Backpack", "Extra Backpack", "Extra Backpack", "Extra Backpack", "額外背包 (5行)", "Extra Backpack", "额外背包 (5行)"
    };
    g_Mod = api->RegisterMod("ExtraBackpack", &modName);
    if (g_Mod == CANOPY_NO_MOD) return false;

    const char* gmSrc = "primary";
    uintptr_t gmInstr = api->FindPattern(kPatGameManager1);
    if (!gmInstr) {
        gmInstr = api->FindPattern(kPatGameManager2);
        gmSrc = gmInstr ? "fallback" : "missing";
    }
    g_GameManagerPtrAddr = ResolveRipDisp32(gmInstr, 3, 7);

    const char* prepSrc = "primary";
    g_PrepareForSaveAddr = api->FindPattern(kPatPrepareForSaveCode);
    if (!g_PrepareForSaveAddr) {
        g_PrepareForSaveAddr = ResolveRipDisp32(api->FindPattern(kPatPrepareForSaveRef), 1, 5);
        prepSrc = g_PrepareForSaveAddr ? "fallback" : "missing";
    }

    g_SerializeSaveAddr = api->FindPattern(kPatSerializeSave);
    const char* serSrc = g_SerializeSaveAddr ? "primary" : "missing";

    const char* ctorSrc = "primary";
    uintptr_t ctorAddr = api->FindPattern(kPatItemStatusCtorCode);
    if (!ctorAddr) {
        ctorAddr = ResolveRipDisp32(api->FindPattern(kPatItemStatusCtorRef), 1, 5);
        ctorSrc = ctorAddr ? "fallback" : "missing";
    }
    g_ItemStatusCtor = reinterpret_cast<ItemStatusCtorFn>(ctorAddr);

    if (!g_GameManagerPtrAddr || !g_PrepareForSaveAddr || !g_SerializeSaveAddr || !g_ItemStatusCtor) {
        char msg[256];
        std::snprintf(
            msg, sizeof(msg),
            "Pattern scan failed (GM=%s, Prep=%s, Ser=%s, Ctor=%s); ExtraBackpack disabled.",
            gmSrc, prepSrc, serSrc, ctorSrc
        );
        api->Log(g_Mod, msg);
        return false;
    }

    {
        char msg[200];
        if (std::strcmp(gmSrc, "primary") == 0 && std::strcmp(prepSrc, "primary") == 0 &&
            std::strcmp(serSrc, "primary") == 0 && std::strcmp(ctorSrc, "primary") == 0) {
            std::snprintf(
                msg, sizeof(msg),
                "Build 0x%08X auto-verified: all addresses and offsets match.",
                api->GameBuild()
            );
        } else {
            std::snprintf(
                msg, sizeof(msg),
                "Build 0x%08X auto-detected with fallback candidates: GM=%s, Prep=%s, Ser=%s, Ctor=%s",
                api->GameBuild(), gmSrc, prepSrc, serSrc, ctorSrc
            );
        }
        api->Log(g_Mod, msg);
    }

    const CanopyText keyLabel = {nullptr, "Page Switch Key", nullptr, nullptr, "背包翻頁按鍵", nullptr, "背包翻页按键"};
    const CanopyText keyHelp = {
        nullptr, "Switch between Backpack Page 1 and Page 2.", nullptr, nullptr, "在主背包與第2頁背包之間切換。", nullptr, "在主背包与第2页背包之间切换。"
    };
    g_SwitchKey = api->AddBinding(g_Mod, "SwitchKey", &keyLabel, &keyHelp, CANOPY_DEVICE_KEYBOARD_MOUSE, kPadF8);

    const CanopyText btnLabel = {nullptr, "Page Switch Button", nullptr, nullptr, "背包翻頁手把按鍵", nullptr, "背包翻页手柄按键"};
    g_SwitchButton = api->AddBinding(g_Mod, "SwitchButton", &btnLabel, &keyHelp, CANOPY_DEVICE_CONTROLLER, CANOPY_NO_PAD);

    const CanopyText skipLabel = {nullptr, "Skip Empty HUD Rows", nullptr, nullptr, "快捷欄跳過空白行", nullptr, "快捷栏跳过空白行"};
    const CanopyText skipHelp = {
        nullptr, "Skip rows with no items when cycling the HUD hotbar.", nullptr, nullptr, "切換右下角快捷欄時自動跳過空行。", nullptr, "切换右下角快捷栏时自动跳过空行。"
    };
    g_SkipEmptyHudRows = api->AddToggle(g_Mod, "SkipEmptyHudRows", &skipLabel, &skipHelp, true);

    const CanopyText sortLabel = {nullptr, "Cross-Page Bag Sort", nullptr, nullptr, "跨頁整理背包", nullptr, "跨页整理背包"};
    const CanopyText sortHelp = {
        nullptr, "Sort both backpack pages together (fill Page 1 first, then Page 2).", nullptr, nullptr, "整理背包時將兩頁視為一頁，優先填滿第1頁再放第2頁。", nullptr, "整理背包时将两页视为一页，优先填满第1页再放第2页。"
    };
    g_CrossPageSort = api->AddToggle(g_Mod, "CrossPageSort", &sortLabel, &sortHelp, true);

    if (!api->CreateHook(g_Mod, reinterpret_cast<void*>(g_PrepareForSaveAddr), reinterpret_cast<void*>(&Detour_PrepareForSave), reinterpret_cast<void**>(&g_OrigPrepareForSave)) ||
        !api->CreateHook(g_Mod, reinterpret_cast<void*>(g_SerializeSaveAddr), reinterpret_cast<void*>(&Detour_SerializeSave), reinterpret_cast<void**>(&g_OrigSerializeSave))) {
        api->Log(g_Mod, "Failed to hook save functions.");
        return false;
    }

    const uintptr_t invInitAddr = ResolveRipDisp32(api->FindPattern(kPatGenericInvInitRef), 23, 27);
    const uintptr_t menuCloseAddr = api->FindPattern(kPatMainMenuClose);
    const uintptr_t refreshAddr = api->FindPattern(kPatGenericInvRefresh);
    g_GenericInvRefresh = reinterpret_cast<GenericInvRefreshFn>(refreshAddr);
    const uintptr_t showHeldAddr = ResolveRipDisp32(api->FindPattern(kPatGenericInvShowHeldRef), 34, 38);
    g_GenericInvShowHeld = reinterpret_cast<GenericInvShowHeldFn>(showHeldAddr);
    if (invInitAddr && menuCloseAddr && refreshAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(invInitAddr), reinterpret_cast<void*>(&Detour_GenericInvInit), reinterpret_cast<void**>(&g_OrigGenericInvInit)) &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(menuCloseAddr), reinterpret_cast<void*>(&Detour_MainMenuClose), reinterpret_cast<void**>(&g_OrigMainMenuClose))) {
        api->Log(g_Mod, "Inventory UI live-refresh hooks installed.");
    } else {
        api->Log(g_Mod, "Inventory UI patterns not matched; falling back to field-only page switch.");
    }

    const uintptr_t slotFocusAddr = api->FindPattern(kPatMainMenuSlotFocus);
    if (slotFocusAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(slotFocusAddr), reinterpret_cast<void*>(&Detour_MainMenuSlotFocus), reinterpret_cast<void**>(&g_OrigMainMenuSlotFocus))) {
        api->Log(g_Mod, "Inventory slot-focus boundary flip hook installed.");
    }

    const uintptr_t genericSlotFocusAddr = api->FindPattern(kPatGenericInvSlotFocus);
    if (genericSlotFocusAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(genericSlotFocusAddr), reinterpret_cast<void*>(&Detour_GenericInvSlotFocus), reinterpret_cast<void**>(&g_OrigGenericInvSlotFocus))) {
        api->Log(g_Mod, "Generic inventory slot-focus hook installed.");
    }
    const uintptr_t slotDataCtorAddr = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)) + 0x7C6930ULL;
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(slotDataCtorAddr), reinterpret_cast<void*>(&Detour_SlotDataCtor), reinterpret_cast<void**>(&g_OrigSlotDataCtor))) {
        api->Log(g_Mod, "SlotData constructor hook installed.");
    }

    const uintptr_t hudSyncAddr = api->FindPattern(kPatHudSyncSlot);
    if (hudSyncAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(hudSyncAddr), reinterpret_cast<void*>(&Detour_HudSyncSlot), reinterpret_cast<void**>(&g_OrigHudSyncSlot))) {
        api->Log(g_Mod, "HUD inventory live-sync hook installed.");
    }

    const uintptr_t hudRefreshAddr = api->FindPattern(kPatHudRefreshAll);
    if (hudRefreshAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(hudRefreshAddr), reinterpret_cast<void*>(&Detour_HudRefreshAll), reinterpret_cast<void**>(&g_OrigHudRefreshAll))) {
        api->Log(g_Mod, "HUD inventory RefreshAll hook installed.");
    }
    const uintptr_t hudSelectAddr = api->FindPattern(kPatHudSelectSlot);
    if (hudSelectAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(hudSelectAddr), reinterpret_cast<void*>(&Detour_HudSelectSlot), reinterpret_cast<void**>(&g_OrigHudSelectSlot))) {
        api->Log(g_Mod, "HUD inventory 6-row wrap hook installed.");
    }
    if (hudSelectAddr &&
        ReadAt<uint8_t>(reinterpret_cast<void*>(hudSelectAddr), 0x7E) == 0xE8 &&
        ReadAt<uint8_t>(reinterpret_cast<void*>(hudSelectAddr), 0x8B) == 0xE8) {
        const uintptr_t scrollDownAddr = ResolveRipDisp32(hudSelectAddr + 0x7E, 1, 5);
        const uintptr_t scrollUpAddr = ResolveRipDisp32(hudSelectAddr + 0x8B, 1, 5);
        if (scrollDownAddr && scrollUpAddr &&
            api->CreateHook(g_Mod, reinterpret_cast<void*>(scrollDownAddr), reinterpret_cast<void*>(&Detour_HudScrollDown), reinterpret_cast<void**>(&g_OrigHudScrollDown)) &&
            api->CreateHook(g_Mod, reinterpret_cast<void*>(scrollUpAddr), reinterpret_cast<void*>(&Detour_HudScrollUp), reinterpret_cast<void**>(&g_OrigHudScrollUp))) {
            api->Log(g_Mod, "HUD ScrollDown/ScrollUp pre-anim hooks installed.");
        }
    }

    const uintptr_t addInvAddr = api->FindPattern(kPatAddInventoryItem);
    if (addInvAddr &&
        api->CreateHook(g_Mod, reinterpret_cast<void*>(addInvAddr), reinterpret_cast<void*>(&Detour_AddInventoryItem), reinterpret_cast<void**>(&g_OrigAddInventoryItem))) {
        api->Log(g_Mod, "AddInventoryItem page-overflow hook installed.");
    }

    const uintptr_t baseAddr = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x386360ULL), reinterpret_cast<void*>(&Detour_CanCook), reinterpret_cast<void**>(&g_OrigCanCook))) {
        api->Log(g_Mod, "Cooking cross-page check hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x38C7A0ULL), reinterpret_cast<void*>(&Detour_CanCraftTable), reinterpret_cast<void**>(&g_OrigCanCraftTable))) {
        api->Log(g_Mod, "CraftTable cross-page check hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x156FA0ULL), reinterpret_cast<void*>(&Detour_RemoveInventoryItem), reinterpret_cast<void**>(&g_OrigRemoveInventoryItem))) {
        api->Log(g_Mod, "RemoveInventoryItem cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x157760ULL), reinterpret_cast<void*>(&Detour_GetItemCountById), reinterpret_cast<void**>(&g_OrigGetItemCountById))) {
        api->Log(g_Mod, "GetItemCountById cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x157890ULL), reinterpret_cast<void*>(&Detour_GetItemCountByTag), reinterpret_cast<void**>(&g_OrigGetItemCountByTag))) {
        api->Log(g_Mod, "GetItemCountByTag cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x157CA0ULL), reinterpret_cast<void*>(&Detour_CanAddInventoryItem), reinterpret_cast<void**>(&g_OrigCanAddInventoryItem))) {
        api->Log(g_Mod, "CanAddInventoryItem cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x1575B0ULL), reinterpret_cast<void*>(&Detour_FindItemByCategory), reinterpret_cast<void**>(&g_OrigFindItemByCategory))) {
        api->Log(g_Mod, "FindItemByCategory cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x157BA0ULL), reinterpret_cast<void*>(&Detour_FindToolByType), reinterpret_cast<void**>(&g_OrigFindToolByType))) {
        api->Log(g_Mod, "FindToolByType cross-page hook installed.");
    }
    if (api->CreateHook(g_Mod, reinterpret_cast<void*>(baseAddr + 0x358010ULL), reinterpret_cast<void*>(&Detour_BundleUpdateSelectable), reinterpret_cast<void**>(&g_OrigBundleUpdateSelectable))) {
        api->Log(g_Mod, "BundleUpdateSelectable hook installed.");
    }

    InitXInput();
    InstallPresentHook(api);

    api->OnEvent(g_Mod, &OnEvent, nullptr);
    api->OnFrame(g_Mod, &OnFrame, nullptr);
    api->Log(g_Mod, "ExtraBackpack initialized.");
    return true;
}
