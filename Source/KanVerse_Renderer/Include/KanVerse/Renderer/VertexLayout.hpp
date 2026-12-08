/**
 * @file VertexLayout.hpp
 * @brief Standard interleaved PNTT vertex layout matching MSL shaders.
 *
 * Defines KanVerse::Renderer::Vertex (64 bytes, 16-byte aligned) with
 * position, normal, UV, and tangent attributes plus equality and std::hash
 * support for mesh index deduplication.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace KanVerse::Renderer {

/**
 * @struct Vertex
 * @brief Interleaved 64-byte PNTT vertex layout (position, normal, uv, tangent).
 *
 * Matches the MSL `Vertex` struct (`float3 position; float3 normal;
 * float2 uv; float3 tangent;`) with exact 16-byte alignment parity.
 */
struct alignas(16) Vertex final {
  /// 3D vertex position in local space (16 bytes, offset 0).
  KanVerse::Math::Vec3 position{};

  /// 3D surface normal vector (16 bytes, offset 16).
  KanVerse::Math::Vec3 normal{0.0f, 1.0f, 0.0f};

  /// 2D texture coordinates in [0, 1] (8 bytes, offset 32).
  KanVerse::Math::Vec2 uv{0.0f, 0.0f};

  /// Explicit padding aligning tangent to 16-byte boundary (offset 40).
  float uv_padding_[2]{0.0f, 0.0f};

  /// 3D surface tangent vector for normal mapping (16 bytes, offset 48).
  KanVerse::Math::Vec3 tangent{1.0f, 0.0f, 0.0f};

  /**
   * @brief Compares two vertices by position, normal, UV, and tangent.
   *
   * @param rhs Right-hand side Vertex.
   * @return true if all geometric attributes match exactly.
   */
  [[nodiscard]] constexpr bool operator==(const Vertex& rhs) const noexcept {
    return position.x == rhs.position.x &&
           position.y == rhs.position.y &&
           position.z == rhs.position.z &&
           normal.x == rhs.normal.x &&
           normal.y == rhs.normal.y &&
           normal.z == rhs.normal.z &&
           uv.x == rhs.uv.x &&
           uv.y == rhs.uv.y &&
           tangent.x == rhs.tangent.x &&
           tangent.y == rhs.tangent.y &&
           tangent.z == rhs.tangent.z;
  }
};

static_assert(sizeof(Vertex) == 64, "Vertex must be 64 bytes to match MSL Vertex layout");
static_assert(alignof(Vertex) == 16, "Vertex must be 16-byte aligned");

} // namespace KanVerse::Renderer

template <>
struct std::hash<KanVerse::Renderer::Vertex> {
  [[nodiscard]] std::size_t operator()(const KanVerse::Renderer::Vertex& v) const noexcept {
    auto hash_combine = [](std::size_t& seed, float val) noexcept {
      const std::size_t h = std::hash<std::uint32_t>{}(std::bit_cast<std::uint32_t>(val));
      seed ^= h + 0x9e3779b97f4a7c15ULL + (seed << 6U) + (seed >> 2U);
    };

    std::size_t seed = 0;
    hash_combine(seed, v.position.x);
    hash_combine(seed, v.position.y);
    hash_combine(seed, v.position.z);
    hash_combine(seed, v.normal.x);
    hash_combine(seed, v.normal.y);
    hash_combine(seed, v.normal.z);
    hash_combine(seed, v.uv.x);
    hash_combine(seed, v.uv.y);
    hash_combine(seed, v.tangent.x);
    hash_combine(seed, v.tangent.y);
    hash_combine(seed, v.tangent.z);
    return seed;
  }
};
