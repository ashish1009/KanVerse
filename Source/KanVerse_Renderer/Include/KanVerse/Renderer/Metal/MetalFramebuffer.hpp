/**
 * @file MetalFramebuffer.hpp
 * @brief Off-screen Metal color + depth framebuffer and infinite grid pass.
 *
 * Defines KanVerse::Renderer::MetalFramebuffer, managing an off-screen
 * BGRA8Unorm color target and Depth32Float depth buffer for ImGui::Image()
 * viewport hosting, plus encoder helpers and the procedural InfiniteGrid pass.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/IRenderer.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDepthState.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalPipeline.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>
#include <KanVerse/Renderer/Metal/ShadowPass.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace KanVerse::Renderer {

/**
 * @class MetalFramebuffer
 * @brief Off-screen Metal render target with BGRA8Unorm color and Depth32Float depth.
 */
class MetalFramebuffer final {
public:
  /**
   * @brief Default-constructs an uninitialized MetalFramebuffer.
   */
  MetalFramebuffer() noexcept;

  /**
   * @brief Destroys owned Metal textures and pipeline states via RAII.
   */
  ~MetalFramebuffer() noexcept;

  MetalFramebuffer(const MetalFramebuffer&) = delete;
  MetalFramebuffer& operator=(const MetalFramebuffer&) = delete;
  MetalFramebuffer(MetalFramebuffer&&) noexcept;
  MetalFramebuffer& operator=(MetalFramebuffer&&) noexcept;

  /**
   * @brief Initializes color/depth attachments and the infinite grid pipeline.
   *
   * @param device Initialized MetalDevice.
   * @param width Initial framebuffer width in pixels (> 0).
   * @param height Initial framebuffer height in pixels (> 0).
   */
  void init(Metal::MetalDevice& device,
            std::uint32_t width,
            std::uint32_t height) noexcept;

  /**
   * @brief Resizes off-screen attachments if dimensions changed and are > 0.
   *
   * @param width New width in pixels.
   * @param height New height in pixels.
   */
  void resize(std::uint32_t width, std::uint32_t height) noexcept;

  /**
   * @brief Releases all GPU attachments and grid pipeline resources.
   */
  void shutdown() noexcept;

  /**
   * @brief Begins an off-screen command buffer and render encoder targeting this framebuffer.
   *
   * @param device Initialized MetalDevice providing the command queue.
   * @return Opaque id<MTLRenderCommandEncoder> pointer, or nullptr on failure.
   */
  void* begin_pass(Metal::MetalDevice& device) noexcept;

  /**
   * @brief Ends off-screen encoding and commits the command buffer to the GPU.
   */
  void end_pass() noexcept;

  void set_pipeline(const Metal::MetalPipeline& pipeline) noexcept;
  void set_depth_state(const Metal::MetalDepthState& depth_state) noexcept;
  void set_cull_mode(CullMode mode) noexcept;
  void set_vertex_buffer(const Metal::MetalBuffer& buffer,
                         std::uint32_t index = 0,
                         std::size_t offset = 0) noexcept;
  void set_vertex_uniform(const void* data,
                          std::size_t size,
                          std::uint32_t slot = 1) noexcept;
  void set_fragment_uniform(const void* data,
                            std::size_t size,
                            std::uint32_t slot = 2) noexcept;
  void set_fragment_texture(const Texture2D& texture,
                            std::uint32_t slot = 0) noexcept;
  void bind_shadow_map(const ShadowPass& shadow_pass,
                       std::uint32_t texture_slot = 1,
                       std::uint32_t sampler_slot = 1) noexcept;
  void draw_indexed_primitives(PrimitiveType type,
                               std::size_t index_count,
                               const Metal::MetalBuffer& index_buffer,
                               std::size_t index_offset = 0,
                               bool use_uint32_indices = true) noexcept;

  /**
   * @brief Renders the procedural anti-aliased infinite XZ grid into the active pass.
   *
   * @param view_proj Active camera View-Projection matrix.
   * @param camera_pos Active camera world-space eye position.
   */
  void draw_infinite_grid(const Math::Mat4x4& view_proj,
                          const Math::Vec3& camera_pos) noexcept;

  /**
   * @brief Returns the opaque MTLRenderPassDescriptor* configured for this framebuffer.
   */
  [[nodiscard]] void* get_render_pass_descriptor() const noexcept;

  /**
   * @brief Returns the opaque id<MTLTexture> color attachment for ImGui::Image().
   */
  [[nodiscard]] void* get_color_texture() const noexcept;

  /**
   * @brief Returns the opaque id<MTLTexture> depth attachment.
   */
  [[nodiscard]] void* get_depth_texture() const noexcept;

  /**
   * @brief Returns the opaque active id<MTLRenderCommandEncoder>.
   */
  [[nodiscard]] void* get_current_encoder() const noexcept;

  [[nodiscard]] std::uint32_t get_width() const noexcept;
  [[nodiscard]] std::uint32_t get_height() const noexcept;
  [[nodiscard]] float get_aspect_ratio() const noexcept;

private:
  void rebuild_attachments() noexcept;

  struct Impl;
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer
