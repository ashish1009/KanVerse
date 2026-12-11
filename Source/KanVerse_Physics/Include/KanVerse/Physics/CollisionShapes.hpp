/**
 * @file CollisionShapes.hpp
 * @brief 3D collision shape primitives, AABB utilities, and GJK support functions.
 *
 * Defines ColliderType, Physics AABB, BoxShape, SphereShape, PlaneShape,
 * MeshShape, ColliderShape, compute_world_aabb(), and support_point() under
 * KanVerse::Physics.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace KanVerse::Physics {

/**
 * @enum ColliderType
 * @brief Supported 3D collision primitive classifications.
 */
enum class ColliderType : std::uint8_t {
  Box = 0,
  Sphere,
  Plane,
  Mesh
};

/**
 * @struct AABB
 * @brief Axis-Aligned Bounding Box for Broadphase spatial partitioning.
 */
struct AABB {
  /// Minimum corner coordinates in world or local space.
  Math::Vec3 min{Math::Vec3::zero()};

  /// Maximum corner coordinates in world or local space.
  Math::Vec3 max{Math::Vec3::zero()};

  /**
   * @brief Default-constructs a zero-volume AABB at the origin.
   */
  constexpr AABB() noexcept = default;

  /**
   * @brief Constructs an AABB from explicit minimum and maximum corners.
   *
   * @param in_min Minimum corner.
   * @param in_max Maximum corner.
   */
  constexpr AABB(const Math::Vec3& in_min, const Math::Vec3& in_max) noexcept
    : min(in_min)
    , max(in_max) {}

  /**
   * @brief Tests whether this AABB overlaps or touches another AABB.
   *
   * @param other Other AABB to test against.
   * @return true if the intervals overlap on all three axes.
   */
  [[nodiscard]] constexpr bool overlaps(const AABB& other) const noexcept {
    return min.x <= other.max.x && max.x >= other.min.x &&
           min.y <= other.max.y && max.y >= other.min.y &&
           min.z <= other.max.z && max.z >= other.min.z;
  }

  /**
   * @brief Tests whether this AABB completely encloses another AABB.
   *
   * @param other Candidate inner AABB.
   * @return true if `other` lies entirely within [min, max].
   */
  [[nodiscard]] constexpr bool contains(const AABB& other) const noexcept {
    return min.x <= other.min.x && max.x >= other.max.x &&
           min.y <= other.min.y && max.y >= other.max.y &&
           min.z <= other.min.z && max.z >= other.max.z;
  }

  /**
   * @brief Returns a copy of this AABB expanded uniformly on all axes by `margin`.
   *
   * @param margin Non-negative expansion margin in meters.
   * @return Fat AABB expanded by `margin`.
   */
  [[nodiscard]] constexpr AABB expanded(float margin) const noexcept {
    const Math::Vec3 m{margin, margin, margin};
    return AABB{min - m, max + m};
  }

  /**
   * @brief Computes the geometric center of the AABB.
   */
  [[nodiscard]] constexpr Math::Vec3 get_center() const noexcept {
    return (min + max) * 0.5f;
  }

  /**
   * @brief Computes the half-extents of the AABB.
   */
  [[nodiscard]] constexpr Math::Vec3 get_extents() const noexcept {
    return (max - min) * 0.5f;
  }
};

/**
 * @struct BoxShape
 * @brief Oriented bounding box defined by local half-extents and optional offset.
 */
struct BoxShape {
  /// Half-sizes along local X, Y, Z axes (in meters).
  Math::Vec3 half_extents{0.5f, 0.5f, 0.5f};

  /// Optional local-space center offset.
  Math::Vec3 local_offset{Math::Vec3::zero()};
};

/**
 * @struct SphereShape
 * @brief Bounding sphere defined by radius and optional local offset.
 */
struct SphereShape {
  /// Sphere radius in meters.
  float radius{0.5f};

  /// Optional local-space center offset.
  Math::Vec3 local_offset{Math::Vec3::zero()};
};

/**
 * @struct PlaneShape
 * @brief Infinite static half-space plane (normal . p + distance = 0).
 */
struct PlaneShape {
  /// Unit plane normal in local/world space.
  Math::Vec3 normal{Math::Vec3::up()};

  /// Signed offset constant along the plane normal.
  float distance{0.0f};
};

/**
 * @struct MeshShape
 * @brief Triangle mesh collision geometry storing vertex positions, indices, and local AABB.
 */
struct MeshShape {
  /// Local-space vertex positions.
  std::vector<Math::Vec3> vertices{};

  /// 32-bit triangle list indices.
  std::vector<std::uint32_t> indices{};

  /// Precomputed tight local-space AABB.
  AABB local_aabb{
    Math::Vec3{-0.5f, -0.5f, -0.5f},
    Math::Vec3{0.5f, 0.5f, 0.5f}
  };
};

