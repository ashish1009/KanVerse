/**
 * @file TimeStep.hpp
 * @brief Lightweight frame delta-time value type in seconds and milliseconds.
 *
 * Defines KanVerse::Core::TimeStep for passing frame delta intervals cleanly
 * across engine subsystems, layers, and simulation ticks.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

namespace KanVerse::Core {

/**
 * @class TimeStep
 * @brief Value wrapper around a frame delta duration in seconds.
 */
class TimeStep final {
public:
  /**
   * @brief Constructs a TimeStep from a duration in seconds.
   *
   * @param time Delta time in seconds (defaults to 0.0f).
   */
  constexpr TimeStep(float time = 0.0f) noexcept
    : m_time(time) {}

  /**
   * @brief Returns the delta time in seconds.
   *
   * @return Frame delta duration in seconds.
   */
  [[nodiscard]] constexpr float get_seconds() const noexcept {
    return m_time;
  }

  /**
   * @brief Returns the delta time in milliseconds.
   *
   * @return Frame delta duration in milliseconds (seconds * 1000.0f).
   */
  [[nodiscard]] constexpr float get_milliseconds() const noexcept {
    return m_time * 1000.0f;
  }

  /**
   * @brief Implicitly converts the TimeStep to a float in seconds.
   *
   * @return Frame delta duration in seconds.
   */
  constexpr operator float() const noexcept {
    return m_time;
  }

private:
  /// Frame delta time stored in seconds.
  float m_time{0.0f};
};

} // namespace KanVerse::Core
