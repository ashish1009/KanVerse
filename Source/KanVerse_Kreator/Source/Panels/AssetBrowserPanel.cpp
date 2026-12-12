/**
 * @file AssetBrowserPanel.cpp
 * @brief Implementation of KanVerse::Kreator::AssetBrowserPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "AssetBrowserPanel.hpp"

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string_view>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] std::string to_lower_copy(std::string_view sv) {
  std::string out(sv);
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return out;
}

[[nodiscard]] bool contains_icase(std::string_view haystack, std::string_view needle) {
  if (needle.empty()) {
    return true;
  }
  const std::string h = to_lower_copy(haystack);
  const std::string n = to_lower_copy(needle);
  return h.find(n) != std::string::npos;
}

[[nodiscard]] const char* state_badge_label(Asset::AssetState state) noexcept {
  switch (state) {
    case Asset::AssetState::Queued:  return "QUEUED";
    case Asset::AssetState::Loading: return "LOADING";
    case Asset::AssetState::Failed:  return "FAILED";
    case Asset::AssetState::Loaded:  return nullptr;
    case Asset::AssetState::Unloaded:
    default:
      return nullptr;
  }
}

[[nodiscard]] ImU32 state_badge_color(Asset::AssetState state) noexcept {
  switch (state) {
    case Asset::AssetState::Queued:  return IM_COL32(214, 158, 46, 230);
    case Asset::AssetState::Loading: return IM_COL32(49, 130, 206, 230);
    case Asset::AssetState::Failed:  return IM_COL32(229, 62, 62, 235);
    default:                         return IM_COL32(0, 0, 0, 0);
  }
}

[[nodiscard]] std::string format_bytes(std::uint64_t bytes) {
  char buf[64]{};
  if (bytes >= 1024ULL * 1024ULL) {
    std::snprintf(buf, sizeof(buf), "%.2f MB",
                  static_cast<double>(bytes) / (1024.0 * 1024.0));
  } else if (bytes >= 1024ULL) {
    std::snprintf(buf, sizeof(buf), "%.1f KB",
                  static_cast<double>(bytes) / 1024.0);
  } else {
    std::snprintf(buf, sizeof(buf), "%llu B", static_cast<unsigned long long>(bytes));
  }
  return std::string{buf};
}

} // namespace

Asset::AssetType AssetBrowserPanel::infer_asset_type(const std::filesystem::path& path) {
  const std::string ext = to_lower_copy(path.extension().string());
  if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" || ext == ".bmp") {
    return Asset::AssetType::Texture2D;
  }
  if (ext == ".wav" || ext == ".ogg" || ext == ".mp3" || ext == ".aiff") {
    return Asset::AssetType::AudioClip;
  }
  if (ext == ".obj" || ext == ".kanmesh" || ext == ".fbx" || ext == ".gltf" || ext == ".glb") {
    return Asset::AssetType::Mesh;
  }
  if (ext == ".kanmat" || ext == ".mat") {
    return Asset::AssetType::Material;
  }
  if (ext == ".kan" || ext == ".kanbin") {
    return Asset::AssetType::Scene;
  }
  if (ext == ".kanprefab") {
    return Asset::AssetType::Prefab;
  }
  if (ext == ".ttf" || ext == ".otf") {
    return Asset::AssetType::Font;
  }
  return Asset::AssetType::Texture2D;
}

void AssetBrowserPanel::set_assets_root(const std::filesystem::path& assetsRoot) {
  m_assets_root = assetsRoot;
  m_current_dir = assetsRoot;
  m_back_stack.clear();
  m_forward_stack.clear();
  m_selected_handle = Asset::kInvalidAssetHandle;
}

void AssetBrowserPanel::set_callbacks(OpenSceneCallback onOpenScene,
                                      SpawnPrefabCallback onSpawnPrefab,
                                      ThumbnailLookupFn thumbnailLookup,
                                      RevealInFinderFn onRevealInFinder) {
  m_on_open_scene = std::move(onOpenScene);
  m_on_spawn_prefab = std::move(onSpawnPrefab);
  m_thumbnail_lookup = std::move(thumbnailLookup);
  m_on_reveal_in_finder = std::move(onRevealInFinder);
}

void AssetBrowserPanel::navigate_to(const std::filesystem::path& dir) {
  if (dir == m_current_dir || dir.empty()) {
    return;
  }
  if (!m_current_dir.empty()) {
    m_back_stack.push_back(m_current_dir);
  }
  m_forward_stack.clear();
  m_current_dir = dir;
}

void AssetBrowserPanel::on_imgui_render(Asset::AssetRegistry& registry,
                                        const AssetCacheTelemetry& telemetry) {
  if (!ImGui::Begin("Asset Browser")) {
    ImGui::End();
    return;
  }

  draw_toolbar(registry);
  ImGui::Separator();

  const float footerHeight = 76.0f;
  const float bodyHeight = std::max(120.0f, ImGui::GetContentRegionAvail().y - footerHeight);

  if (ImGui::BeginTable("AssetBrowserSplit", 2,
                        ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV,
                        ImVec2(0.0f, bodyHeight))) {
    ImGui::TableSetupColumn("Folders", ImGuiTableColumnFlags_WidthFixed, 210.0f);
    ImGui::TableSetupColumn("Assets", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableNextRow();

    ImGui::TableSetColumnIndex(0);
    if (ImGui::BeginChild("AssetFolderTree", ImVec2(0.0f, 0.0f), false)) {
      std::error_code ec;
      if (!m_assets_root.empty() && std::filesystem::exists(m_assets_root, ec)) {
        draw_directory_tree(m_assets_root);
      } else {
        ImGui::TextDisabled("No project Assets folder");
      }
    }
    ImGui::EndChild();

    ImGui::TableSetColumnIndex(1);
    if (ImGui::BeginChild("AssetGridPane", ImVec2(0.0f, 0.0f), false)) {
      draw_asset_grid(registry);
    }
    ImGui::EndChild();

    ImGui::EndTable();
  }

  ImGui::Separator();
  draw_selected_metadata_and_footer(registry, telemetry);

  ImGui::End();
}

void AssetBrowserPanel::draw_toolbar(Asset::AssetRegistry& /*registry*/) {
  if (m_fallback_icon_texture != nullptr) {
    ImGui::Image(reinterpret_cast<ImTextureID>(m_fallback_icon_texture), ImVec2(18.0f, 18.0f));
    ImGui::SameLine();
  }

  ImGui::BeginDisabled(m_back_stack.empty());
  if (ImGui::Button("<")) {
    m_forward_stack.push_back(m_current_dir);
    m_current_dir = m_back_stack.back();
    m_back_stack.pop_back();
  }
  ImGui::EndDisabled();

  ImGui::SameLine();
  ImGui::BeginDisabled(m_forward_stack.empty());
  if (ImGui::Button(">")) {
    m_back_stack.push_back(m_current_dir);
    m_current_dir = m_forward_stack.back();
    m_forward_stack.pop_back();
  }
  ImGui::EndDisabled();

  ImGui::SameLine();
  std::string breadcrumb{"assets://"};
  if (!m_assets_root.empty() && !m_current_dir.empty()) {
    std::error_code ec;
    const auto rel = std::filesystem::relative(m_current_dir, m_assets_root, ec);
    if (!ec && !rel.empty() && rel != ".") {
      breadcrumb += rel.generic_string();
    }
  }
  ImGui::TextUnformatted(breadcrumb.c_str());

  ImGui::SameLine();
  ImGui::SetNextItemWidth(200.0f);
  ImGui::InputTextWithHint("##AssetSearch", "Search assets...",
                           m_search_buffer, sizeof(m_search_buffer));

  ImGui::SameLine();
  ImGui::SetNextItemWidth(110.0f);
  ImGui::SliderFloat("##TileSize", &m_tile_size, 64.0f, 160.0f, "Size %.0f");

  struct FilterChip {
    const char* label;
    int value;
  };
  constexpr FilterChip kChips[]{
    {"All", -1},
    {"Texture2D", static_cast<int>(Asset::AssetType::Texture2D)},
    {"AudioClip", static_cast<int>(Asset::AssetType::AudioClip)},
    {"Mesh", static_cast<int>(Asset::AssetType::Mesh)},
    {"Material", static_cast<int>(Asset::AssetType::Material)},
    {"Scene", static_cast<int>(Asset::AssetType::Scene)},
    {"Prefab", static_cast<int>(Asset::AssetType::Prefab)},
    {"Font", static_cast<int>(Asset::AssetType::Font)}
  };

  for (std::size_t i = 0U; i < std::size(kChips); ++i) {
    if (i > 0U) {
      ImGui::SameLine();
    }
    const bool active = (m_type_filter == kChips[i].value);
    if (active) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.22f, 0.45f, 0.78f, 1.0f));
    }
    if (ImGui::SmallButton(kChips[i].label)) {
      m_type_filter = kChips[i].value;
    }
    if (active) {
      ImGui::PopStyleColor();
    }
  }
}

