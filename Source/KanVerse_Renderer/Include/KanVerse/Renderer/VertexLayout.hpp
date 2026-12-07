/**
 * @file VertexLayout.hpp
 * @brief Standard interleaved vertex layout structures matching MSL shaders.
 *
 * Defines KanVerse::Renderer::Vertex with 16-byte aligned 3D position and
 * RGBA color attributes matching the Metal Shading Language Vertex struct.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Math/Vec4.hpp>

namespace KanVerse::Renderer {

/**
 * @struct Vertex
 * @brief Interleaved 32-byte vertex layout (position + RGBA color).
 *
 * Matches the MSL `Vertex` struct (`float3 position; float4 color;`) where
 * both `Vec3`/`float3` and `Vec4`/`float4` occupy 16 bytes with 16-byte alignment.
 */
struct alignas(16) Vertex final {
  /// 3D vertex position in local/clip space (16-byte aligned).
  KanVerse::Math::Vec3 position{};

  /// RGBA vertex color in linear/sRGB [0.0, 1.0] (16-byte aligned).
  KanVerse::Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
};

static_assert(sizeof(Vertex) == 32, "Vertex must be 32 bytes to match MSL Vertex layout");
static_assert(alignof(Vertex) == 16, "Vertex must be 16-byte aligned");

} // namespace KanVerse::Renderer
