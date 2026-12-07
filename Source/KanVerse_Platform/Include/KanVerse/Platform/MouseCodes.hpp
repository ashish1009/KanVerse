/**
 * @file MouseCodes.hpp
 * @brief Platform-agnostic mouse button code definitions for KanVerse.
 *
 * Defines KanVerse::Platform::MouseCode with standard button indices and
 * std::formatter support.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <format>

namespace KanVerse::Platform {

/**
 * @enum MouseCode
 * @brief Cross-platform mouse button identifiers.
 */
enum class MouseCode : std::uint8_t {
  Button0 = 0,
  Button1 = 1,
  Button2 = 2,
  Button3 = 3,
  Button4 = 4,

  ButtonLeft   = Button0,
  ButtonRight  = Button1,
  ButtonMiddle = Button2
};

} // namespace KanVerse::Platform

template <>
struct std::formatter<KanVerse::Platform::MouseCode> : std::formatter<std::uint8_t> {
  auto format(KanVerse::Platform::MouseCode button, std::format_context& ctx) const {
    return std::formatter<std::uint8_t>::format(static_cast<std::uint8_t>(button), ctx);
  }
};
