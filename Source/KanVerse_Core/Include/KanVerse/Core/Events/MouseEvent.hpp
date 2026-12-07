/**
 * @file MouseEvent.hpp
 * @brief Mouse cursor, scroll wheel, and button event definitions.
 *
 * Defines MouseMovedEvent, MouseScrolledEvent, MouseButtonEvent,
 * MouseButtonPressedEvent, and MouseButtonReleasedEvent under
 * KanVerse::Core::Events.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>

#include <format>

namespace KanVerse::Core::Events {

/**
 * @class MouseMovedEvent
 * @brief Event emitted when the mouse cursor moves within the window.
 */
class MouseMovedEvent final : public Event {
public:
  /**
   * @brief Constructs a MouseMovedEvent with cursor coordinates.
   *
   * @param x Horizontal cursor position in window points.
   * @param y Vertical cursor position in window points.
   */
  constexpr MouseMovedEvent(float x, float y) noexcept
    : m_x(x)
    , m_y(y) {}

  /**
   * @brief Returns the horizontal cursor coordinate.
   *
   * @return X coordinate.
   */
  [[nodiscard]] constexpr float get_x() const noexcept {
    return m_x;
  }

  /**
   * @brief Returns the vertical cursor coordinate.
   *
   * @return Y coordinate.
   */
  [[nodiscard]] constexpr float get_y() const noexcept {
    return m_y;
  }

  /**
   * @brief Formats the cursor position for diagnostic logging.
   *
   * @return Formatted string "MouseMovedEvent: x, y".
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("MouseMovedEvent: {}, {}", m_x, m_y);
  }

  EVENT_CLASS_TYPE(MouseMoved)
  EVENT_CLASS_CATEGORY(EventCategory::Mouse | EventCategory::Input)

private:
  /// Cursor X coordinate.
  float m_x{0.0f};

  /// Cursor Y coordinate.
  float m_y{0.0f};
};

/**
 * @class MouseScrolledEvent
 * @brief Event emitted when the mouse wheel or trackpad scrolls.
 */
class MouseScrolledEvent final : public Event {
public:
  /**
   * @brief Constructs a MouseScrolledEvent with scroll deltas.
   *
   * @param x_offset Horizontal scroll delta.
   * @param y_offset Vertical scroll delta.
   */
  constexpr MouseScrolledEvent(float x_offset, float y_offset) noexcept
    : m_x_offset(x_offset)
    , m_y_offset(y_offset) {}

  /**
   * @brief Returns the horizontal scroll offset.
   *
   * @return X scroll delta.
   */
  [[nodiscard]] constexpr float get_x_offset() const noexcept {
    return m_x_offset;
  }

  /**
   * @brief Returns the vertical scroll offset.
   *
   * @return Y scroll delta.
   */
  [[nodiscard]] constexpr float get_y_offset() const noexcept {
    return m_y_offset;
  }

  /**
   * @brief Formats the scroll deltas for diagnostic logging.
   *
   * @return Formatted string "MouseScrolledEvent: x, y".
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("MouseScrolledEvent: {}, {}", m_x_offset, m_y_offset);
  }

  EVENT_CLASS_TYPE(MouseScrolled)
  EVENT_CLASS_CATEGORY(EventCategory::Mouse | EventCategory::Input)

private:
  /// Horizontal scroll delta.
  float m_x_offset{0.0f};

  /// Vertical scroll delta.
  float m_y_offset{0.0f};
};

/**
 * @class MouseButtonEvent
 * @brief Abstract base class for mouse button press and release events.
 */
class MouseButtonEvent : public Event {
public:
  /**
   * @brief Returns the mouse button index associated with this event.
   *
   * @return Mouse button code.
   */
  [[nodiscard]] constexpr int get_mouse_button() const noexcept {
    return m_button;
  }

  EVENT_CLASS_CATEGORY(EventCategory::Mouse | EventCategory::Input | EventCategory::MouseButton)

protected:
  /**
   * @brief Constructs a MouseButtonEvent for the specified button.
   *
   * @param button Mouse button index.
   */
  explicit constexpr MouseButtonEvent(int button) noexcept
    : m_button(button) {}

  /// Mouse button index.
  int m_button{0};
};

/**
 * @class MouseButtonPressedEvent
 * @brief Event emitted when a mouse button is pressed down.
 */
class MouseButtonPressedEvent final : public MouseButtonEvent {
public:
  /**
   * @brief Constructs a MouseButtonPressedEvent.
   *
   * @param button Mouse button index pressed.
   */
  explicit constexpr MouseButtonPressedEvent(int button) noexcept
    : MouseButtonEvent(button) {}

  /**
   * @brief Formats the mouse button press for diagnostic logging.
   *
   * @return Formatted string with button index.
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("MouseButtonPressedEvent: {}", m_button);
  }

  EVENT_CLASS_TYPE(MouseButtonPressed)
};

/**
 * @class MouseButtonReleasedEvent
 * @brief Event emitted when a mouse button is released.
 */
class MouseButtonReleasedEvent final : public MouseButtonEvent {
public:
  /**
   * @brief Constructs a MouseButtonReleasedEvent.
   *
   * @param button Mouse button index released.
   */
  explicit constexpr MouseButtonReleasedEvent(int button) noexcept
    : MouseButtonEvent(button) {}

  /**
   * @brief Formats the mouse button release for diagnostic logging.
   *
   * @return Formatted string with button index.
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("MouseButtonReleasedEvent: {}", m_button);
  }

  EVENT_CLASS_TYPE(MouseButtonReleased)
};

} // namespace KanVerse::Core::Events
