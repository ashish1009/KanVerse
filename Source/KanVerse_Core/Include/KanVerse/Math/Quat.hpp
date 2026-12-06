/**
 * @file Quat.hpp
 * @brief 16-byte aligned quaternion math for gimbal-lock-free 3D rotations.
 *
 * Defines KanVerse::Math::Quat with Hamilton product multiplication, axis-angle
 * and Euler builders, shortest-arc spherical linear interpolation (slerp),
 * fast vector rotation, and column-major Mat4x4 conversion.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

namespace KanVerse::Math {

/**
 * @struct Quat
 * @brief Unit quaternion representing 3D orientation (16-byte aligned).
 *
 * Stored as imaginary vector (x, y, z) and real scalar (w), defaulting to the
 * identity rotation (0, 0, 0, 1).
 */
struct alignas(16) Quat {
  /// X imaginary component.
  float x{0.0f};

  /// Y imaginary component.
  float y{0.0f};

  /// Z imaginary component.
  float z{0.0f};

  /// W real (scalar) component.
  float w{1.0f};

  /**
   * @brief Default-constructs the identity quaternion (0, 0, 0, 1).
   */
  constexpr Quat() noexcept = default;

  /**
   * @brief Constructs a quaternion from explicit components.
   *
   * @param in_x X imaginary component.
   * @param in_y Y imaginary component.
   * @param in_z Z imaginary component.
   * @param in_w W real component.
   */
  explicit constexpr Quat(float in_x, float in_y, float in_z, float in_w) noexcept
    : x(in_x)
    , y(in_y)
    , z(in_z)
    , w(in_w) {}

  /**
   * @brief Constructs a quaternion from an imaginary 3D vector and real scalar.
   *
   * @param imaginary Imaginary (x, y, z) vector part.
   * @param real_w Real scalar w part.
   */
  constexpr Quat(const Vec3& imaginary, float real_w) noexcept
    : x(imaginary.x)
    , y(imaginary.y)
    , z(imaginary.z)
    , w(real_w) {}

  /**
   * @brief Returns the identity quaternion (0, 0, 0, 1).
   *
   * @return Identity Quat.
   */
  [[nodiscard]] static constexpr Quat identity() noexcept {
    return Quat{0.0f, 0.0f, 0.0f, 1.0f};
  }

  /**
   * @brief Builds a unit quaternion from a rotation axis and angle in radians.
   *
   * @param axis Rotation axis (normalized internally).
   * @param angle_rad Counter-clockwise rotation angle in radians.
   * @return Unit Quat representing the axis-angle rotation.
   */
  [[nodiscard]] static Quat from_axis_angle(const Vec3& axis,
                                            float angle_rad) noexcept {
    const Vec3 norm_axis = axis.normalized();
    if (norm_axis.length_squared() <= EPSILON) {
      return identity();
    }

    const float half_angle = angle_rad * 0.5f;
    const float s = std::sin(half_angle);
    const float c = std::cos(half_angle);
    return Quat{norm_axis.x * s, norm_axis.y * s, norm_axis.z * s, c};
  }

  /**
   * @brief Builds a unit quaternion from Euler angles in radians (Pitch X, Yaw Y, Roll Z).
   *
   * @param pitch_rad Rotation around X axis in radians.
   * @param yaw_rad Rotation around Y axis in radians.
   * @param roll_rad Rotation around Z axis in radians.
   * @return Unit Quat combining yaw, pitch, and roll.
   */
  [[nodiscard]] static Quat from_euler(float pitch_rad,
                                       float yaw_rad,
                                       float roll_rad) noexcept {
    const float hp = pitch_rad * 0.5f;
    const float hy = yaw_rad * 0.5f;
    const float hr = roll_rad * 0.5f;

    const float sp = std::sin(hp);
    const float cp = std::cos(hp);
    const float sy = std::sin(hy);
    const float cy = std::cos(hy);
    const float sr = std::sin(hr);
    const float cr = std::cos(hr);

    return Quat{
      sp * cy * cr + cp * sy * sr,
      cp * sy * cr - sp * cy * sr,
      cp * cy * sr - sp * sy * cr,
      cp * cy * cr + sp * sy * sr
    }.normalized();
  }

