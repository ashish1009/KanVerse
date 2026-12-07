/**
 * @file MetalDepthState.hpp
 * @brief Apple Metal depth-stencil state wrapper for 3D occlusion testing.
 *
 * Declares KanVerse::Renderer::Metal::MetalDepthState wrapping
 * id<MTLDepthStencilState> with MTLCompareFunctionLess and configurable
 * depth-write enable behind an opaque PIMPL boundary.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <memory>

namespace KanVerse::Renderer::Metal {

/**
 * @class MetalDepthState
 * @brief RAII wrapper around Metal's id<MTLDepthStencilState>.
 *
 * Configures depth comparison (Less) and depth buffer writes for 3D rendering.
 */
class MetalDepthState final {
public:
  /**
   * @brief Creates a Metal depth-stencil state with MTLCompareFunctionLess.
   *
   * @param device Initialized MetalDevice owning the MTLDevice.
   * @param depth_write Enables writing fragment depth values to the depth buffer.
   */
  explicit MetalDepthState(MetalDevice& device, bool depth_write = true) noexcept;

  /**
   * @brief Releases the underlying id<MTLDepthStencilState> via RAII.
   */
  ~MetalDepthState() noexcept;

  /// Non-copyable depth state resource.
  MetalDepthState(const MetalDepthState&) = delete;
  /// Non-copyable depth state resource.
  MetalDepthState& operator=(const MetalDepthState&) = delete;
  /// Non-movable depth state resource.
  MetalDepthState(MetalDepthState&&) = delete;
  /// Non-movable depth state resource.
  MetalDepthState& operator=(MetalDepthState&&) = delete;

  /**
   * @brief Returns the underlying id<MTLDepthStencilState> handle.
   *
   * @return Opaque pointer bridged from id<MTLDepthStencilState>, or nullptr if invalid.
   */
  [[nodiscard]] void* get_native_depth_state() const noexcept;

private:
  /// Forward-declared Objective-C++ depth-stencil state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ Metal depth state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal
