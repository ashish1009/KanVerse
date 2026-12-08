/**
 * @file MeshLoader.cpp
 * @brief Implementation of KanVerse::Renderer::Mesh::MeshLoader (.obj parser).
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Math/MathCommon.hpp>
#include <KanVerse/Renderer/Mesh/MeshLoader.hpp>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace KanVerse::Renderer::Mesh {

namespace {

[[nodiscard]] std::int32_t parse_obj_index(std::string_view token,
                                           std::size_t count) noexcept {
  if (token.empty()) {
    return -1;
  }

  std::int32_t raw{0};
  const auto [ptr, ec] = std::from_chars(token.data(), token.data() + token.size(), raw);
  if (ec != std::errc{} || ptr != token.data() + token.size() || raw == 0) {
    return -1;
  }

  if (raw > 0) {
    const std::size_t idx = static_cast<std::size_t>(raw - 1);
    return (idx < count) ? static_cast<std::int32_t>(idx) : -1;
  }

  const std::int64_t resolved = static_cast<std::int64_t>(count) + raw;
  return (resolved >= 0 && static_cast<std::size_t>(resolved) < count)
    ? static_cast<std::int32_t>(resolved)
    : -1;
}

[[nodiscard]] Vertex build_vertex(std::string_view face_token,
                                  const std::vector<Math::Vec3>& positions,
                                  const std::vector<Math::Vec2>& uvs,
                                  const std::vector<Math::Vec3>& normals) noexcept {
  Vertex v{};
  const std::size_t slash1 = face_token.find('/');
  const std::string_view pos_str = (slash1 == std::string_view::npos)
    ? face_token
    : face_token.substr(0, slash1);

  const std::int32_t pos_idx = parse_obj_index(pos_str, positions.size());
  if (pos_idx >= 0) {
    v.position = positions[static_cast<std::size_t>(pos_idx)];
  }

  if (slash1 != std::string_view::npos) {
    const std::size_t slash2 = face_token.find('/', slash1 + 1U);
    const std::string_view uv_str = (slash2 == std::string_view::npos)
      ? face_token.substr(slash1 + 1U)
      : face_token.substr(slash1 + 1U, slash2 - slash1 - 1U);

    const std::int32_t uv_idx = parse_obj_index(uv_str, uvs.size());
    if (uv_idx >= 0) {
      v.uv = uvs[static_cast<std::size_t>(uv_idx)];
    }

    if (slash2 != std::string_view::npos) {
      const std::string_view norm_str = face_token.substr(slash2 + 1U);
      const std::int32_t norm_idx = parse_obj_index(norm_str, normals.size());
      if (norm_idx >= 0) {
        v.normal = normals[static_cast<std::size_t>(norm_idx)].normalized();
      }
    }
  }

  return v;
}

void compute_bounds_and_tangents(MeshData& data) noexcept {
  if (data.vertices.empty()) {
    return;
  }

  Math::Vec3 min_pt{
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max(),
    std::numeric_limits<float>::max()
  };
  Math::Vec3 max_pt{
    std::numeric_limits<float>::lowest(),
    std::numeric_limits<float>::lowest(),
    std::numeric_limits<float>::lowest()
  };

  for (Vertex& v : data.vertices) {
    min_pt.x = std::min(min_pt.x, v.position.x);
    min_pt.y = std::min(min_pt.y, v.position.y);
    min_pt.z = std::min(min_pt.z, v.position.z);

    max_pt.x = std::max(max_pt.x, v.position.x);
    max_pt.y = std::max(max_pt.y, v.position.y);
    max_pt.z = std::max(max_pt.z, v.position.z);

    const Math::Vec3 n = v.normal.normalized();
    const Math::Vec3 fallback = (std::abs(n.y) < 0.99f)
      ? Math::Vec3::up()
      : Math::Vec3::right();
    v.tangent = Math::Vec3::cross(fallback, n).normalized();
  }

  data.aabb = Math::AABB{min_pt, max_pt};
}

} // namespace

MeshData MeshLoader::load_obj_data(const std::filesystem::path& file_path) {
  std::ifstream file(file_path);
  if (!file.is_open()) {
    KV_LOG_WARN("MeshLoader: Failed to open '{}'. Falling back to procedural cube.",
                file_path.string());
    return MeshPrimitives::create_cube(1.0f);
  }

  std::vector<Math::Vec3> positions;
  std::vector<Math::Vec2> uvs;
  std::vector<Math::Vec3> normals;

  MeshData data;
  std::unordered_map<Vertex, std::uint32_t> unique_vertices;

  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }

    std::istringstream iss(line);
    std::string prefix;
    iss >> prefix;

    if (prefix == "v") {
      float x{0.0f}, y{0.0f}, z{0.0f};
      iss >> x >> y >> z;
      positions.emplace_back(x, y, z);
    } else if (prefix == "vt") {
      float u{0.0f}, v{0.0f};
      iss >> u >> v;
      uvs.emplace_back(u, 1.0f - v);
    } else if (prefix == "vn") {
      float nx{0.0f}, ny{0.0f}, nz{0.0f};
      iss >> nx >> ny >> nz;
      normals.emplace_back(nx, ny, nz);
    } else if (prefix == "f") {
      std::vector<std::uint32_t> face_indices;
      std::string token;
      while (iss >> token) {
        const Vertex vertex = build_vertex(token, positions, uvs, normals);
        const auto [it, inserted] = unique_vertices.emplace(
          vertex,
          static_cast<std::uint32_t>(data.vertices.size()));
        if (inserted) {
          data.vertices.push_back(vertex);
        }
        face_indices.push_back(it->second);
      }

      // Fan triangulation for triangles and convex polygons.
      for (std::size_t i = 1; i + 1 < face_indices.size(); ++i) {
        data.indices.push_back(face_indices[0]);
        data.indices.push_back(face_indices[i]);
        data.indices.push_back(face_indices[i + 1]);
      }
    }
  }

  if (data.vertices.empty() || data.indices.empty()) {
    KV_LOG_WARN("MeshLoader: '{}' contained no valid geometry. Falling back to cube.",
                file_path.string());
    return MeshPrimitives::create_cube(1.0f);
  }

  compute_bounds_and_tangents(data);
  KV_LOG_INFO("MeshLoader: Loaded '{}' ({} vertices, {} tris).",
              file_path.string(),
              data.vertices.size(),
              data.indices.size() / 3U);
  return data;
}

std::shared_ptr<Mesh> MeshLoader::load_obj(Metal::MetalDevice& device,
                                           const std::filesystem::path& file_path) {
  return Mesh::create_from_data(device, load_obj_data(file_path));
}

} // namespace KanVerse::Renderer::Mesh
