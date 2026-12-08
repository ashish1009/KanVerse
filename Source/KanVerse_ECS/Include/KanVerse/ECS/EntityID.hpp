/**
 * @file EntityID.hpp
 * @brief Generational 64-bit entity identifier and packing helpers.
 *
 * Defines KanVerse::ECS::EntityID (32-bit index + 32-bit generation version)
 * to eliminate stale handle use-after-free bugs in O(1).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>

namespace KanVerse::ECS {

/// Generational 64-bit entity handle (lower 32 bits: index, upper 32 bits: version).
using EntityID = std::uint64_t;

/// Sentinel invalid entity identifier.
inline constexpr EntityID k_null_entity{0xFFFF'FFFF'FFFF'FFFFULL};

/**
 * @brief Extracts the 32-bit sparse slot index from an EntityID.
 *
 * @param id Packed 64-bit EntityID.
 * @return 32-bit entity slot index.
 */
[[nodiscard]] constexpr std::uint32_t get_entity_index(EntityID id) noexcept {
  return static_cast<std::uint32_t>(id & 0xFFFF'FFFFULL);
}

/**
 * @brief Extracts the 32-bit generation version from an EntityID.
 *
 * @param id Packed 64-bit EntityID.
 * @return 32-bit generation counter.
 */
[[nodiscard]] constexpr std::uint32_t get_entity_version(EntityID id) noexcept {
  return static_cast<std::uint32_t>((id >> 32) & 0xFFFF'FFFFULL);
}

/**
 * @brief Packs a 32-bit index and 32-bit version into a 64-bit EntityID.
 *
 * @param index Sparse slot index.
 * @param version Generation version counter.
 * @return Combined 64-bit EntityID.
 */
[[nodiscard]] constexpr EntityID make_entity_id(std::uint32_t index,
                                                std::uint32_t version) noexcept {
  return (static_cast<std::uint64_t>(version) << 32) | static_cast<std::uint64_t>(index);
}

} // namespace KanVerse::ECS
