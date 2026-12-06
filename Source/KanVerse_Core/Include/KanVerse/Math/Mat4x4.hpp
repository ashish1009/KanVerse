/**
 * @file Mat4x4.hpp
 * @brief Column-major 4x4 transformation matrix matching Metal GPU conventions.
 *
 * Defines KanVerse::Math::Mat4x4 (64 bytes, 16-byte aligned) with column-vector
 * post-multiplication (v' = M * v), Metal [0, 1] depth projections, analytical
 * 4x4 determinant/inversion, and ARM NEON SIMD matrix multiplication.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Math/Vec4.hpp>

#include <cassert>
#include <cmath>
#include <cstddef>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace KanVerse::Math {

/**
 * @struct Mat4x4
 * @brief Column-major 4x4 single-precision matrix (64 bytes, 16-byte aligned).
 *
 * Columns are stored contiguously as four Vec4 instances (`columns[0..3]`),
 * where `m[col][row]` addresses row `row` of column `col`.
 */
struct alignas(16) Mat4x4 {
  union {
    /// Four 16-byte aligned column vectors.
    Vec4 columns[4];

    /// Flat 16-float column-major array.
    float data[16];

    /// 2D column-major accessor `m[col][row]`.
    float m[4][4];
  };

  /**
   * @brief Default-constructs a zero-initialized 4x4 matrix.
   */
  constexpr Mat4x4() noexcept
    : columns{Vec4::zero(), Vec4::zero(), Vec4::zero(), Vec4::zero()} {}

  /**
   * @brief Constructs a diagonal matrix with `diagonal` along the main diagonal.
   *
   * @param diagonal Scalar value placed at (0,0), (1,1), (2,2), and (3,3).
   */
  explicit constexpr Mat4x4(float diagonal) noexcept
    : columns{
        Vec4{diagonal, 0.0f, 0.0f, 0.0f},
        Vec4{0.0f, diagonal, 0.0f, 0.0f},
        Vec4{0.0f, 0.0f, diagonal, 0.0f},
        Vec4{0.0f, 0.0f, 0.0f, diagonal}
      } {}

  /**
   * @brief Constructs a matrix from four explicit column vectors.
   *
   * @param c0 First column (X basis).
   * @param c1 Second column (Y basis).
   * @param c2 Third column (Z basis).
   * @param c3 Fourth column (translation / homogeneous).
   */
  constexpr Mat4x4(const Vec4& c0,
                   const Vec4& c1,
                   const Vec4& c2,
                   const Vec4& c3) noexcept
    : columns{c0, c1, c2, c3} {}

  /**
   * @brief Returns the 4x4 zero matrix.
   *
   * @return Zero-filled Mat4x4.
   */
  [[nodiscard]] static constexpr Mat4x4 zero() noexcept {
    return Mat4x4{};
  }

  /**
   * @brief Returns the 4x4 identity matrix I_4.
   *
   * @return Identity Mat4x4.
   */
  [[nodiscard]] static constexpr Mat4x4 identity() noexcept {
    return Mat4x4{1.0f};
  }

  /**
   * @brief Builds a 3D translation matrix.
   *
   * @param offset Translation vector in world/local units.
   * @return Translation Mat4x4.
   */
  [[nodiscard]] static constexpr Mat4x4 translate(const Vec3& offset) noexcept {
    Mat4x4 result = identity();
    result.columns[3] = Vec4{offset, 1.0f};
    return result;
  }

  /**
   * @brief Builds a non-uniform 3D scaling matrix.
   *
   * @param factors Per-axis scale multipliers (x, y, z).
   * @return Scale Mat4x4.
   */
  [[nodiscard]] static constexpr Mat4x4 scale(const Vec3& factors) noexcept {
    Mat4x4 result{};
    result.columns[0].x = factors.x;
    result.columns[1].y = factors.y;
    result.columns[2].z = factors.z;
    result.columns[3].w = 1.0f;
    return result;
  }

