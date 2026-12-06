/**
 * @file Vec3.hpp
 * @brief 16-byte aligned 3D single-precision vector type for CPU and Metal GPU buffers.
 *
 * Defines KanVerse::Math::Vec3 with explicit 4-byte padding for 16-byte Metal
 * buffer alignment, basis direction helpers, dot/cross products, normalization,
 * distance, and linear interpolation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec2.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

namespace KanVerse::Math {

/**
 * @struct Vec3
 * @brief 3-component vector padded to 16 bytes for GPU uniform alignment safety.
 */
struct alignas(16) Vec3 {
  /// X coordinate / component.
  float x{0.0f};

  /// Y coordinate / component.
  float y{0.0f};

  /// Z coordinate / component.
  float z{0.0f};

  /// Explicit padding ensuring 16-byte Metal struct layout parity.
  float padding_{0.0f};

  /**
   * @brief Default-constructs a zero vector (0, 0, 0).
   */
  constexpr Vec3() noexcept = default;

  /**
   * @brief Constructs a vector with x, y, and z set to the same scalar.
   *
   * @param scalar Value assigned to x, y, and z.
   */
  explicit constexpr Vec3(float scalar) noexcept
    : x(scalar)
    , y(scalar)
    , z(scalar) {}

  /**
   * @brief Constructs a vector from explicit x, y, and z components.
   *
   * @param in_x X component.
   * @param in_y Y component.
   * @param in_z Z component.
   */
  constexpr Vec3(float in_x, float in_y, float in_z) noexcept
    : x(in_x)
    , y(in_y)
    , z(in_z) {}

  /**
   * @brief Constructs a 3D vector from a 2D vector and a Z component.
   *
   * @param xy 2D vector supplying x and y.
   * @param in_z Z component.
   */
  constexpr Vec3(const Vec2& xy, float in_z) noexcept
    : x(xy.x)
    , y(xy.y)
    , z(in_z) {}

  /**
   * @brief Returns the zero vector (0, 0, 0).
   *
   * @return Vec3(0.0f, 0.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec3 zero() noexcept {
    return Vec3{0.0f, 0.0f, 0.0f};
  }

  /**
   * @brief Returns the unit-all vector (1, 1, 1).
   *
   * @return Vec3(1.0f, 1.0f, 1.0f).
   */
  [[nodiscard]] static constexpr Vec3 one() noexcept {
    return Vec3{1.0f, 1.0f, 1.0f};
  }

  /**
   * @brief Returns the world-up unit vector (0, 1, 0).
   *
   * @return Vec3(0.0f, 1.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec3 up() noexcept {
    return Vec3{0.0f, 1.0f, 0.0f};
  }

  /**
   * @brief Returns the world-down unit vector (0, -1, 0).
   *
   * @return Vec3(0.0f, -1.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec3 down() noexcept {
    return Vec3{0.0f, -1.0f, 0.0f};
  }

  /**
   * @brief Returns the world-left unit vector (-1, 0, 0).
   *
   * @return Vec3(-1.0f, 0.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec3 left() noexcept {
    return Vec3{-1.0f, 0.0f, 0.0f};
  }

  /**
   * @brief Returns the world-right unit vector (1, 0, 0).
   *
   * @return Vec3(1.0f, 0.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec3 right() noexcept {
    return Vec3{1.0f, 0.0f, 0.0f};
  }

  /**
   * @brief Returns the right-handed forward unit vector (0, 0, -1).
   *
   * @return Vec3(0.0f, 0.0f, -1.0f).
   */
  [[nodiscard]] static constexpr Vec3 forward() noexcept {
    return Vec3{0.0f, 0.0f, -1.0f};
  }

  /**
   * @brief Returns the right-handed back unit vector (0, 0, 1).
   *
   * @return Vec3(0.0f, 0.0f, 1.0f).
   */
  [[nodiscard]] static constexpr Vec3 back() noexcept {
    return Vec3{0.0f, 0.0f, 1.0f};
  }

  /**
   * @brief Computes the squared Euclidean length of the vector.
   *
   * @return x*x + y*y + z*z.
   */
  [[nodiscard]] constexpr float length_squared() const noexcept {
    return (x * x) + (y * y) + (z * z);
  }

  /**
   * @brief Computes the Euclidean length (magnitude) of the vector.
   *
   * @return sqrt(x*x + y*y + z*z).
   */
  [[nodiscard]] float length() const noexcept {
    return std::sqrt(length_squared());
  }

