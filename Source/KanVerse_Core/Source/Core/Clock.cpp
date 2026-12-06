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

#include <mach/mach_time.h>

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

} // namespace KanVerse::Core
