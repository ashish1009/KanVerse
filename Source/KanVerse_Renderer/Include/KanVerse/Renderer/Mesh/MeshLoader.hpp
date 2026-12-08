/**
 * @file MeshLoader.hpp
 * @brief Wavefront .obj mesh parser with vertex deduplication and fallback.
 *
 * Defines KanVerse::Renderer::Mesh::MeshLoader for loading .obj files into
 * CPU MeshData or GPU Mesh instances with zero external dependencies.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Renderer/Mesh/Mesh.hpp>
#include <KanVerse/Renderer/Mesh/MeshPrimitives.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <filesystem>
#include <memory>

namespace KanVerse::Renderer::Mesh {

/**
 * @class MeshLoader
 * @brief Static parser for Wavefront .obj geometry into MeshData / Mesh.
 */
class MeshLoader final {
public:
  MeshLoader() = delete;

  /**
   * @brief Parses a Wavefront .obj file into deduplicated MeshData.
   *
   * Falls back to a procedural unit cube if the file is missing or malformed.
   *
   * @param file_path Path to the .obj file.
   * @return Parsed MeshData (or fallback cube on error).
   */
  [[nodiscard]] static MeshData load_obj_data(const std::filesystem::path& file_path);

  /**
   * @brief Loads a Wavefront .obj file and uploads it as a GPU Mesh.
   *
   * @param device Initialized MetalDevice.
   * @param file_path Path to the .obj file.
   * @return Shared pointer to the uploaded Mesh (or fallback cube on error).
   */
  [[nodiscard]] static std::shared_ptr<Mesh> load_obj(
    Metal::MetalDevice& device,
    const std::filesystem::path& file_path);
};

} // namespace KanVerse::Renderer::Mesh
