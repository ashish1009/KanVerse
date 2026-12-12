/**
 * @file WelcomeScreen.cpp
 * @brief Implementation of KanVerse::Kreator::UI::WelcomeScreen.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "WelcomeScreen.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Platform/PlatformDialogs.hpp>
#include <KanVerse/UI/Theme.hpp>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>

namespace KanVerse::Kreator::UI {

namespace {

[[nodiscard]] bool contains_case_insensitive(const std::string& haystack,
                                             const char* needle) {
  if (needle == nullptr || needle[0] == '\0') {
    return true;
  }
  const std::string needle_str{needle};
  auto it = std::search(
    haystack.begin(),
    haystack.end(),
    needle_str.begin(),
    needle_str.end(),
    [](char a, char b) {
      return std::tolower(static_cast<unsigned char>(a)) ==
             std::tolower(static_cast<unsigned char>(b));
    });
  return it != haystack.end();
}

} // namespace

void WelcomeScreen::init(KanVerse::Renderer::Metal::MetalDevice& device,
                         ProjectSelectedCallback on_project_selected) {
  m_on_project_selected = std::move(on_project_selected);

  namespace fs = std::filesystem;
  const fs::path logo_candidates[] = {
    fs::path("Assets/Logo/IKan.png"),
    fs::path("Source/KanVerse_Kreator/Assets/Logo/IKan.png")
  };
  for (const fs::path& candidate : logo_candidates) {
    if (fs::exists(candidate)) {
      m_logo_texture =
        KanVerse::Renderer::Texture2D::load_from_file(device, candidate.string());
      break;
    }
  }

  if (const char* home = std::getenv("HOME"); home != nullptr) {
    const fs::path default_dir = fs::path(home) / "Documents";
    std::snprintf(m_new_project_dir, sizeof(m_new_project_dir), "%s", default_dir.c_str());
  }

  refresh_recent_projects();
  KV_LOG_INFO("Displaying Studio Welcome Screen.");
}

void WelcomeScreen::refresh_recent_projects() {
  m_recent_projects = ProjectManager::load_recent_projects();
}

void WelcomeScreen::render() {
  const ImGuiIO& io = ImGui::GetIO();
  constexpr float k_width = 820.0f;
  constexpr float k_height = 520.0f;

  ImGui::SetNextWindowPos(
    ImVec2((io.DisplaySize.x - k_width) * 0.5f, (io.DisplaySize.y - k_height) * 0.5f),
    ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(k_width, k_height), ImGuiCond_Always);

  constexpr ImGuiWindowFlags k_flags =
    ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove |
    ImGuiWindowFlags_NoCollapse |
    ImGuiWindowFlags_NoDocking |
    ImGuiWindowFlags_NoTitleBar;

  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f, 22.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.102f, 0.102f, 0.102f, 0.99f));

  if (ImGui::Begin("##StudioWelcomeScreen", nullptr, k_flags)) {
    // Top Banner: Logo + Title
    if (m_logo_texture != nullptr && m_logo_texture->get_native_texture() != nullptr) {
      const ImTextureID tex_id =
        reinterpret_cast<ImTextureID>(m_logo_texture->get_native_texture());
      ImGui::Image(tex_id, ImVec2(64.0f, 64.0f));
      ImGui::SameLine(0.0f, 16.0f);
    }

    ImGui::BeginGroup();
    ImFont* header_font = KanVerse::UI::Theme::get_header_font();
    if (header_font != nullptr) {
      ImGui::PushFont(header_font);
    } else {
      ImGui::SetWindowFontScale(1.45f);
    }
    ImGui::TextUnformatted("KanVerse Studio");
    if (header_font != nullptr) {
      ImGui::PopFont();
    } else {
      ImGui::SetWindowFontScale(1.0f);
    }
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.55f, 1.0f),
                       "Professional C++ Engine & DCC Suite");
    ImGui::EndGroup();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    const float content_height = ImGui::GetContentRegionAvail().y;

    // Left Column: Recent Projects
    ImGui::BeginChild("##RecentProjectsCol", ImVec2(430.0f, content_height), true);
    ImGui::TextUnformatted("Recent Projects");
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##SearchProjects", "Search recent projects...",
                             m_search_buffer, sizeof(m_search_buffer));
    ImGui::Spacing();

    std::string remove_path;
    for (std::size_t i = 0; i < m_recent_projects.size(); ++i) {
      const ProjectMetadata& proj = m_recent_projects[i];
      if (!contains_case_insensitive(proj.name, m_search_buffer) &&
          !contains_case_insensitive(proj.path, m_search_buffer)) {
        continue;
      }

      ImGui::PushID(static_cast<int>(i));
      const float row_width = ImGui::GetContentRegionAvail().x;
      bool refresh_after_loop = false;
      if (ImGui::Button("##OpenRecent", ImVec2(row_width - 30.0f, 48.0f))) {
        if (auto opened = ProjectManager::open_project(proj.path)) {
          if (m_on_project_selected) {
            m_on_project_selected(*opened);
          }
        } else {
          refresh_after_loop = true;
        }
      }
      if (refresh_after_loop) {
        remove_path = proj.path;
      }
      const ImVec2 btn_min = ImGui::GetItemRectMin();
      ImGui::GetWindowDrawList()->AddText(
        ImVec2(btn_min.x + 10.0f, btn_min.y + 6.0f),
        IM_COL32(235, 238, 245, 255),
        proj.name.c_str());
      ImGui::GetWindowDrawList()->AddText(
        ImVec2(btn_min.x + 10.0f, btn_min.y + 25.0f),
        IM_COL32(140, 146, 160, 255),
        proj.path.c_str());

      ImGui::SameLine();
      if (ImGui::Button("X", ImVec2(24.0f, 48.0f))) {
        remove_path = proj.path;
      }
      ImGui::PopID();
    }

    if (!remove_path.empty()) {
      ProjectManager::remove_recent_project(remove_path);
      refresh_recent_projects();
    }
    ImGui::EndChild();

    ImGui::SameLine(0.0f, 16.0f);

    // Right Column: Actions & New Project Wizard
    ImGui::BeginChild("##ActionsCol", ImVec2(0.0f, content_height), true);
    if (!m_show_new_project_wizard) {
      ImGui::TextUnformatted("Get Started");
      ImGui::Spacing();

      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.44f, 0.85f, 1.0f));
      if (ImGui::Button("Create New Project", ImVec2(-1.0f, 44.0f))) {
        m_show_new_project_wizard = true;
      }
      ImGui::PopStyleColor();

      ImGui::Spacing();
      if (ImGui::Button("Open Existing Project...", ImVec2(-1.0f, 44.0f))) {
        const std::string chosen =
          KanVerse::Platform::PlatformDialogs::open_file_dialog("kanproj");
        if (!chosen.empty()) {
          if (auto opened = ProjectManager::open_project(chosen)) {
            if (m_on_project_selected) {
              m_on_project_selected(*opened);
            }
          }
        }
      }
    } else {
      ImGui::TextUnformatted("New Project Wizard");
      ImGui::Separator();
      ImGui::Spacing();

      ImGui::TextUnformatted("Project Name");
      ImGui::SetNextItemWidth(-1.0f);
      ImGui::InputText("##ProjName", m_new_project_name, sizeof(m_new_project_name));
      ImGui::Spacing();

      ImGui::TextUnformatted("Location");
      ImGui::SetNextItemWidth(-86.0f);
      ImGui::InputText("##ProjDir", m_new_project_dir, sizeof(m_new_project_dir));
      ImGui::SameLine();
      if (ImGui::Button("Browse...", ImVec2(78.0f, 0.0f))) {
        const std::string folder =
          KanVerse::Platform::PlatformDialogs::open_folder_dialog("Select Project Folder");
        if (!folder.empty()) {
          std::snprintf(m_new_project_dir, sizeof(m_new_project_dir), "%s", folder.c_str());
        }
      }
      ImGui::Spacing();

      ImGui::TextUnformatted("Template");
      ImGui::RadioButton("Empty 3D", &m_selected_template, 0);
      ImGui::SameLine();
      ImGui::RadioButton("Physics Playground", &m_selected_template, 1);

      ImGui::Spacing();
      ImGui::Separator();
      ImGui::Spacing();

      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.44f, 0.85f, 1.0f));
      if (ImGui::Button("Create", ImVec2(120.0f, 32.0f))) {
        const ProjectTemplate tmpl = (m_selected_template == 1)
          ? ProjectTemplate::PhysicsPlayground
          : ProjectTemplate::Empty3D;
        if (auto created = ProjectManager::create_project(
              m_new_project_name,
              std::filesystem::path(m_new_project_dir),
              tmpl)) {
          refresh_recent_projects();
          m_show_new_project_wizard = false;
          if (m_on_project_selected) {
            m_on_project_selected(*created);
          }
        }
      }
      ImGui::PopStyleColor();

      ImGui::SameLine();
      if (ImGui::Button("Cancel", ImVec2(100.0f, 32.0f))) {
        m_show_new_project_wizard = false;
      }
    }
    ImGui::EndChild();
  }
  ImGui::End();

  ImGui::PopStyleColor();
  ImGui::PopStyleVar(2);
}

} // namespace KanVerse::Kreator::UI
