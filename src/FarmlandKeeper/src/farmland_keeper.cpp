#define NOMINMAX
#include <windows.h>

#include <cstdint>
#include <cstring>

#include "canopy_api.h"

namespace {

constexpr uintptr_t kRevertThresholdRva = 0x2BEF0F;
constexpr uint8_t kRevertThresholdOrig[3] = {0x83, 0xF8, 0x32};  // cmp eax, 50
constexpr uint8_t kRevertThresholds[4] = {0, 50, 30, 15};

constexpr uintptr_t kNoWeedsOnFarmlandRva = 0x2C1B9D;
constexpr uint8_t kNoWeedsOnFarmlandOrig[2] = {0x75, 0x38};
constexpr uint8_t kNoWeedsOnFarmlandPatched[2] = {0x90, 0x90};

constexpr uintptr_t kNoWeedSpreadOnFarmlandRva = 0x2C0F97;
constexpr uint8_t kNoWeedSpreadOnFarmlandOrig[33] = {
    0x49, 0x8B, 0x06, 0x48, 0x8B, 0x90, 0xD8, 0x00, 0x00, 0x00, 0x48,
    0x8B, 0x4A, 0x30, 0x4C, 0x8B, 0xC6, 0x48, 0x8B, 0x89, 0x60, 0x05,
    0x00, 0x00, 0xE8, 0x7C, 0x02, 0xE6, 0xFF, 0xBA, 0x64, 0xEA, 0x00,
};
constexpr uint8_t kNoWeedSpreadOnFarmlandPatched[33] = {
    0xB8, 0xFF, 0xFF, 0xFF, 0xFF,        // mov eax, -1
    0xF0, 0x0F, 0xC1, 0x43, 0x08,        // lock xadd dword ptr [rbx + 8], eax
    0x83, 0xF8, 0x01,                    // cmp eax, 1
    0x75, 0x0D,                          // jne 0x2C0FB3
    0x48, 0x8B, 0x03,                    // mov rax, qword ptr [rbx]
    0xBA, 0x01, 0x00, 0x00, 0x00,        // mov edx, 1
    0x48, 0x89, 0xD9,                    // mov rcx, rbx
    0xFF, 0x10,                          // call qword ptr [rax]
    0xE9, 0x83, 0x01, 0x00, 0x00,        // jmp 0x2C113B
};

const CanopyApi* g_api = nullptr;
CanopyMod g_mod = CANOPY_NO_MOD;
uintptr_t g_base = 0;

CanopySetting g_revert_rate_setting = CANOPY_NO_SETTING;
CanopySetting g_no_weeds_setting = CANOPY_NO_SETTING;

int32_t g_revert_rate_index = -1;
bool g_no_weeds_active = false;

constexpr CanopyText kModName = {
    "耕地保護",          // japanese
    "Farmland Keeper",   // english
    "Farmland Keeper",   // french
    "Farmland Keeper",   // spanish
    "耕地保護",          // chinese_traditional
    "Farmland Keeper",   // korean
    "耕地保护",          // chinese_simplified
};

constexpr CanopyText kRevertRateLabel = {
    "空耕地の劣化確率",
    "Empty Farmland Revert Rate",
    "Empty Farmland Revert Rate",
    "Empty Farmland Revert Rate",
    "空耕地退化機率",
    "Empty Farmland Revert Rate",
    "空耕地退化概率",
};

constexpr CanopyText kRevertRateHelp = {
    "耕した空き地が一晩で元の地面に戻る確率を選択します。",
    "Chance for empty tilled soil to revert to plain ground overnight.",
    "Chance for empty tilled soil to revert to plain ground overnight.",
    "Chance for empty tilled soil to revert to plain ground overnight.",
    "設定已鋤過的空耕地過夜後自動變回未鋤地的機率。",
    "Chance for empty tilled soil to revert to plain ground overnight.",
    "设置已锄过的空耕地过夜后自动变回未锄地的概率。",
};

constexpr CanopyText kRevertRateChoices[4] = {
    {
        "0%（劣化しない）",
        "0% (Never)",
        "0% (Never)",
        "0% (Never)",
        "0%（永不退化）",
        "0% (Never)",
        "0%（永不退化）",
    },
    {
        "50%（バニラ）",
        "50% (Vanilla)",
        "50% (Vanilla)",
        "50% (Vanilla)",
        "50%（原版）",
        "50% (Vanilla)",
        "50%（原版）",
    },
    {
        "30%",
        "30%",
        "30%",
        "30%",
        "30%",
        "30%",
        "30%",
    },
    {
        "15%",
        "15%",
        "15%",
        "15%",
        "15%",
        "15%",
        "15%",
    },
};

constexpr CanopyText kNoWeedsLabel = {
    "耕地に雑草を生やさない",
    "No Weeds on Farmland",
    "No Weeds on Farmland",
    "No Weeds on Farmland",
    "耕地不長雜草",
    "No Weeds on Farmland",
    "耕地不长野草",
};

constexpr CanopyText kNoWeedsHelp = {
    "雑草は未耕作の地面にのみ生え、耕地や作物の上に生えません。",
    "Weeds only grow on untilled ground and will not spawn on tilled soil or crops.",
    "Weeds only grow on untilled ground and will not spawn on tilled soil or crops.",
    "Weeds only grow on untilled ground and will not spawn on tilled soil or crops.",
    "雜草只在未鋤過的地面生長，不會在已鋤地或作物格上生成。",
    "Weeds only grow on untilled ground and will not spawn on tilled soil or crops.",
    "野草只在未锄过的地面生长，不会在已锄地或作物格上生成。",
};

bool VerifyOrigBytes(uintptr_t rva, const uint8_t* orig, size_t size) {
    const auto* addr = reinterpret_cast<const uint8_t*>(g_base + rva);
    return std::memcmp(addr, orig, size) == 0;
}

bool WritePatchBytes(uintptr_t rva, const uint8_t* bytes, size_t size) {
    auto* addr = reinterpret_cast<void*>(g_base + rva);
    DWORD old_protect = 0;
    if (!VirtualProtect(addr, size, PAGE_EXECUTE_READWRITE, &old_protect)) {
        return false;
    }
    std::memcpy(addr, bytes, size);
    DWORD dummy = 0;
    VirtualProtect(addr, size, old_protect, &dummy);
    FlushInstructionCache(GetCurrentProcess(), addr, size);
    return true;
}

void SyncPatches(bool force_log) {
    int32_t rate_idx = g_api->GetSetting(g_revert_rate_setting, 2);
    if (rate_idx < 0 || rate_idx >= 4) {
        rate_idx = 2;
    }
    if (rate_idx != g_revert_rate_index) {
        const uint8_t bytes[3] = {0x83, 0xF8, kRevertThresholds[rate_idx]};
        if (WritePatchBytes(kRevertThresholdRva, bytes, sizeof(bytes))) {
            g_revert_rate_index = rate_idx;
            if (force_log || g_api->Log) {
                static constexpr const char* kRateNames[4] = {"0%", "50% (Vanilla)", "30%", "15%"};
                g_api->Log(g_mod, kRateNames[rate_idx]);
            }
        }
    }

    const bool want_no_weeds = g_api->GetSetting(g_no_weeds_setting, 1) != 0;
    if (want_no_weeds != g_no_weeds_active) {
        const uint8_t* bytes = want_no_weeds ? kNoWeedsOnFarmlandPatched : kNoWeedsOnFarmlandOrig;
        const uint8_t* spread_bytes =
            want_no_weeds ? kNoWeedSpreadOnFarmlandPatched : kNoWeedSpreadOnFarmlandOrig;
        if (WritePatchBytes(kNoWeedsOnFarmlandRva, bytes, sizeof(kNoWeedsOnFarmlandOrig))) {
            if (WritePatchBytes(
                    kNoWeedSpreadOnFarmlandRva, spread_bytes, sizeof(kNoWeedSpreadOnFarmlandOrig))) {
                g_no_weeds_active = want_no_weeds;
                if (force_log || g_api->Log) {
                    g_api->Log(
                        g_mod, want_no_weeds ? "No Weeds on Farmland: ON" : "No Weeds on Farmland: OFF");
                }
            } else {
                const uint8_t* rollback =
                    g_no_weeds_active ? kNoWeedsOnFarmlandPatched : kNoWeedsOnFarmlandOrig;
                WritePatchBytes(kNoWeedsOnFarmlandRva, rollback, sizeof(kNoWeedsOnFarmlandOrig));
            }
        }
    }
}

void OnFrame(void*) {
    SyncPatches(false);
}

}  // namespace

