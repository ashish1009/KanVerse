/**
 * @file Geometry.hpp
 * @brief 3D computational geometry primitives and Metal-clip Frustum culling.
 *
 * Defines Ray, Plane, Sphere, AABB, and Frustum under KanVerse::Math for
 * spatial queries, ray intersection tests, and Gribb-Hartmann view-frustum
 * culling adapted to Metal's [0, 1] NDC depth convention.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace KanVerse::Math {

/**
 * @struct Ray
 * @brief Semi-infinite 3D ray defined by an origin and unit direction vector.
 */
struct Ray {
  /// Ray origin in world/local space.
  Vec3 origin{Vec3::zero()};

  /// Normalized ray direction vector.
  Vec3 direction{Vec3::forward()};

  /**
   * @brief Default-constructs a ray at the origin pointing along -Z.
   */
  constexpr Ray() noexcept = default;

  /**
   * @brief Constructs a ray with an origin and direction (normalized).
   *
   * @param in_origin Ray origin point.
   * @param in_direction Ray direction vector (normalized on construction).
   */
  Ray(const Vec3& in_origin, const Vec3& in_direction) noexcept
    : origin(in_origin)
    , direction(in_direction.normalized()) {}

  /**
   * @brief Evaluates a point along the ray at parameter t.
   *
   * @param t Distance along the normalized ray direction.
   * @return Point origin + direction * t.
   */
  [[nodiscard]] constexpr Vec3 get_point(float t) const noexcept {
    return origin + (direction * t);
  }
};

/**
 * @struct Plane
 * @brief 3D plane defined by unit normal n and signed offset d (n . p + d = 0).
 */
struct Plane {
  /// Unit normal vector pointing toward the positive half-space.
  Vec3 normal{Vec3::up()};

  /// Signed plane equation constant d in (n . p + d = 0).
  float distance{0.0f};

  /**
   * @brief Default-constructs the horizontal XZ plane (normal +Y, distance 0).
   */
  constexpr Plane() noexcept = default;

  /**
   * @brief Constructs a plane from a normal vector and signed distance scalar.
   *
   * @param in_normal Plane normal (normalized automatically).
   * @param in_distance Signed offset d scaled alongside normal normalization.
   */
  Plane(const Vec3& in_normal, float in_distance) noexcept {
    const float len = in_normal.length();
    if (len > EPSILON) {
      const float inv_len = 1.0f / len;
      normal = in_normal * inv_len;
      distance = in_distance * inv_len;
    }
  }

  /**
   * @brief Constructs a plane passing through a point with a given normal.
   *
   * @param point A point lying on the plane.
   * @param in_normal Plane normal vector (normalized automatically).
   */
  Plane(const Vec3& point, const Vec3& in_normal) noexcept
    : normal(in_normal.normalized())
    , distance(-Vec3::dot(normal, point)) {}

  /**
   * @brief Computes the signed distance from the plane to a 3D point.
   *
   * @param point Query point.
   * @return Positive if in front of the plane, negative if behind, 0 if on it.
   */
  [[nodiscard]] constexpr float get_signed_distance(const Vec3& point) const noexcept {
    return Vec3::dot(normal, point) + distance;
  }
};

/**
 * @struct Sphere
 * @brief 3D bounding sphere defined by center point and non-negative radius.
 */
struct Sphere {
  /// World/local-space sphere center.
  Vec3 center{Vec3::zero()};

  /// Sphere radius (>= 0).
  float radius{0.5f};

  /**
   * @brief Default-constructs a unit-diameter sphere at the origin (r = 0.5).
   */
  constexpr Sphere() noexcept = default;

  /**
   * @brief Constructs a sphere with explicit center and radius.
   *
   * @param in_center Sphere center point.
   * @param in_radius Sphere radius (clamped to >= 0).
   */
  constexpr Sphere(const Vec3& in_center, float in_radius) noexcept
    : center(in_center)
    , radius(in_radius >= 0.0f ? in_radius : 0.0f) {}

  /**
   * @brief Tests whether a point lies inside or on the sphere surface.
   *
   * @param point Query point.
   * @return true if distance(point, center) <= radius.
   */
  [[nodiscard]] constexpr bool contains(const Vec3& point) const noexcept {
    return (point - center).length_squared() <= (radius * radius);
  }

  /**
   * @brief Tests whether this sphere overlaps another sphere.
   *
   * @param other Other Sphere to test against.
   * @return true if the spheres intersect or touch.
   */
  [[nodiscard]] constexpr bool intersects(const Sphere& other) const noexcept {
    const float radius_sum = radius + other.radius;
    return (other.center - center).length_squared() <= (radius_sum * radius_sum);
  }

