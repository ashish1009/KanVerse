/**
 * @file Vec4.hpp
 * @brief 16-byte aligned 4D SIMD vector accelerated by Apple Silicon ARM NEON.
 *
 * Defines KanVerse::Math::Vec4 with union layout supporting named components
 * (x, y, z, w), contiguous float[4] indexing, and ARM NEON float32x4_t SIMD
 * arithmetic on arm64 targets while remaining constexpr-compatible.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace KanVerse::Math {

/**
 * @struct Vec4
 * @brief 4-component single-precision SIMD vector (16-byte aligned).
 */
struct alignas(16) Vec4 {
  union {
    struct {
      /// X component.
      float x;
      /// Y component.
      float y;
      /// Z component.
      float z;
      /// W homogeneous / alpha component.
      float w;
    };
    /// Contiguous 4-float array view.
    float data[4];
#if defined(__ARM_NEON)
    /// Native 128-bit ARM NEON SIMD register view.
    float32x4_t simd;
#endif
  };

  /**
   * @brief Default-constructs a zero vector (0, 0, 0, 0).
   */
  constexpr Vec4() noexcept
    : x(0.0f)
    , y(0.0f)
    , z(0.0f)
    , w(0.0f) {}

  /**
   * @brief Constructs a vector with all four components set to the same scalar.
   *
   * @param scalar Value assigned to x, y, z, and w.
   */
  explicit constexpr Vec4(float scalar) noexcept
    : x(scalar)
    , y(scalar)
    , z(scalar)
    , w(scalar) {}

  /**
   * @brief Constructs a vector from explicit x, y, z, and w components.
   *
   * @param in_x X component.
   * @param in_y Y component.
   * @param in_z Z component.
   * @param in_w W component.
   */
  constexpr Vec4(float in_x, float in_y, float in_z, float in_w) noexcept
    : x(in_x)
    , y(in_y)
    , z(in_z)
    , w(in_w) {}

  /**
   * @brief Constructs a 4D vector from a 3D vector and a W component.
   *
   * @param xyz 3D vector supplying x, y, and z.
   * @param in_w W component.
   */
  constexpr Vec4(const Vec3& xyz, float in_w) noexcept
    : x(xyz.x)
    , y(xyz.y)
    , z(xyz.z)
    , w(in_w) {}

  /**
   * @brief Returns a zero vector (0, 0, 0, 0).
   *
   * @return Vec4(0.0f, 0.0f, 0.0f, 0.0f).
   */
  [[nodiscard]] static constexpr Vec4 zero() noexcept {
    return Vec4{0.0f, 0.0f, 0.0f, 0.0f};
  }

  /**
   * @brief Returns a unit-all vector (1, 1, 1, 1).
   *
   * @return Vec4(1.0f, 1.0f, 1.0f, 1.0f).
   */
  [[nodiscard]] static constexpr Vec4 one() noexcept {
    return Vec4{1.0f, 1.0f, 1.0f, 1.0f};
  }

  /**
   * @brief Computes the squared 4D Euclidean length of the vector.
   *
   * @return x*x + y*y + z*z + w*w.
   */
  [[nodiscard]] constexpr float length_squared() const noexcept {
    return dot(*this);
  }

  /**
   * @brief Computes the 4D Euclidean length (magnitude) of the vector.
   *
   * @return sqrt(x*x + y*y + z*z + w*w).
   */
  [[nodiscard]] float length() const noexcept {
    return std::sqrt(length_squared());
  }

  /**
   * @brief Returns a unit-length copy of this vector, or zero if degenerate.
   *
   * @return Normalized Vec4, or Vec4::zero() when length <= EPSILON.
   */
  [[nodiscard]] Vec4 normalized() const noexcept {
    const float len = length();
    if (len <= EPSILON) {
      return zero();
    }
    const float inv_len = 1.0f / len;
    return (*this) * inv_len;
  }