void AssetBrowserPanel::draw_directory_tree(const std::filesystem::path& dir) {
  std::error_code ec;
  std::vector<std::filesystem::path> subdirs;
  for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
    if (entry.is_directory(ec)) {
      const std::string name = entry.path().filename().string();
      if (!name.empty() && name[0] != '.') {
        subdirs.push_back(entry.path());
      }
    }
  }
  std::sort(subdirs.begin(), subdirs.end());

  const std::string label =
    (dir == m_assets_root) ? std::string{"Assets"} : dir.filename().string();
  ImGuiTreeNodeFlags flags =
    ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
  if (dir == m_assets_root) {
    flags |= ImGuiTreeNodeFlags_DefaultOpen;
  }
  if (dir == m_current_dir) {
    flags |= ImGuiTreeNodeFlags_Selected;
  }
  if (subdirs.empty()) {
    flags |= ImGuiTreeNodeFlags_Leaf;
  }

  const bool opened = ImGui::TreeNodeEx(dir.c_str(), flags, "%s", label.c_str());
  if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
    navigate_to(dir);
  }
  if (opened) {
    for (const auto& sub : subdirs) {
      draw_directory_tree(sub);
    }
    ImGui::TreePop();
  }
}

void AssetBrowserPanel::draw_asset_grid(Asset::AssetRegistry& registry) {
  std::error_code ec;
  if (m_current_dir.empty() || !std::filesystem::exists(m_current_dir, ec)) {
    ImGui::TextDisabled("Select a valid directory.");
    return;
  }

  std::vector<std::filesystem::directory_entry> dirs;
  std::vector<std::filesystem::directory_entry> files;
  for (const auto& entry : std::filesystem::directory_iterator(m_current_dir, ec)) {
    const std::string name = entry.path().filename().string();
    if (name.empty() || name[0] == '.' || name == "assets.kanmeta") {
      continue;
    }
    if (!contains_icase(name, m_search_buffer)) {
      continue;
    }
    if (entry.is_directory(ec)) {
      dirs.push_back(entry);
    } else if (entry.is_regular_file(ec)) {
      const Asset::AssetType type = infer_asset_type(entry.path());
      if (m_type_filter != -1 && static_cast<int>(type) != m_type_filter) {
        continue;
      }
      files.push_back(entry);
    }
  }

  std::sort(dirs.begin(), dirs.end(), [](const auto& a, const auto& b) {
    return a.path().filename() < b.path().filename();
  });
  std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) {
    return a.path().filename() < b.path().filename();
  });

  const float padding = 12.0f;
  const float cellSize = m_tile_size + padding;
  const float panelWidth = ImGui::GetContentRegionAvail().x;
  const int columnCount = std::max(1, static_cast<int>(panelWidth / cellSize));

  if (!ImGui::BeginTable("AssetGridTable", columnCount)) {
    return;
  }

  auto advance_cell = []() {
    ImGui::TableNextColumn();
  };

  for (const auto& dirEntry : dirs) {
    advance_cell();
    const std::string name = dirEntry.path().filename().string();
    ImGui::PushID(dirEntry.path().c_str());

    if (m_fallback_icon_texture != nullptr) {
      ImGui::ImageButton("##FolderBtn",
                         reinterpret_cast<ImTextureID>(m_fallback_icon_texture),
                         ImVec2(m_tile_size, m_tile_size));
    } else {
      ImGui::Button("[DIR]", ImVec2(m_tile_size, m_tile_size));
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
      navigate_to(dirEntry.path());
    }
    ImGui::TextWrapped("%s", name.c_str());
    ImGui::PopID();
  }

  for (const auto& fileEntry : files) {
    advance_cell();
    const std::filesystem::path& filePath = fileEntry.path();
    const std::string filename = filePath.filename().string();
    const Asset::AssetType type = infer_asset_type(filePath);
    const Asset::AssetHandle handle =
      registry.RegisterAsset(filePath.generic_string(), type, false);
    const Asset::AssetState state = registry.GetState(handle);

    if (type == Asset::AssetType::Texture2D && state == Asset::AssetState::Unloaded) {
      registry.RequestLoadAsync(handle);
    }

    ImGui::PushID(static_cast<int>(handle & 0x7FFFFFFFULL));
    const bool selected = (m_selected_handle == handle);
    if (selected) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.20f, 0.42f, 0.72f, 0.75f));
    }

    void* thumbTex = nullptr;
    if (type == Asset::AssetType::Texture2D &&
        state == Asset::AssetState::Loaded &&
        m_thumbnail_lookup) {
      thumbTex = m_thumbnail_lookup(handle);
    }
    if (thumbTex == nullptr) {
      thumbTex = m_fallback_icon_texture;
    }

    if (thumbTex != nullptr) {
      ImGui::ImageButton("##AssetThumb",
                         reinterpret_cast<ImTextureID>(thumbTex),
                         ImVec2(m_tile_size, m_tile_size));
    } else {
      ImGui::Button(Asset::asset_type_to_string(type).data(),
                    ImVec2(m_tile_size, m_tile_size));
    }

    if (selected) {
      ImGui::PopStyleColor();
    }

    if (const char* badge = state_badge_label(state)) {
      const ImVec2 itemMin = ImGui::GetItemRectMin();
      ImDrawList* drawList = ImGui::GetWindowDrawList();
      drawList->AddRectFilled(
        ImVec2(itemMin.x + 4.0f, itemMin.y + 4.0f),
        ImVec2(itemMin.x + 62.0f, itemMin.y + 20.0f),
        state_badge_color(state),
        3.0f);
      drawList->AddText(ImVec2(itemMin.x + 7.0f, itemMin.y + 5.0f),
                        IM_COL32(255, 255, 255, 255),
                        badge);
    }

    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
      m_selected_handle = handle;
      registry.TouchAsset(handle);
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
      if (type == Asset::AssetType::Scene && m_on_open_scene) {
        m_on_open_scene(filePath);
      } else if (type == Asset::AssetType::Prefab && m_on_spawn_prefab) {
        m_on_spawn_prefab(filePath);
      } else {
        registry.RequestLoadAsync(handle);
      }
    }

    if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
      const AssetDragPayload payload{handle, type};
      ImGui::SetDragDropPayload(kDragPayloadType, &payload, sizeof(payload));
      ImGui::Text("%s (%.*s)",
                  filename.c_str(),
                  static_cast<int>(Asset::asset_type_to_string(type).size()),
                  Asset::asset_type_to_string(type).data());
      ImGui::EndDragDropSource();
    }

    if (ImGui::BeginPopupContextItem("AssetItemContextMenu")) {
      m_selected_handle = handle;
      const auto metaOpt = registry.GetMetadata(handle);
      if (ImGui::MenuItem("Copy assets:// Path") && metaOpt.has_value()) {
        ImGui::SetClipboardText(metaOpt->virtualPath.c_str());
      }
      if (ImGui::MenuItem("Copy AssetHandle UUID")) {
        const std::string uuidStr = std::to_string(handle);
        ImGui::SetClipboardText(uuidStr.c_str());
      }
      if (ImGui::MenuItem("Reimport / Reload")) {
        registry.RequestLoadAsync(handle);
      }
      const bool resident = metaOpt.has_value() && metaOpt->keepResident;
      if (ImGui::MenuItem("Toggle Keep Resident", nullptr, resident)) {
        if (metaOpt.has_value()) {
          (void)registry.RegisterAsset(metaOpt->virtualPath, metaOpt->type, !resident);
        }
      }
      if (ImGui::MenuItem("Reveal in Finder") && m_on_reveal_in_finder) {
        m_on_reveal_in_finder(filePath);
      }
      ImGui::EndPopup();
    }

    ImGui::TextWrapped("%s", filename.c_str());
    ImGui::PopID();
  }

  ImGui::EndTable();
}

