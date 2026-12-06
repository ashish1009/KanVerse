/**
 * @file MetalRenderer.hpp
 * @brief Metal render pass and frame command encoding abstraction.
 *
 * Declares KanVerse::Graphics::Metal::MetalRenderer, which coordinates per-frame
 * MTLCommandBuffer creation, MTLRenderPassDescriptor clear-color encoding,
 * and drawable presentation via MetalDevice and MetalSwapchain.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Graphics/Metal/MetalDevice.hpp>
#include <KanVerse/Graphics/Metal/MetalSwapchain.hpp>

#include <memory>

namespace KanVerse::Graphics::Metal {

/**
 * @class MetalRenderer
 * @brief RAII Metal frame encoder managing render pass begin/end lifecycles.
 *
 * Isolates Objective-C Metal command buffer and render command encoder types
 * behind a PIMPL boundary so pure C++ engine layers remain backend-agnostic.
 */
class MetalRenderer final {
public:
  /**
   * @brief Constructs a MetalRenderer bound to a MetalDevice and MetalSwapchain.
   *
   * @param device Initialized MetalDevice providing the master MTLCommandQueue.
   * @param swapchain Initialized MetalSwapchain providing CAMetalDrawable surfaces.
   */
  explicit MetalRenderer(MetalDevice& device, MetalSwapchain& swapchain) noexcept;

  /**
   * @brief Releases any active Metal encoding state via RAII.
   */
  ~MetalRenderer() noexcept;

  /// Non-copyable renderer resource.
  MetalRenderer(const MetalRenderer&) = delete;
  /// Non-copyable renderer resource.
  MetalRenderer& operator=(const MetalRenderer&) = delete;
  /// Non-movable renderer resource.
  MetalRenderer(MetalRenderer&&) = delete;
  /// Non-movable renderer resource.
  MetalRenderer& operator=(MetalRenderer&&) = delete;

  /**
   * @brief Acquires the next swapchain drawable and begins a clear render pass.
   *
   * Creates an MTLCommandBuffer, configures an MTLRenderPassDescriptor with
   * MTLLoadActionClear and MTLStoreActionStore targeting the drawable texture,
   * and opens an MTLRenderCommandEncoder with the specified RGBA clear color.
   *
   * @param r Red clear color component in [0.0, 1.0].
   * @param g Green clear color component in [0.0, 1.0].
   * @param b Blue clear color component in [0.0, 1.0].
   * @param a Alpha clear color component in [0.0, 1.0] (defaults to 1.0).
   */
  void begin_frame(double r, double g, double b, double a = 1.0) noexcept;

  /**
   * @brief Finishes render command encoding, presents the drawable, and commits.
   *
   * Calls endEncoding on the active MTLRenderCommandEncoder, schedules
   * presentDrawable: on the MTLCommandBuffer, and commits work to the GPU.
   */
  void end_frame() noexcept;

  /**
   * @brief Returns the active per-frame MTLCommandBuffer handle, if any.
   *
   * @return Opaque pointer bridged from id<MTLCommandBuffer>, or nullptr outside a frame.
   */
  [[nodiscard]] void* get_current_command_buffer() const noexcept;

  /**
   * @brief Returns the active per-frame MTLRenderCommandEncoder handle, if any.
   *
   * @return Opaque pointer bridged from id<MTLRenderCommandEncoder>, or nullptr outside a frame.
   */
  [[nodiscard]] void* get_current_encoder() const noexcept;

  /**
   * @brief Returns the CPU command encoding duration for the last completed frame.
   *
   * @return Elapsed CPU time between begin_frame() and end_frame() in milliseconds.
   */
  [[nodiscard]] double get_last_cpu_encode_time_ms() const noexcept;

  /**
   * @brief Returns the GPU execution duration for the most recently completed frame.
   *
   * Measured via Metal's addCompletedHandler: (GPUEndTime - GPUStartTime).
   *
   * @return Last recorded GPU execution duration in milliseconds.
   */
  [[nodiscard]] double get_last_gpu_execution_time_ms() const noexcept;

  /**
   * @brief Returns the rolling 60-frame average GPU execution duration.
   *
   * @return Smoothed average GPU execution time in milliseconds.
   */
  [[nodiscard]] double get_avg_gpu_execution_time_ms() const noexcept;

private:
  /// Forward-declared Objective-C++ per-frame command encoding state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ renderer state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Graphics::Metal
