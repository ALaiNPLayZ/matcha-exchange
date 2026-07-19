#pragma once

#include <cstdint>
#include <string_view>

namespace matcha {

inline constexpr std::string_view kVersion = "0.0.1";

// Walking-skeleton function: proves headers, tests, and benchmarks all see the
// same library target. Replaced by real components from Phase 1 on.
constexpr std::uint64_t fibonacci(std::uint64_t n) {
    std::uint64_t a = 0, b = 1;
    for (std::uint64_t i = 0; i < n; ++i) {
        const std::uint64_t next = a + b;
        a = b;
        b = next;
    }
    return a;
}

}  // namespace matcha