  /**
   * @brief Returns a unit-length copy of this vector, or zero if degenerate.
   *
   * @return Normalized Vec3, or Vec3::zero() when length <= EPSILON.
   */
  [[nodiscard]] Vec3 normalized() const noexcept {
    const float len = length();
    if (len <= EPSILON) {
      return zero();
    }
    const float inv_len = 1.0f / len;
    return Vec3{x * inv_len, y * inv_len, z * inv_len};
  }

  /**
   * @brief Computes the dot product with another Vec3.
   *
   * @param rhs Right-hand side vector.
   * @return Scalar dot product x*rhs.x + y*rhs.y + z*rhs.z.
   */
  [[nodiscard]] constexpr float dot(const Vec3& rhs) const noexcept {
    return (x * rhs.x) + (y * rhs.y) + (z * rhs.z);
  }

  /**
   * @brief Computes the dot product of two Vec3 instances.
   *
   * @param a First vector.
   * @param b Second vector.
   * @return Scalar dot product.
   */
  [[nodiscard]] static constexpr float dot(const Vec3& a, const Vec3& b) noexcept {
    return a.dot(b);
  }

  /**
   * @brief Computes the 3D cross product (this x rhs).
   *
   * @param rhs Right-hand side vector.
   * @return Orthogonal Vec3 perpendicular to *this and rhs.
   */
  [[nodiscard]] constexpr Vec3 cross(const Vec3& rhs) const noexcept {
    return Vec3{
      (y * rhs.z) - (z * rhs.y),
      (z * rhs.x) - (x * rhs.z),
      (x * rhs.y) - (y * rhs.x)
    };
  }

  /**
   * @brief Computes the 3D cross product (a x b).
   *
   * @param a First vector.
   * @param b Second vector.
   * @return Orthogonal Vec3 perpendicular to a and b.
   */
  [[nodiscard]] static constexpr Vec3 cross(const Vec3& a, const Vec3& b) noexcept {
    return a.cross(b);
  }

  /**
   * @brief Computes the Euclidean distance between two 3D points.
   *
   * @param a First point.
   * @param b Second point.
   * @return Distance |b - a|.
   */
  [[nodiscard]] static float distance(const Vec3& a, const Vec3& b) noexcept {
    return (b - a).length();
  }

  /**
   * @brief Linearly interpolates between two Vec3 values.
   *
   * @param a Start vector (t == 0.0f).
   * @param b End vector (t == 1.0f).
   * @param t Interpolation factor.
   * @return Interpolated Vec3.
   */
  [[nodiscard]] static constexpr Vec3 lerp(const Vec3& a,
                                           const Vec3& b,
                                           float t) noexcept {
    return Vec3{
      KanVerse::Math::lerp(a.x, b.x, t),
      KanVerse::Math::lerp(a.y, b.y, t),
      KanVerse::Math::lerp(a.z, b.z, t)
    };
  }

  /**
   * @brief Provides mutable indexed component access (0 -> x, 1 -> y, 2 -> z).
   *
   * @param index Component index in [0, 2].
   * @return Reference to the selected component.
   */
  [[nodiscard]] constexpr float& operator[](std::size_t index) noexcept {
    assert(index < 3 && "Vec3 index out of bounds");
    if (index == 0) {
      return x;
    }
    return (index == 1) ? y : z;
  }

  /**
   * @brief Provides const indexed component access (0 -> x, 1 -> y, 2 -> z).
   *
   * @param index Component index in [0, 2].
   * @return Const reference to the selected component.
   */
  [[nodiscard]] constexpr const float& operator[](std::size_t index) const noexcept {
    assert(index < 3 && "Vec3 index out of bounds");
    if (index == 0) {
      return x;
    }
    return (index == 1) ? y : z;
  }

  /**
   * @brief Returns the negated vector (-x, -y, -z).
   *
   * @return Negated Vec3.
   */
  [[nodiscard]] constexpr Vec3 operator-() const noexcept {
    return Vec3{-x, -y, -z};
  }

  /**
   * @brief Adds another Vec3 component-wise in place.
   *
   * @param rhs Vector to add.
   * @return Reference to *this.
   */
  constexpr Vec3& operator+=(const Vec3& rhs) noexcept {
    x += rhs.x;
    y += rhs.y;
    z += rhs.z;
    return *this;
  }

