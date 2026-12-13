#pragma once
#include <cstdint>

struct BiteWait {
    static constexpr std::uint64_t TimeoutMs = 30000;
    const void* rod = nullptr;
    std::uint64_t since = 0;
    bool spent = false;

    bool Ready(const void* current, bool waiting, std::uint64_t now) {
        if (!waiting) {
            *this = {};
            return false;
        }
        if (rod != current) {
            rod = current;
            since = now;
            spent = false;
        }
        return !spent && now - since >= TimeoutMs;
    }
};