  /**
   * @brief Builds a 3D rotation matrix around an arbitrary unit or non-unit axis.
   *
   * @param angle_rad Counter-clockwise rotation angle in radians.
   * @param axis Rotation axis vector (normalized internally).
   * @return Rotation Mat4x4 (Rodrigues' rotation formula).
   */
  [[nodiscard]] static Mat4x4 rotate(float angle_rad, const Vec3& axis) noexcept {
    const Vec3 a = axis.normalized();
    if (a.length_squared() <= EPSILON) {
      return identity();
    }

    const float c = std::cos(angle_rad);
    const float s = std::sin(angle_rad);
    const float omc = 1.0f - c;

    const float xx = a.x * a.x;
    const float yy = a.y * a.y;
    const float zz = a.z * a.z;
    const float xy = a.x * a.y;
    const float xz = a.x * a.z;
    const float yz = a.y * a.z;

    return Mat4x4{
      Vec4{xx * omc + c,        xy * omc + a.z * s, xz * omc - a.y * s, 0.0f},
      Vec4{xy * omc - a.z * s,  yy * omc + c,       yz * omc + a.x * s, 0.0f},
      Vec4{xz * omc + a.y * s,  yz * omc - a.x * s, zz * omc + c,       0.0f},
      Vec4{0.0f,                0.0f,               0.0f,               1.0f}
    };
  }

  /**
   * @brief Builds a right-handed perspective projection matrix for Metal [0, 1] NDC depth.
   *
   * @param fov_rad Vertical field of view in radians.
   * @param aspect_ratio Viewport width divided by height.
   * @param near_plane Positive distance to the near clipping plane.
   * @param far_plane Positive distance to the far clipping plane (> near_plane).
   * @return Perspective projection Mat4x4 mapping [-near, -far] to [0, 1].
   */
  [[nodiscard]] static Mat4x4 perspective(float fov_rad,
                                          float aspect_ratio,
                                          float near_plane,
                                          float far_plane) noexcept {
    const float tan_half_fov = std::tan(fov_rad * 0.5f);
    const float f = (tan_half_fov > EPSILON) ? (1.0f / tan_half_fov) : 1.0f;
    const float inv_range = 1.0f / (near_plane - far_plane);

    Mat4x4 result{};
    result.columns[0].x = f / aspect_ratio;
    result.columns[1].y = f;
    result.columns[2].z = far_plane * inv_range;
    result.columns[2].w = -1.0f;
    result.columns[3].z = (near_plane * far_plane) * inv_range;
    return result;
  }

  /**
   * @brief Builds a right-handed orthographic projection matrix for Metal [0, 1] NDC depth.
   *
   * @param left Left clipping plane coordinate.
   * @param right Right clipping plane coordinate.
   * @param bottom Bottom clipping plane coordinate.
   * @param top Top clipping plane coordinate.
   * @param near_plane Near clipping plane distance.
   * @param far_plane Far clipping plane distance.
   * @return Orthographic projection Mat4x4.
   */
  [[nodiscard]] static constexpr Mat4x4 orthographic(float left,
                                                     float right,
                                                     float bottom,
                                                     float top,
                                                     float near_plane,
                                                     float far_plane) noexcept {
    const float inv_rl = 1.0f / (right - left);
    const float inv_tb = 1.0f / (top - bottom);
    const float inv_nf = 1.0f / (near_plane - far_plane);

    Mat4x4 result{};
    result.columns[0].x = 2.0f * inv_rl;
    result.columns[1].y = 2.0f * inv_tb;
    result.columns[2].z = inv_nf;
    result.columns[3].x = -(right + left) * inv_rl;
    result.columns[3].y = -(top + bottom) * inv_tb;
    result.columns[3].z = near_plane * inv_nf;
    result.columns[3].w = 1.0f;
    return result;
  }