CANOPY_MOD_MANIFEST("FarmlandKeeper", "FarmlandKeeper", "Bubble", CANOPY_VERSION(1, 0, 1), 3, NULL, 0);

CANOPY_MOD_EXPORT bool CanopyModInit(const CanopyApi* api) {
    if (!api || api->version < CANOPY_API_VERSION || api->size < sizeof(CanopyApi)) {
        return false;
    }
    g_api = api;
    g_base = api->GameBase();

    g_mod = api->RegisterMod("FarmlandKeeper", &kModName);
    if (g_mod == CANOPY_NO_MOD) {
        return false;
    }

    if (!VerifyOrigBytes(kRevertThresholdRva, kRevertThresholdOrig, sizeof(kRevertThresholdOrig)) ||
        !VerifyOrigBytes(kNoWeedsOnFarmlandRva, kNoWeedsOnFarmlandOrig, sizeof(kNoWeedsOnFarmlandOrig)) ||
        !VerifyOrigBytes(
            kNoWeedSpreadOnFarmlandRva, kNoWeedSpreadOnFarmlandOrig, sizeof(kNoWeedSpreadOnFarmlandOrig))) {
        api->Log(g_mod, "Signature mismatch: unsupported game build, patches disabled.");
        return false;
    }

    g_revert_rate_setting = api->AddChoice(
        g_mod, "empty_farmland_revert_rate", &kRevertRateLabel, &kRevertRateHelp, kRevertRateChoices, 4, 2
    );
    g_no_weeds_setting =
        api->AddToggle(g_mod, "no_weeds_on_farmland", &kNoWeedsLabel, &kNoWeedsHelp, true);

    if (g_revert_rate_setting == CANOPY_NO_SETTING || g_no_weeds_setting == CANOPY_NO_SETTING) {
        api->Log(g_mod, "Failed to register settings.");
        return false;
    }

    SyncPatches(true);
    api->OnFrame(g_mod, &OnFrame, nullptr);
    api->Log(g_mod, "FarmlandKeeper initialized.");
    return true;
}

CANOPY_MOD_EXPORT void CanopyModShutdown() {
    if (g_base == 0) {
        return;
    }
    if (g_revert_rate_index != 1 && g_revert_rate_index != -1) {
        WritePatchBytes(kRevertThresholdRva, kRevertThresholdOrig, sizeof(kRevertThresholdOrig));
        g_revert_rate_index = -1;
    }
    if (g_no_weeds_active) {
        WritePatchBytes(kNoWeedsOnFarmlandRva, kNoWeedsOnFarmlandOrig, sizeof(kNoWeedsOnFarmlandOrig));
        WritePatchBytes(
            kNoWeedSpreadOnFarmlandRva, kNoWeedSpreadOnFarmlandOrig, sizeof(kNoWeedSpreadOnFarmlandOrig));
        g_no_weeds_active = false;
    }
}
