/**
 * @file Version.hpp
 * @brief Compile-time engine identity and semantic version metadata.
 *
 * Provides constexpr version constants and consteval query utilities under
 * KanVerse::Core to verify C++23 compilation and expose engine build identity
 * with zero runtime overhead.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <string_view>

namespace KanVerse::Core {

/**
 * @struct EngineVersion
 * @brief Semantic version numbers for the KanVerse engine.
 *
 * Stores Major, Minor, and Patch version components as 32-bit unsigned
 * integers with compile-time defaults.
 */
struct EngineVersion final {
    /// Major version number (incremented on incompatible architectural changes).
    std::uint32_t major{0};

    /// Minor version number (incremented on backwards-compatible feature additions).
    std::uint32_t minor{1};

    /// Patch version number (incremented on backwards-compatible bug fixes).
    std::uint32_t patch{0};
};

/**
 * @brief Returns the human-readable engine name.
 *
 * Evaluated strictly at compile time via C++23 consteval.
 *
 * @return Compile-time std::string_view containing "KanVerse Engine".
 */
[[nodiscard]] consteval std::string_view get_engine_name() noexcept {
    return "KanVerse Engine";
}

/**
 * @brief Returns the semantic version string of the KanVerse engine.
 *
 * Evaluated strictly at compile time via C++23 consteval.
 *
 * @return Compile-time std::string_view containing "0.1.0-dev".
 * @see EngineVersion
 */
[[nodiscard]] consteval std::string_view get_version_string() noexcept {
    return "0.1.0-dev";
}

} // namespace KanVerse::Core