  /**
   * @brief Builds a right-handed view matrix looking from `eye` toward `target`.
   *
   * @param eye Camera world-space position.
   * @param target World-space point the camera is oriented toward.
   * @param up World-space up reference vector.
   * @return View transformation Mat4x4.
   */
  [[nodiscard]] static Mat4x4 look_at(const Vec3& eye,
                                      const Vec3& target,
                                      const Vec3& up) noexcept {
    const Vec3 f = (target - eye).normalized();
    const Vec3 s = Vec3::cross(f, up).normalized();
    const Vec3 u = Vec3::cross(s, f);

    return Mat4x4{
      Vec4{s.x,  u.x, -f.x, 0.0f},
      Vec4{s.y,  u.y, -f.y, 0.0f},
      Vec4{s.z,  u.z, -f.z, 0.0f},
      Vec4{-Vec3::dot(s, eye), -Vec3::dot(u, eye), Vec3::dot(f, eye), 1.0f}
    };
  }

  /**
   * @brief Transposes this matrix in place.
   */
  constexpr void transpose() noexcept {
    *this = transposed();
  }

  /**
   * @brief Returns a transposed copy of this matrix.
   *
   * @return Transposed Mat4x4.
   */
  [[nodiscard]] constexpr Mat4x4 transposed() const noexcept {
    return Mat4x4{
      Vec4{m[0][0], m[1][0], m[2][0], m[3][0]},
      Vec4{m[0][1], m[1][1], m[2][1], m[3][1]},
      Vec4{m[0][2], m[1][2], m[2][2], m[3][2]},
      Vec4{m[0][3], m[1][3], m[2][3], m[3][3]}
    };
  }

  /**
   * @brief Computes the analytical 4x4 determinant.
   *
   * @return Scalar determinant of the matrix.
   */
  [[nodiscard]] constexpr float determinant() const noexcept {
    const float a00 = m[0][0], a01 = m[0][1], a02 = m[0][2], a03 = m[0][3];
    const float a10 = m[1][0], a11 = m[1][1], a12 = m[1][2], a13 = m[1][3];
    const float a20 = m[2][0], a21 = m[2][1], a22 = m[2][2], a23 = m[2][3];
    const float a30 = m[3][0], a31 = m[3][1], a32 = m[3][2], a33 = m[3][3];

    const float b00 = a00 * a11 - a01 * a10;
    const float b01 = a00 * a12 - a02 * a10;
    const float b02 = a00 * a13 - a03 * a10;
    const float b03 = a01 * a12 - a02 * a11;
    const float b04 = a01 * a13 - a03 * a11;
    const float b05 = a02 * a13 - a03 * a12;
    const float b06 = a20 * a31 - a21 * a30;
    const float b07 = a20 * a32 - a22 * a30;
    const float b08 = a20 * a33 - a23 * a30;
    const float b09 = a21 * a32 - a22 * a31;
    const float b10 = a21 * a33 - a23 * a31;
    const float b11 = a22 * a33 - a23 * a32;

    return b00 * b11 - b01 * b10 + b02 * b09 + b03 * b08 - b04 * b07 + b05 * b06;
  }

