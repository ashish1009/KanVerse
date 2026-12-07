/**
 * @file ApplicationEvent.hpp
 * @brief Window and application lifecycle event definitions.
 *
 * Defines WindowResizeEvent, WindowCloseEvent, and WindowFocusEvent under
 * KanVerse::Core::Events for stack-allocated event dispatch.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>

#include <cstdint>
#include <format>

namespace KanVerse::Core::Events {

/**
 * @class WindowResizeEvent
 * @brief Event emitted when a native window's content dimensions change.
 */
class WindowResizeEvent final : public Event {
public:
  /**
   * @brief Constructs a WindowResizeEvent with the new content dimensions.
   *
   * @param width New logical content width in points/pixels.
   * @param height New logical content height in points/pixels.
   */
  constexpr WindowResizeEvent(std::uint32_t width, std::uint32_t height) noexcept
    : m_width(width)
    , m_height(height) {}

  /**
   * @brief Returns the updated window width.
   *
   * @return Width in points/pixels.
   */
  [[nodiscard]] constexpr std::uint32_t get_width() const noexcept {
    return m_width;
  }

  /**
   * @brief Returns the updated window height.
   *
   * @return Height in points/pixels.
   */
  [[nodiscard]] constexpr std::uint32_t get_height() const noexcept {
    return m_height;
  }

  /**
   * @brief Formats the resize dimensions for diagnostic logging.
   *
   * @return Formatted string "WindowResizeEvent: WxH".
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("WindowResizeEvent: {}x{}", m_width, m_height);
  }

  EVENT_CLASS_TYPE(WindowResize)
  EVENT_CLASS_CATEGORY(EventCategory::Application)

private:
  /// New window width.
  std::uint32_t m_width{0};

  /// New window height.
  std::uint32_t m_height{0};
};

/**
 * @class WindowCloseEvent
 * @brief Event emitted when the user or OS requests closing the window.
 */
class WindowCloseEvent final : public Event {
public:
  /**
   * @brief Default-constructs a WindowCloseEvent.
   */
  constexpr WindowCloseEvent() noexcept = default;

  EVENT_CLASS_TYPE(WindowClose)
  EVENT_CLASS_CATEGORY(EventCategory::Application)
};

/**
 * @class WindowFocusEvent
 * @brief Event emitted when the native window gains or loses keyboard focus.
 */
class WindowFocusEvent final : public Event {
public:
  /**
   * @brief Constructs a WindowFocusEvent with the active focus state.
   *
   * @param focused true if the window gained focus, false if it lost focus.
   */
  explicit constexpr WindowFocusEvent(bool focused) noexcept
    : m_focused(focused) {}

  /**
   * @brief Checks whether the window is currently focused.
   *
   * @return true if focused, false otherwise.
   */
  [[nodiscard]] constexpr bool is_focused() const noexcept {
    return m_focused;
  }

  /**
   * @brief Formats the focus transition for diagnostic logging.
   *
   * @return Formatted string "WindowFocusEvent: true/false".
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("WindowFocusEvent: {}", m_focused);
  }

  EVENT_CLASS_TYPE(WindowFocus)
  EVENT_CLASS_CATEGORY(EventCategory::Application)

private:
  /// Active focus state flag.
  bool m_focused{false};
};

} // namespace KanVerse::Core::Events
