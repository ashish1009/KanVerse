/**
 * @file ConsolePanel.cpp
 * @brief Implementation of KanVerse::Kreator::ConsolePanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "ConsolePanel.hpp"

#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] std::string format_current_timestamp() {
  const auto now = std::chrono::system_clock::now();
  const auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
    now.time_since_epoch());
  const std::time_t now_seconds = std::chrono::system_clock::to_time_t(now);
  const long long millis = now_ms.count() % 1000;

  std::tm local_tm{};
  localtime_r(&now_seconds, &local_tm);

  std::array<char, 24> buf{};
  std::snprintf(
    buf.data(),
    buf.size(),
    "%02d:%02d:%02d.%03lld",
    local_tm.tm_hour,
    local_tm.tm_min,
    local_tm.tm_sec,
    millis);
  return std::string{buf.data()};
}

[[nodiscard]] bool contains_case_insensitive(std::string_view haystack,
                                             std::string_view needle) noexcept {
  if (needle.empty()) {
    return true;
  }
  const auto it = std::search(
    haystack.begin(),
    haystack.end(),
    needle.begin(),
    needle.end(),
    [](char a, char b) {
      return std::tolower(static_cast<unsigned char>(a)) ==
             std::tolower(static_cast<unsigned char>(b));
    });
  return it != haystack.end();
}

[[nodiscard]] const char* severity_tag(Core::LogLevel level) noexcept {
  switch (level) {
    case Core::LogLevel::Trace: return "TRACE";
    case Core::LogLevel::Info:  return "INFO ";
    case Core::LogLevel::Warn:  return "WARN ";
    case Core::LogLevel::Error: return "ERROR";
    case Core::LogLevel::Fatal: return "FATAL";
  }
  return "INFO ";
}

[[nodiscard]] ImVec4 severity_color(Core::LogLevel level) noexcept {
  switch (level) {
    case Core::LogLevel::Trace: return ImVec4(0.55f, 0.56f, 0.60f, 1.0f);
    case Core::LogLevel::Info:  return ImVec4(0.32f, 0.78f, 0.45f, 1.0f);
    case Core::LogLevel::Warn:  return ImVec4(0.95f, 0.72f, 0.22f, 1.0f);
    case Core::LogLevel::Error: return ImVec4(0.92f, 0.32f, 0.32f, 1.0f);
    case Core::LogLevel::Fatal: return ImVec4(1.00f, 0.22f, 0.28f, 1.0f);
  }
  return ImVec4(0.85f, 0.85f, 0.88f, 1.0f);
}

} // namespace

void ConsolePanel::push_log(Core::LogLevel level, std::string_view message) {
  std::lock_guard<std::mutex> lock(m_mutex);

  if (m_entries.size() >= k_max_entries) {
    const Core::LogLevel evicted = m_entries.front().severity;
    m_entries.pop_front();
    switch (evicted) {
      case Core::LogLevel::Trace: if (m_trace_count > 0U) { --m_trace_count; } break;
      case Core::LogLevel::Info:  if (m_info_count > 0U) { --m_info_count; } break;
      case Core::LogLevel::Warn:  if (m_warn_count > 0U) { --m_warn_count; } break;
      case Core::LogLevel::Error:
      case Core::LogLevel::Fatal: if (m_error_count > 0U) { --m_error_count; } break;
    }
  }

  m_entries.push_back(LogEntry{
    format_current_timestamp(),
    level,
    std::string{message}
  });

  switch (level) {
    case Core::LogLevel::Trace: ++m_trace_count; break;
    case Core::LogLevel::Info:  ++m_info_count; break;
    case Core::LogLevel::Warn:  ++m_warn_count; break;
    case Core::LogLevel::Error:
    case Core::LogLevel::Fatal: ++m_error_count; break;
  }

  m_filter_dirty = true;
  if (m_auto_scroll) {
    m_scroll_to_bottom = true;
  }
}

void ConsolePanel::clear() {
  std::lock_guard<std::mutex> lock(m_mutex);
  m_entries.clear();
  m_filtered_indices.clear();
  m_trace_count = 0U;
  m_info_count = 0U;
  m_warn_count = 0U;
  m_error_count = 0U;
  m_filter_dirty = false;
}

void ConsolePanel::rebuild_filtered_indices_locked() {
  m_filtered_indices.clear();
  const std::string_view search{m_search_buffer};

  for (std::size_t i = 0; i < m_entries.size(); ++i) {
    const LogEntry& entry = m_entries[i];
    bool visible = false;
    switch (entry.severity) {
      case Core::LogLevel::Trace: visible = m_show_trace; break;
      case Core::LogLevel::Info:  visible = m_show_info; break;
      case Core::LogLevel::Warn:  visible = m_show_warn; break;
      case Core::LogLevel::Error:
      case Core::LogLevel::Fatal: visible = m_show_error; break;
    }
    if (visible && contains_case_insensitive(entry.message, search)) {
      m_filtered_indices.push_back(i);
    }
  }
  m_filter_dirty = false;
}

void ConsolePanel::on_imgui_render(bool* p_open) {
  if (!ImGui::Begin("Console", p_open)) {
    ImGui::End();
    return;
  }

  if (ImGui::SmallButton("Clear")) {
    clear();
  }
  ImGui::SameLine();

  auto severity_toggle = [&](const char* label,
                             std::uint32_t count,
                             bool& flag,
                             const ImVec4& active_col) {
    char buf[40]{};
    std::snprintf(buf, sizeof(buf), "%s (%u)", label, count);
    if (flag) {
      ImGui::PushStyleColor(ImGuiCol_Button, active_col);
    } else {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.16f, 0.18f, 1.0f));
    }
    if (ImGui::SmallButton(buf)) {
      flag = !flag;
      m_filter_dirty = true;
    }
    ImGui::PopStyleColor();
    ImGui::SameLine();
  };

  severity_toggle("Trace", m_trace_count, m_show_trace, ImVec4(0.32f, 0.33f, 0.36f, 1.0f));
  severity_toggle("Info",  m_info_count,  m_show_info,  ImVec4(0.20f, 0.48f, 0.32f, 1.0f));
  severity_toggle("Warn",  m_warn_count,  m_show_warn,  ImVec4(0.62f, 0.45f, 0.12f, 1.0f));
  severity_toggle("Error", m_error_count, m_show_error, ImVec4(0.62f, 0.20f, 0.20f, 1.0f));

  ImFont* mono = UI::Theme::get_mono_font();
  if (mono != nullptr) {
    ImGui::PushFont(mono);
  }
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::InputTextWithHint(
        "##ConsoleFilter",
        "Filter logs...",
        m_search_buffer,
        sizeof(m_search_buffer))) {
    m_filter_dirty = true;
  }
  if (mono != nullptr) {
    ImGui::PopFont();
  }
  ImGui::SameLine();

  ImGui::Checkbox("Auto-scroll", &m_auto_scroll);
  ImGui::Separator();

  if (ImGui::BeginChild("##ConsoleScrollRegion",
                        ImVec2(0.0f, 0.0f),
                        false,
                        ImGuiWindowFlags_HorizontalScrollbar)) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_filter_dirty) {
      rebuild_filtered_indices_locked();
    }

    if (mono != nullptr) {
      ImGui::PushFont(mono);
    }

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(m_filtered_indices.size()));
    while (clipper.Step()) {
      for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
        const std::size_t idx = m_filtered_indices[static_cast<std::size_t>(row)];
        const LogEntry& entry = m_entries[idx];

        ImGui::PushID(row);
        ImGui::TextColored(ImVec4(0.48f, 0.50f, 0.54f, 1.0f), "[%s]", entry.timestamp.c_str());
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::TextColored(severity_color(entry.severity), "[%s]", severity_tag(entry.severity));
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::TextUnformatted(entry.message.c_str());

        if (ImGui::BeginPopupContextItem("##ConsoleRowContext")) {
          if (ImGui::MenuItem("Copy Message")) {
            ImGui::SetClipboardText(entry.message.c_str());
          }
          ImGui::EndPopup();
        }
        ImGui::PopID();
      }
    }

    if (mono != nullptr) {
      ImGui::PopFont();
    }

    if (m_scroll_to_bottom && m_auto_scroll) {
      ImGui::SetScrollHereY(1.0f);
      m_scroll_to_bottom = false;
    }
  }
  ImGui::EndChild();

  ImGui::End();
}

} // namespace KanVerse::Kreator
