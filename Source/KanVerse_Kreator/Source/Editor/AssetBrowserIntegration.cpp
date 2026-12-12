/**
 * @file AssetBrowserIntegration.cpp
 * @brief Implementation of KanVerse::Kreator::AssetBrowserIntegration.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "AssetBrowserIntegration.hpp"

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Serialization/PrefabSerializer.hpp>
#include <KanVerse/Serialization/SceneSerializer.hpp>

#include <imgui.h>

#include <fstream>
#include <vector>

namespace KanVerse::Kreator {

namespace {

[[nodiscard]] bool read_binary_file(const std::filesystem::path& path,
                                    std::vector<std::byte>& outBytes) {
  std::ifstream ifs(path, std::ios::in | std::ios::binary | std::ios::ate);
  if (!ifs.is_open()) {
    return false;
  }
  const std::streamsize size = ifs.tellg();
  if (size <= 0) {
    return false;
  }
  outBytes.resize(static_cast<std::size_t>(size));
  ifs.seekg(0, std::ios::beg);
  return static_cast<bool>(ifs.read(reinterpret_cast<char*>(outBytes.data()), size));
}

} // namespace

AssetBrowserIntegration::~AssetBrowserIntegration() {
  shutdown();
}

void AssetBrowserIntegration::initialize(void* mtlDevice, void* mtlCommandQueue) {
  m_mtl_device = mtlDevice;
  m_mtl_command_queue = mtlCommandQueue;

  m_brand_icon = Asset::TextureLoader::load_from_file(
    m_mtl_device,
    m_mtl_command_queue,
    Asset::kInvalidAssetHandle,
    AssetBrowserPanel::kStandingLogoPath,
    Asset::TextureLoadOptions{false, true});
  m_panel.set_fallback_icon_texture(m_brand_icon.nativeTexture);

  register_default_loaders();

  m_panel.set_callbacks(
    nullptr,
    nullptr,
    [this](Asset::AssetHandle handle) -> void* {
      return get_metal_texture(handle);
    },
    nullptr);
}

void AssetBrowserIntegration::shutdown() {
  if (!m_project_root.empty()) {
    on_project_saved(m_project_root);
  }

  {
    std::lock_guard lock{m_texture_mutex};
    for (auto& [handle, tex] : m_gpu_textures) {
      Asset::TextureLoader::release_texture(tex.nativeTexture);
      tex.nativeTexture = nullptr;
    }
    m_gpu_textures.clear();
  }

  if (m_brand_icon.nativeTexture != nullptr) {
    Asset::TextureLoader::release_texture(m_brand_icon.nativeTexture);
    m_brand_icon.nativeTexture = nullptr;
  }
  m_panel.set_fallback_icon_texture(nullptr);

  m_audio_bank.Clear();
  m_registry.Clear();
  m_known_handles.clear();
}

void AssetBrowserIntegration::register_default_loaders() {
  m_registry.RegisterLoader(
    Asset::AssetType::Texture2D,
    [](const Asset::AssetMetadata& /*meta*/,
       const std::filesystem::path& resolvedPath,
       std::vector<std::byte>& outCpuPayload,
       std::uint64_t& outDecodedBytes) -> bool {
      if (!read_binary_file(resolvedPath, outCpuPayload)) {
        return false;
      }
      outDecodedBytes = static_cast<std::uint64_t>(outCpuPayload.size());
      return true;
    },
    [this](const Asset::AssetMetadata& meta,
           std::vector<std::byte>&& cpuPayload) -> bool {
      Asset::TextureLoadResult result = Asset::TextureLoader::load_from_memory(
        m_mtl_device,
        m_mtl_command_queue,
        meta.handle,
        cpuPayload,
        Asset::TextureLoadOptions{true, true});
      if (result.nativeTexture == nullptr) {
        return false;
      }
      std::lock_guard lock{m_texture_mutex};
      if (const auto it = m_gpu_textures.find(meta.handle); it != m_gpu_textures.end()) {
        Asset::TextureLoader::release_texture(it->second.nativeTexture);
      }
      m_gpu_textures[meta.handle] = result;
      return !result.usedFallback;
    });

  m_registry.RegisterLoader(
    Asset::AssetType::AudioClip,
    [this](const Asset::AssetMetadata& meta,
           const std::filesystem::path& resolvedPath,
           std::vector<std::byte>& /*outCpuPayload*/,
           std::uint64_t& outDecodedBytes) -> bool {
      if (!m_audio_bank.LoadFromFile(meta.handle, resolvedPath)) {
        return false;
      }
      if (const auto clip = m_audio_bank.GetClip(meta.handle)) {
        outDecodedBytes = clip->byteSize;
      }
      return true;
    },
    nullptr);

  m_registry.RegisterEvictionHook(
    Asset::AssetType::Texture2D,
    [this](const Asset::AssetMetadata& meta) {
      std::lock_guard lock{m_texture_mutex};
      if (const auto it = m_gpu_textures.find(meta.handle); it != m_gpu_textures.end()) {
        Asset::TextureLoader::release_texture(it->second.nativeTexture);
        m_gpu_textures.erase(it);
      }
    });

  m_registry.RegisterEvictionHook(
    Asset::AssetType::AudioClip,
    [this](const Asset::AssetMetadata& meta) {
      m_audio_bank.UnloadClip(meta.handle);
    });
}

