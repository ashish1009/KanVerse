/**
 * @file MeshPrimitives.hpp
 * @brief Procedural 3D mesh geometry generators (Cube, Sphere, Plane, Cylinder, Torus).
 *
 * Defines KanVerse::Renderer::Mesh::MeshData and MeshPrimitives for generating
 * indexed PNTT vertex buffers and bounding AABBs with zero external dependencies.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Renderer/VertexLayout.hpp>

#include <cstdint>
#include <vector>

namespace KanVerse::Renderer::Mesh {

/**
 * @struct MeshData
 * @brief CPU-side indexed PNTT mesh payload and tight bounding box.
 */
struct MeshData {
  /// Interleaved PNTT vertices.
  std::vector<Vertex> vertices;

  /// 32-bit triangle list indices (counter-clockwise front faces).
  std::vector<std::uint32_t> indices;

  /// Tight local-space axis-aligned bounding box.
  Math::AABB aabb{};
};

/**
 * @class MeshPrimitives
 * @brief Static factory generating standard procedural 3D primitives.
 */
class MeshPrimitives final {
public:
  MeshPrimitives() = delete;

  /**
   * @brief Generates a 24-vertex UV-mapped cube centered at the origin.
   *
   * @param size Edge length of the cube in meters (default 1.0f).
   * @return Indexed MeshData for the cube.
   */
  [[nodiscard]] static MeshData create_cube(float size = 1.0f);

  /**
   * @brief Generates a UV-sphere with smooth normals and tangents.
   *
   * @param radius Sphere radius in meters (default 0.5f).
   * @param segments Longitudinal slice count (default 32).
   * @param rings Latitudinal stack count (default 16).
   * @return Indexed MeshData for the sphere.
   */
  [[nodiscard]] static MeshData create_sphere(float radius = 0.5f,
                                              std::uint32_t segments = 32,
                                              std::uint32_t rings = 16);

  /**
   * @brief Generates a subdivided horizontal XZ plane centered at the origin.
   *
   * @param width Total width along X in meters (default 10.0f).
   * @param depth Total depth along Z in meters (default 10.0f).
   * @param subdivisions_x Grid divisions along X (default 10).
   * @param subdivisions_z Grid divisions along Z (default 10).
   * @return Indexed MeshData for the plane.
   */
  [[nodiscard]] static MeshData create_plane(float width = 10.0f,
                                             float depth = 10.0f,
                                             std::uint32_t subdivisions_x = 10,
                                             std::uint32_t subdivisions_z = 10);

  /**
   * @brief Generates a capped cylinder aligned along the Y axis.
   *
   * @param radius Cylinder radius in meters (default 0.5f).
   * @param height Cylinder height along Y in meters (default 1.0f).
   * @param segments Radial slice count (default 32).
   * @return Indexed MeshData for the cylinder.
   */
  [[nodiscard]] static MeshData create_cylinder(float radius = 0.5f,
                                                float height = 1.0f,
                                                std::uint32_t segments = 32);

  /**
   * @brief Generates a 3D torus in the XZ plane around the Y axis.
   *
   * @param major_radius Distance from center to tube center (default 0.8f).
   * @param minor_radius Tube cross-section radius (default 0.2f).
   * @param segments Major ring segment count (default 32).
   * @param rings Minor tube ring count (default 16).
   * @return Indexed MeshData for the torus.
   */
  [[nodiscard]] static MeshData create_torus(float major_radius = 0.8f,
                                             float minor_radius = 0.2f,
                                             std::uint32_t segments = 32,
                                             std::uint32_t rings = 16);
};

} // namespace KanVerse::Renderer::Mesh
