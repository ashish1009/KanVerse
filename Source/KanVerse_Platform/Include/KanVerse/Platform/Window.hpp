/**
 * @file Window.hpp
 * @brief Abstract platform-agnostic window interface for the KanVerse engine.
 *
 * Defines the KanVerse::Platform::IWindow interface used by engine and editor
 * layers to poll OS events, query lifecycle state, bind event callbacks,
 * control cursor/title properties, and retrieve the native window handle.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Events/Event.hpp>

#include <cstdint>
#include <functional>
#include <string_view>
#include <utility>

namespace KanVerse::Platform {

/**
 * @class IWindow
 * @brief Abstract interface representing a native OS window.
 *
 * Enforces Dependency Inversion (DIP) so higher-level engine subsystems
 * interact with a uniform window contract regardless of the underlying
 * platform backend (AppKit, Win32, etc.).
 */
class IWindow {
public:
  /// Callback signature invoked when the window emits a stack-allocated Event.
  using EventCallbackFn = std::function<void(KanVerse::Core::Events::Event&)>;

  /**
   * @brief Virtual destructor ensuring safe polymorphic destruction.
   */
  virtual ~IWindow() = default;

  /**
   * @brief Polls and dispatches pending operating system window events.
   *
   * Drains the platform event queue for this window without blocking the
   * calling thread.
   *
   * @note Must be called from the main UI thread.
   */
  virtual void poll_events() noexcept = 0;

  /**
   * @brief Checks whether the window has been requested to close.
   *
   * @return true if the user or system initiated a close request, false otherwise.
   */
  [[nodiscard]] virtual bool should_close() const noexcept = 0;

  /**
   * @brief Retrieves the underlying OS-specific window handle.
   *
   * @return Opaque pointer to the native window object (e.g., NSWindow* on macOS),
   *         or nullptr if the handle is unavailable.
   */
  [[nodiscard]] virtual void* get_native_handle() const noexcept = 0;

  /**
   * @brief Registers the event callback invoked for window and input events.
   *
   * @param callback Function object receiving stack-allocated Event references.
   */
  virtual void set_event_callback(const EventCallbackFn& callback) = 0;

  /**
   * @brief Updates the window title bar text at runtime.
   *
   * @param title UTF-8 window title string.
   */
  virtual void set_title(std::string_view title) = 0;

  /**
   * @brief Shows or hides the OS mouse cursor when inside the window.
   *
   * @param visible true to show the cursor, false to hide it.
   */
  virtual void set_cursor_visible(bool visible) = 0;

  /**
   * @brief Queries whether the OS mouse cursor is currently visible.
   *
   * @return true if visible, false if hidden.
   */
  [[nodiscard]] virtual bool is_cursor_visible() const noexcept = 0;

  /**
   * @brief Moves the window's top-left/origin screen position.
   *
   * @param x Screen X coordinate in points.
   * @param y Screen Y coordinate in points.
   */
  virtual void set_position(int x, int y) = 0;

  /**
   * @brief Returns the window's current screen position.
   *
   * @return Pair of {x, y} coordinates in points.
   */
  [[nodiscard]] virtual std::pair<int, int> get_position() const noexcept = 0;

  /**
   * @brief Resizes the window content area.
   *
   * @param width Content width in points.
   * @param height Content height in points.
   */
  virtual void set_size(std::uint32_t width, std::uint32_t height) = 0;

  /**
   * @brief Returns the window's current content dimensions.
   *
   * @return Pair of {width, height} in points.
   */
  [[nodiscard]] virtual std::pair<std::uint32_t, std::uint32_t> get_size() const noexcept = 0;

  /**
   * @brief Translates the window on screen by a delta offset.
   *
   * @param delta_x Horizontal delta in points (+right).
   * @param delta_y Vertical delta in points (+down).
   */
  virtual void move_by(float delta_x, float delta_y) = 0;

  /**
   * @brief Initiates native OS window dragging from the current mouse event.
   */
  virtual void begin_native_drag() noexcept = 0;

  /**
   * @brief Queries whether the window is currently maximized/zoomed.
   *
   * @return true if maximized, false otherwise.
   */
  [[nodiscard]] virtual bool is_maximized() const noexcept = 0;

  /**
   * @brief Maximizes or restores the window.
   *
   * @param maximized true to maximize/zoom, false to restore.
   */
  virtual void set_maximized(bool maximized) = 0;

  /**
   * @brief Expands the window to fill the active screen's visible frame.
   */
  virtual void maximize() = 0;

  /**
   * @brief Minimizes the window to the OS dock/taskbar.
   */
  virtual void minimize() {
  }

  /**
   * @brief Shows or hides the native macOS red/yellow/green traffic lights.
   *
   * @param visible true to show native traffic lights, false to hide them.
   */
  virtual void set_traffic_lights_visible(bool visible) {
    (void)visible;
  }

  /**
   * @brief Enables or disables transparent frameless window mode (e.g. Welcome Screen).
   *
   * @param enabled true for transparent clear background and hidden traffic lights.
   */
  virtual void set_transparent_mode(bool enabled) {
    (void)enabled;
  }

  /**
   * @brief Resizes the window content area and centers it on the active screen.
   *
   * @param width Content width in points.
   * @param height Content height in points.
   */
  virtual void set_size_and_center(std::uint32_t width, std::uint32_t height) {
    set_size(width, height);
  }

protected:
  /**
   * @brief Protected default constructor to prevent direct instantiation.
   */
  IWindow() = default;

  /// Non-copyable interface.
  IWindow(const IWindow&) = delete;
  /// Non-copyable interface.
  IWindow& operator=(const IWindow&) = delete;
  /// Non-movable interface.
  IWindow(IWindow&&) = delete;
  /// Non-movable interface.
  IWindow& operator=(IWindow&&) = delete;
};

} // namespace KanVerse::Platform
