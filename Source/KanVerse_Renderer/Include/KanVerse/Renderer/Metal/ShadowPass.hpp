/**
 * @file ShadowPass.hpp
 * @brief Off-screen 2048x2048 directional shadow map pass in Metal.
 *
 * Defines KanVerse::Renderer::ShadowPass managing an MTLPixelFormatDepth32Float
 * shadow map texture, depth-only PSO, comparison sampler, and orthographic
 * sun light-space view-projection calculation behind a pure C++23 PIMPL.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstdint>
#include <memory>

namespace KanVerse::Renderer {

/**
 * @class ShadowPass
 * @brief Renders scene depth from the directional light into a 2048x2048 depth map.
 */
class ShadowPass final {
public:
  /// Resolution of the square directional shadow map in texels.
  static constexpr std::uint32_t k_shadow_map_size{2048};

  /**
   * @brief Constructs the shadow depth texture, sampler, and depth-only PSO.
   *
   * @param device Initialized MetalDevice.
   */
  explicit ShadowPass(Metal::MetalDevice& device) noexcept;

  /**
   * @brief Releases all owned Metal shadow pass resources via RAII.
   */
  ~ShadowPass() noexcept;

  ShadowPass(const ShadowPass&) = delete;
  ShadowPass& operator=(const ShadowPass&) = delete;
  ShadowPass(ShadowPass&&) noexcept;
  ShadowPass& operator=(ShadowPass&&) noexcept;

  /**
   * @brief Computes an orthographic light-space View-Projection matrix.
   *
   * @param light_dir Normalized world-space light propagation direction.
   * @param target World-space shadow frustum center (typically origin).
   * @param ortho_extent Half-width/height of the orthographic shadow volume.
   * @return Column-major light-space View-Projection matrix.
   */
  [[nodiscard]] static Math::Mat4x4 compute_light_view_proj(
    const Math::Vec3& light_dir,
    const Math::Vec3& target = Math::Vec3::zero(),
    float ortho_extent = 12.0f) noexcept;

  /**
   * @brief Begins the depth-only shadow render pass on `native_command_buffer`.
   *
   * @param native_command_buffer Opaque pointer bridged from id<MTLCommandBuffer>.
   * @param light_view_proj Light-space View-Projection matrix.
   */
  void begin_pass(void* native_command_buffer,
                  const Math::Mat4x4& light_view_proj) noexcept;

  /**
   * @brief Begins the depth-only shadow pass on a dedicated command buffer from `device`.
   *
   * Commits the command buffer automatically on end_pass(), preserving FIFO
   * GPU ordering ahead of the main forward render pass.
   *
   * @param device Initialized MetalDevice.
   * @param light_view_proj Light-space View-Projection matrix.
   */
  void begin_pass(Metal::MetalDevice& device,
                  const Math::Mat4x4& light_view_proj) noexcept;

  /**
   * @brief Encodes an indexed shadow caster mesh draw call.
   *
   * @param vertex_buffer GPU PNTT vertex buffer.
   * @param index_buffer GPU 32-bit index buffer.
   * @param index_count Number of indices to draw.
   * @param model_matrix Object-to-world model matrix.
   */
  void draw_mesh(const Metal::MetalBuffer& vertex_buffer,
                 const Metal::MetalBuffer& index_buffer,
                 std::uint32_t index_count,
                 const Math::Mat4x4& model_matrix) noexcept;

  /**
   * @brief Finishes encoding the shadow render pass.
   */
  void end_pass() noexcept;

  /**
   * @brief Binds the shadow depth texture and comparison sampler to a fragment encoder.
   *
   * @param native_encoder Opaque pointer bridged from id<MTLRenderCommandEncoder>.
   * @param texture_slot Fragment texture slot (defaults to 1).
   * @param sampler_slot Fragment sampler slot (defaults to 1).
   */
  void bind_shadow_map(void* native_encoder,
                       std::uint32_t texture_slot = 1,
                       std::uint32_t sampler_slot = 1) const noexcept;

  /**
   * @brief Checks whether the shadow pass pipeline and texture are valid.
   *
   * @return true if ready for rendering.
   */
  [[nodiscard]] bool is_valid() const noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> m_impl;
};

} // namespace KanVerse::Renderer
