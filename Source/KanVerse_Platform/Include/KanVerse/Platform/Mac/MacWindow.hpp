/**
 * @file MacWindow.hpp
 * @brief macOS AppKit implementation of the IWindow interface.
 *
 * Declares KanVerse::Platform::MacWindow, which wraps a native NSWindow,
 * custom NSView responder, and Cocoa delegate behind a C++23 PIMPL boundary
 * so pure C++ translation units never depend on Objective-C headers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Platform/Window.hpp>

#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

namespace KanVerse::Platform {

/**
 * @class MacWindow
 * @brief Native macOS window backed by AppKit's NSWindow.
 *
 * Manages creation, centering, event polling, Cocoa event translation,
 * cursor/title controls, and deterministic RAII teardown without Storyboard
 * or XIB dependencies.
 */
class MacWindow final : public IWindow {
public:
  /**
   * @brief Constructs and displays a centered native macOS window.
   *
   * Initializes an NSWindow with titled, closable, miniaturizable, and
   * resizable style masks, configures its tracking NSView, centers it on the
   * main screen, and orders it to the front.
   *
   * @param title UTF-8 window title displayed in the title bar.
   * @param width Initial content width in points (must be > 0).
   * @param height Initial content height in points (must be > 0).
   * @note Must be invoked on the main Cocoa UI thread after NSApplication setup.
   */
  explicit MacWindow(std::string_view title = "KanVerse Kreator - Viewport",
                     std::uint32_t width = 1280,
                     std::uint32_t height = 720) noexcept;

  /**
   * @brief Destroys the native window and releases AppKit resources.
   */
  ~MacWindow() noexcept override;

  /// Non-copyable window resource.
  MacWindow(const MacWindow&) = delete;
  /// Non-copyable window resource.
  MacWindow& operator=(const MacWindow&) = delete;
  /// Non-movable window resource.
  MacWindow(MacWindow&&) = delete;
  /// Non-movable window resource.
  MacWindow& operator=(MacWindow&&) = delete;

  /**
   * @brief Polls and dispatches pending AppKit events for the application.
   *
   * Drains all queued NSEvent instances up to the current timestamp inside
   * an autorelease pool without blocking.
   *
   * @note Must be called on the main UI thread.
   */
  void poll_events() noexcept override;

  /**
   * @brief Queries whether the window close button or system close was triggered.
   *
   * @return true if the window has been marked for closing, false otherwise.
   */
  [[nodiscard]] bool should_close() const noexcept override;

  /**
   * @brief Returns the underlying NSWindow pointer as an opaque handle.
   *
   * @return Non-owning void* bridged from NSWindow*, or nullptr if uninitialized.
   */
  [[nodiscard]] void* get_native_handle() const noexcept override;

  /**
   * @brief Registers the callback invoked for window, keyboard, and mouse events.
   *
   * @param callback Function object receiving stack-allocated Event references.
   */
  void set_event_callback(const EventCallbackFn& callback) override;

  /**
   * @brief Updates the native NSWindow title bar text at runtime.
   *
   * @param title UTF-8 window title string.
   */
  void set_title(std::string_view title) override;

  /**
   * @brief Shows or hides the OS mouse cursor.
   *
   * @param visible true to show the cursor, false to hide it.
   */
  void set_cursor_visible(bool visible) override;

  /**
   * @brief Queries whether the OS mouse cursor is currently visible.
   *
   * @return true if visible, false if hidden.
   */
  [[nodiscard]] bool is_cursor_visible() const noexcept override;

  void set_position(int x, int y) override;
  [[nodiscard]] std::pair<int, int> get_position() const noexcept override;
  void set_size(std::uint32_t width, std::uint32_t height) override;
  [[nodiscard]] std::pair<std::uint32_t, std::uint32_t> get_size() const noexcept override;
  void move_by(float delta_x, float delta_y) override;
  void begin_native_drag() noexcept override;
  [[nodiscard]] bool is_maximized() const noexcept override;
  void set_maximized(bool maximized) override;
  void maximize() override;
  void minimize() override;
  void set_traffic_lights_visible(bool visible) override;
  void set_transparent_mode(bool enabled) override;
  void set_size_and_center(std::uint32_t width, std::uint32_t height) override;

private:
  /// Forward-declared Objective-C++ implementation state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ window and delegate state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Platform
