/**
 * @file Version.cpp
 * @brief Translation unit validating KanVerse::Core::Version under C++23.
 *
 * Verifies that <KanVerse/Core/Version.hpp> compiles cleanly as part of the
 * KanVerse_Core static library target and provides a concrete object symbol
 * for archiving libKanVerse_Core.a.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Version.hpp>

namespace KanVerse::Core {

static_assert(EngineVersion{}.major == 0, "Expected EngineVersion::major == 0");
static_assert(EngineVersion{}.minor == 1, "Expected EngineVersion::minor == 1");
static_assert(EngineVersion{}.patch == 0, "Expected EngineVersion::patch == 0");
static_assert(!get_engine_name().empty(), "Engine name must not be empty");
static_assert(!get_version_string().empty(), "Version string must not be empty");

/**
 * @brief Exposes the compile-time version string as a linked library symbol.
 *
 * Ensures the KanVerse_Core static archive contains a concrete object symbol
 * while returning the consteval-evaluated version string.
 *
 * @return Non-owning std::string_view of the engine semantic version.
 */
[[nodiscard]] std::string_view query_linked_version_string() noexcept {
    constexpr std::string_view version = get_version_string();
    return version;
}

} // namespace KanVerse::Core
