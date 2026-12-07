/**
 * @file UUID.hpp
 * @brief Thread-safe 64-bit universally unique identifier for engine handles.
 *
 * Defines KanVerse::Core::UUID wrapping a non-zero 64-bit unsigned integer
 * with std::hash specialization for O(1) use in associative containers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <span>

namespace KanVerse::Core {

/**
 * @class UUID
 * @brief 64-bit non-zero identifier for entities, assets, and scene nodes.
 */
class UUID final {
public:
  /**
   * @brief Generates a new thread-safe, uniformly distributed non-zero 64-bit UUID.
   */
  UUID() noexcept;

  /**
   * @brief Constructs a UUID from an explicit 64-bit integer value.
   *
   * @param uuid Raw 64-bit identifier value.
   */
  explicit constexpr UUID(std::uint64_t uuid) noexcept
    : m_uuid(uuid) {}

  /// Default copyable identifier.
  constexpr UUID(const UUID&) noexcept = default;
  /// Default copy-assignable identifier.
  constexpr UUID& operator=(const UUID&) noexcept = default;
  /// Default movable identifier.
  constexpr UUID(UUID&&) noexcept = default;
  /// Default move-assignable identifier.
  constexpr UUID& operator=(UUID&&) noexcept = default;

  /**
   * @brief Implicitly converts the UUID to its underlying 64-bit integer.
   *
   * @return Raw 64-bit unsigned integer value.
   */
  constexpr operator std::uint64_t() const noexcept {
    return m_uuid;
  }

  /**
   * @brief Checks whether this UUID is non-zero (valid).
   *
   * @return true if m_uuid != 0, false otherwise.
   */
  [[nodiscard]] constexpr bool is_valid() const noexcept {
    return m_uuid != 0ULL;
  }

  /**
   * @brief Formats the 64-bit UUID as a 16-character hexadecimal string without heap allocation.
   *
   * @param out_buffer Destination character span (requires >= 17 bytes for null termination).
   * @return Number of hex characters written (excluding null terminator), or 0 if buffer is too small.
   */
  [[nodiscard]] std::size_t to_hex_string(std::span<char> out_buffer) const noexcept {
    if (out_buffer.size() < 17) {
      return 0;
    }
    const auto res = std::format_to_n(out_buffer.data(), 16, "{:016x}", m_uuid);
    *res.out = '\0';
    return 16;
  }

  /**
   * @brief Three-way comparison operator supporting ==, !=, <, <=, >, >=.
   *
   * @param rhs Right-hand side UUID.
   * @return Ordering relationship.
   */
  [[nodiscard]] constexpr auto operator<=>(const UUID& rhs) const noexcept = default;

private:
  /// Underlying 64-bit identifier (0 denotes an invalid/null UUID).
  std::uint64_t m_uuid{0};
};

static_assert(sizeof(UUID) == 8, "UUID must be 64-bit (8 bytes)");

} // namespace KanVerse::Core

namespace std {

template <>
struct hash<KanVerse::Core::UUID> {
  /**
   * @brief Computes a hash value for KanVerse::Core::UUID.
   *
   * @param uuid Identifier to hash.
   * @return Hash code matching std::hash<std::uint64_t>.
   */
  [[nodiscard]] std::size_t operator()(const KanVerse::Core::UUID& uuid) const noexcept {
    return std::hash<std::uint64_t>{}(static_cast<std::uint64_t>(uuid));
  }
};

} // namespace std
