#ifndef D3D12_ENGINE_HASH_H
#define D3D12_ENGINE_HASH_H

// Combines the hashes of several values into one, for hashing a struct field by field.

#include <cstddef>
#include <functional>

namespace core {
    template <typename... Values> [[nodiscard]] size_t HashAll(const Values &...values) noexcept {
        size_t seed = 0;
        ((seed ^= std::hash<Values>{}(values) + 0x9e3779b97f4a7c15 + (seed << 6) + (seed >> 2)), ...);
        return seed;
    }
} // namespace core

#endif // D3D12_ENGINE_HASH_H
