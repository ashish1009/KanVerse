/**
 * @file KeyEvent.hpp
 * @brief Keyboard input event definitions.
 *
 * Defines KeyEvent, KeyPressedEvent, KeyReleasedEvent, and KeyTypedEvent
 * under KanVerse::Core::Events.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>

#include <format>

namespace KanVerse::Core::Events {

/**
 * @class KeyEvent
 * @brief Abstract base class for all keyboard-related input events.
 */
class KeyEvent : public Event {
public:
  /**
   * @brief Returns the platform-agnostic key code associated with this event.
   *
   * @return Integer key code.
   */
  [[nodiscard]] constexpr int get_key_code() const noexcept {
    return m_key_code;
  }

  EVENT_CLASS_CATEGORY(EventCategory::Keyboard | EventCategory::Input)

protected:
  /**
   * @brief Constructs a KeyEvent with the target key code.
   *
   * @param key_code Integer key code.
   */
  explicit constexpr KeyEvent(int key_code) noexcept
    : m_key_code(key_code) {}

  /// Key code associated with the event.
  int m_key_code{0};
};

/**
 * @class KeyPressedEvent
 * @brief Event emitted when a keyboard key is pressed or auto-repeated.
 */
class KeyPressedEvent final : public KeyEvent {
public:
  /**
   * @brief Constructs a KeyPressedEvent.
   *
   * @param key_code Key code pressed.
   * @param repeat_count Number of OS key-repeat ticks (0 on initial press).
   */
  constexpr KeyPressedEvent(int key_code, int repeat_count) noexcept
    : KeyEvent(key_code)
    , m_repeat_count(repeat_count) {}

  /**
   * @brief Returns the key-repeat count (0 for initial press, >= 1 for repeats).
   *
   * @return Repeat count.
   */
  [[nodiscard]] constexpr int get_repeat_count() const noexcept {
    return m_repeat_count;
  }

  /**
   * @brief Formats the key press event for diagnostic logging.
   *
   * @return Formatted string with key code and repeat count.
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("KeyPressedEvent: {} ({} repeats)", m_key_code, m_repeat_count);
  }

  EVENT_CLASS_TYPE(KeyPressed)

private:
  /// Number of key-repeat events generated while held.
  int m_repeat_count{0};
};

/**
 * @class KeyReleasedEvent
 * @brief Event emitted when a held keyboard key is released.
 */
class KeyReleasedEvent final : public KeyEvent {
public:
  /**
   * @brief Constructs a KeyReleasedEvent.
   *
   * @param key_code Key code released.
   */
  explicit constexpr KeyReleasedEvent(int key_code) noexcept
    : KeyEvent(key_code) {}

  /**
   * @brief Formats the key release event for diagnostic logging.
   *
   * @return Formatted string with key code.
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("KeyReleasedEvent: {}", m_key_code);
  }

  EVENT_CLASS_TYPE(KeyReleased)
};

/**
 * @class KeyTypedEvent
 * @brief Event emitted when a printable character is typed for text input.
 */
class KeyTypedEvent final : public KeyEvent {
public:
  /**
   * @brief Constructs a KeyTypedEvent.
   *
   * @param key_code Unicode / character code typed.
   */
  explicit constexpr KeyTypedEvent(int key_code) noexcept
    : KeyEvent(key_code) {}

  /**
   * @brief Formats the character typed event for diagnostic logging.
   *
   * @return Formatted string with character code.
   */
  [[nodiscard]] std::string to_string() const override {
    return std::format("KeyTypedEvent: {}", m_key_code);
  }

  EVENT_CLASS_TYPE(KeyTyped)
};

} // namespace KanVerse::Core::Events
