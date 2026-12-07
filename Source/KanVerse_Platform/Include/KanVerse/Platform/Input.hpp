/**
 * @file Input.hpp
 * @brief Static platform-agnostic hardware input polling interface.
 *
 * Declares KanVerse::Platform::Input for querying instantaneous keyboard,
 * mouse button, and cursor position state without dynamic heap allocations.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Platform/KeyCodes.hpp>
#include <KanVerse/Platform/MouseCodes.hpp>

#include <utility>

namespace KanVerse::Platform {

/**
 * @class Input
 * @brief Static hardware input polling API implemented per OS platform.
 */
class Input final {
public:
  Input() = delete;

  /**
   * @brief Queries whether the specified keyboard key is currently held down.
   *
   * @param key Cross-platform KeyCode to test.
   * @return true if the key is pressed, false otherwise.
   */
  [[nodiscard]] static bool is_key_pressed(KeyCode key) noexcept;

  /**
   * @brief Queries whether the specified mouse button is currently held down.
   *
   * @param button Cross-platform MouseCode to test.
   * @return true if the button is pressed, false otherwise.
   */
  [[nodiscard]] static bool is_mouse_button_pressed(MouseCode button) noexcept;

  /**
   * @brief Returns the current mouse cursor position (x, y).
   *
   * @return Pair of {x, y} coordinates in window/screen points.
   */
  [[nodiscard]] static std::pair<float, float> get_mouse_position() noexcept;

  /**
   * @brief Returns the current horizontal mouse cursor coordinate.
   *
   * @return Cursor X coordinate in points.
   */
  [[nodiscard]] static float get_mouse_x() noexcept;

  /**
   * @brief Returns the current vertical mouse cursor coordinate.
   *
   * @return Cursor Y coordinate in points.
   */
  [[nodiscard]] static float get_mouse_y() noexcept;
};

} // namespace KanVerse::Platform
