/**
 * @file MetalRenderer.hpp
 * @brief Metal render pass, frame command encoding, and pipeline telemetry.
 *
 * Declares KanVerse::Renderer::Metal::MetalRenderer, implementing
 * KanVerse::Renderer::IRenderer to coordinate per-frame MTLCommandBuffer
 * creation, MTLRenderPassDescriptor clear-color encoding, drawable
 * presentation, and CPU/GPU execution telemetry.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/IRenderer.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>
#include <KanVerse/Renderer/Metal/MetalSwapchain.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace KanVerse::Renderer::Metal {

/**
 * @class MetalRenderer
 * @brief RAII Metal frame encoder managing render pass begin/end lifecycles.
 *
 * Isolates Objective-C Metal command buffer and render command encoder types
 * behind a PIMPL boundary so pure C++ engine layers remain backend-agnostic.
 */
class MetalRenderer final : public KanVerse::Renderer::IRenderer {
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
  ~MetalRenderer() noexcept override;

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
  void begin_frame(double r, double g, double b, double a = 1.0) noexcept override;

  /**
   * @brief Finishes render command encoding, presents the drawable, and commits.
   *
   * Calls endEncoding on the active MTLRenderCommandEncoder, schedules
   * presentDrawable: on the MTLCommandBuffer, and commits work to the GPU.
   */
  void end_frame() noexcept override;

  /**
   * @brief Binds a compiled MetalPipeline state to the active render encoder.
   *
   * @param pipeline Valid compiled MetalPipeline to bind.
   */
  void set_pipeline(const MetalPipeline& pipeline) noexcept;

  /**
   * @brief Binds a MetalDepthState to the active render encoder.
   *
   * @param depth_state Compiled depth-stencil state object.
   */
  void set_depth_state(const MetalDepthState& depth_state) noexcept;

  /**
   * @brief Configures front-facing winding (CCW) and face culling mode.
   *
   * @param mode Polygon culling mode (None, Front, or Back).
   */
  void set_cull_mode(CullMode mode) noexcept;

  /**
   * @brief Uploads inline uniform bytes directly to a vertex shader buffer slot.
   *
   * @param data Pointer to uniform struct data (must not be nullptr).
   * @param size Byte size of uniform payload (<= 4096 bytes for setVertexBytes).
   * @param slot Vertex shader buffer binding slot (defaults to 1).
   */
  void set_vertex_uniform(const void* data,
                          std::size_t size,
                          std::uint32_t slot = 1) noexcept;

  /**
   * @brief Uploads inline uniform bytes directly to a fragment shader buffer slot.
   *
   * @param data Pointer to uniform struct data (must not be nullptr).
   * @param size Byte size of uniform payload (<= 4096 bytes for setFragmentBytes).
   * @param slot Fragment shader buffer binding slot (defaults to 2).
   */
  void set_fragment_uniform(const void* data,
                            std::size_t size,
                            std::uint32_t slot = 2) noexcept;

  /**
   * @brief Binds a MetalBuffer as a vertex buffer at the specified shader slot.
   *
   * @param buffer GPU vertex buffer to bind.
   * @param index Vertex buffer binding slot index (defaults to 0).
   * @param offset Byte offset into the buffer (defaults to 0).
   */
  void set_vertex_buffer(const MetalBuffer& buffer,
                         std::uint32_t index = 0,
                         std::size_t offset = 0) noexcept;

  /**
   * @brief Binds a Texture2D and its sampler to a fragment shader slot.
   *
   * @param texture Valid Texture2D to bind.
   * @param slot Fragment texture/sampler binding slot (defaults to 0).
   */
  void set_fragment_texture(const Texture2D& texture,
                            std::uint32_t slot = 0) noexcept;

  /**
   * @brief Issues a non-indexed draw call on the active render encoder.
   *
   * @param type Primitive topology (e.g., PrimitiveType::Triangle).
   * @param vertex_start Starting vertex index.
   * @param vertex_count Number of vertices to draw.
   */
  void draw_primitives(PrimitiveType type,
                       std::size_t vertex_start,
                       std::size_t vertex_count) noexcept;

  /**
   * @brief Issues an indexed draw call using a MetalBuffer index buffer.
   *
   * @param type Primitive topology (e.g., PrimitiveType::Triangle).
   * @param index_count Number of indices to draw.
   * @param index_buffer GPU index buffer (BufferType::Index).
   * @param index_offset Byte offset into the index buffer (defaults to 0).
   * @param use_uint32_indices True for 32-bit uint32 indices, false for 16-bit uint16 (default).
   */
  void draw_indexed_primitives(PrimitiveType type,
                               std::size_t index_count,
                               const MetalBuffer& index_buffer,
                               std::size_t index_offset = 0,
                               bool use_uint32_indices = false) noexcept;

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
   * @brief Returns the active per-frame MTLRenderPassDescriptor handle, if any.
   *
   * @return Opaque pointer bridged from MTLRenderPassDescriptor*, or nullptr outside a frame.
   */
  [[nodiscard]] void* get_current_render_pass_descriptor() const noexcept;

  /**
   * @brief Returns the CPU command encoding duration for the last completed frame.
   *
   * @return Elapsed CPU time between begin_frame() and end_frame() in milliseconds.
   */
  [[nodiscard]] double get_last_cpu_encode_time_ms() const noexcept override;

  /**
   * @brief Returns the GPU execution duration for the most recently completed frame.
   *
   * Measured via Metal's addCompletedHandler: (GPUEndTime - GPUStartTime).
   *
   * @return Last recorded GPU execution duration in milliseconds.
   */
  [[nodiscard]] double get_last_gpu_execution_time_ms() const noexcept override;

  /**
   * @brief Returns the rolling 60-frame average GPU execution duration.
   *
   * @return Smoothed average GPU execution time in milliseconds.
   */
  [[nodiscard]] double get_avg_gpu_execution_time_ms() const noexcept override;

private:
  /// Forward-declared Objective-C++ per-frame command encoding state.
  struct Impl;

  /// RAII-owned pointer to the Objective-C++ renderer state.
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer::Metal

namespace KanVerse::Graphics {
namespace Metal = ::KanVerse::Renderer::Metal;
} // namespace KanVerse::Graphics
