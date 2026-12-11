/**
 * @file GJK.cpp
 * @brief Implementation of GJK convex intersection detection.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Physics/GJK.hpp>

#include <KanVerse/Math/MathCommon.hpp>

#include <algorithm>
#include <cmath>

namespace KanVerse::Physics {

namespace {

[[nodiscard]] bool same_direction(const Math::Vec3& a, const Math::Vec3& b) noexcept {
  return Math::Vec3::dot(a, b) > 0.0f;
}

[[nodiscard]] bool handle_line(Simplex& simplex, Math::Vec3& direction) noexcept {
  const SimplexPoint& a = simplex.points[0];
  const SimplexPoint& b = simplex.points[1];
  const Math::Vec3 ab = b.point - a.point;
  const Math::Vec3 ao = -a.point;

  if (same_direction(ab, ao)) {
    direction = Math::Vec3::cross(Math::Vec3::cross(ab, ao), ab);
    if (direction.length_squared() <= Math::EPSILON) {
      const Math::Vec3 fallback =
        (std::fabs(ab.y) < 0.9f) ? Math::Vec3::up() : Math::Vec3::right();
      direction = Math::Vec3::cross(ab, fallback);
    }
  } else {
    simplex.points[0] = a;
    simplex.count = 1U;
    direction = ao;
  }
  return false;
}

[[nodiscard]] bool handle_triangle(Simplex& simplex, Math::Vec3& direction) noexcept {
  const SimplexPoint a = simplex.points[0];
  const SimplexPoint b = simplex.points[1];
  const SimplexPoint c = simplex.points[2];

  const Math::Vec3 ab = b.point - a.point;
  const Math::Vec3 ac = c.point - a.point;
  const Math::Vec3 ao = -a.point;
  const Math::Vec3 abc = Math::Vec3::cross(ab, ac);

  if (same_direction(Math::Vec3::cross(abc, ac), ao)) {
    if (same_direction(ac, ao)) {
      simplex.points[0] = a;
      simplex.points[1] = c;
      simplex.count = 2U;
      direction = Math::Vec3::cross(Math::Vec3::cross(ac, ao), ac);
    } else {
      simplex.points[0] = a;
      simplex.points[1] = b;
      simplex.count = 2U;
      return handle_line(simplex, direction);
    }
  } else if (same_direction(Math::Vec3::cross(ab, abc), ao)) {
    simplex.points[0] = a;
    simplex.points[1] = b;
    simplex.count = 2U;
    return handle_line(simplex, direction);
  } else {
    if (same_direction(abc, ao)) {
      direction = abc;
    } else {
      simplex.points[0] = a;
      simplex.points[1] = c;
      simplex.points[2] = b;
      direction = -abc;
    }
  }

  return false;
}

[[nodiscard]] bool handle_tetrahedron(Simplex& simplex, Math::Vec3& direction) noexcept {
  const SimplexPoint a = simplex.points[0];
  const SimplexPoint b = simplex.points[1];
  const SimplexPoint c = simplex.points[2];
  const SimplexPoint d = simplex.points[3];

  const Math::Vec3 ab = b.point - a.point;
  const Math::Vec3 ac = c.point - a.point;
  const Math::Vec3 ad = d.point - a.point;
  const Math::Vec3 ao = -a.point;

  const Math::Vec3 abc = Math::Vec3::cross(ab, ac);
  const Math::Vec3 acd = Math::Vec3::cross(ac, ad);
  const Math::Vec3 adb = Math::Vec3::cross(ad, ab);

  if (same_direction(abc, ao)) {
    simplex.points[0] = a;
    simplex.points[1] = b;
    simplex.points[2] = c;
    simplex.count = 3U;
    return handle_triangle(simplex, direction);
  }
  if (same_direction(acd, ao)) {
    simplex.points[0] = a;
    simplex.points[1] = c;
    simplex.points[2] = d;
    simplex.count = 3U;
    return handle_triangle(simplex, direction);
  }
  if (same_direction(adb, ao)) {
    simplex.points[0] = a;
    simplex.points[1] = d;
    simplex.points[2] = b;
    simplex.count = 3U;
    return handle_triangle(simplex, direction);
  }

  return true;
}

[[nodiscard]] bool next_simplex(Simplex& simplex, Math::Vec3& direction) noexcept {
  switch (simplex.count) {
    case 2U: return handle_line(simplex, direction);
    case 3U: return handle_triangle(simplex, direction);
    case 4U: return handle_tetrahedron(simplex, direction);
    default: return false;
  }
}

} // namespace

SimplexPoint compute_minkowski_support(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  const Math::Vec3& direction) noexcept {
  const Math::Vec3 dir = (direction.length_squared() > Math::EPSILON)
    ? direction
    : Math::Vec3::right();

  const Math::Vec3 pa = support_point(
    shape_a,
    dir,
    transform_a.position,
    transform_a.rotation,
    transform_a.scale);
  const Math::Vec3 pb = support_point(
    shape_b,
    -dir,
    transform_b.position,
    transform_b.rotation,
    transform_b.scale);

  return SimplexPoint{pa - pb, pa, pb};
}

bool gjk_intersect(
  const ColliderShape& shape_a,
  const TransformState& transform_a,
  const ColliderShape& shape_b,
  const TransformState& transform_b,
  Simplex& out_simplex,
  std::uint32_t max_iterations) noexcept {
  out_simplex = Simplex{};

  Math::Vec3 direction = transform_b.position - transform_a.position;
  if (direction.length_squared() <= Math::EPSILON) {
    direction = Math::Vec3::right();
  }

  const SimplexPoint initial = compute_minkowski_support(
    shape_a,
    transform_a,
    shape_b,
    transform_b,
    direction);
  out_simplex.push_front(initial);
  direction = -initial.point;

  constexpr std::uint32_t k_hard_max_iterations = 32U;
  const std::uint32_t clamped_iters = std::min(max_iterations, k_hard_max_iterations);

  for (std::uint32_t iter = 0U; iter < clamped_iters; ++iter) {
    if (!std::isfinite(direction.x) ||
        !std::isfinite(direction.y) ||
        !std::isfinite(direction.z) ||
        direction.length_squared() < 1e-8f) {
      return false;
    }

    const SimplexPoint support = compute_minkowski_support(
      shape_a,
      transform_a,
      shape_b,
      transform_b,
      direction);

    if (!std::isfinite(support.point.x) ||
        !std::isfinite(support.point.y) ||
        !std::isfinite(support.point.z)) {
      return false;
    }

    if (Math::Vec3::dot(support.point, direction) <= 0.0f) {
      return false;
    }

    out_simplex.push_front(support);

    if (next_simplex(out_simplex, direction)) {
      return true;
    }
  }

  return false;
}

} // namespace KanVerse::Physics