  /**
   * @brief Computes the analytical 4x4 matrix inverse.
   *
   * @return Inverted Mat4x4, or identity() if the matrix is singular.
   */
  [[nodiscard]] constexpr Mat4x4 inverse() const noexcept {
    const float a00 = m[0][0], a01 = m[0][1], a02 = m[0][2], a03 = m[0][3];
    const float a10 = m[1][0], a11 = m[1][1], a12 = m[1][2], a13 = m[1][3];
    const float a20 = m[2][0], a21 = m[2][1], a22 = m[2][2], a23 = m[2][3];
    const float a30 = m[3][0], a31 = m[3][1], a32 = m[3][2], a33 = m[3][3];

    const float b00 = a00 * a11 - a01 * a10;
    const float b01 = a00 * a12 - a02 * a10;
    const float b02 = a00 * a13 - a03 * a10;
    const float b03 = a01 * a12 - a02 * a11;
    const float b04 = a01 * a13 - a03 * a11;
    const float b05 = a02 * a13 - a03 * a12;
    const float b06 = a20 * a31 - a21 * a30;
    const float b07 = a20 * a32 - a22 * a30;
    const float b08 = a20 * a33 - a23 * a30;
    const float b09 = a21 * a32 - a22 * a31;
    const float b10 = a21 * a33 - a23 * a31;
    const float b11 = a22 * a33 - a23 * a32;

    const float det = b00 * b11 - b01 * b10 + b02 * b09 + b03 * b08 - b04 * b07 + b05 * b06;
    const float abs_det = (det >= 0.0f) ? det : -det;
    if (abs_det <= EPSILON) {
      return identity();
    }

    const float inv_det = 1.0f / det;

    return Mat4x4{
      Vec4{
        (a11 * b11 - a12 * b10 + a13 * b09) * inv_det,
        (a02 * b10 - a01 * b11 - a03 * b09) * inv_det,
        (a31 * b05 - a32 * b04 + a33 * b03) * inv_det,
        (a22 * b04 - a21 * b05 - a23 * b03) * inv_det
      },
      Vec4{
        (a12 * b08 - a10 * b11 - a13 * b07) * inv_det,
        (a00 * b11 - a02 * b08 + a03 * b07) * inv_det,
        (a32 * b02 - a30 * b05 - a33 * b01) * inv_det,
        (a20 * b05 - a22 * b02 + a23 * b01) * inv_det
      },
      Vec4{
        (a10 * b10 - a11 * b08 + a13 * b06) * inv_det,
        (a01 * b08 - a00 * b10 - a03 * b06) * inv_det,
        (a30 * b04 - a31 * b02 + a33 * b00) * inv_det,
        (a21 * b02 - a20 * b04 - a23 * b00) * inv_det
      },
      Vec4{
        (a11 * b07 - a10 * b09 - a12 * b06) * inv_det,
        (a00 * b09 - a01 * b07 + a02 * b06) * inv_det,
        (a31 * b01 - a30 * b03 - a32 * b00) * inv_det,
        (a20 * b03 - a21 * b01 + a22 * b00) * inv_det
      }
    };
  }

  /**
   * @brief Transforms a 3D point (with implicit w = 1.0f).
   *
   * @param point 3D point to transform.
   * @return Transformed 3D point.
   */
  [[nodiscard]] constexpr Vec3 transform_point(const Vec3& point) const noexcept {
    const Vec4 res = (*this) * Vec4{point, 1.0f};
    return Vec3{res.x, res.y, res.z};
  }

  /**
   * @brief Transforms a 3D direction vector (with implicit w = 0.0f, ignoring translation).
   *
   * @param direction 3D direction vector to transform.
   * @return Transformed 3D direction.
   */
  [[nodiscard]] constexpr Vec3 transform_direction(const Vec3& direction) const noexcept {
    const Vec4 res = (*this) * Vec4{direction, 0.0f};
    return Vec3{res.x, res.y, res.z};
  }

  /**
   * @brief Provides mutable indexed access to column `col` (0..3).
   *
   * @param col Column index in [0, 3].
   * @return Reference to column Vec4.
   */
  [[nodiscard]] constexpr Vec4& operator[](std::size_t col) noexcept {
    assert(col < 4 && "Mat4x4 column index out of bounds");
    return columns[col];
  }

  /**
   * @brief Provides const indexed access to column `col` (0..3).
   *
   * @param col Column index in [0, 3].
   * @return Const reference to column Vec4.
   */
  [[nodiscard]] constexpr const Vec4& operator[](std::size_t col) const noexcept {
    assert(col < 4 && "Mat4x4 column index out of bounds");
    return columns[col];
  }

