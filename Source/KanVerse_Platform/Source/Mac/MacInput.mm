/**
 * @file MacInput.mm
 * @brief macOS CoreGraphics/AppKit implementation of KanVerse::Platform::Input.
 *
 * Queries instantaneous keyboard and mouse button states via CoreGraphics
 * CGEventSourceKeyState / CGEventSourceButtonState and cursor coordinates via
 * NSEvent/NSWindow.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Platform/Input.hpp>

#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>

#include <cstdint>

namespace KanVerse::Platform {

namespace {

/// Sentinel macOS virtual keycode for unmapped keys.
constexpr CGKeyCode INVALID_MAC_KEY_CODE{0xFFFF};

/// Tracks whether the hardware cursor is currently locked for free-look.
bool s_cursor_locked{false};

/// Tracks whether a previous unlocked cursor position has been recorded.
bool s_has_last_mouse_pos{false};

/// Last recorded unlocked cursor X coordinate.
float s_last_mouse_x{0.0f};

/// Last recorded unlocked cursor Y coordinate.
float s_last_mouse_y{0.0f};

/**
 * @brief Translates KanVerse::Platform::KeyCode to macOS CGKeyCode.
 *
 * @param key Cross-platform KeyCode enumerator.
 * @return Native macOS virtual key code, or INVALID_MAC_KEY_CODE if unmapped.
 */
[[nodiscard]] constexpr CGKeyCode to_mac_key_code(KeyCode key) noexcept {
  switch (key) {
    case KeyCode::A:            return 0x00;
    case KeyCode::S:            return 0x01;
    case KeyCode::D:            return 0x02;
    case KeyCode::F:            return 0x03;
    case KeyCode::H:            return 0x04;
    case KeyCode::G:            return 0x05;
    case KeyCode::Z:            return 0x06;
    case KeyCode::X:            return 0x07;
    case KeyCode::C:            return 0x08;
    case KeyCode::V:            return 0x09;
    case KeyCode::B:            return 0x0B;
    case KeyCode::Q:            return 0x0C;
    case KeyCode::W:            return 0x0D;
    case KeyCode::E:            return 0x0E;
    case KeyCode::R:            return 0x0F;
    case KeyCode::Y:            return 0x10;
    case KeyCode::T:            return 0x11;
    case KeyCode::D1:           return 0x12;
    case KeyCode::D2:           return 0x13;
    case KeyCode::D3:           return 0x14;
    case KeyCode::D4:           return 0x15;
    case KeyCode::D6:           return 0x16;
    case KeyCode::D5:           return 0x17;
    case KeyCode::Equal:        return 0x18;
    case KeyCode::D9:           return 0x19;
    case KeyCode::D7:           return 0x1A;
    case KeyCode::Minus:        return 0x1B;
    case KeyCode::D8:           return 0x1C;
    case KeyCode::D0:           return 0x1D;
    case KeyCode::RightBracket: return 0x1E;
    case KeyCode::O:            return 0x1F;
    case KeyCode::U:            return 0x20;
    case KeyCode::LeftBracket:  return 0x21;
    case KeyCode::I:            return 0x22;
    case KeyCode::P:            return 0x23;
    case KeyCode::Enter:        return 0x24;
    case KeyCode::L:            return 0x25;
    case KeyCode::J:            return 0x26;
    case KeyCode::Apostrophe:   return 0x27;
    case KeyCode::K:            return 0x28;
    case KeyCode::Semicolon:    return 0x29;
    case KeyCode::Backslash:    return 0x2A;
    case KeyCode::Comma:        return 0x2B;
    case KeyCode::Slash:        return 0x2C;
    case KeyCode::N:            return 0x2D;
    case KeyCode::M:            return 0x2E;
    case KeyCode::Period:       return 0x2F;
    case KeyCode::Tab:          return 0x30;
    case KeyCode::Space:        return 0x31;
    case KeyCode::GraveAccent:  return 0x32;
    case KeyCode::Backspace:    return 0x33;
    case KeyCode::Escape:       return 0x35;
    case KeyCode::RightCommand: return 0x36;
    case KeyCode::LeftCommand:  return 0x37;
    case KeyCode::LeftShift:    return 0x38;
    case KeyCode::CapsLock:     return 0x39;
    case KeyCode::LeftAlt:      return 0x3A;
    case KeyCode::LeftControl:  return 0x3B;
    case KeyCode::RightShift:   return 0x3C;
    case KeyCode::RightAlt:     return 0x3D;
    case KeyCode::RightControl: return 0x3E;
    case KeyCode::F1:           return 0x7A;
    case KeyCode::F2:           return 0x78;
    case KeyCode::F3:           return 0x63;
    case KeyCode::F4:           return 0x76;
    case KeyCode::F5:           return 0x60;
    case KeyCode::F6:           return 0x61;
    case KeyCode::F7:           return 0x62;
    case KeyCode::F8:           return 0x64;
    case KeyCode::F9:           return 0x65;
    case KeyCode::F10:          return 0x6D;
    case KeyCode::F11:          return 0x67;
    case KeyCode::F12:          return 0x6F;
    case KeyCode::Delete:       return 0x75;
    case KeyCode::Left:         return 0x7B;
    case KeyCode::Right:        return 0x7C;
    case KeyCode::Down:         return 0x7D;
    case KeyCode::Up:           return 0x7E;
    default:                    return INVALID_MAC_KEY_CODE;
  }
}

} // namespace