  /**
   * @brief Tests ray-sphere intersection and outputs the nearest hit distance.
   *
   * @param ray Normalized query ray.
   * @param t_out Receives the smallest non-negative intersection parameter t.
   * @return true if the ray hits the sphere at t >= 0.
   */
  [[nodiscard]] bool intersects(const Ray& ray, float& t_out) const noexcept {
    const Vec3 oc = ray.origin - center;
    const float a = Vec3::dot(ray.direction, ray.direction);
    const float half_b = Vec3::dot(oc, ray.direction);
    const float c = Vec3::dot(oc, oc) - (radius * radius);
    const float discriminant = (half_b * half_b) - (a * c);

    if (discriminant < 0.0f || a <= EPSILON) {
      return false;
    }

    const float sqrt_d = std::sqrt(discriminant);
    float t = (-half_b - sqrt_d) / a;
    if (t < 0.0f) {
      t = (-half_b + sqrt_d) / a;
      if (t < 0.0f) {
        return false;
      }
    }

    t_out = t;
    return true;
  }
};

/**
 * @struct AABB
 * @brief Axis-Aligned Bounding Box defined by minimum and maximum corners.
 */
struct AABB {
  /// Minimum corner (min_x, min_y, min_z).
  Vec3 min{Vec3::zero()};

  /// Maximum corner (max_x, max_y, max_z).
  Vec3 max{Vec3::zero()};

  /**
   * @brief Default-constructs a degenerate zero-volume box at the origin.
   */
  constexpr AABB() noexcept = default;

  /**
   * @brief Constructs an AABB from minimum and maximum corner coordinates.
   *
   * @param in_min Minimum corner vector.
   * @param in_max Maximum corner vector.
   */
  constexpr AABB(const Vec3& in_min, const Vec3& in_max) noexcept
    : min(in_min)
    , max(in_max) {}

  /**
   * @brief Computes the geometric center of the bounding box.
   *
   * @return Midpoint (min + max) * 0.5f.
   */
  [[nodiscard]] constexpr Vec3 get_center() const noexcept {
    return (min + max) * 0.5f;
  }

  /**
   * @brief Computes the half-extents (half-size along each axis) of the box.
   *
   * @return Half-extents (max - min) * 0.5f.
   */
  [[nodiscard]] constexpr Vec3 get_extents() const noexcept {
    return (max - min) * 0.5f;
  }

  /**
   * @brief Tests whether a point lies inside or on the bounding box.
   *
   * @param point Query point.
   * @return true if point is within [min, max] on all axes.
   */
  [[nodiscard]] constexpr bool contains(const Vec3& point) const noexcept {
    return point.x >= min.x && point.x <= max.x &&
           point.y >= min.y && point.y <= max.y &&
           point.z >= min.z && point.z <= max.z;
  }

  /**
   * @brief Tests whether this AABB overlaps another AABB.
   *
   * @param other Other AABB to test against.
   * @return true if the boxes overlap on all three axes.
   */
  [[nodiscard]] constexpr bool intersects(const AABB& other) const noexcept {
    return min.x <= other.max.x && max.x >= other.min.x &&
           min.y <= other.max.y && max.y >= other.min.y &&
           min.z <= other.max.z && max.z >= other.min.z;
  }

