/**
 * @file Clock.hpp
 * @brief Monotonic high-resolution engine clock and frame-rate smoother.
 *
 * Wraps Apple's mach_absolute_time and mach_timebase_info to provide
 * sub-microsecond frame delta timing, total elapsed runtime, and a rolling
 * 60-frame smoothed FPS calculation with zero heap allocations.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace KanVerse::Core {

/**
 * @class Clock
 * @brief High-resolution monotonic timer for frame pacing and profiling.
 *
 * Maintains a fixed-size 60-sample ring buffer of frame delta times to
 * compute a jitter-resistant smoothed FPS readout.
 */
class Clock final {
public:
  /// Number of recent frame delta samples averaged for smoothed FPS.
  static constexpr std::size_t FPS_SAMPLE_COUNT{60};

  /**
   * @brief Initializes the monotonic clock and calibrates Mach timebase.
   */
  Clock() noexcept;

  /**
   * @brief Advances the clock by one frame and updates timing metrics.
   *
   * Computes frame delta time, total elapsed time since construction, and
   * updates the rolling 60-frame FPS average.
   */
  void tick() noexcept;

  /**
   * @brief Sleeps and micro-spins to lock execution to the target frame rate.
   *
   * Measures time elapsed since the previous tick(), sleeps for the majority of
   * the remaining frame budget to avoid CPU pegging, and performs a brief
   * monotonic spin-wait for sub-millisecond precision.
   *
   * @param target_fps Desired frame rate in frames per second (defaults to 60.0).
   */
  void wait_for_target_frame_rate(double target_fps = 60.0) noexcept;

  /**
   * @brief Returns the duration of the most recent frame in seconds.
   *
   * @return Frame delta time ($\Delta t$) in seconds.
   */
  [[nodiscard]] double get_delta_time_seconds() const noexcept;

  /**
   * @brief Returns the total monotonic time elapsed since clock creation.
   *
   * @return Total elapsed time in seconds.
   */
  [[nodiscard]] double get_elapsed_seconds() const noexcept;

  /**
   * @brief Returns the rolling 60-frame smoothed frames-per-second rate.
   *
   * @return Smoothed FPS over the active sample window, or 0.0f before ticking.
   */
  [[nodiscard]] float get_smoothed_fps() const noexcept;

private:
  /// Mach tick timestamp captured when the Clock was constructed.
  std::uint64_t m_start_ticks{0};

  /// Mach tick timestamp captured on the previous tick() call.
  std::uint64_t m_previous_ticks{0};

  /// Conversion factor from Mach absolute ticks to seconds.
  double m_seconds_per_tick{0.0};

  /// Most recent frame delta time in seconds.
  double m_delta_seconds{0.0};

  /// Total elapsed monotonic time in seconds.
  double m_elapsed_seconds{0.0};

  /// Fixed-size ring buffer storing recent frame delta times (in seconds).
  std::array<double, FPS_SAMPLE_COUNT> m_frame_samples{};

  /// Current write cursor into m_frame_samples.
  std::size_t m_sample_index{0};

  /// Number of valid samples currently populated (up to FPS_SAMPLE_COUNT).
  std::size_t m_sample_count{0};

  /// Running sum of frame delta times inside m_frame_samples.
  double m_sample_sum{0.0};

  /// Cached rolling average FPS computed from m_sample_sum.
  float m_smoothed_fps{0.0f};
};

} // namespace KanVerse::Core
