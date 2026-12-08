/**
 * @file Mesh.hpp
 * @brief GPU-resident 3D Mesh abstraction owning vertex/index MetalBuffers.
 *
 * Defines KanVerse::Renderer::Mesh::Mesh encapsulating shared GPU vertex and
 * 32-bit index buffers, index count, and local-space AABB bounds.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Renderer/Mesh/MeshPrimitives.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalDevice.hpp>

#include <cstdint>
#include <memory>

namespace KanVerse::Renderer::Mesh {

/**
 * @class Mesh
 * @brief GPU-uploaded indexed PNTT mesh with local-space bounding volume.
 */
class Mesh final {
public:
  /**
   * @brief Uploads CPU-side MeshData into Metal vertex and index buffers.
   *
   * @param device Initialized MetalDevice.
   * @param data CPU-side MeshData containing vertices, indices, and AABB.
   */
  Mesh(Metal::MetalDevice& device, const MeshData& data);

  /**
   * @brief Creates a shared Mesh uploaded from CPU-side MeshData.
   *
   * @param device Initialized MetalDevice.
   * @param data CPU-side MeshData.
   * @return Shared pointer to the created Mesh.
   */
  [[nodiscard]] static std::shared_ptr<Mesh> create_from_data(
    Metal::MetalDevice& device,
    const MeshData& data);

  /**
   * @brief Returns the GPU vertex buffer.
   *
   * @return Shared pointer to vertex MetalBuffer.
   */
  [[nodiscard]] const std::shared_ptr<Metal::MetalBuffer>& get_vertex_buffer() const noexcept;

  /**
   * @brief Returns the GPU 32-bit index buffer.
   *
   * @return Shared pointer to index MetalBuffer.
   */
  [[nodiscard]] const std::shared_ptr<Metal::MetalBuffer>& get_index_buffer() const noexcept;

  /**
   * @brief Returns the number of indices stored in the index buffer.
   *
   * @return Total 32-bit index count.
   */
  [[nodiscard]] std::uint32_t get_index_count() const noexcept;

  /**
   * @brief Returns the local-space axis-aligned bounding box of this mesh.
   *
   * @return Const reference to Math::AABB.
   */
  [[nodiscard]] const Math::AABB& get_aabb() const noexcept;

  /**
   * @brief Checks whether both GPU buffers are valid and non-empty.
   *
   * @return true if ready for draw submission.
   */
  [[nodiscard]] bool is_valid() const noexcept;

private:
  /// GPU vertex buffer storing interleaved PNTT Vertex structs.
  std::shared_ptr<Metal::MetalBuffer> m_vertex_buffer;

  /// GPU index buffer storing 32-bit uint32_t triangle indices.
  std::shared_ptr<Metal::MetalBuffer> m_index_buffer;

  /// Number of triangle indices in m_index_buffer.
  std::uint32_t m_index_count{0};

  /// Local-space bounding box.
  Math::AABB m_aabb{};
};

} // namespace KanVerse::Renderer::Mesh
