#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <intrin.h>
#include "canopy_api.h"
#include "bite_wait.h"

namespace {
#include "compat_reference.inc"
#include "cast_reference.inc"
constexpr uintptr_t kUpdate = 0x3a8fd0;
constexpr uintptr_t kVtable = 0xe6abf8;
const CanopyApi* api;
CanopyMod mod;
uintptr_t vtable, base;
CanopySetting enabled = -1, autoReel = -1, autoCast = -1;
void* originalCastQuery;
ULONGLONG castUntil, successAt;
const void* successQte;
bool castWasForeground;
BiteWait biteWait;
const void* timeoutRod;
ULONGLONG timeoutUntil;
bool retryDue;
constexpr uintptr_t kRodUpdate = 0x21cfc0, kRodVtable = 0xe56690;
constexpr uintptr_t kReelCall = 0x21d91c;
void* originalRod;
thread_local const unsigned char* activeRod;
void* originalInput;
thread_local const unsigned char* active;
using Update = bool (*)(void*, const void*);
void* original;
struct Snapshot { int step; unsigned end, ready; };
const void* lastObject;
Snapshot last{};
ULONGLONG lastTick;
unsigned round;

template<class T> T Read(const unsigned char* p, size_t offset) {
    T value;
    std::memcpy(&value, p + offset, sizeof(value));
    return value;
}
template<size_t N>
bool MatchCode(const IMAGE_NT_HEADERS64* pe, uintptr_t rva, const unsigned char (&bytes)[N]) {
    const auto size = pe->OptionalHeader.SizeOfImage;
    if (rva >= size || N > size - rva) return false;
    auto* section = IMAGE_FIRST_SECTION(pe);
    for (unsigned i = 0; i < pe->FileHeader.NumberOfSections; ++i) {
        const auto start = section[i].VirtualAddress;
        const auto length = section[i].Misc.VirtualSize;
        if ((section[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) && rva >= start &&
            rva - start < length && N <= length - (rva - start))
            return std::memcmp(reinterpret_cast<const void*>(base + rva), bytes, N) == 0;
    }
    return false;
}
bool IsType(const IMAGE_NT_HEADERS64* pe, uintptr_t table, const char* name) {
    const auto* image = reinterpret_cast<const unsigned char*>(base);
    const auto size = pe->OptionalHeader.SizeOfImage;
    if (table < 8 || table + 8 > size) return false;
    const auto loc = Read<uintptr_t>(image, table - 8);
    if (loc < base || loc - base > size - 24) return false;
    const auto* col = reinterpret_cast<const unsigned char*>(loc);
    if (Read<unsigned>(col, 0) != 1 || Read<unsigned>(col, 4) != 0 ||
        Read<unsigned>(col, 20) != loc - base) return false;
    const auto type = Read<unsigned>(col, 12);
    const auto len = std::strlen(name) + 1;
    return type < size && 16 + len <= size - type &&
           std::memcmp(image + type + 16, name, len) == 0;
}
void Status(void*) {
    constexpr CanopyText msg{nullptr, "Fishing assists unavailable on this build.", nullptr,
        nullptr, nullptr, nullptr, u8"此构建未通过钓鱼辅助兼容检查。"};
    if (CANOPY_HAS(api, ShowToast))
        api->ShowToast(mod, CANOPY_HAS(api, Language) && api->Language() == CANOPY_LANGUAGE_CHINESE_SIMPLIFIED
            ? msg.chinese_simplified : msg.english);
}
void* CastQuery(void* input, unsigned action, unsigned char* args) {
    using Query = void* (*)(void*, unsigned, unsigned char*);
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    auto* data = static_cast<unsigned char*>(reinterpret_cast<Query>(originalCastQuery)(input, action, args));
    if (caller != base + 0x25a6b1 || action != 0x496 || !castUntil) return data;
    const auto now = GetTickCount64();
    if (now > castUntil || !api->GetSetting(autoCast, 0) || !api->GameFocused()) {
        castUntil = 0;
        return data;
    }
    if (!api->PlayerInField() || !args) return data;
    if (!data || data[0x80] == 0) {
        // At this call site the return is used only for the active byte and
        // repeat counter; the original leaves the result inactive without a press.
        // Do not change the game's shared input record.
        alignas(16) static thread_local unsigned char pulse[0xc0]{};
        pulse[0x80] = 1;
        const unsigned zero = 0;
        std::memcpy(pulse + 0xbc, &zero, sizeof(zero));
        args[0x28] = 0;
        args[0x2a] = 1;
        data = pulse;
    }
    castUntil = 0;
    if (Read<unsigned>(data, 0xbc) > 1 && !args[0x2a]) args[0x2a] = 1;
    api->Log(mod, "auto recast: native fishing input requested");
    return data;
}
void CheckCastFrame(void*) {
    if (!api->GameFocused() || !api->GetSetting(autoCast, 0)) {
        castUntil = 0;
        successAt = 0;
        castWasForeground = false;
        biteWait = {};
        timeoutRod = nullptr;
        timeoutUntil = 0;
    }
    if (timeoutUntil && GetTickCount64() > timeoutUntil) {
        timeoutRod = nullptr;
        timeoutUntil = 0;
    }
    if (castUntil && GetTickCount64() > castUntil) {
        castUntil = 0;
        api->Log(mod, "auto recast: expired without an eligible fishing query");
    }
}
bool AssistInput(void* input, unsigned action, void* context) {
    using Query = bool (*)(void*, unsigned, void*);
    const auto caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool pressed = reinterpret_cast<Query>(originalInput)(input, action, context);
    // Cancel only through the native waiting-phase action. Manual cancel is
    // not a retry request, and a pending bite/transition wins over the timer.
    if (activeRod && caller == base + 0x21d3a4 && action == 0x497 &&
        Read<const void*>(activeRod, 0x240) == input) {
        if (pressed) {
            biteWait.spent = true;
            return true;
        }
        if (retryDue && Read<unsigned>(activeRod, 0x1d8) == 1 &&
            Read<unsigned>(activeRod, 0x1dc) == ~0u &&
            !Read<uintptr_t>(activeRod, 0x2a0)) {
            biteWait.spent = true;
            timeoutRod = activeRod;
            timeoutUntil = GetTickCount64() + 8000;
            api->Log(mod, "auto recast: no bite for 30s; native line withdrawal requested");
            return true;
        }
    }
    if (!pressed && activeRod && caller == base + kReelCall + 5 && action == 0x498 &&
        api->GetSetting(autoReel, 0) && api->GameFocused() &&
        Read<unsigned>(activeRod, 0x1d8) == 2 &&
        Read<unsigned>(activeRod, 0x1dc) == ~0u  /* no pending transition */ &&
        Read<const void*>(activeRod, 0x240) == input &&
        Read<uintptr_t>(activeRod, 0x2a0)) {
        api->Log(mod, "assisted reel: bite confirmed");
        return true;  // The native branch transitions to phase 3.
    }
    const auto* p = active;
    if (pressed || !p || caller != base + 0x3a90ba || action != 0x55a ||
        !api->GetSetting(enabled, 0) || !api->GameFocused() || Read<unsigned char>(p, 0x248))
        return pressed;

    const auto begin = Read<uintptr_t>(p, 0x250);
    const auto end = Read<uintptr_t>(p, 0x258);
    const int step = Read<int>(p, 0x268);
    if (!begin || end <= begin || (end - begin) % 8 || step < 0 ||
        static_cast<uintptr_t>(step) >= (end - begin) / 8) return false;
    const auto* note = reinterpret_cast<const unsigned char*>(begin + static_cast<uintptr_t>(step) * 8);
    if (Read<unsigned>(note, 4) != 1) return false;
    const auto* animation = Read<const unsigned char*>(p, 0x238);
    const auto* prompt = Read<const unsigned char*>(p, 0x240);
    if (!animation || !prompt) return false;
    const auto* promptState = Read<const unsigned char*>(prompt, 0x20);
    const auto* animationState = Read<const void*>(animation, 0x20);
    if (!promptState || !animationState || Read<unsigned>(promptState, 0x568) != 0x3f2)
        return false;
    using Clock = float (*)(const void*);
    const float t = reinterpret_cast<Clock>(base + 0x779700)(animationState);
    const float target = Read<float>(note, 0);
    const float halfWidth = Read<float>(p, 0x224);
    if (!(halfWidth > 0 && std::isfinite(t) && std::isfinite(target) &&
          std::fabs(t - target) <= halfWidth * 0.5f)) return false;

    char line[100];
    std::snprintf(line, sizeof(line), "assisted step=%d timing_error=%.3f", step, t - target);
    api->Log(mod, line);
    return true;
}
bool ObserveRod(void* self, const void* info) {
    const auto* prior = activeRod;
    const bool priorDue = retryDue;
    retryDue = false;
    const auto* p = static_cast<const unsigned char*>(self);
    activeRod = Read<uintptr_t>(p, 0) == base + kRodVtable ? p : nullptr;
    if (activeRod) {
        const auto phase = Read<unsigned>(p, 0x1d8);
        const auto now = GetTickCount64();
        if (phase == 0) {
            castUntil = 0;
            timeoutRod = nullptr;
            timeoutUntil = 0;
            successAt = 0;
            successQte = nullptr;
            castWasForeground = api->GameFocused();
        }
        const bool repeat = castWasForeground && api->GameFocused() &&
            api->GetSetting(autoCast, 0);
        retryDue = biteWait.Ready(self, repeat && phase == 1, now);
        if (timeoutRod == self && timeoutUntil && now <= timeoutUntil) {
            if (repeat && phase == 7) {
                castUntil = now + 8000;
                timeoutRod = nullptr;
                timeoutUntil = 0;
                api->Log(mod, "auto recast: line withdrawn after timeout; retry armed");
            } else if (!repeat || phase == 2) {
                timeoutRod = nullptr;
                timeoutUntil = 0;
            }
        }
        if (phase == 4 && successAt && now - successAt <= 10000 &&
            castWasForeground && api->GetSetting(autoCast, 0) && api->GameFocused()) {
            castUntil = now + 8000;
            api->Log(mod, "auto recast: armed after catch");
            successAt = 0;
        }
    }
    const bool result = reinterpret_cast<Update>(originalRod)(self, info);
    activeRod = prior;
    retryDue = priorDue;
    return result;
}
// Catch roll (0x21F6C0): at 0x21FC43 each candidate's weight (r15d) is added to
// the running total and rows with weight <= 0 are skipped. rbx -> fish.dat
// record, whose +0x10 is the kind (0 = trash). The stub zeroes trash weight.
constexpr uintptr_t kRollSite = 0x21fc22, kRollPatch = 0x21fc43;
constexpr unsigned char kRollBytes[] = {
    0x48, 0x8b, 0x03, 0x83, 0x78, 0x10, 0x02, 0x75, 0x18, 0xb8, 0x03, 0xb5, 0x7e, 0xa5,
    0xf7, 0xee, 0x44, 0x8d, 0x3c, 0x16, 0x41, 0xc1, 0xff, 0x06, 0x41, 0x8b, 0xc7, 0xc1,
    0xe8, 0x1f, 0x44, 0x03, 0xf8, 0x41, 0x03, 0xf7, 0x48, 0x89, 0x7c, 0x24, 0x60};
CanopySetting noTrash = -1;
volatile unsigned char noTrashOn;
void SyncNoTrash(void*) { noTrashOn = api->GetSetting(noTrash, 0) ? 1 : 0; }
unsigned char* AllocNear(uintptr_t target) {
    const uintptr_t start = (target & ~uintptr_t(0xffff));
    for (uintptr_t d = 0x10000; d < 0x7ff00000; d += 0x10000) {
        const uintptr_t candidates[2] = {start - d, start + d};
        for (const uintptr_t a : candidates) {
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(a), 0x1000, MEM_RESERVE | MEM_COMMIT,
                                       PAGE_EXECUTE_READWRITE))
                return static_cast<unsigned char*>(p);
        }
    }
    return nullptr;
}
bool InstallNoTrash() {
    const uintptr_t site = base + kRollPatch;
    auto* stub = AllocNear(site);
    if (!stub) return false;
    const auto flag = reinterpret_cast<uintptr_t>(&noTrashOn);
    unsigned char code[] = {
        0x48, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0,  // mov rax, &noTrashOn
        0x80, 0x38, 0x00,                    // cmp byte [rax], 0
        0x74, 0x0c,                          // je orig
        0x48, 0x8b, 0x03,                    // mov rax, [rbx]
        0x83, 0x78, 0x10, 0x00,              // cmp dword [rax+0x10], 0 (trash)
        0x75, 0x03,                          // jne orig
        0x45, 0x33, 0xff,                    // xor r15d, r15d
        0x41, 0x03, 0xf7,                    // orig: add esi, r15d
        0x48, 0x89, 0x7c, 0x24, 0x60,        // mov [rsp+0x60], rdi
        0xe9, 0, 0, 0, 0};                   // jmp site + 8
    std::memcpy(code + 2, &flag, 8);
    const auto back = static_cast<int32_t>(static_cast<intptr_t>(site + 8) -
        static_cast<intptr_t>(reinterpret_cast<uintptr_t>(stub) + sizeof(code)));
    std::memcpy(code + sizeof(code) - 4, &back, 4);
    std::memcpy(stub, code, sizeof(code));
    unsigned char jump[8] = {0xe9, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    const auto to = static_cast<int32_t>(static_cast<intptr_t>(reinterpret_cast<uintptr_t>(stub)) -
        static_cast<intptr_t>(site + 5));
    std::memcpy(jump + 1, &to, 4);
    DWORD old;
    if (!VirtualProtect(reinterpret_cast<void*>(site), sizeof(jump), PAGE_EXECUTE_READWRITE, &old))
        return false;
    std::memcpy(reinterpret_cast<void*>(site), jump, sizeof(jump));
    VirtualProtect(reinterpret_cast<void*>(site), sizeof(jump), old, &old);
    FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(site), sizeof(jump));
    return true;
}
bool Observe(void* self, const void* info) {
    const auto* p = static_cast<const unsigned char*>(self);
    if (Read<uintptr_t>(p, 0) == vtable) {
        const ULONGLONG now = GetTickCount64();
        const bool fresh = !round || self != lastObject || now - lastTick > 2000;
        Snapshot s{Read<int>(p, 0x268), Read<unsigned char>(p, 0x248), 0};
        if (autoCast >= 0 && api->GetSetting(autoCast, 0) && api->GameFocused() &&
            s.end && successQte != self) {
            const auto begin = Read<uintptr_t>(p, 0x250), end = Read<uintptr_t>(p, 0x258);
            if (begin && end > begin && end - begin <= 4096 && (end - begin) % 8 == 0) {
                bool won = true;
                for (auto pos = begin; pos < end; pos += 8)
                    won = won && Read<unsigned>(reinterpret_cast<const unsigned char*>(pos), 4) == 2;
                if (won) {
                    successQte = self;
                    successAt = now;
                    api->Log(mod, "auto recast: successful QTE observed");
                }
            }
        }
        for (unsigned i = 0; i < 3; ++i)
            if (Read<uintptr_t>(p, 0x230 + i * 8)) s.ready |= 1u << i;
        if (fresh) ++round;
        if (fresh || s.step != last.step || s.end != last.end || s.ready != last.ready) {
            char line[144];
            std::snprintf(line, sizeof(line), "sample=%u tick_ms=%llu step=%d flag248=%u ready_mask=%u",
                round, static_cast<unsigned long long>(now), s.step, s.end, s.ready);
            api->Log(mod, line);
        }
        lastObject = self;
        lastTick = now;
        last = s;
    }
    const auto* prior = active;
    active = Read<uintptr_t>(p, 0) == vtable ? p : nullptr;
    const bool result = reinterpret_cast<Update>(original)(self, info);
    active = prior;
    return result;
}
}