  /**
   * @brief Computes the 4D dot product with another Vec4.
   *
   * @param rhs Right-hand side vector.
   * @return Scalar dot product x*rhs.x + y*rhs.y + z*rhs.z + w*rhs.w.
   */
  [[nodiscard]] constexpr float dot(const Vec4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      const float32x4_t prod = vmulq_f32(vld1q_f32(data), vld1q_f32(rhs.data));
      return vaddvq_f32(prod);
    }
#endif
    return (x * rhs.x) + (y * rhs.y) + (z * rhs.z) + (w * rhs.w);
  }

  /**
   * @brief Computes the 4D dot product of two Vec4 instances.
   *
   * @param a First vector.
   * @param b Second vector.
   * @return Scalar dot product.
   */
  [[nodiscard]] static constexpr float dot(const Vec4& a, const Vec4& b) noexcept {
    return a.dot(b);
  }

  /**
   * @brief Computes the 4D Euclidean distance between two Vec4 points.
   *
   * @param a First point.
   * @param b Second point.
   * @return Distance |b - a|.
   */
  [[nodiscard]] static float distance(const Vec4& a, const Vec4& b) noexcept {
    return (b - a).length();
  }

  /**
   * @brief Linearly interpolates between two Vec4 values.
   *
   * @param a Start vector (t == 0.0f).
   * @param b End vector (t == 1.0f).
   * @param t Interpolation factor.
   * @return Interpolated Vec4.
   */
  [[nodiscard]] static constexpr Vec4 lerp(const Vec4& a,
                                           const Vec4& b,
                                           float t) noexcept {
    return a + (b - a) * t;
  }

  /**
   * @brief Provides mutable indexed component access (0..3 -> x..w).
   *
   * @param index Component index in [0, 3].
   * @return Reference to the selected component.
   */
  [[nodiscard]] constexpr float& operator[](std::size_t index) noexcept {
    assert(index < 4 && "Vec4 index out of bounds");
    return data[index];
  }

  /**
   * @brief Provides const indexed component access (0..3 -> x..w).
   *
   * @param index Component index in [0, 3].
   * @return Const reference to the selected component.
   */
  [[nodiscard]] constexpr const float& operator[](std::size_t index) const noexcept {
    assert(index < 4 && "Vec4 index out of bounds");
    return data[index];
  }

  /**
   * @brief Returns the negated vector (-x, -y, -z, -w).
   *
   * @return Negated Vec4.
   */
  [[nodiscard]] constexpr Vec4 operator-() const noexcept {
    return Vec4{-x, -y, -z, -w};
  }

  /**
   * @brief Adds another Vec4 component-wise in place.
   *
   * @param rhs Vector to add.
   * @return Reference to *this.
   */
  constexpr Vec4& operator+=(const Vec4& rhs) noexcept {
    *this = *this + rhs;
    return *this;
  }

  /**
   * @brief Subtracts another Vec4 component-wise in place.
   *
   * @param rhs Vector to subtract.
   * @return Reference to *this.
   */
  constexpr Vec4& operator-=(const Vec4& rhs) noexcept {
    *this = *this - rhs;
    return *this;
  }

  /**
   * @brief Multiplies by another Vec4 component-wise in place.
   *
   * @param rhs Vector multiplier.
   * @return Reference to *this.
   */
  constexpr Vec4& operator*=(const Vec4& rhs) noexcept {
    *this = *this * rhs;
    return *this;
  }

  /**
   * @brief Divides by another Vec4 component-wise in place.
   *
   * @param rhs Vector divisor.
   * @return Reference to *this.
   */
  constexpr Vec4& operator/=(const Vec4& rhs) noexcept {
    *this = *this / rhs;
    return *this;
  }

  /**
   * @brief Scales the vector by a scalar in place.
   *
   * @param scalar Scalar multiplier.
   * @return Reference to *this.
   */
  constexpr Vec4& operator*=(float scalar) noexcept {
    *this = *this * scalar;
    return *this;
  }

  /**
   * @brief Divides the vector by a scalar in place.
   *
   * @param scalar Scalar divisor.
   * @return Reference to *this.
   */
  constexpr Vec4& operator/=(float scalar) noexcept {
    *this = *this / scalar;
    return *this;
  }

  /**
   * @brief Component-wise vector addition (NEON-accelerated on arm64).
   *
   * @param rhs Right-hand side vector.
   * @return Sum vector.
   */
  [[nodiscard]] constexpr Vec4 operator+(const Vec4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Vec4 result;
      vst1q_f32(result.data, vaddq_f32(vld1q_f32(data), vld1q_f32(rhs.data)));
      return result;
    }
