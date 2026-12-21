#pragma once
#include <cstdint>
#include <optional>

namespace monitor {
using Count = std::uint64_t;
struct Cpu { Count total, idle; };
struct Memory { Count total, available; };

inline std::optional<double> used(Count total, Count free) {
    if (!total || free > total) return std::nullopt;
    return 100.0 * static_cast<double>(total - free) / static_cast<double>(total);
}

inline std::optional<double> load(Cpu before, Cpu after) {
    if (after.total <= before.total || after.idle < before.idle)
        return std::nullopt;
    return used(after.total - before.total, after.idle - before.idle);
}
}
