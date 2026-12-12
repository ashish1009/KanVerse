/**
 * @file AssetBrowserIntegration.hpp
 * @brief Wires KanVerse_Asset and KanVerse_Serialization into KanVerse_Kreator.
 *
 * Manages AssetRegistry lifecycle, TextureLoader GPU uploads/eviction,
 * AudioClipBank decoding, `.kanproj` / `.kanmeta` / `.kancache` persistence,
 * and ImGui drag-and-drop acceptance for InspectorPanel and ViewportPanel.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include "../Panels/AssetBrowserPanel.hpp"

#include <KanVerse/Asset/AssetRegistry.hpp>
#include <KanVerse/Asset/AudioClipBank.hpp>
#include <KanVerse/Asset/TextureLoader.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Serialization/ProjectSerializer.hpp>

#include <filesystem>
#include <mutex>
#include <unordered_map>

namespace KanVerse::Kreator {

/**
 * @class AssetBrowserIntegration
 * @brief Coordinates AssetRegistry, TextureLoader, AudioClipBank, and Serializers.
 */
class AssetBrowserIntegration final {
public:
  AssetBrowserIntegration() = default;
  ~AssetBrowserIntegration();

  AssetBrowserIntegration(const AssetBrowserIntegration&) = delete;
  AssetBrowserIntegration& operator=(const AssetBrowserIntegration&) = delete;

  /**
   * @brief Binds Metal handles, loads the standing `IKan.png` brand icon, and registers loaders.
   *
   * @param mtlDevice Opaque `id<MTLDevice>` pointer.
   * @param mtlCommandQueue Opaque `id<MTLCommandQueue>` pointer.
   */
  void initialize(void* mtlDevice, void* mtlCommandQueue);

  /**
   * @brief Flushes manifest/cache index and releases all GPU textures and audio clips.
   */
  void shutdown();

  /**
   * @brief Loads `.kanproj`, `assets.kanmeta`, `<cacheDir>/index.kancache`, and scans `Assets/`.
   *
   * @param projectRoot Root folder of the opened project.
   * @param outProjectConfig Optional output ProjectConfig loaded from `.kanproj`.
   */
  void on_project_opened(const std::filesystem::path& projectRoot,
                         Serialization::ProjectConfig* outProjectConfig = nullptr);

  /**
   * @brief Persists `assets.kanmeta` and `<cacheDir>/index.kancache` on project save.
   *
   * @param projectRoot Root folder of the active project.
   */
  void on_project_saved(const std::filesystem::path& projectRoot);

  /**
   * @brief Processes up to 4 main-thread GPU uploads and enforces the LRU byte budget.
   */
  void on_update();

  /**
   * @brief Renders the dockable AssetBrowserPanel.
   */
  void on_imgui_render();

  /**
   * @brief Returns current resident cache telemetry for ProfilerPanel / AssetBrowserPanel.
   */
  [[nodiscard]] AssetCacheTelemetry get_cache_telemetry() const;

  /**
   * @brief Opens a `.kan` or `.kanbin` scene file into the active ECS Registry.
   */
  bool open_scene(const std::filesystem::path& scenePath,
                  ECS::Registry& registry,
                  ECS::SceneGraph& sceneGraph);

  /**
   * @brief Instantiates a `.kanprefab` file into the active ECS Registry.
   */
  bool spawn_prefab(const std::filesystem::path& prefabPath,
                    ECS::Registry& registry,
                    ECS::SceneGraph& sceneGraph);

  /**
   * @brief Accepts `"KANVERSE_ASSET_HANDLE"` drops on an InspectorPanel asset slot.
   *
   * @param expectedType Required AssetType for the slot.
   * @param inOutHandle Updated with dropped handle on drop acceptance.
   * @return true if a matching asset was dropped.
   */
  bool accept_inspector_asset_drop(Asset::AssetType expectedType,
                                   Asset::AssetHandle& inOutHandle);

  /**
   * @brief Accepts `"KANVERSE_ASSET_HANDLE"` prefab drops onto the ViewportPanel.
   *
   * @return true if a `.kanprefab` was dropped and instantiated.
   */
  bool accept_viewport_prefab_drop(ECS::Registry& registry,
                                   ECS::SceneGraph& sceneGraph);

  /**
   * @brief Returns the opaque `id<MTLTexture>` pointer for a loaded Texture2D handle.
   */
  [[nodiscard]] void* get_metal_texture(Asset::AssetHandle handle) const;

  /**
   * @brief Returns direct access to the owned AssetRegistry.
   */
  [[nodiscard]] Asset::AssetRegistry& get_registry() noexcept {
    return m_registry;
  }

  /**
   * @brief Returns direct access to the owned AudioClipBank.
   */
  [[nodiscard]] Asset::AudioClipBank& get_audio_bank() noexcept {
    return m_audio_bank;
  }

  /**
   * @brief Returns direct access to the AssetBrowserPanel.
   */
  [[nodiscard]] AssetBrowserPanel& get_panel() noexcept {
    return m_panel;
  }

private:
  void register_default_loaders();
  void scan_assets_directory(const std::filesystem::path& assetsDir);

  /// Active asset metadata & async streaming registry.
  Asset::AssetRegistry m_registry{};

  /// Thread-safe decoded PCM audio clip bank.
  Asset::AudioClipBank m_audio_bank{};

  /// Dockable ImGui browser panel.
  AssetBrowserPanel m_panel{};

  /// Opaque `id<MTLDevice>` handle.
  void* m_mtl_device{nullptr};

  /// Opaque `id<MTLCommandQueue>` handle.
  void* m_mtl_command_queue{nullptr};

  /// Standing brand/fallback icon loaded from `IKan.png`.
  Asset::TextureLoadResult m_brand_icon{};

  /// Active project root directory.
  std::filesystem::path m_project_root{};

  /// Protects m_gpu_textures across main-thread upload and thumbnail lookup.
  mutable std::mutex m_texture_mutex;

  /// Loaded Metal textures keyed by AssetHandle.
  std::unordered_map<Asset::AssetHandle, Asset::TextureLoadResult> m_gpu_textures{};

  /// Tracked registered handles for lightweight telemetry counting.
  std::vector<Asset::AssetHandle> m_known_handles{};
};

} // namespace KanVerse::Kreator
