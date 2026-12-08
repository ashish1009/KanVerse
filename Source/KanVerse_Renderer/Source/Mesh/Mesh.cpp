/**
 * @file Mesh.cpp
 * @brief Implementation of KanVerse::Renderer::Mesh::Mesh.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Renderer/Mesh/Mesh.hpp>

namespace KanVerse::Renderer::Mesh {

Mesh::Mesh(Metal::MetalDevice& device, const MeshData& data)
  : m_index_count(static_cast<std::uint32_t>(data.indices.size()))
  , m_aabb(data.aabb) {
  if (data.vertices.empty() || data.indices.empty()) {
    KV_LOG_WARN("Mesh constructed from empty MeshData.");
    return;
  }

  m_vertex_buffer = std::make_shared<Metal::MetalBuffer>(
    device,
    data.vertices.data(),
    data.vertices.size() * sizeof(Vertex),
    Metal::BufferType::Vertex);

  m_index_buffer = std::make_shared<Metal::MetalBuffer>(
    device,
    data.indices.data(),
    data.indices.size() * sizeof(std::uint32_t),
    Metal::BufferType::Index);
}

std::shared_ptr<Mesh> Mesh::create_from_data(Metal::MetalDevice& device,
                                             const MeshData& data) {
  return std::make_shared<Mesh>(device, data);
}

const std::shared_ptr<Metal::MetalBuffer>& Mesh::get_vertex_buffer() const noexcept {
  return m_vertex_buffer;
}

const std::shared_ptr<Metal::MetalBuffer>& Mesh::get_index_buffer() const noexcept {
  return m_index_buffer;
}

std::uint32_t Mesh::get_index_count() const noexcept {
  return m_index_count;
}

const Math::AABB& Mesh::get_aabb() const noexcept {
  return m_aabb;
}

bool Mesh::is_valid() const noexcept {
  return m_vertex_buffer != nullptr &&
         m_index_buffer != nullptr &&
         m_vertex_buffer->get_native_buffer() != nullptr &&
         m_index_buffer->get_native_buffer() != nullptr &&
         m_index_count > 0U;
}

} // namespace KanVerse::Renderer::Mesh
