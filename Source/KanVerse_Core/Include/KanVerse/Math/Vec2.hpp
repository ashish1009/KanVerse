/**
 * @file Vec2.hpp
 * @brief 2D single-precision vector type and geometric operations.
 *
 * Defines KanVerse::Math::Vec2 (8-byte aligned) with component-wise
 * arithmetic, epsilon equality, dot product, normalization, distance, and
 * linear interpolation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

namespace KanVerse::Math {

/**
 * @struct Vec2
 * @brief 2-component single-precision floating-point vector (8-byte aligned).
 */
struct alignas(8) Vec2 {
  /// Horizontal X component.
  float x{0.0f};

  /// Vertical Y component.
  float y{0.0f};

  /**
   * @brief Default-constructs a zero vector (0, 0).
   */
  constexpr Vec2() noexcept = default;

  /**
   * @brief Constructs a vector with both components set to the same scalar.
   *
   * @param scalar Value assigned to both x and y.
   */
  explicit constexpr Vec2(float scalar) noexcept
    : x(scalar)
    , y(scalar) {}

  /**
   * @brief Constructs a vector from explicit x and y components.
   *
   * @param in_x X component.
   * @param in_y Y component.
   */
  constexpr Vec2(float in_x, float in_y) noexcept
    : x(in_x)
    , y(in_y) {}

  /**
   * @brief Returns a zero vector (0, 0).
   *
   * @return Vec2(0.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec2 zero() noexcept {
    return Vec2{0.0f, 0.0f};
  }

  /**
   * @brief Returns a unit-all vector (1, 1).
   *
   * @return Vec2(1.0f, 1.0f).
   */
  [[nodiscard]] static constexpr Vec2 one() noexcept {
    return Vec2{1.0f, 1.0f};
  }

  /**
   * @brief Computes the squared Euclidean length of the vector.
   *
   * @return x*x + y*y.
   */
  [[nodiscard]] constexpr float length_squared() const noexcept {
    return (x * x) + (y * y);
  }

  /**
   * @brief Computes the Euclidean length (magnitude) of the vector.
   *
   * @return sqrt(x*x + y*y).
   */
  [[nodiscard]] float length() const noexcept {
    return std::sqrt(length_squared());
  }

  /**
   * @brief Returns a unit-length copy of this vector, or zero if degenerate.
   *
   * @return Normalized Vec2, or Vec2::zero() when length <= EPSILON.
   */
  [[nodiscard]] Vec2 normalized() const noexcept {
    const float len = length();
    if (len <= EPSILON) {
      return zero();
    }
    const float inv_len = 1.0f / len;
    return Vec2{x * inv_len, y * inv_len};
  }

  /**
   * @brief Computes the dot product with another Vec2.
   *
   * @param rhs Right-hand side vector.
   * @return Scalar dot product x*rhs.x + y*rhs.y.
   */
  [[nodiscard]] constexpr float dot(const Vec2& rhs) const noexcept {
    return (x * rhs.x) + (y * rhs.y);
  }

  /**
   * @brief Computes the dot product of two Vec2 instances.
   *
   * @param a First vector.
   * @param b Second vector.
   * @return Scalar dot product.
   */
  [[nodiscard]] static constexpr float dot(const Vec2& a, const Vec2& b) noexcept {
    return a.dot(b);
  }

  /**
   * @brief Computes the Euclidean distance between two 2D points.
   *
   * @param a First point.
   * @param b Second point.
   * @return Distance |b - a|.
   */
  [[nodiscard]] static float distance(const Vec2& a, const Vec2& b) noexcept {
    return (b - a).length();
  }

  /**
   * @brief Linearly interpolates between two Vec2 values.
   *
   * @param a Start vector (t == 0.0f).
   * @param b End vector (t == 1.0f).
   * @param t Interpolation factor.
   * @return Interpolated Vec2.
   */
  [[nodiscard]] static constexpr Vec2 lerp(const Vec2& a,
                                           const Vec2& b,
                                           float t) noexcept {
    return Vec2{
      KanVerse::Math::lerp(a.x, b.x, t),
      KanVerse::Math::lerp(a.y, b.y, t)
    };
  }

  /**
   * @brief Provides mutable indexed component access (0 -> x, 1 -> y).
   *
   * @param index Component index in [0, 1].
   * @return Reference to the selected component.
   */
  [[nodiscard]] constexpr float& operator[](std::size_t index) noexcept {
    assert(index < 2 && "Vec2 index out of bounds");
    return (index == 0) ? x : y;
  }

  /**
   * @brief Provides const indexed component access (0 -> x, 1 -> y).
   *
   * @param index Component index in [0, 1].
   * @return Const reference to the selected component.
   */
  [[nodiscard]] constexpr const float& operator[](std::size_t index) const noexcept {
    assert(index < 2 && "Vec2 index out of bounds");
    return (index == 0) ? x : y;
  }