  /**
   * @brief Tests ray-AABB intersection using the slab clipping method.
   *
   * @param ray Query ray.
   * @param t_min_out Receives the entry parameter t along the ray.
   * @param t_max_out Receives the exit parameter t along the ray.
   * @return true if the ray intersects the box with t_max >= max(0, t_min).
   */
  [[nodiscard]] bool intersects(const Ray& ray,
                                float& t_min_out,
                                float& t_max_out) const noexcept {
    float t_min = 0.0f;
    float t_max = 1e30f;

    const float origins[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
    const float dirs[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
    const float mins[3] = {min.x, min.y, min.z};
    const float maxs[3] = {max.x, max.y, max.z};

    for (std::size_t axis = 0; axis < 3; ++axis) {
      if (std::abs(dirs[axis]) <= EPSILON) {
        if (origins[axis] < mins[axis] || origins[axis] > maxs[axis]) {
          return false;
        }
        continue;
      }

      const float inv_d = 1.0f / dirs[axis];
      float t0 = (mins[axis] - origins[axis]) * inv_d;
      float t1 = (maxs[axis] - origins[axis]) * inv_d;
      if (inv_d < 0.0f) {
        std::swap(t0, t1);
      }

      t_min = std::max(t_min, t0);
      t_max = std::min(t_max, t1);
      if (t_max < t_min) {
        return false;
      }
    }

    t_min_out = t_min;
    t_max_out = t_max;
    return true;
  }
};

/**
 * @class Frustum
 * @brief Six-plane view frustum for Metal [0, 1] clip-space culling.
 */
class Frustum {
public:
  /**
   * @enum PlaneIndex
   * @brief Indices for the six bounding planes of the view frustum.
   */
  enum PlaneIndex : std::size_t {
    Near = 0,
    Far = 1,
    Left = 2,
    Right = 3,
    Top = 4,
    Bottom = 5
  };

  /// Six normalized inward-facing frustum planes.
  std::array<Plane, 6> planes{};

  /**
   * @brief Extracts and normalizes the 6 frustum planes from a View-Projection matrix.
   *
   * Uses the Gribb-Hartmann method adapted for Metal's [0, 1] clip-space depth
   * convention (Near = row2, Far = row3 - row2).
   *
   * @param vp Combined column-major Projection * View matrix.
   * @return Extracted Frustum with normalized inward-facing planes.
   */
  [[nodiscard]] static Frustum from_view_projection(const Mat4x4& vp) noexcept {
    Frustum frustum;

    // Near: row 2 (z >= 0 in Metal clip space)
    frustum.planes[Near] = Plane{
      Vec3{vp.m[0][2], vp.m[1][2], vp.m[2][2]},
      vp.m[3][2]
    };

    // Far: row 3 - row 2 (w - z >= 0)
    frustum.planes[Far] = Plane{
      Vec3{vp.m[0][3] - vp.m[0][2], vp.m[1][3] - vp.m[1][2], vp.m[2][3] - vp.m[2][2]},
      vp.m[3][3] - vp.m[3][2]
    };

    // Left: row 3 + row 0 (w + x >= 0)
    frustum.planes[Left] = Plane{
      Vec3{vp.m[0][3] + vp.m[0][0], vp.m[1][3] + vp.m[1][0], vp.m[2][3] + vp.m[2][0]},
      vp.m[3][3] + vp.m[3][0]
    };

    // Right: row 3 - row 0 (w - x >= 0)
    frustum.planes[Right] = Plane{
      Vec3{vp.m[0][3] - vp.m[0][0], vp.m[1][3] - vp.m[1][0], vp.m[2][3] - vp.m[2][0]},
      vp.m[3][3] - vp.m[3][0]
    };

    // Top: row 3 - row 1 (w - y >= 0)
    frustum.planes[Top] = Plane{
      Vec3{vp.m[0][3] - vp.m[0][1], vp.m[1][3] - vp.m[1][1], vp.m[2][3] - vp.m[2][1]},
      vp.m[3][3] - vp.m[3][1]
    };

    // Bottom: row 3 + row 1 (w + y >= 0)
    frustum.planes[Bottom] = Plane{
      Vec3{vp.m[0][3] + vp.m[0][1], vp.m[1][3] + vp.m[1][1], vp.m[2][3] + vp.m[2][1]},
      vp.m[3][3] + vp.m[3][1]
    };

    return frustum;
  }

  /**
   * @brief Tests whether a bounding sphere is at least partially inside the frustum.
   *
   * @param sphere World-space bounding sphere.
   * @return true if visible or intersecting the frustum, false if culled.
   */
  [[nodiscard]] bool is_on_frustum(const Sphere& sphere) const noexcept {
    for (const Plane& plane : planes) {
      if (plane.get_signed_distance(sphere.center) < -sphere.radius) {
        return false;
      }
    }
    return true;
  }

  /**
   * @brief Tests whether an AABB is at least partially inside the frustum.
   *
   * Evaluates the box's positive vertex (furthest along each plane normal)
   * against all six frustum planes.
   *
   * @param aabb World-space axis-aligned bounding box.
   * @return true if visible or intersecting the frustum, false if culled.
   */
  [[nodiscard]] bool is_on_frustum(const AABB& aabb) const noexcept {
    for (const Plane& plane : planes) {
      const Vec3 positive_vertex{
        (plane.normal.x >= 0.0f) ? aabb.max.x : aabb.min.x,
        (plane.normal.y >= 0.0f) ? aabb.max.y : aabb.min.y,
        (plane.normal.z >= 0.0f) ? aabb.max.z : aabb.min.z
      };

      if (plane.get_signed_distance(positive_vertex) < 0.0f) {
        return false;
      }
    }
    return true;
  }
};

} // namespace KanVerse::Math