extern "C" __declspec(dllexport) bool CanopyModInit(const CanopyApi* a) {
    if (!a || !CANOPY_HAS(a, RegisterMod) || !CANOPY_HAS(a, Log) ||
        !CANOPY_HAS(a, GameBase) || !CANOPY_HAS(a, CreateHook) ||
        !CANOPY_HAS(a, GameFocused) || !CANOPY_HAS(a, AddToggle) || !CANOPY_HAS(a, GetSetting)) return false;
    api = a;
    static const CanopyText label{nullptr, "Fishing QTE Assist"};
    mod = api->RegisterMod("FishingQteProbe", &label);
    if (mod < 0) return false;
    base = api->GameBase();
    if (!base) return false;
    const auto* image = reinterpret_cast<const unsigned char*>(base);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS64*>(image + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE || pe->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return false;
    const bool inputOK = MatchCode(pe, 0x820980, kInputBytes);
    const bool qteOK = inputOK && MatchCode(pe, kUpdate, kQteBytes) &&
        MatchCode(pe, 0x779700, kClockBytes) && MatchCode(pe, 0x3a72a0, kQteCtorBytes) &&
        IsType(pe, kVtable, ".?AVCTask_Menu_Fishing@@");
    const bool reelOK = inputOK && MatchCode(pe, kRodUpdate, kRodBytes) &&
        IsType(pe, kRodVtable, ".?AVCState_Player_FishingRod@@");
    char line[144];
    std::snprintf(line, sizeof(line), "Auto-detect build 0x%08lX: QTE=%s, reel=%s",
        pe->FileHeader.TimeDateStamp, qteOK ? "matched" : "unsupported", reelOK ? "matched" : "unsupported");
    api->Log(mod, line);
    if (!qteOK && !reelOK) {
        static const CanopyText unsupported{nullptr, "Unsupported game build (see Canopy.log)",
            nullptr, nullptr, nullptr, nullptr, u8"不支持当前游戏构建（见 Canopy.log）"};
        if (CANOPY_HAS(api, AddButton)) api->AddButton(mod, "Compatibility", &unsupported, &Status, nullptr);
        return true;
    }
    vtable = base + kVtable;
    const bool qteHook = qteOK && api->CreateHook(mod, reinterpret_cast<void*>(base + kUpdate),
                         reinterpret_cast<void*>(&Observe), &original);
    if (!api->CreateHook(mod, reinterpret_cast<void*>(base + 0x820980),
                         reinterpret_cast<void*>(&AssistInput), &originalInput)) {
        api->Log(mod, "Input query hook could not be registered; observation only.");
        return true;
    }
    static const CanopyText toggle{nullptr, "Auto Fishing QTE", nullptr, nullptr, nullptr, nullptr,
                                   u8"自动完成钓鱼 QTE"};
    if (qteHook) enabled = api->AddToggle(mod, "AutoQte", &toggle, nullptr, false);
    if (reelOK &&
        api->CreateHook(mod, reinterpret_cast<void*>(base + kRodUpdate),
                        reinterpret_cast<void*>(&ObserveRod), &originalRod)) {
        static const CanopyText reel{nullptr, "Auto Reel on Bite", nullptr, nullptr, nullptr,
                                      nullptr, u8"咬钩时自动收竿"};
        autoReel = api->AddToggle(mod, "AutoReel", &reel, nullptr, false);
        api->Log(mod, "Auto Reel on Bite installed. Defaults to off.");
    } else {
        api->Log(mod, "Auto Reel unavailable: fishing rod hooks did not match.");
    }
    if (qteHook && autoReel >= 0 && CANOPY_HAS(api, PlayerInField) && CANOPY_HAS(api, OnFrame) &&
        MatchCode(pe, 0x2585b0, kCastDispatchBytes) && MatchCode(pe, 0x820ae0, kCastQueryBytes) &&
        MatchCode(pe, 0x21fe80, kCastCheckBytes) && api->OnFrame(mod, &CheckCastFrame, nullptr) &&
        api->CreateHook(mod, reinterpret_cast<void*>(base + 0x820ae0),
                        reinterpret_cast<void*>(&CastQuery), &originalCastQuery)) {
        static const CanopyText cast{nullptr, "Auto Recast", nullptr, nullptr, nullptr, nullptr,
                                      u8"钓获后自动续抛"};
        autoCast = api->AddToggle(mod, "AutoRecast", &cast, nullptr, false);
        api->Log(mod, "Auto Recast installed with 30-second no-bite retry; defaults to off.");
    }
    if (CANOPY_HAS(api, OnFrame) && MatchCode(pe, kRollSite, kRollBytes) &&
        api->OnFrame(mod, &SyncNoTrash, nullptr) && InstallNoTrash()) {
        static const CanopyText trash{nullptr, "No Trash Catches", nullptr, nullptr, nullptr, nullptr,
                                       u8"不钓起垃圾（只钓鱼）"};
        noTrash = api->AddToggle(mod, "NoTrash", &trash, nullptr, false);
        api->Log(mod, "No Trash Catches installed; defaults to off.");
    } else {
        api->Log(mod, "No Trash Catches unavailable: catch roll did not match.");
    }
    api->Log(mod, "Fishing assist hooks registered. Auto QTE defaults to off.");
    return true;
}