  /**
   * @brief Returns the negated vector (-x, -y).
   *
   * @return Negated Vec2.
   */
  [[nodiscard]] constexpr Vec2 operator-() const noexcept {
    return Vec2{-x, -y};
  }

  /**
   * @brief Adds another Vec2 component-wise in place.
   *
   * @param rhs Vector to add.
   * @return Reference to *this.
   */
  constexpr Vec2& operator+=(const Vec2& rhs) noexcept {
    x += rhs.x;
    y += rhs.y;
    return *this;
  }

  /**
   * @brief Subtracts another Vec2 component-wise in place.
   *
   * @param rhs Vector to subtract.
   * @return Reference to *this.
   */
  constexpr Vec2& operator-=(const Vec2& rhs) noexcept {
    x -= rhs.x;
    y -= rhs.y;
    return *this;
  }

  /**
   * @brief Multiplies by another Vec2 component-wise in place.
   *
   * @param rhs Vector multiplier.
   * @return Reference to *this.
   */
  constexpr Vec2& operator*=(const Vec2& rhs) noexcept {
    x *= rhs.x;
    y *= rhs.y;
    return *this;
  }

  /**
   * @brief Divides by another Vec2 component-wise in place.
   *
   * @param rhs Vector divisor.
   * @return Reference to *this.
   */
  constexpr Vec2& operator/=(const Vec2& rhs) noexcept {
    x /= rhs.x;
    y /= rhs.y;
    return *this;
  }

  /**
   * @brief Scales the vector by a scalar in place.
   *
   * @param scalar Scalar multiplier.
   * @return Reference to *this.
   */
  constexpr Vec2& operator*=(float scalar) noexcept {
    x *= scalar;
    y *= scalar;
    return *this;
  }

  /**
   * @brief Divides the vector by a scalar in place.
   *
   * @param scalar Scalar divisor.
   * @return Reference to *this.
   */
  constexpr Vec2& operator/=(float scalar) noexcept {
    const float inv = 1.0f / scalar;
    x *= inv;
    y *= inv;
    return *this;
  }

  /**
   * @brief Component-wise vector addition.
   *
   * @param rhs Right-hand side vector.
   * @return Sum vector.
   */
  [[nodiscard]] constexpr Vec2 operator+(const Vec2& rhs) const noexcept {
    return Vec2{x + rhs.x, y + rhs.y};
  }

  /**
   * @brief Component-wise vector subtraction.
   *
   * @param rhs Right-hand side vector.
   * @return Difference vector.
   */
  [[nodiscard]] constexpr Vec2 operator-(const Vec2& rhs) const noexcept {
    return Vec2{x - rhs.x, y - rhs.y};
  }

  /**
   * @brief Component-wise vector multiplication.
   *
   * @param rhs Right-hand side vector.
   * @return Product vector.
   */
  [[nodiscard]] constexpr Vec2 operator*(const Vec2& rhs) const noexcept {
    return Vec2{x * rhs.x, y * rhs.y};
  }

  /**
   * @brief Component-wise vector division.
   *
   * @param rhs Right-hand side vector.
   * @return Quotient vector.
   */
  [[nodiscard]] constexpr Vec2 operator/(const Vec2& rhs) const noexcept {
    return Vec2{x / rhs.x, y / rhs.y};
  }

  /**
   * @brief Scalar multiplication (vector * scalar).
   *
   * @param scalar Scalar multiplier.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec2 operator*(float scalar) const noexcept {
    return Vec2{x * scalar, y * scalar};
  }

  /**
   * @brief Scalar division (vector / scalar).
   *
   * @param scalar Scalar divisor.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec2 operator/(float scalar) const noexcept {
    const float inv = 1.0f / scalar;
    return Vec2{x * inv, y * inv};
  }

  /**
   * @brief Epsilon-tolerant equality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if both components match within EPSILON.
   */
  [[nodiscard]] constexpr bool operator==(const Vec2& rhs) const noexcept {
    return approx_equal(x, rhs.x) && approx_equal(y, rhs.y);
  }

  /**
   * @brief Epsilon-tolerant inequality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if any component differs by more than EPSILON.
   */
  [[nodiscard]] constexpr bool operator!=(const Vec2& rhs) const noexcept {
    return !(*this == rhs);
  }
};

/**
 * @brief Commutative scalar multiplication (scalar * Vec2).
 *
 * @param scalar Scalar multiplier.
 * @param vec Vector operand.
 * @return Scaled Vec2.
 */
[[nodiscard]] constexpr Vec2 operator*(float scalar, const Vec2& vec) noexcept {
  return vec * scalar;
}

static_assert(sizeof(Vec2) == 8, "Vec2 must be 8 bytes");
static_assert(alignof(Vec2) == 8, "Vec2 must be 8-byte aligned");

} // namespace KanVerse::Math