void AssetBrowserIntegration::on_project_opened(
  const std::filesystem::path& projectRoot,
  Serialization::ProjectConfig* outProjectConfig) {
  m_project_root = projectRoot;
  m_registry.SetProjectRoot(projectRoot);

  if (outProjectConfig != nullptr) {
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(projectRoot, ec)) {
      if (entry.is_regular_file(ec) && entry.path().extension() == ".kanproj") {
        (void)Serialization::load_project(entry.path(), *outProjectConfig);
        break;
      }
    }
  }

  const std::filesystem::path metaPath = projectRoot / "assets.kanmeta";
  (void)m_registry.LoadManifest(metaPath);

  const std::filesystem::path cacheDir = projectRoot / ".kancache";
  (void)m_registry.ReadCacheIndex(cacheDir);

  std::filesystem::path assetsDir = projectRoot / "Assets";
  std::error_code ec;
  if (!std::filesystem::exists(assetsDir, ec) &&
      std::filesystem::exists(projectRoot / "assets", ec)) {
    assetsDir = projectRoot / "assets";
  }

  m_panel.set_assets_root(assetsDir);
  if (std::filesystem::exists(assetsDir, ec)) {
    scan_assets_directory(assetsDir);
  }
}

void AssetBrowserIntegration::scan_assets_directory(const std::filesystem::path& assetsDir) {
  m_known_handles.clear();
  std::error_code ec;
  for (const auto& entry : std::filesystem::recursive_directory_iterator(assetsDir, ec)) {
    if (!entry.is_regular_file(ec)) {
      continue;
    }
    const std::string name = entry.path().filename().string();
    if (name.empty() || name[0] == '.' || name == "assets.kanmeta") {
      continue;
    }
    const Asset::AssetType type = AssetBrowserPanel::infer_asset_type(entry.path());
    const Asset::AssetHandle handle =
      m_registry.RegisterAsset(entry.path().generic_string(), type, false);
    if (handle != Asset::kInvalidAssetHandle) {
      m_known_handles.push_back(handle);
    }
  }
}

void AssetBrowserIntegration::on_project_saved(const std::filesystem::path& projectRoot) {
  if (projectRoot.empty()) {
    return;
  }
  (void)m_registry.SaveManifest(projectRoot / "assets.kanmeta");
  (void)m_registry.WriteCacheIndex(projectRoot / ".kancache");
}

void AssetBrowserIntegration::on_update() {
  (void)m_registry.ProcessMainThreadUploads(4U);
  (void)m_registry.EvictIfNeeded();
}