  /**
   * @brief Subtracts another Vec3 component-wise in place.
   *
   * @param rhs Vector to subtract.
   * @return Reference to *this.
   */
  constexpr Vec3& operator-=(const Vec3& rhs) noexcept {
    x -= rhs.x;
    y -= rhs.y;
    z -= rhs.z;
    return *this;
  }

  /**
   * @brief Multiplies by another Vec3 component-wise in place.
   *
   * @param rhs Vector multiplier.
   * @return Reference to *this.
   */
  constexpr Vec3& operator*=(const Vec3& rhs) noexcept {
    x *= rhs.x;
    y *= rhs.y;
    z *= rhs.z;
    return *this;
  }

  /**
   * @brief Divides by another Vec3 component-wise in place.
   *
   * @param rhs Vector divisor.
   * @return Reference to *this.
   */
  constexpr Vec3& operator/=(const Vec3& rhs) noexcept {
    x /= rhs.x;
    y /= rhs.y;
    z /= rhs.z;
    return *this;
  }

  /**
   * @brief Scales the vector by a scalar in place.
   *
   * @param scalar Scalar multiplier.
   * @return Reference to *this.
   */
  constexpr Vec3& operator*=(float scalar) noexcept {
    x *= scalar;
    y *= scalar;
    z *= scalar;
    return *this;
  }

  /**
   * @brief Divides the vector by a scalar in place.
   *
   * @param scalar Scalar divisor.
   * @return Reference to *this.
   */
  constexpr Vec3& operator/=(float scalar) noexcept {
    const float inv = 1.0f / scalar;
    x *= inv;
    y *= inv;
    z *= inv;
    return *this;
  }

  /**
   * @brief Component-wise vector addition.
   *
   * @param rhs Right-hand side vector.
   * @return Sum vector.
   */
  [[nodiscard]] constexpr Vec3 operator+(const Vec3& rhs) const noexcept {
    return Vec3{x + rhs.x, y + rhs.y, z + rhs.z};
  }

  /**
   * @brief Component-wise vector subtraction.
   *
   * @param rhs Right-hand side vector.
   * @return Difference vector.
   */
  [[nodiscard]] constexpr Vec3 operator-(const Vec3& rhs) const noexcept {
    return Vec3{x - rhs.x, y - rhs.y, z - rhs.z};
  }

  /**
   * @brief Component-wise vector multiplication.
   *
   * @param rhs Right-hand side vector.
   * @return Product vector.
   */
  [[nodiscard]] constexpr Vec3 operator*(const Vec3& rhs) const noexcept {
    return Vec3{x * rhs.x, y * rhs.y, z * rhs.z};
  }

  /**
   * @brief Component-wise vector division.
   *
   * @param rhs Right-hand side vector.
   * @return Quotient vector.
   */
  [[nodiscard]] constexpr Vec3 operator/(const Vec3& rhs) const noexcept {
    return Vec3{x / rhs.x, y / rhs.y, z / rhs.z};
  }

  /**
   * @brief Scalar multiplication (vector * scalar).
   *
   * @param scalar Scalar multiplier.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec3 operator*(float scalar) const noexcept {
    return Vec3{x * scalar, y * scalar, z * scalar};
  }

  /**
   * @brief Scalar division (vector / scalar).
   *
   * @param scalar Scalar divisor.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec3 operator/(float scalar) const noexcept {
    const float inv = 1.0f / scalar;
    return Vec3{x * inv, y * inv, z * inv};
  }

  /**
   * @brief Epsilon-tolerant equality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if x, y, and z match within EPSILON.
   */
  [[nodiscard]] constexpr bool operator==(const Vec3& rhs) const noexcept {
    return approx_equal(x, rhs.x) && approx_equal(y, rhs.y) && approx_equal(z, rhs.z);
  }

  /**
   * @brief Epsilon-tolerant inequality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if any component differs by more than EPSILON.
   */
  [[nodiscard]] constexpr bool operator!=(const Vec3& rhs) const noexcept {
    return !(*this == rhs);
  }
};

/**
 * @brief Commutative scalar multiplication (scalar * Vec3).
 *
 * @param scalar Scalar multiplier.
 * @param vec Vector operand.
 * @return Scaled Vec3.
 */
[[nodiscard]] constexpr Vec3 operator*(float scalar, const Vec3& vec) noexcept {
  return vec * scalar;
}

static_assert(sizeof(Vec3) == 16, "Vec3 must be 16 bytes");
static_assert(alignof(Vec3) == 16, "Vec3 must be 16-byte aligned");

} // namespace KanVerse::Math