#endif
    return Vec4{x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w};
  }

  /**
   * @brief Component-wise vector subtraction (NEON-accelerated on arm64).
   *
   * @param rhs Right-hand side vector.
   * @return Difference vector.
   */
  [[nodiscard]] constexpr Vec4 operator-(const Vec4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Vec4 result;
      vst1q_f32(result.data, vsubq_f32(vld1q_f32(data), vld1q_f32(rhs.data)));
      return result;
    }
#endif
    return Vec4{x - rhs.x, y - rhs.y, z - rhs.z, w - rhs.w};
  }

  /**
   * @brief Component-wise vector multiplication (NEON-accelerated on arm64).
   *
   * @param rhs Right-hand side vector.
   * @return Product vector.
   */
  [[nodiscard]] constexpr Vec4 operator*(const Vec4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Vec4 result;
      vst1q_f32(result.data, vmulq_f32(vld1q_f32(data), vld1q_f32(rhs.data)));
      return result;
    }
#endif
    return Vec4{x * rhs.x, y * rhs.y, z * rhs.z, w * rhs.w};
  }

  /**
   * @brief Component-wise vector division (NEON-accelerated on arm64).
   *
   * @param rhs Right-hand side vector.
   * @return Quotient vector.
   */
  [[nodiscard]] constexpr Vec4 operator/(const Vec4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Vec4 result;
      vst1q_f32(result.data, vdivq_f32(vld1q_f32(data), vld1q_f32(rhs.data)));
      return result;
    }
#endif
    return Vec4{x / rhs.x, y / rhs.y, z / rhs.z, w / rhs.w};
  }

  /**
   * @brief Scalar multiplication (vector * scalar, NEON-accelerated on arm64).
   *
   * @param scalar Scalar multiplier.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec4 operator*(float scalar) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Vec4 result;
      vst1q_f32(result.data, vmulq_n_f32(vld1q_f32(data), scalar));
      return result;
    }
#endif
    return Vec4{x * scalar, y * scalar, z * scalar, w * scalar};
  }

  /**
   * @brief Scalar division (vector / scalar, NEON-accelerated on arm64).
   *
   * @param scalar Scalar divisor.
   * @return Scaled vector.
   */
  [[nodiscard]] constexpr Vec4 operator/(float scalar) const noexcept {
    const float inv = 1.0f / scalar;
    return (*this) * inv;
  }

  /**
   * @brief Epsilon-tolerant equality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if x, y, z, and w match within EPSILON.
   */
  [[nodiscard]] constexpr bool operator==(const Vec4& rhs) const noexcept {
    return approx_equal(x, rhs.x)
      && approx_equal(y, rhs.y)
      && approx_equal(z, rhs.z)
      && approx_equal(w, rhs.w);
  }

  /**
   * @brief Epsilon-tolerant inequality comparison.
   *
   * @param rhs Vector to compare against.
   * @return true if any component differs by more than EPSILON.
   */
  [[nodiscard]] constexpr bool operator!=(const Vec4& rhs) const noexcept {
    return !(*this == rhs);
  }
};

/**
 * @brief Commutative scalar multiplication (scalar * Vec4).
 *
 * @param scalar Scalar multiplier.
 * @param vec Vector operand.
 * @return Scaled Vec4.
 */
[[nodiscard]] constexpr Vec4 operator*(float scalar, const Vec4& vec) noexcept {
  return vec * scalar;
}

static_assert(sizeof(Vec4) == 16, "Vec4 must be 16 bytes");
static_assert(alignof(Vec4) == 16, "Vec4 must be 16-byte aligned");

} // namespace KanVerse::Math