  /**
   * @brief Performs shortest-arc spherical linear interpolation between two quaternions.
   *
   * @param a Start orientation (t == 0.0f).
   * @param b End orientation (t == 1.0f).
   * @param t Interpolation factor in [0.0f, 1.0f].
   * @return Unit Quat interpolated along the shortest geodesic arc.
   */
  [[nodiscard]] static Quat slerp(const Quat& a, const Quat& b, float t) noexcept {
    const Quat qa = a.normalized();
    Quat qb = b.normalized();

    float dot_val = qa.dot(qb);
    if (dot_val < 0.0f) {
      qb = Quat{-qb.x, -qb.y, -qb.z, -qb.w};
      dot_val = -dot_val;
    }

    constexpr float SLERP_THRESHOLD = 0.9995f;
    if (dot_val > SLERP_THRESHOLD) {
      return (qa + (qb - qa) * t).normalized();
    }

    const float clamped_dot = clamp(dot_val, -1.0f, 1.0f);
    const float theta_0 = std::acos(clamped_dot);
    const float theta = theta_0 * t;
    const float sin_theta = std::sin(theta);
    const float sin_theta_0 = std::sin(theta_0);

    const float s0 = std::cos(theta) - clamped_dot * (sin_theta / sin_theta_0);
    const float s1 = sin_theta / sin_theta_0;

    return (qa * s0 + qb * s1).normalized();
  }

  /**
   * @brief Computes the 4D dot product with another quaternion.
   *
   * @param rhs Right-hand side quaternion.
   * @return Scalar dot product.
   */
  [[nodiscard]] constexpr float dot(const Quat& rhs) const noexcept {
    return (x * rhs.x) + (y * rhs.y) + (z * rhs.z) + (w * rhs.w);
  }

  /**
   * @brief Computes the 4D dot product of two quaternions.
   *
   * @param a First quaternion.
   * @param b Second quaternion.
   * @return Scalar dot product.
   */
  [[nodiscard]] static constexpr float dot(const Quat& a, const Quat& b) noexcept {
    return a.dot(b);
  }

  /**
   * @brief Computes the squared norm of the quaternion.
   *
   * @return x*x + y*y + z*z + w*w.
   */
  [[nodiscard]] constexpr float length_squared() const noexcept {
    return dot(*this);
  }

  /**
   * @brief Computes the Euclidean norm of the quaternion.
   *
   * @return sqrt(x*x + y*y + z*z + w*w).
   */
  [[nodiscard]] float length() const noexcept {
    return std::sqrt(length_squared());
  }

  /**
   * @brief Returns a unit-norm copy of this quaternion, or identity if degenerate.
   *
   * @return Normalized unit Quat.
   */
  [[nodiscard]] Quat normalized() const noexcept {
    const float len = length();
    if (len <= EPSILON) {
      return identity();
    }
    const float inv_len = 1.0f / len;
    return Quat{x * inv_len, y * inv_len, z * inv_len, w * inv_len};
  }

  /**
   * @brief Returns the quaternion conjugate (-x, -y, -z, w).
   *
   * @return Conjugate Quat.
   */
  [[nodiscard]] constexpr Quat conjugate() const noexcept {
    return Quat{-x, -y, -z, w};
  }

  /**
   * @brief Returns the multiplicative inverse q^-1 = conjugate(q) / ||q||^2.
   *
   * @return Inverse Quat, or identity() if degenerate.
   */
  [[nodiscard]] constexpr Quat inverse() const noexcept {
    const float len_sq = length_squared();
    if (len_sq <= EPSILON) {
      return identity();
    }
    const float inv_len_sq = 1.0f / len_sq;
    return Quat{-x * inv_len_sq, -y * inv_len_sq, -z * inv_len_sq, w * inv_len_sq};
  }

  /**
   * @brief Rotates a 3D vector by this quaternion (assumes unit norm).
   *
   * @param v 3D vector to rotate.
   * @return Rotated Vec3.
   */
  [[nodiscard]] constexpr Vec3 rotate_vector(const Vec3& v) const noexcept {
    const Vec3 u{x, y, z};
    const Vec3 t = 2.0f * Vec3::cross(u, v);
    return v + (w * t) + Vec3::cross(u, t);
  }

  /**
   * @brief Converts this quaternion into a column-major 4x4 rotation matrix.
   *
   * @return Rotation Mat4x4 suitable for Metal GPU uniform buffers.
   */
  [[nodiscard]] Mat4x4 to_mat4() const noexcept {
    const Quat q = normalized();
    const float xx = q.x * q.x;
    const float yy = q.y * q.y;
    const float zz = q.z * q.z;
    const float xy = q.x * q.y;
    const float xz = q.x * q.z;
    const float yz = q.y * q.z;
    const float wx = q.w * q.x;
    const float wy = q.w * q.y;
    const float wz = q.w * q.z;

    return Mat4x4{
      Vec4{1.0f - 2.0f * (yy + zz), 2.0f * (xy + wz),        2.0f * (xz - wy),        0.0f},
      Vec4{2.0f * (xy - wz),        1.0f - 2.0f * (xx + zz), 2.0f * (yz + wx),        0.0f},
      Vec4{2.0f * (xz + wy),        2.0f * (yz - wx),        1.0f - 2.0f * (xx + yy), 0.0f},
      Vec4{0.0f,                    0.0f,                    0.0f,                    1.0f}
    };
  }