  /**
   * @brief Transforms a 4D column vector (M * v).
   *
   * @param vec Column vector operand.
   * @return Transformed Vec4.
   */
  [[nodiscard]] constexpr Vec4 operator*(const Vec4& vec) const noexcept {
    return columns[0] * vec.x
      + columns[1] * vec.y
      + columns[2] * vec.z
      + columns[3] * vec.w;
  }

  /**
   * @brief Multiplies two 4x4 matrices (A * B), accelerated by ARM NEON on arm64.
   *
   * @param rhs Right-hand side matrix B.
   * @return Product matrix A * B.
   */
  [[nodiscard]] constexpr Mat4x4 operator*(const Mat4x4& rhs) const noexcept {
#if defined(__ARM_NEON)
    if !consteval {
      Mat4x4 result;
      const float32x4_t c0 = vld1q_f32(columns[0].data);
      const float32x4_t c1 = vld1q_f32(columns[1].data);
      const float32x4_t c2 = vld1q_f32(columns[2].data);
      const float32x4_t c3 = vld1q_f32(columns[3].data);

      for (int j = 0; j < 4; ++j) {
        const float32x4_t b = vld1q_f32(rhs.columns[j].data);
        float32x4_t acc = vmulq_laneq_f32(c0, b, 0);
        acc = vfmaq_laneq_f32(acc, c1, b, 1);
        acc = vfmaq_laneq_f32(acc, c2, b, 2);
        acc = vfmaq_laneq_f32(acc, c3, b, 3);
        vst1q_f32(result.columns[j].data, acc);
      }
      return result;
    }
#endif
    return Mat4x4{
      (*this) * rhs.columns[0],
      (*this) * rhs.columns[1],
      (*this) * rhs.columns[2],
      (*this) * rhs.columns[3]
    };
  }

  /**
   * @brief Component-wise matrix addition in place.
   *
   * @param rhs Matrix to add.
   * @return Reference to *this.
   */
  constexpr Mat4x4& operator+=(const Mat4x4& rhs) noexcept {
    for (int i = 0; i < 4; ++i) {
      columns[i] += rhs.columns[i];
    }
    return *this;
  }

  /**
   * @brief Component-wise matrix subtraction in place.
   *
   * @param rhs Matrix to subtract.
   * @return Reference to *this.
   */
  constexpr Mat4x4& operator-=(const Mat4x4& rhs) noexcept {
    for (int i = 0; i < 4; ++i) {
      columns[i] -= rhs.columns[i];
    }
    return *this;
  }

  /**
   * @brief Multiplies this matrix by `rhs` in place (*this = *this * rhs).
   *
   * @param rhs Right-hand side matrix.
   * @return Reference to *this.
   */
  constexpr Mat4x4& operator*=(const Mat4x4& rhs) noexcept {
    *this = (*this) * rhs;
    return *this;
  }

  /**
   * @brief Epsilon-tolerant equality comparison across all 4 columns.
   *
   * @param rhs Matrix to compare against.
   * @return true if all 16 elements match within EPSILON.
   */
  [[nodiscard]] constexpr bool operator==(const Mat4x4& rhs) const noexcept {
    return columns[0] == rhs.columns[0]
      && columns[1] == rhs.columns[1]
      && columns[2] == rhs.columns[2]
      && columns[3] == rhs.columns[3];
  }

  /**
   * @brief Epsilon-tolerant inequality comparison.
   *
   * @param rhs Matrix to compare against.
   * @return true if any element differs by more than EPSILON.
   */
  [[nodiscard]] constexpr bool operator!=(const Mat4x4& rhs) const noexcept {
    return !(*this == rhs);
  }
};

static_assert(sizeof(Mat4x4) == 64, "Mat4x4 must be exactly 64 bytes");
static_assert(alignof(Mat4x4) == 16, "Mat4x4 must be 16-byte aligned");

} // namespace KanVerse::Math