void AssetBrowserIntegration::on_imgui_render() {
  m_panel.on_imgui_render(m_registry, get_cache_telemetry());
}

AssetCacheTelemetry AssetBrowserIntegration::get_cache_telemetry() const {
  AssetCacheTelemetry telemetry{};
  telemetry.currentBytes = m_registry.GetCurrentBytes();
  telemetry.budgetBytes = m_registry.GetMemoryBudgetBytes();
  telemetry.registeredCount = m_known_handles.size();

  std::size_t loaded{0U};
  for (const Asset::AssetHandle handle : m_known_handles) {
    if (m_registry.GetState(handle) == Asset::AssetState::Loaded) {
      ++loaded;
    }
  }
  telemetry.loadedCount = loaded;
  return telemetry;
}

bool AssetBrowserIntegration::open_scene(const std::filesystem::path& scenePath,
                                         ECS::Registry& registry,
                                         ECS::SceneGraph& sceneGraph) {
  (void)sceneGraph;
  const Serialization::SerializationResult res =
    Serialization::load_scene(scenePath, registry, m_project_root);
  if (!res.success) {
    KV_LOG_ERROR("AssetBrowserIntegration::open_scene failed: {}", res.error_message);
  }
  return res.success;
}

bool AssetBrowserIntegration::spawn_prefab(const std::filesystem::path& prefabPath,
                                           ECS::Registry& registry,
                                           ECS::SceneGraph& sceneGraph) {
  (void)sceneGraph;
  ECS::EntityID rootEntity{ECS::k_null_entity};
  const Serialization::SerializationResult res =
    Serialization::instantiate_prefab(prefabPath, registry, rootEntity, m_project_root);
  if (!res.success) {
    KV_LOG_ERROR("AssetBrowserIntegration::spawn_prefab failed: {}", res.error_message);
  }
  return res.success;
}

bool AssetBrowserIntegration::accept_inspector_asset_drop(
  Asset::AssetType expectedType,
  Asset::AssetHandle& inOutHandle) {
  if (!ImGui::BeginDragDropTarget()) {
    return false;
  }
  bool accepted{false};
  if (const ImGuiPayload* payload =
        ImGui::AcceptDragDropPayload(AssetBrowserPanel::kDragPayloadType)) {
    if (payload->DataSize == sizeof(AssetDragPayload)) {
      const auto* dropped = static_cast<const AssetDragPayload*>(payload->Data);
      if (dropped->type == expectedType &&
          dropped->handle != Asset::kInvalidAssetHandle) {
        inOutHandle = dropped->handle;
        m_registry.TouchAsset(inOutHandle);
        accepted = true;
      }
    }
  }
  ImGui::EndDragDropTarget();
  return accepted;
}

bool AssetBrowserIntegration::accept_viewport_prefab_drop(
  ECS::Registry& registry,
  ECS::SceneGraph& sceneGraph) {
  if (!ImGui::BeginDragDropTarget()) {
    return false;
  }
  bool spawned{false};
  if (const ImGuiPayload* payload =
        ImGui::AcceptDragDropPayload(AssetBrowserPanel::kDragPayloadType)) {
    if (payload->DataSize == sizeof(AssetDragPayload)) {
      const auto* dropped = static_cast<const AssetDragPayload*>(payload->Data);
      if (dropped->type == Asset::AssetType::Prefab) {
        if (const auto metaOpt = m_registry.GetMetadata(dropped->handle)) {
          const std::filesystem::path diskPath =
            m_registry.ResolveDiskPath(metaOpt->virtualPath);
          spawned = spawn_prefab(diskPath, registry, sceneGraph);
        }
      }
    }
  }
  ImGui::EndDragDropTarget();
  return spawned;
}

void* AssetBrowserIntegration::get_metal_texture(Asset::AssetHandle handle) const {
  std::lock_guard lock{m_texture_mutex};
  const auto it = m_gpu_textures.find(handle);
  return (it != m_gpu_textures.end()) ? it->second.nativeTexture : nullptr;
}

} // namespace KanVerse::Kreator
