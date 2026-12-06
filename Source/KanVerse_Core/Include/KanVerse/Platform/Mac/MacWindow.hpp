/**
 * @file MacWindow.hpp
 * @brief macOS AppKit implementation of the IWindow interface.
 *
 * Declares KanVerse::Platform::MacWindow, which wraps a native NSWindow and
 * its Cocoa delegate behind an opaque PIMPL boundary so pure C++ consumers
 * remain isolated from Objective-C headers.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Platform/Window.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace KanVerse::Platform {

/**
 * @class MacWindow
 * @brief Native macOS window backed by AppKit's NSWindow.
 *
 * Manages creation, centering, event polling, dimension tracking, and
 * deterministic RAII teardown of a Cocoa window without Storyboard or XIB
 * dependencies.
 */
class MacWindow final : public IWindow {
public:
    /**
     * @brief Constructs and displays a centered native macOS window.
     *
     * Initializes an NSWindow with titled, closable, miniaturizable, and
     * resizable style masks, configures its content view, centers it on the
     * main screen, and orders it to the front.
     *
     * @param title UTF-8 window title displayed in the title bar.
     * @param width Initial content width in points (defaults to 1280).
     * @param height Initial content height in points (defaults to 720).
     * @note Must be invoked on the main Cocoa UI thread after NSApplication setup.
     */
    explicit MacWindow(const std::string& title,
                       std::uint32_t width = 1280,
                       std::uint32_t height = 720) noexcept;

    /**
     * @brief Destroys the native window and releases AppKit resources via RAII.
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
     * @brief Returns the current content width of the macOS window.
     *
     * @return Current content width in points.
     */
    [[nodiscard]] std::uint32_t get_width() const noexcept override;

    /**
     * @brief Returns the current content height of the macOS window.
     *
     * @return Current content height in points.
     */
    [[nodiscard]] std::uint32_t get_height() const noexcept override;

private:
    /// Forward-declared Objective-C++ implementation state.
    struct Impl;

    /// RAII-owned pointer to the Objective-C++ window and delegate state.
    std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Platform
