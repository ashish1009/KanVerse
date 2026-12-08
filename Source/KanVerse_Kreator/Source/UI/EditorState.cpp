/**
 * @file EditorState.cpp
 * @brief Implementation of KanVerse::Kreator::EditorState INI persistence.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "EditorState.hpp"

#include <KanVerse/Core/Logger.hpp>

#include <charconv>
#include <fstream>
#include <string>
#include <string_view>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] bool parse_int(std::string_view value, int& out) noexcept {
  const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), out);
  return ec == std::errc{} && ptr == value.data() + value.size();
}

[[nodiscard]] bool parse_uint32(std::string_view value, std::uint32_t& out) noexcept {
  const auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), out);
  return ec == std::errc{} && ptr == value.data() + value.size();
}

} // namespace

bool EditorState::load(EditorWindowState& out_state,
                       const std::filesystem::path& file_path) {
  std::ifstream file(file_path);
  if (!file.is_open()) {
    return false;
  }

  bool parsed_any = false;
  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#' || line[0] == '[') {
      continue;
    }

    const std::size_t eq = line.find('=');
    if (eq == std::string::npos) {
      continue;
    }

    const std::string_view key{line.data(), eq};
    const std::string_view val{line.data() + eq + 1U, line.size() - eq - 1U};

    if (key == "window_x") {
      parsed_any |= parse_int(val, out_state.window_x);
    } else if (key == "window_y") {
      parsed_any |= parse_int(val, out_state.window_y);
    } else if (key == "window_width") {
      parsed_any |= parse_uint32(val, out_state.window_width);
    } else if (key == "window_height") {
      parsed_any |= parse_uint32(val, out_state.window_height);
    } else if (key == "maximized") {
      int flag{0};
      if (parse_int(val, flag)) {
        out_state.maximized = (flag != 0);
        parsed_any = true;
      }
    }
  }

  if (parsed_any) {
    KV_LOG_INFO("EditorState loaded: Window restored to ({}, {}) [{}x{}]",
                out_state.window_x,
                out_state.window_y,
                out_state.window_width,
                out_state.window_height);
  }
  return parsed_any;
}

void EditorState::save(const EditorWindowState& state,
                       const std::filesystem::path& file_path) {
  std::ofstream file(file_path, std::ios::trunc);
  if (!file.is_open()) {
    KV_LOG_WARN("EditorState::save failed to open '{}'.", file_path.string());
    return;
  }

  file << "[Window]\n";
  file << "window_x=" << state.window_x << "\n";
  file << "window_y=" << state.window_y << "\n";
  file << "window_width=" << state.window_width << "\n";
  file << "window_height=" << state.window_height << "\n";
  file << "maximized=" << (state.maximized ? 1 : 0) << "\n";
}

} // namespace KanVerse::Kreator
