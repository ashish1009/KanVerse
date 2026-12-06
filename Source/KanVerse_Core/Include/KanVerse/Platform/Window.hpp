/**
 * @file Window.hpp
 * @brief Abstract platform-agnostic window interface for the KanVerse engine.
 *
 * Defines the KanVerse::Platform::IWindow interface used by engine and editor
 * layers to poll OS events, query lifecycle and dimension state, and retrieve
 * the native platform window handle without coupling to OS-specific APIs.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstdint>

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
     * @brief Returns the current content width of the window.
     *
     * @return Width of the window client/content area in points/pixels.
     */
    [[nodiscard]] virtual std::uint32_t get_width() const noexcept = 0;

    /**
     * @brief Returns the current content height of the window.
     *
     * @return Height of the window client/content area in points/pixels.
     */
    [[nodiscard]] virtual std::uint32_t get_height() const noexcept = 0;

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
