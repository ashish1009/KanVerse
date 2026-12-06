/**
 * @file MathCommon.hpp
 * @brief Fundamental mathematical constants and scalar utilities for KanVerse.
 *
 * Provides compile-time trigonometric constants, floating-point epsilon
 * comparison, clamping, linear interpolation, and angle unit conversions under
 * KanVerse::Math with zero third-party dependencies.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <algorithm>

namespace KanVerse::Math {

/// Mathematical constant pi (single-precision).
inline constexpr float PI{3.14159265358979323846f};

/// Mathematical constant 2 * pi (full circle in radians).
inline constexpr float TWO_PI{6.28318530717958647692f};

/// Mathematical constant pi / 2 (quarter circle in radians).
inline constexpr float HALF_PI{1.57079632679489661923f};

/// Multiplier converting degrees to radians (pi / 180).
inline constexpr float DEG2RAD{PI / 180.0f};

/// Multiplier converting radians to degrees (180 / pi).
inline constexpr float RAD2DEG{180.0f / PI};

/// Default floating-point tolerance for approximate equality comparisons.
inline constexpr float EPSILON{1e-6f};

/**
 * @brief Compares two single-precision floats within an epsilon tolerance.
 *
 * @param a First scalar operand.
 * @param b Second scalar operand.
 * @param eps Maximum allowed absolute difference (defaults to EPSILON).
 * @return true if |a - b| <= eps, false otherwise.
 */
[[nodiscard]] constexpr bool approx_equal(float a,
                                          float b,
                                          float eps = EPSILON) noexcept {
  const float diff = (a >= b) ? (a - b) : (b - a);
  return diff <= eps;
}

/**
 * @brief Clamps a scalar value to the closed interval [min_val, max_val].
 *
 * @param value Input scalar value.
 * @param min_val Lower bound.
 * @param max_val Upper bound.
 * @return Clamped value in [min_val, max_val].
 */
[[nodiscard]] constexpr float clamp(float value,
                                    float min_val,
                                    float max_val) noexcept {
  return std::clamp(value, min_val, max_val);
}

/**
 * @brief Computes linear interpolation between two scalar values.
 *
 * @param a Start value (returned when t == 0.0f).
 * @param b End value (returned when t == 1.0f).
 * @param t Interpolation factor.
 * @return Interpolated value a + (b - a) * t.
 */
[[nodiscard]] constexpr float lerp(float a, float b, float t) noexcept {
  return a + (b - a) * t;
}

/**
 * @brief Converts an angle from degrees to radians.
 *
 * @param degrees Angle in degrees.
 * @return Equivalent angle in radians.
 */
[[nodiscard]] constexpr float radians(float degrees) noexcept {
  return degrees * DEG2RAD;
}

/**
 * @brief Converts an angle from radians to degrees.
 *
 * @param rad Angle in radians.
 * @return Equivalent angle in degrees.
 */
[[nodiscard]] constexpr float degrees(float rad) noexcept {
  return rad * RAD2DEG;
}

} // namespace KanVerse::Math