  /**
   * @brief Provides mutable indexed component access (0->x, 1->y, 2->z, 3->w).
   *
   * @param index Component index in [0, 3].
   * @return Reference to the selected component.
   */
  [[nodiscard]] constexpr float& operator[](std::size_t index) noexcept {
    assert(index < 4 && "Quat index out of bounds");
    if (index == 0) return x;
    if (index == 1) return y;
    if (index == 2) return z;
    return w;
  }

  /**
   * @brief Provides const indexed component access (0->x, 1->y, 2->z, 3->w).
   *
   * @param index Component index in [0, 3].
   * @return Const reference to the selected component.
   */
  [[nodiscard]] constexpr const float& operator[](std::size_t index) const noexcept {
    assert(index < 4 && "Quat index out of bounds");
    if (index == 0) return x;
    if (index == 1) return y;
    if (index == 2) return z;
    return w;
  }

  /**
   * @brief Component-wise quaternion addition.
   *
   * @param rhs Right-hand side quaternion.
   * @return Sum Quat.
   */
  [[nodiscard]] constexpr Quat operator+(const Quat& rhs) const noexcept {
    return Quat{x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w};
  }

  /**
   * @brief Component-wise quaternion subtraction.
   *
   * @param rhs Right-hand side quaternion.
   * @return Difference Quat.
   */
  [[nodiscard]] constexpr Quat operator-(const Quat& rhs) const noexcept {
    return Quat{x - rhs.x, y - rhs.y, z - rhs.z, w - rhs.w};
  }

  /**
   * @brief Computes the Hamilton product (this * rhs).
   *
   * @param rhs Right-hand side quaternion.
   * @return Combined rotation quaternion.
   */
  [[nodiscard]] constexpr Quat operator*(const Quat& rhs) const noexcept {
    return Quat{
      (w * rhs.x) + (x * rhs.w) + (y * rhs.z) - (z * rhs.y),
      (w * rhs.y) - (x * rhs.z) + (y * rhs.w) + (z * rhs.x),
      (w * rhs.z) + (x * rhs.y) - (y * rhs.x) + (z * rhs.w),
      (w * rhs.w) - (x * rhs.x) - (y * rhs.y) - (z * rhs.z)
    };
  }

  /**
   * @brief Scales all quaternion components by a scalar.
   *
   * @param scalar Scalar multiplier.
   * @return Scaled Quat.
   */
  [[nodiscard]] constexpr Quat operator*(float scalar) const noexcept {
    return Quat{x * scalar, y * scalar, z * scalar, w * scalar};
  }

  /**
   * @brief Rotates a 3D vector using this quaternion (q * v).
   *
   * @param vec 3D vector to rotate.
   * @return Rotated Vec3.
   */
  [[nodiscard]] constexpr Vec3 operator*(const Vec3& vec) const noexcept {
    return rotate_vector(vec);
  }

  /**
   * @brief Epsilon-tolerant equality comparison.
   *
   * @param rhs Quaternion to compare against.
   * @return true if all components match within EPSILON.
   */
  [[nodiscard]] constexpr bool operator==(const Quat& rhs) const noexcept {
    return approx_equal(x, rhs.x)
      && approx_equal(y, rhs.y)
      && approx_equal(z, rhs.z)
      && approx_equal(w, rhs.w);
  }

  /**
   * @brief Epsilon-tolerant inequality comparison.
   *
   * @param rhs Quaternion to compare against.
   * @return true if any component differs by more than EPSILON.
   */
  [[nodiscard]] constexpr bool operator!=(const Quat& rhs) const noexcept {
    return !(*this == rhs);
  }
};

/**
 * @brief Commutative scalar multiplication (scalar * Quat).
 *
 * @param scalar Scalar multiplier.
 * @param q Quaternion operand.
 * @return Scaled Quat.
 */
[[nodiscard]] constexpr Quat operator*(float scalar, const Quat& q) noexcept {
  return q * scalar;
}

static_assert(sizeof(Quat) == 16, "Quat must be exactly 16 bytes");
static_assert(alignof(Quat) == 16, "Quat must be 16-byte aligned");

} // namespace KanVerse::Math
