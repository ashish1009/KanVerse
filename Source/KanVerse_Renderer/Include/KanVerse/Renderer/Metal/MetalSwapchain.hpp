/**
 * @file MetalSwapchain.hpp
 * @brief CAMetalLayer swapchain bridge between MacWindow and Metal rendering.
 *
 * Declares KanVerse::Renderer::Metal::MetalSwapchain, which attaches a
 * CAMetalLayer to a native NSWindow content view, synchronizes HiDPI backing
 * scale and window resize events, enables V-Sync presentation, and acquires
 * CAMetalDrawable surfaces per frame.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstdint>
#include <memory>

namespace KanVerse::Renderer::Metal {

/**
 * @class MetalSwapchain
 * @brief RAII wrapper around QuartzCore's CAMetalLayer for macOS presentation.
 *
 * Bridges an opaque native NSWindow* handle to Metal's drawable presentation
 * queue using MTLPixelFormatBGRA8Unorm and displaySyncEnabled (V-Sync).
 */
class MetalSwapchain final {
public:
  /**
   * @brief Creates and attaches a CAMetalLayer to the given native NSWindow.
   *
   * Configures pixel format (MTLPixelFormatBGRA8Unorm), framebufferOnly,
   * V-Sync (displaySyncEnabled), HiDPI contentsScale, and resize observation.
   *
   * @param device Initialized MetalDevice providing the backing MTLDevice.
   * @param native_window_handle Opaque NSWindow* pointer from IWindow::get_native_handle().
   * @note Must be constructed on the main Cocoa UI thread.
   */
  explicit MetalSwapchain(MetalDevice& device, void* native_window_handle) noexcept;

  /**
   * @brief Detaches resize observers and releases CAMetalLayer resources via RAII.
   */
  ~MetalSwapchain() noexcept;

  /// Non-copyable swapchain resource.
  MetalSwapchain(const MetalSwapchain&) = delete;
  /// Non-copyable swapchain resource.
  MetalSwapchain& operator=(const MetalSwapchain&) = delete;
  /// Non-movable swapchain resource.
  MetalSwapchain(MetalSwapchain&&) = delete;
  /// Non-movable swapchain resource.
  MetalSwapchain& operator=(MetalSwapchain&&) = delete;

  /**
   * @brief Updates the swapchain drawable dimensions for a logical window size.
   *
   * Multiplies logical points by the window's backingScaleFactor to compute
   * physical pixel dimensions for CAMetalLayer::drawableSize.
   *
   * @param width Logical content width in points.
   * @param height Logical content height in points.
   */
  void resize(std::uint32_t width, std::uint32_t height) noexcept;

  /**
   * @brief Acquires the next available CAMetalDrawable from the swapchain.
   *
   * @return Opaque pointer bridged from id<CAMetalDrawable>, or nullptr if unavailable.
   * @note Should be called inside a per-frame @autoreleasepool scope.
   */
  [[nodiscard]] void* acquire_next_drawable() noexcept;

  /**
   * @brief Returns the underlying CAMetalLayer pointer.
   *
   * @return Opaque pointer bridged from CAMetalLayer*, or nullptr if uninitialized.
   */
  [[nodiscard]] void* get_native_layer() const noexcept;

  /**
   * @brief Returns the active 32-bit float depth attachment texture.
   *
   * @return Opaque pointer bridged from id<MTLTexture>, or nullptr if uninitialized.
   */
  [[nodiscard]] void* get_depth_texture() const noexcept;

  /**
   * @brief Returns the current physical drawable width in pixels.
   *
   * @return Drawable width in pixels.
   */
  [[nodiscard]] std::uint32_t get_drawable_width() const noexcept;

  /**
   * @brief Returns the current physical drawable height in pixels.
   *
   * @return Drawable height in pixels.
   */
  [[nodiscard]] std::uint32_t get_drawable_height() const noexcept;

private:
  /// Forward-declared Objective-C++ swapchain state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ CAMetalLayer and observer state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal

namespace KanVerse::Graphics {
namespace Metal = ::KanVerse::Renderer::Metal;
} // namespace KanVerse::Graphics
