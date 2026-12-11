/**
 * @file ConsolePanel.hpp
 * @brief Dockable severity-filtered Console panel with ImGuiListClipper.
 *
 * Defines LogEntry and ConsolePanel under KanVerse::Kreator, maintaining a
 * thread-safe 2048-entry ring buffer with Trace/Info/Warn/Error filter badges,
 * substring search, auto-scroll, clear, and right-click clipboard copy.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Logger.hpp>

#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @struct LogEntry
 * @brief Timestamped, severity-tagged diagnostic log record.
 */
struct LogEntry {
  /// Local wall-clock timestamp formatted as HH:MM:SS.mmm.
  std::string timestamp;

  /// Severity classification (Trace, Info, Warn, Error, Fatal).
  Core::LogLevel severity{Core::LogLevel::Info};

  /// Formatted log payload.
  std::string message;
};

/**
 * @class ConsolePanel
 * @brief Dockable log viewer supporting 2048-entry ring buffering and ImGuiListClipper.
 */
class ConsolePanel final {
public:
  /// Maximum number of log entries retained before evicting the oldest entry.
  static constexpr std::size_t k_max_entries{2048U};

  /**
   * @brief Appends a timestamped log entry in a thread-safe manner.
   *
   * @param level Severity level of the entry.
   * @param message Log message text.
   */
  void push_log(Core::LogLevel level, std::string_view message);

  /**
   * @brief Clears all retained log entries and resets severity counts.
   */
  void clear();

  /**
   * @brief Renders the dockable `Console` panel with filters and clipped rows.
   *
   * @param p_open Optional close-button visibility pointer.
   */
  void on_imgui_render(bool* p_open = nullptr);

  /**
   * @brief Returns the number of retained Warning-level entries.
   */
  [[nodiscard]] std::uint32_t get_warning_count() const noexcept {
    return m_warn_count;
  }

  /**
   * @brief Returns the number of retained Error/Fatal-level entries.
   */
  [[nodiscard]] std::uint32_t get_error_count() const noexcept {
    return m_error_count;
  }

private:
  void rebuild_filtered_indices_locked();

  mutable std::mutex m_mutex;
  std::deque<LogEntry> m_entries;
  std::vector<std::size_t> m_filtered_indices;

  bool m_show_trace{true};
  bool m_show_info{true};
  bool m_show_warn{true};
  bool m_show_error{true};
  bool m_auto_scroll{true};
  bool m_scroll_to_bottom{false};
  bool m_filter_dirty{true};

  char m_search_buffer[128]{};

  std::uint32_t m_trace_count{0U};
  std::uint32_t m_info_count{0U};
  std::uint32_t m_warn_count{0U};
  std::uint32_t m_error_count{0U};
};

} // namespace KanVerse::Kreator