/**
 * @struct ColliderShape
 * @brief Tagged collider shape descriptor supporting Box, Sphere, Plane, and Mesh.
 */
struct ColliderShape {
  /// Active shape classification.
  ColliderType type{ColliderType::Box};

  /// Box parameters (used when type == ColliderType::Box).
  BoxShape box{};

  /// Sphere parameters (used when type == ColliderType::Sphere).
  SphereShape sphere{};

  /// Plane parameters (used when type == ColliderType::Plane).
  PlaneShape plane{};

  /// Mesh parameters (used when type == ColliderType::Mesh).
  MeshShape mesh{};
};

/**
 * @brief Computes a tight world-space AABB for a transformed ColliderShape.
 *
 * @param shape ColliderShape descriptor.
 * @param position World-space origin position.
 * @param rotation World-space orientation quaternion.
 * @param scale World-space scale factors.
 * @return World-space bounding AABB.
 */
[[nodiscard]] inline AABB compute_world_aabb(const ColliderShape& shape,
                                             const Math::Vec3& position,
                                             const Math::Quat& rotation,
                                             const Math::Vec3& scale) noexcept {
  const Math::Vec3 abs_scale{
    std::fabs(scale.x),
    std::fabs(scale.y),
    std::fabs(scale.z)
  };

  switch (shape.type) {
    case ColliderType::Box: {
      const Math::Vec3 he{
        shape.box.half_extents.x * abs_scale.x,
        shape.box.half_extents.y * abs_scale.y,
        shape.box.half_extents.z * abs_scale.z
      };
      const Math::Vec3 center =
        position + rotation.rotate_vector(Math::Vec3{
          shape.box.local_offset.x * scale.x,
          shape.box.local_offset.y * scale.y,
          shape.box.local_offset.z * scale.z
        });

      const Math::Mat4x4 rot_mat = rotation.to_mat4();
      const Math::Vec3 world_he{
        std::fabs(rot_mat.m[0][0]) * he.x +
          std::fabs(rot_mat.m[1][0]) * he.y +
          std::fabs(rot_mat.m[2][0]) * he.z,
        std::fabs(rot_mat.m[0][1]) * he.x +
          std::fabs(rot_mat.m[1][1]) * he.y +
          std::fabs(rot_mat.m[2][1]) * he.z,
        std::fabs(rot_mat.m[0][2]) * he.x +
          std::fabs(rot_mat.m[1][2]) * he.y +
          std::fabs(rot_mat.m[2][2]) * he.z
      };
      return AABB{center - world_he, center + world_he};
    }

    case ColliderType::Sphere: {
      const float max_s = std::max(abs_scale.x, std::max(abs_scale.y, abs_scale.z));
      const float r = shape.sphere.radius * max_s;
      const Math::Vec3 center =
        position + rotation.rotate_vector(Math::Vec3{
          shape.sphere.local_offset.x * scale.x,
          shape.sphere.local_offset.y * scale.y,
          shape.sphere.local_offset.z * scale.z
        });
      const Math::Vec3 r_vec{r, r, r};
      return AABB{center - r_vec, center + r_vec};
    }

    case ColliderType::Plane: {
      constexpr float k_plane_extent = 10000.0f;
      const Math::Vec3 world_n = rotation.rotate_vector(shape.plane.normal).normalized();
      const Math::Vec3 plane_origin = position - (world_n * shape.plane.distance);
      const Math::Vec3 half{
        (std::fabs(world_n.x) > 0.999f) ? 0.05f : k_plane_extent,
        (std::fabs(world_n.y) > 0.999f) ? 0.05f : k_plane_extent,
        (std::fabs(world_n.z) > 0.999f) ? 0.05f : k_plane_extent
      };
      return AABB{plane_origin - half, plane_origin + half};
    }

    case ColliderType::Mesh: {
      const Math::Vec3 scaled_min{
        shape.mesh.local_aabb.min.x * scale.x,
        shape.mesh.local_aabb.min.y * scale.y,
        shape.mesh.local_aabb.min.z * scale.z
      };
      const Math::Vec3 scaled_max{
        shape.mesh.local_aabb.max.x * scale.x,
        shape.mesh.local_aabb.max.y * scale.y,
        shape.mesh.local_aabb.max.z * scale.z
      };
      const Math::Vec3 lmin{
        std::min(scaled_min.x, scaled_max.x),
        std::min(scaled_min.y, scaled_max.y),
        std::min(scaled_min.z, scaled_max.z)
      };
      const Math::Vec3 lmax{
        std::max(scaled_min.x, scaled_max.x),
        std::max(scaled_min.y, scaled_max.y),
        std::max(scaled_min.z, scaled_max.z)
      };

      const std::array<Math::Vec3, 8> corners{{
        Math::Vec3{lmin.x, lmin.y, lmin.z},
        Math::Vec3{lmax.x, lmin.y, lmin.z},
        Math::Vec3{lmin.x, lmax.y, lmin.z},
        Math::Vec3{lmax.x, lmax.y, lmin.z},
        Math::Vec3{lmin.x, lmin.y, lmax.z},
        Math::Vec3{lmax.x, lmin.y, lmax.z},
        Math::Vec3{lmin.x, lmax.y, lmax.z},
        Math::Vec3{lmax.x, lmax.y, lmax.z}
      }};

      constexpr float k_inf = std::numeric_limits<float>::max();
      Math::Vec3 wmin{k_inf, k_inf, k_inf};
      Math::Vec3 wmax{-k_inf, -k_inf, -k_inf};

      for (const Math::Vec3& c : corners) {
        const Math::Vec3 wp = position + rotation.rotate_vector(c);
        wmin.x = std::min(wmin.x, wp.x);
        wmin.y = std::min(wmin.y, wp.y);
        wmin.z = std::min(wmin.z, wp.z);
        wmax.x = std::max(wmax.x, wp.x);
        wmax.y = std::max(wmax.y, wp.y);
        wmax.z = std::max(wmax.z, wp.z);
      }
      return AABB{wmin, wmax};
    }
  }

  return AABB{};
}

