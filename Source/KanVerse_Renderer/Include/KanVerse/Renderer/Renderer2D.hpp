/**
 * @file Renderer2D.hpp
 * @brief High-throughput batched 2D quad renderer for HUDs and 2D sprites.
 *
 * Defines KanVerse::Renderer::Renderer2D, batching up to 10,000 quads
 * (40,000 vertices / 60,000 indices) per draw call into a shared Metal buffer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Math/Vec4.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <cstdint>
#include <memory>

namespace KanVerse::Renderer {

/**
 * @class Renderer2D
 * @brief Static batched 2D quad renderer with alpha blending and rotation support.
 */
class Renderer2D final {
public:
  /// Maximum quads per dynamic batch.
  static constexpr std::uint32_t k_max_quads{10000};

  Renderer2D() = delete;

  /**
   * @brief Allocates the dynamic vertex/index ring buffers and 2D Metal PSO.
   *
   * @param device Initialized MetalDevice.
   */
  static void init(Metal::MetalDevice& device);

  /**
   * @brief Releases all static GPU buffers, textures, and pipeline states.
   */
  static void shutdown() noexcept;

  /**
   * @brief Begins a 2D batch using a Camera's projection matrix.
   *
   * @param camera Camera providing projection/view-projection matrix.
   */
  static void begin_scene(const Camera::Camera& camera) noexcept;

  /**
   * @brief Begins a 2D batch with an explicit column-major View-Projection matrix.
   *
   * @param view_proj Column-major 2D/orthographic View-Projection matrix.
   */
  static void begin_scene(const Math::Mat4x4& view_proj) noexcept;

  /**
   * @brief Submits the accumulated 2D quad batch to `native_encoder`.
   *
   * @param native_encoder Opaque pointer bridged from id<MTLRenderCommandEncoder>.
   */
  static void end_scene(void* native_encoder) noexcept;

  /**
   * @brief Appends an axis-aligned colored 2D quad at Z = 0.
   *
   * @param position Center position in 2D space.
   * @param size Width and height of the quad.
   * @param color Linear RGBA color.
   */
  static void draw_quad(const Math::Vec2& position,
                        const Math::Vec2& size,
                        const Math::Vec4& color) noexcept;

  /**
   * @brief Appends a textured 2D quad in 3D space.
   *
   * @param position Center position (x, y, z).
   * @param size Width and height of the quad.
   * @param texture Optional Texture2D (uses 1x1 white texture if nullptr).
   * @param tint Linear RGBA tint multiplier.
   */
  static void draw_quad(const Math::Vec3& position,
                        const Math::Vec2& size,
                        const std::shared_ptr<Texture2D>& texture,
                        const Math::Vec4& tint = Math::Vec4{1.0f, 1.0f, 1.0f, 1.0f}) noexcept;

  /**
   * @brief Appends a Z-rotated colored 2D quad.
   *
   * @param position Center position (x, y, z).
   * @param size Width and height of the quad.
   * @param rotation_radians Counter-clockwise rotation around Z in radians.
   * @param color Linear RGBA color.
   */
  static void draw_rotated_quad(const Math::Vec3& position,
                                const Math::Vec2& size,
                                float rotation_radians,
                                const Math::Vec4& color) noexcept;
};

} // namespace KanVerse::Renderer
