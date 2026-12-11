/**
 * @file ProfilerPanel.cpp
 * @brief Implementation of KanVerse::Kreator::ProfilerPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ProfilerPanel.hpp"

#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <limits>

namespace KanVerse::Kreator {

namespace {

void format_byte_size(std::size_t bytes, char* out_buf, std::size_t buf_size) noexcept {
  if (bytes >= (1024UZ * 1024UZ)) {
    std::snprintf(
      out_buf,
      buf_size,
      "%.2f MB",
      static_cast<double>(bytes) / (1024.0 * 1024.0));
  } else if (bytes >= 1024UZ) {
    std::snprintf(
      out_buf,
      buf_size,
      "%.1f KB",
      static_cast<double>(bytes) / 1024.0);
  } else {
    std::snprintf(out_buf, buf_size, "%zu B", bytes);
  }
}

} // namespace

void ProfilerPanel::push_sample(const TelemetrySample& sample) noexcept {
  if (m_paused) {
    return;
  }

  m_latest = sample;
  m_fps_history[m_write_offset] = sample.fps;
  m_frame_ms_history[m_write_offset] = sample.frame_time_ms;
  m_cpu_encode_history[m_write_offset] = sample.cpu_encode_ms;
  m_gpu_exec_history[m_write_offset] = sample.gpu_exec_ms;

  m_write_offset = (m_write_offset + 1U) % k_history_size;
  if (m_sample_count < k_history_size) {
    ++m_sample_count;
  }

  m_peak_frame_ms = std::max(m_peak_frame_ms, sample.frame_time_ms);
  m_peak_cpu_ms = std::max(m_peak_cpu_ms, sample.cpu_encode_ms);
  m_peak_gpu_ms = std::max(m_peak_gpu_ms, sample.gpu_exec_ms);
  m_session_peak_arena_bytes = std::max(
    m_session_peak_arena_bytes,
    std::max(sample.arena_allocated_bytes, sample.arena_peak_bytes));
}

void ProfilerPanel::reset_peaks() noexcept {
  m_peak_frame_ms = m_latest.frame_time_ms;
  m_peak_cpu_ms = m_latest.cpu_encode_ms;
  m_peak_gpu_ms = m_latest.gpu_exec_ms;
  m_session_peak_arena_bytes = m_latest.arena_allocated_bytes;
}

void ProfilerPanel::on_imgui_render(bool* p_open) {
  if (!ImGui::Begin("Profiler", p_open)) {
    ImGui::End();
    return;
  }

  if (m_paused) {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.55f, 0.18f, 1.0f));
  }
  if (ImGui::SmallButton(m_paused ? "Resume" : "Pause")) {
    m_paused = !m_paused;
  }
  if (m_paused) {
    ImGui::PopStyleColor();
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Reset Peaks")) {
    reset_peaks();
  }

  ImFont* mono = UI::Theme::get_mono_font();
  if (mono != nullptr) {
    ImGui::SameLine();
    ImGui::PushFont(mono);
    ImGui::TextColored(
      ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
      m_paused ? " [PAUSED]" : " [LIVE]");
    ImGui::PopFont();
  }

  ImGui::Separator();

  float min_fps = std::numeric_limits<float>::max();
  float max_fps = 0.0f;
  float sum_fps = 0.0f;
  const std::size_t valid_count = m_sample_count;
  for (std::size_t i = 0; i < valid_count; ++i) {
    const float v = m_fps_history[i];
    min_fps = std::min(min_fps, v);
    max_fps = std::max(max_fps, v);
    sum_fps += v;
  }
  if (valid_count == 0U) {
    min_fps = 0.0f;
  }
  const float avg_fps = (valid_count > 0U)
    ? (sum_fps / static_cast<float>(valid_count))
    : 0.0f;

  if (mono != nullptr) {
    ImGui::PushFont(mono);
  }
  ImGui::Text("FPS: %.1f (%.2f ms) | Peak: %.2f ms",
              m_latest.fps,
              m_latest.frame_time_ms,
              m_peak_frame_ms);
  ImGui::TextColored(
    ImVec4(0.60f, 0.62f, 0.68f, 1.0f),
    "Min: %.1f | Avg: %.1f | Max: %.1f",
    min_fps,
    avg_fps,
    max_fps);
  if (mono != nullptr) {
    ImGui::PopFont();
  }

  const float plot_width = ImGui::GetContentRegionAvail().x;
  ImGui::PlotLines(
    "##FPSGraph",
    m_fps_history.data(),
    static_cast<int>(k_history_size),
    static_cast<int>(m_write_offset),
    nullptr,
    0.0f,
    std::max(120.0f, max_fps * 1.15f),
    ImVec2(plot_width, 56.0f));

  ImGui::Spacing();
  ImGui::TextUnformatted("CPU Encode vs. GPU Execution (16.67 ms budget)");

  constexpr float k_frame_budget_ms = 16.67f;
  char cpu_overlay[64]{};
  std::snprintf(
    cpu_overlay,
    sizeof(cpu_overlay),
    "CPU Encode: %.3f ms (Peak %.3f)",
    m_latest.cpu_encode_ms,
    m_peak_cpu_ms);
  ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.227f, 0.510f, 0.965f, 1.0f));
  ImGui::ProgressBar(
    std::clamp(m_latest.cpu_encode_ms / k_frame_budget_ms, 0.0f, 1.0f),
    ImVec2(-1.0f, 18.0f),
    cpu_overlay);
  ImGui::PopStyleColor();

  char gpu_overlay[64]{};
  std::snprintf(
    gpu_overlay,
    sizeof(gpu_overlay),
    "GPU Exec:   %.3f ms (Peak %.3f)",
    m_latest.gpu_exec_ms,
    m_peak_gpu_ms);
  ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.322f, 0.769f, 0.420f, 1.0f));
  ImGui::ProgressBar(
    std::clamp(m_latest.gpu_exec_ms / k_frame_budget_ms, 0.0f, 1.0f),
    ImVec2(-1.0f, 18.0f),
    gpu_overlay);
  ImGui::PopStyleColor();

  ImGui::Spacing();
  ImGui::TextUnformatted("LinearArena Frame Memory Watermark");

  char alloc_buf[32]{};
  char cap_buf[32]{};
  char peak_buf[32]{};
  format_byte_size(m_latest.arena_allocated_bytes, alloc_buf, sizeof(alloc_buf));
  format_byte_size(m_latest.arena_capacity_bytes, cap_buf, sizeof(cap_buf));
  format_byte_size(m_session_peak_arena_bytes, peak_buf, sizeof(peak_buf));

  char arena_overlay[96]{};
  std::snprintf(
    arena_overlay,
    sizeof(arena_overlay),
    "%s / %s (Peak %s)",
    alloc_buf,
    cap_buf,
    peak_buf);
  const float arena_frac = (m_latest.arena_capacity_bytes > 0U)
    ? std::clamp(
        static_cast<float>(m_session_peak_arena_bytes) /
          static_cast<float>(m_latest.arena_capacity_bytes),
        0.0f,
        1.0f)
    : 0.0f;
  ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.68f, 0.45f, 0.90f, 1.0f));
  ImGui::ProgressBar(arena_frac, ImVec2(-1.0f, 18.0f), arena_overlay);
  ImGui::PopStyleColor();

  ImGui::Spacing();
  ImGui::Separator();
  if (ImGui::BeginTable("##ProfilerStats", 2, ImGuiTableFlags_BordersInnerV)) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::Text("Active Entities: %zu", m_latest.entity_count);
    ImGui::TableSetColumnIndex(1);
    ImGui::Text("Draw Calls: %u", m_latest.draw_calls);

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::Text("Rendered Meshes: %u", m_latest.visible_meshes);
    ImGui::TableSetColumnIndex(1);
    ImGui::Text("Culled Meshes: %u", m_latest.culled_meshes);
    ImGui::EndTable();
  }

  ImGui::End();
}

} // namespace KanVerse::Kreator