void AssetBrowserPanel::draw_selected_metadata_and_footer(
  Asset::AssetRegistry& registry,
  const AssetCacheTelemetry& telemetry) {
  if (m_selected_handle != Asset::kInvalidAssetHandle) {
    if (const auto metaOpt = registry.GetMetadata(m_selected_handle)) {
      const Asset::AssetState state = registry.GetState(m_selected_handle);
      ImGui::Text("Selected: %s | UUID: %llu | Hash: %s | Size: %s | State: %.*s",
                  metaOpt->virtualPath.c_str(),
                  static_cast<unsigned long long>(metaOpt->handle),
                  metaOpt->sourceHash.empty() ? "n/a" : metaOpt->sourceHash.c_str(),
                  format_bytes(metaOpt->decodedByteSize).c_str(),
                  static_cast<int>(Asset::asset_state_to_string(state).size()),
                  Asset::asset_state_to_string(state).data());
    }
  } else {
    ImGui::TextDisabled("No asset selected.");
  }

  ImGui::Text("Cache Telemetry: %s / %s | Loaded: %zu | Registered: %zu",
              format_bytes(telemetry.currentBytes).c_str(),
              format_bytes(telemetry.budgetBytes).c_str(),
              telemetry.loadedCount,
              telemetry.registeredCount);
}

} // namespace KanVerse::Kreator
