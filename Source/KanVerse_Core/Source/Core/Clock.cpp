/**
 * @file Clock.cpp
 * @brief Implementation of KanVerse::Core::Clock using Mach monotonic timers.
 *
 * Uses mach_absolute_time() and mach_timebase_info() to convert hardware
 * counter ticks into high-precision seconds and maintain a rolling 60-frame
 * smoothed FPS ring buffer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Clock.hpp>

#include <chrono>
#include <mach/mach_time.h>
#include <thread>

namespace KanVerse::Core {

Clock::Clock() noexcept {
  mach_timebase_info_data_t timebase{};
  mach_timebase_info(&timebase);

  if (timebase.denom != 0) {
    m_seconds_per_tick =
      (static_cast<double>(timebase.numer) / static_cast<double>(timebase.denom)) * 1e-9;
  }

  m_start_ticks = mach_absolute_time();
  m_previous_ticks = m_start_ticks;
}

void Clock::tick() noexcept {
  const std::uint64_t current_ticks = mach_absolute_time();
  const std::uint64_t delta_ticks = current_ticks - m_previous_ticks;
  m_previous_ticks = current_ticks;

  m_delta_seconds = static_cast<double>(delta_ticks) * m_seconds_per_tick;
  m_elapsed_seconds = static_cast<double>(current_ticks - m_start_ticks) * m_seconds_per_tick;

  m_sample_sum -= m_frame_samples[m_sample_index];
  m_frame_samples[m_sample_index] = m_delta_seconds;
  m_sample_sum += m_delta_seconds;

  m_sample_index = (m_sample_index + 1) % FPS_SAMPLE_COUNT;
  if (m_sample_count < FPS_SAMPLE_COUNT) {
    ++m_sample_count;
  }

  if (m_sample_sum > 0.0 && m_sample_count > 0) {
    m_smoothed_fps = static_cast<float>(
      static_cast<double>(m_sample_count) / m_sample_sum);
  }
}

double Clock::get_delta_time_seconds() const noexcept {
  return m_delta_seconds;
}

double Clock::get_elapsed_seconds() const noexcept {
  return m_elapsed_seconds;
}

float Clock::get_smoothed_fps() const noexcept {
  return m_smoothed_fps;
}

void Clock::wait_for_target_frame_rate(double target_fps) noexcept {
  if (target_fps <= 0.0 || m_seconds_per_tick <= 0.0) {
    return;
  }

  const double target_frame_seconds = 1.0 / target_fps;
  const std::uint64_t target_ticks =
    static_cast<std::uint64_t>(target_frame_seconds / m_seconds_per_tick);
  const std::uint64_t deadline_ticks = m_previous_ticks + target_ticks;

  std::uint64_t now_ticks = mach_absolute_time();
  if (now_ticks >= deadline_ticks) {
    return;
  }

  const double remaining_seconds =
    static_cast<double>(deadline_ticks - now_ticks) * m_seconds_per_tick;

  // Yield to the OS scheduler for the bulk of the frame budget, leaving ~1.5 ms
  // for a sub-millisecond monotonic spin-wait.
  constexpr double SPIN_MARGIN_SECONDS = 0.0015;
  if (remaining_seconds > 0.002) {
    const auto sleep_duration = std::chrono::duration<double>(
      remaining_seconds - SPIN_MARGIN_SECONDS);
    std::this_thread::sleep_for(sleep_duration);
  }

  while (mach_absolute_time() < deadline_ticks) {
    // Brief spin-wait for sub-millisecond frame pacing accuracy.
  }
}

} // namespace KanVerse::Core