/**
 * @brief Evaluates the Minkowski support point of a transformed shape along `direction`.
 *
 * Used by GJK/EPA narrowphase collision detection to find the extreme vertex
 * in a given world-space search direction.
 *
 * @param shape ColliderShape descriptor.
 * @param direction World-space search direction.
 * @param position World-space origin position.
 * @param rotation World-space orientation quaternion.
 * @param scale World-space scale factors.
 * @return Extreme world-space point on the shape boundary.
 */
[[nodiscard]] inline Math::Vec3 support_point(const ColliderShape& shape,
                                              const Math::Vec3& direction,
                                              const Math::Vec3& position,
                                              const Math::Quat& rotation,
                                              const Math::Vec3& scale) noexcept {
  const Math::Quat inv_rot = rotation.conjugate();
  const Math::Vec3 local_dir = inv_rot.rotate_vector(direction);

  switch (shape.type) {
    case ColliderType::Box: {
      const Math::Vec3 local_pt{
        (local_dir.x >= 0.0f ? shape.box.half_extents.x : -shape.box.half_extents.x) +
          shape.box.local_offset.x,
        (local_dir.y >= 0.0f ? shape.box.half_extents.y : -shape.box.half_extents.y) +
          shape.box.local_offset.y,
        (local_dir.z >= 0.0f ? shape.box.half_extents.z : -shape.box.half_extents.z) +
          shape.box.local_offset.z
      };
      const Math::Vec3 scaled{
        local_pt.x * scale.x,
        local_pt.y * scale.y,
        local_pt.z * scale.z
      };
      return position + rotation.rotate_vector(scaled);
    }

    case ColliderType::Sphere: {
      const float max_s = std::max(
        std::fabs(scale.x),
        std::max(std::fabs(scale.y), std::fabs(scale.z)));
      const float r = shape.sphere.radius * max_s;
      const Math::Vec3 center =
        position + rotation.rotate_vector(Math::Vec3{
          shape.sphere.local_offset.x * scale.x,
          shape.sphere.local_offset.y * scale.y,
          shape.sphere.local_offset.z * scale.z
        });
      const float len_sq = direction.length_squared();
      if (len_sq <= Math::EPSILON) {
        return center + Math::Vec3{r, 0.0f, 0.0f};
      }
      return center + (direction * (r / std::sqrt(len_sq)));
    }

    case ColliderType::Plane: {
      const Math::Vec3 world_n = rotation.rotate_vector(shape.plane.normal).normalized();
      return position - (world_n * shape.plane.distance);
    }

    case ColliderType::Mesh: {
      if (shape.mesh.vertices.empty()) {
        return position;
      }
      const Math::Vec3 scaled_dir{
        local_dir.x * scale.x,
        local_dir.y * scale.y,
        local_dir.z * scale.z
      };
      float best_dot = -std::numeric_limits<float>::max();
      Math::Vec3 best_vertex = shape.mesh.vertices[0];
      for (const Math::Vec3& v : shape.mesh.vertices) {
        const float d = Math::Vec3::dot(v, scaled_dir);
        if (d > best_dot) {
          best_dot = d;
          best_vertex = v;
        }
      }
      const Math::Vec3 scaled{
        best_vertex.x * scale.x,
        best_vertex.y * scale.y,
        best_vertex.z * scale.z
      };
      return position + rotation.rotate_vector(scaled);
    }
  }

  return position;
}

} // namespace KanVerse::Physics
