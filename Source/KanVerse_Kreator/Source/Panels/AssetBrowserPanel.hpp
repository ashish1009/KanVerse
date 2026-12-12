/**
 * @file AssetBrowserPanel.hpp
 * @brief Dockable Content / Asset Browser panel for KanVerse_Kreator.
 *
 * Provides a collapsible directory tree rooted at the project's Assets folder,
 * breadcrumb navigation, search and AssetType filter chips, responsive Metal
 * thumbnail grid, async state badges, `"KANVERSE_ASSET_HANDLE"` drag-and-drop,
 * and right-click context actions.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Asset/AssetRegistry.hpp>
#include <KanVerse/Asset/AssetTypes.hpp>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @struct AssetDragPayload
 * @brief POD payload carried by ImGui drag-and-drop `"KANVERSE_ASSET_HANDLE"`.
 */
struct AssetDragPayload {
  /// 64-bit UUID of the dragged asset.
  Asset::AssetHandle handle{Asset::kInvalidAssetHandle};

  /// Classification of the dragged asset.
  Asset::AssetType type{Asset::AssetType::Texture2D};
};

/**
 * @struct AssetCacheTelemetry
 * @brief Lightweight snapshot of AssetRegistry resident memory and counts.
 */
struct AssetCacheTelemetry {
  /// Currently resident decoded bytes across Loaded assets.
  std::uint64_t currentBytes{0ULL};

  /// Configured LRU memory budget in bytes.
  std::uint64_t budgetBytes{0ULL};

  /// Number of assets currently in AssetState::Loaded.
  std::size_t loadedCount{0U};

  /// Total number of registered assets in AssetRegistry.
  std::size_t registeredCount{0U};
};

/**
 * @class AssetBrowserPanel
 * @brief Dockable ImGui Content/Asset Browser synchronized with AssetRegistry.
 */
class AssetBrowserPanel final {
public:
  /// ImGui drag-and-drop payload type identifier.
  static constexpr const char* kDragPayloadType{"KANVERSE_ASSET_HANDLE"};

  /// Standing path to the engine brand logo icon.
  static constexpr const char* kStandingLogoPath{
    "/Users/ashish./IKanStorage/Code/Project/KanVerse_Game_BKP/"
    "KanVerse_App/KanVerse_Kreator/assets/logo/IKan.png"};

  /// Standing path to the editor fonts directory.
  static constexpr const char* kStandingFontsDir{
    "/Users/ashish./IKanStorage/Code/Project/KanVerse_Game_BKP/"
    "KanVerse_App/KanVerse_Kreator/assets/fonts"};

  /// Callback invoked when user double-clicks a `.kan` / `.kanbin` scene asset.
  using OpenSceneCallback = std::function<void(const std::filesystem::path& scenePath)>;

  /// Callback invoked when user double-clicks a `.kanprefab` asset.
  using SpawnPrefabCallback = std::function<void(const std::filesystem::path& prefabPath)>;

  /// Callback resolving a loaded Texture2D handle to an opaque `id<MTLTexture>` pointer.
  using ThumbnailLookupFn = std::function<void*(Asset::AssetHandle handle)>;

  /// Callback invoked for "Reveal in Finder" context menu action.
  using RevealInFinderFn = std::function<void(const std::filesystem::path& diskPath)>;

  AssetBrowserPanel() = default;

  /**
   * @brief Sets the active project's Assets root directory and resets navigation.
   *
   * @param assetsRoot Directory path to `Assets/` (or `assets/`).
   */
  void set_assets_root(const std::filesystem::path& assetsRoot);

  /**
   * @brief Binds the fallback brand icon texture (`IKan.png` `id<MTLTexture>`).
   *
   * @param nativeTexture Opaque `id<MTLTexture>` pointer.
   */
  void set_fallback_icon_texture(void* nativeTexture) noexcept {
    m_fallback_icon_texture = nativeTexture;
  }

  /**
   * @brief Sets callback hooks for scene opening, prefab spawning, thumbnails, and Finder.
   */
  void set_callbacks(OpenSceneCallback onOpenScene,
                     SpawnPrefabCallback onSpawnPrefab,
                     ThumbnailLookupFn thumbnailLookup,
                     RevealInFinderFn onRevealInFinder = nullptr);

  /**
   * @brief Renders the dockable `Asset Browser` ImGui window.
   *
   * @param registry Active AssetRegistry.
   * @param telemetry Current cache telemetry snapshot for footer readout.
   */
  void on_imgui_render(Asset::AssetRegistry& registry,
                       const AssetCacheTelemetry& telemetry);

  /**
   * @brief Returns the currently selected AssetHandle in the browser.
   */
  [[nodiscard]] Asset::AssetHandle get_selected_handle() const noexcept {
    return m_selected_handle;
  }

  /**
   * @brief Infers AssetType from a file extension.
   *
   * @param path Disk or virtual file path.
   * @return Matching AssetType.
   */
  [[nodiscard]] static Asset::AssetType infer_asset_type(
    const std::filesystem::path& path);

private:
  void navigate_to(const std::filesystem::path& dir);
  void draw_toolbar(Asset::AssetRegistry& registry);
  void draw_directory_tree(const std::filesystem::path& dir);
  void draw_asset_grid(Asset::AssetRegistry& registry);
  void draw_selected_metadata_and_footer(Asset::AssetRegistry& registry,
                                         const AssetCacheTelemetry& telemetry);

  /// Root `Assets/` folder of the active project.
  std::filesystem::path m_assets_root{};

  /// Currently browsed directory inside `m_assets_root`.
  std::filesystem::path m_current_dir{};

  /// Navigation history stack for Back button.
  std::vector<std::filesystem::path> m_back_stack{};

  /// Navigation history stack for Forward button.
  std::vector<std::filesystem::path> m_forward_stack{};

  /// Search filter substring (case-insensitive).
  char m_search_buffer[128]{};

  /// Active type filter (-1 = All, otherwise static_cast<int>(AssetType)).
  int m_type_filter{-1};

  /// Responsive thumbnail tile size in logical pixels.
  float m_tile_size{88.0f};

  /// Currently selected asset handle for metadata inspection.
  Asset::AssetHandle m_selected_handle{Asset::kInvalidAssetHandle};

  /// Fallback brand icon (`IKan.png`) opaque `id<MTLTexture>`.
  void* m_fallback_icon_texture{nullptr};

  /// Scene open callback.
  OpenSceneCallback m_on_open_scene{};

  /// Prefab spawn callback.
  SpawnPrefabCallback m_on_spawn_prefab{};

  /// Thumbnail texture lookup callback.
  ThumbnailLookupFn m_thumbnail_lookup{};

  /// Optional Finder reveal callback.
  RevealInFinderFn m_on_reveal_in_finder{};
};

} // namespace KanVerse::Kreator