bool Input::is_key_pressed(KeyCode key) noexcept {
  const CGKeyCode mac_key = to_mac_key_code(key);
  if (mac_key == INVALID_MAC_KEY_CODE) {
    return false;
  }
  return CGEventSourceKeyState(kCGEventSourceStateCombinedSessionState, mac_key);
}

bool Input::is_mouse_button_pressed(MouseCode button) noexcept {
  return CGEventSourceButtonState(
    kCGEventSourceStateCombinedSessionState,
    static_cast<CGMouseButton>(button));
}

std::pair<float, float> Input::get_mouse_position() noexcept {
  @autoreleasepool {
    const NSPoint screen_pos = [NSEvent mouseLocation];
    NSWindow* key_window = [NSApp keyWindow];
    if (key_window != nil) {
      const NSRect screen_rect = NSMakeRect(screen_pos.x, screen_pos.y, 0.0, 0.0);
      const NSRect window_rect = [key_window convertRectFromScreen:screen_rect];
      return {
        static_cast<float>(window_rect.origin.x),
        static_cast<float>(window_rect.origin.y)
      };
    }
    return {
      static_cast<float>(screen_pos.x),
      static_cast<float>(screen_pos.y)
    };
  }
}

float Input::get_mouse_x() noexcept {
  return get_mouse_position().first;
}

float Input::get_mouse_y() noexcept {
  return get_mouse_position().second;
}

std::pair<float, float> Input::get_mouse_delta() noexcept {
  if (s_cursor_locked) {
    int32_t dx{0};
    int32_t dy{0};
    CGGetLastMouseDelta(&dx, &dy);
    return {static_cast<float>(dx), static_cast<float>(dy)};
  }

  const auto [x, y] = get_mouse_position();
  if (!s_has_last_mouse_pos) {
    s_last_mouse_x = x;
    s_last_mouse_y = y;
    s_has_last_mouse_pos = true;
    return {0.0f, 0.0f};
  }

  const float dx = x - s_last_mouse_x;
  const float dy = y - s_last_mouse_y;
  s_last_mouse_x = x;
  s_last_mouse_y = y;
  return {dx, dy};
}

void Input::set_cursor_locked(bool locked) {
  if (s_cursor_locked == locked) {
    return;
  }

  s_cursor_locked = locked;
  CGAssociateMouseAndMouseCursorPosition(locked ? false : true);

  @autoreleasepool {
    if (locked) {
      [NSCursor hide];
      int32_t discard_x{0};
      int32_t discard_y{0};
      CGGetLastMouseDelta(&discard_x, &discard_y);
    } else {
      [NSCursor unhide];
      s_has_last_mouse_pos = false;
    }
  }
}

bool Input::is_cursor_locked() noexcept {
  return s_cursor_locked;
}

} // namespace KanVerse::Platform
