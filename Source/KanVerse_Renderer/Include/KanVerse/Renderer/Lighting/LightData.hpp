/**
 * @file LightData.hpp
 * @brief 16-byte aligned GPU lighting and shadow uniform structures.
 *
 * Defines DirectionalLightData, PointLightData, and LightingUniforms under
 * KanVerse::Renderer matching Metal Shading Language (MSL) buffer layouts.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec4.hpp>

#include <cstdint>

namespace KanVerse::Renderer {

/// Maximum number of dynamic point lights supported in a single forward pass.
inline constexpr std::uint32_t k_max_point_lights{32};

/**
 * @struct DirectionalLightData
 * @brief GPU payload for the primary directional sun light (48 bytes).
 */
struct alignas(16) DirectionalLightData {
  /// World-space light propagation direction (xyz).
  Math::Vec4 direction{-0.5f, -1.0f, -0.3f, 0.0f};

  /// Linear RGB light color (xyz).
  Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};

  /// Luminous intensity multiplier.
  float intensity{1.0f};

  /// Explicit 16-byte struct alignment padding.
  float padding_[3]{0.0f, 0.0f, 0.0f};
};
static_assert(sizeof(DirectionalLightData) == 48, "DirectionalLightData must be 48 bytes");

/**
 * @struct PointLightData
 * @brief GPU payload for a local omnidirectional point light (48 bytes).
 */
struct alignas(16) PointLightData {
  /// World-space light position (xyz).
  Math::Vec4 position{0.0f, 0.0f, 0.0f, 1.0f};

  /// Linear RGB light color (xyz).
  Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};

  /// Luminous intensity multiplier.
  float intensity{1.0f};

  /// Maximum effective attenuation radius in meters.
  float radius{10.0f};

  /// Distance falloff exponent.
  float falloff{1.0f};

  /// Explicit 16-byte alignment padding.
  float padding_{0.0f};
};
static_assert(sizeof(PointLightData) == 48, "PointLightData must be 48 bytes");

/**
 * @struct LightingUniforms
 * @brief Combined per-frame lighting, shadow matrix, and debug mode uniforms.
 */
struct alignas(16) LightingUniforms {
  /// Primary directional sun light.
  DirectionalLightData dir_light{};

  /// Active local point lights (up to 32).
  PointLightData point_lights[k_max_point_lights]{};

  /// Sun orthographic light-space View-Projection matrix for shadow mapping.
  Math::Mat4x4 light_view_proj{Math::Mat4x4::identity()};

  /// World-space active camera eye position (xyz).
  Math::Vec4 camera_position{0.0f, 0.0f, 0.0f, 1.0f};

  /// Number of active entries in `point_lights`.
  std::uint32_t point_light_count{0};

  /// Debug view mode (0: Shaded, 1: Normals, 2: Unlit, 3: Shadow Depth).
  std::uint32_t debug_mode{0};

  /// Explicit 16-byte alignment padding.
  float padding_[2]{0.0f, 0.0f};
};
static_assert(sizeof(LightingUniforms) == 1680, "LightingUniforms must be 1680 bytes");

} // namespace KanVerse::Renderer
