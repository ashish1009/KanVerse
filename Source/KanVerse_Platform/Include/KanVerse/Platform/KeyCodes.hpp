/**
 * @file KeyCodes.hpp
 * @brief Platform-agnostic keyboard key code definitions for KanVerse.
 *
 * Defines KanVerse::Platform::KeyCode mapping standard printable ASCII keys,
 * function keys, navigation keys, and modifier keys, plus std::formatter support.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>
#include <format>

namespace KanVerse::Platform {

/**
 * @enum KeyCode
 * @brief Cross-platform virtual key identifiers.
 */
enum class KeyCode : std::uint16_t {
  Unknown = 0,

  // Printable ASCII keys
  Space      = 32,
  Apostrophe = 39,
  Comma      = 44,
  Minus      = 45,
  Period     = 46,
  Slash      = 47,

  D0 = 48,
  D1 = 49,
  D2 = 50,
  D3 = 51,
  D4 = 52,
  D5 = 53,
  D6 = 54,
  D7 = 55,
  D8 = 56,
  D9 = 57,

  Semicolon = 59,
  Equal     = 61,

  A = 65,
  B = 66,
  C = 67,
  D = 68,
  E = 69,
  F = 70,
  G = 71,
  H = 72,
  I = 73,
  J = 74,
  K = 75,
  L = 76,
  M = 77,
  N = 78,
  O = 79,
  P = 80,
  Q = 81,
  R = 82,
  S = 83,
  T = 84,
  U = 85,
  V = 86,
  W = 87,
  X = 88,
  Y = 89,
  Z = 90,

  LeftBracket  = 91,
  Backslash    = 92,
  RightBracket = 93,
  GraveAccent  = 96,

  // Control & navigation keys
  Escape    = 256,
  Enter     = 257,
  Tab       = 258,
  Backspace = 259,
  Delete    = 261,
  Right     = 262,
  Left      = 263,
  Down      = 264,
  Up        = 265,
  CapsLock  = 280,

  // Function keys
  F1  = 290,
  F2  = 291,
  F3  = 292,
  F4  = 293,
  F5  = 294,
  F6  = 295,
  F7  = 296,
  F8  = 297,
  F9  = 298,
  F10 = 299,
  F11 = 300,
  F12 = 301,

  // Modifier keys
  LeftShift    = 340,
  LeftControl  = 341,
  LeftAlt      = 342,
  LeftCommand  = 343,
  RightShift   = 344,
  RightControl = 345,
  RightAlt     = 346,
  RightCommand = 347
};

} // namespace KanVerse::Platform

template <>
struct std::formatter<KanVerse::Platform::KeyCode> : std::formatter<std::uint16_t> {
  auto format(KanVerse::Platform::KeyCode key, std::format_context& ctx) const {
    return std::formatter<std::uint16_t>::format(static_cast<std::uint16_t>(key), ctx);
  }
};
