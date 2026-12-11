/**
 * @file ProfilerPanel.hpp
 * @brief Dockable Editor Telemetry Profiler panel with rolling frame graphs.
 *
 * Defines TelemetrySample and ProfilerPanel under KanVerse::Kreator for
 * visualizing 120-frame rolling FPS/frame-time graphs, CPU encode vs. GPU
 * execution timings, LinearArena peak watermarks, and scene/draw statistics.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace KanVerse::Kreator {

/**
 * @struct TelemetrySample
 * @brief Per-frame CPU, GPU, memory arena, and scene render metrics snapshot.
 */
struct TelemetrySample {
  /// Smoothed frames per second.
  float fps{0.0f};

  /// Total frame delta time in milliseconds.
  float frame_time_ms{0.0f};

  /// CPU Metal command encoding time in milliseconds.
  float cpu_encode_ms{0.0f};

  /// GPU command buffer execution time in milliseconds.
  float gpu_exec_ms{0.0f};

  /// Current LinearArena allocated bytes.
  std::size_t arena_allocated_bytes{0U};

  /// LinearArena lifetime peak bytes.
  std::size_t arena_peak_bytes{0U};

  /// LinearArena total backing capacity in bytes.
  std::size_t arena_capacity_bytes{1U};

  /// Total alive ECS entities in the active registry.
  std::size_t entity_count{0U};

  /// Number of visible meshes submitted after frustum culling.
  std::uint32_t visible_meshes{0U};

  /// Number of meshes culled by frustum culling.
  std::uint32_t culled_meshes{0U};

  /// Total draw calls issued this frame.
  std::uint32_t draw_calls{0U};
};

/**
 * @class ProfilerPanel
 * @brief Dockable telemetry panel displaying live rolling performance metrics.
 */
class ProfilerPanel final {
public:
  /// Number of frames retained in the rolling history ring buffers.
  static constexpr std::size_t k_history_size{120U};

  /**
   * @brief Pushes a new per-frame telemetry sample unless paused.
   *
   * @param sample Current frame metrics snapshot.
   */
  void push_sample(const TelemetrySample& sample) noexcept;

  /**
   * @brief Renders the dockable `Profiler` ImGui panel.
   *
   * @param p_open Optional close-button visibility pointer.
   */
  void on_imgui_render(bool* p_open = nullptr);

  /**
   * @brief Resets recorded peak frame, CPU, GPU, and arena watermarks.
   */
  void reset_peaks() noexcept;

private:
  std::array<float, k_history_size> m_fps_history{};
  std::array<float, k_history_size> m_frame_ms_history{};
  std::array<float, k_history_size> m_cpu_encode_history{};
  std::array<float, k_history_size> m_gpu_exec_history{};

  std::size_t m_write_offset{0U};
  std::size_t m_sample_count{0U};
  bool m_paused{false};

  TelemetrySample m_latest{};
  float m_peak_frame_ms{0.0f};
  float m_peak_cpu_ms{0.0f};
  float m_peak_gpu_ms{0.0f};
  std::size_t m_session_peak_arena_bytes{0U};
};

} // namespace KanVerse::Kreator
