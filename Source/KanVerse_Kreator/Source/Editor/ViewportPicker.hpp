/**
 * @file ViewportPicker.hpp
 * @brief Screen-to-world ray casting, AABB/triangle intersection, and entity selection.
 *
 * Defines Ray, RayHit, PickableMeshView, SelectionManager, and ViewportPicker
 * under KanVerse::Kreator for accurate 3D viewport entity picking and
 * single/multi-entity selection tracking.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/Math/Geometry.hpp>
#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Vec2.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>
#include <KanVerse/Renderer/VertexLayout.hpp>

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace KanVerse::Kreator {

/**
 * @struct Ray
 * @brief 3D picking ray defined by an origin and direction vector.
 */
struct Ray {
  /// Ray origin in world or local space.
  Math::Vec3 origin{Math::Vec3::zero()};

  /// Ray direction vector (unit-length in world space).
  Math::Vec3 direction{Math::Vec3::forward()};
};

/**
 * @struct RayHit
 * @brief Result of a successful entity ray-picking query.
 */
struct RayHit {
  /// Closest intersected entity handle.
  ECS::Entity entity{};

  /// Distance along the world-space ray from origin to hit_point.
  float distance{0.0f};

  /// World-space intersection point.
  Math::Vec3 hit_point{Math::Vec3::zero()};
};

/**
 * @struct PickableMeshView
 * @brief Non-owning CPU-side mesh geometry view used for narrow-phase ray picking.
 */
struct PickableMeshView {
  /// Local-space tight bounding box.
  Math::AABB local_aabb{
    Math::Vec3{-0.5f, -0.5f, -0.5f},
    Math::Vec3{0.5f, 0.5f, 0.5f}
  };

  /// Optional non-owning span of PNTT vertices for narrow-phase triangle tests.
  std::span<const Renderer::Vertex> vertices{};

  /// Optional non-owning span of 32-bit triangle indices.
  std::span<const std::uint32_t> indices{};
};

/**
 * @class SelectionManager
 * @brief Tracks single and multi-selected ECS entities across editor panels.
 */
class SelectionManager final {
public:
  /**
   * @brief Updates the active selection list.
   *
   * Single-select clears previous selections and selects `entity` (or clears
   * selection if `entity` is invalid). Multi-select (`Shift`/`Cmd`) toggles
   * `entity` in or out of the selection list.
   *
   * @param entity Target entity handle (may be invalid/null to clear).
   * @param multi_select True to toggle membership instead of replacing selection.
   */
  void select(ECS::Entity entity, bool multi_select = false);

  /**
   * @brief Queries whether an entity ID is currently selected.
   *
   * @param id Target EntityID.
   * @return true if present in the selection list.
   */
  [[nodiscard]] bool is_selected(ECS::EntityID id) const noexcept;

  /**
   * @brief Queries whether an Entity handle is currently selected.
   *
   * @param entity Target Entity handle.
   * @return true if valid and present in the selection list.
   */
  [[nodiscard]] bool is_selected(ECS::Entity entity) const noexcept;

  /**
   * @brief Returns the primary (most recently selected) entity, or null Entity.
   *
   * @return Primary selected Entity handle.
   */
  [[nodiscard]] ECS::Entity get_primary_selection() const noexcept;

  /**
   * @brief Returns all currently selected entities.
   *
   * @return Const reference to the selected entity vector.
   */
  [[nodiscard]] const std::vector<ECS::Entity>& get_selected_entities() const noexcept {
    return m_selected_entities;
  }

  /**
   * @brief Clears all active selections.
   */
  void clear_selection() noexcept;

private:
  /// Ordered list of currently selected entities (back() is primary selection).
  std::vector<ECS::Entity> m_selected_entities;
};

/**
 * @class ViewportPicker
 * @brief Static ray-casting and broad/narrow-phase entity picking utilities.
 */
class ViewportPicker final {
public:
  /// Callback resolving optional CPU-side mesh geometry for a MeshRendererComponent.
  using MeshLookupFn = std::function<std::optional<PickableMeshView>(
    const ECS::MeshRendererComponent&)>;

  ViewportPicker() = delete;

  /**
   * @brief Unprojects a 2D viewport screen coordinate into a world-space Ray.
   *
   * @param mouse_pos Mouse position in screen/ImGui coordinates.
   * @param viewport_origin Top-left screen origin of the rendered viewport image.
   * @param viewport_size Rendered viewport image dimensions in points.
   * @param camera Active Camera providing the projection matrix.
   * @param view_matrix Active camera column-major view matrix.
   * @return Normalized world-space Ray originating at the near clip plane.
   */
  [[nodiscard]] static Ray screen_to_world_ray(
    const Math::Vec2& mouse_pos,
    const Math::Vec2& viewport_origin,
    const Math::Vec2& viewport_size,
    const Renderer::Camera::Camera& camera,
    const Math::Mat4x4& view_matrix = Math::Mat4x4::identity()) noexcept;

  /**
   * @brief Unprojects a 2D viewport screen coordinate using explicit matrices.
   *
   * @param mouse_pos Mouse position in screen/ImGui coordinates.
   * @param viewport_origin Top-left screen origin of the rendered viewport image.
   * @param viewport_size Rendered viewport image dimensions in points.
   * @param view_matrix Active camera column-major view matrix.
   * @param projection_matrix Active camera column-major projection matrix.
   * @return Normalized world-space Ray originating at the near clip plane.
   */
  [[nodiscard]] static Ray screen_to_world_ray(
    const Math::Vec2& mouse_pos,
    const Math::Vec2& viewport_origin,
    const Math::Vec2& viewport_size,
    const Math::Mat4x4& view_matrix,
    const Math::Mat4x4& projection_matrix) noexcept;

  /**
   * @brief Tests ray-AABB intersection using the branchless slab clipping method.
   *
   * @param ray Query ray.
   * @param min_bounds Minimum corner of the AABB.
   * @param max_bounds Maximum corner of the AABB.
   * @param out_t Receives the nearest non-negative hit distance along the ray.
   * @return true if the ray intersects the AABB at t >= 0.
   */
  [[nodiscard]] static bool intersect_aabb(const Ray& ray,
                                           const Math::Vec3& min_bounds,
                                           const Math::Vec3& max_bounds,
                                           float& out_t) noexcept;

  /**
   * @brief Tests ray-triangle intersection using the Möller–Trumbore algorithm.
   *
   * @param ray Query ray (direction need not be unit-length for local-space tests).
   * @param v0 First triangle vertex.
   * @param v1 Second triangle vertex.
   * @param v2 Third triangle vertex.
   * @param out_t Receives the intersection parameter t >= 0 along the ray.
   * @return true if the ray intersects the triangle in front of ray.origin.
   */
  [[nodiscard]] static bool intersect_triangle(const Ray& ray,
                                               const Math::Vec3& v0,
                                               const Math::Vec3& v1,
                                               const Math::Vec3& v2,
                                               float& out_t) noexcept;

  /**
   * @brief Picks the closest visible renderable entity intersected by a world ray.
   *
   * Performs broad-phase world-AABB culling sorted by hit distance followed by
   * narrow-phase local-space ray-triangle testing when CPU mesh data is provided
   * (falling back to AABB hit distance otherwise).
   *
   * @param ray Normalized world-space picking ray.
   * @param registry Active ECS Registry containing scene entities.
   * @param mesh_lookup Optional resolver returning PickableMeshView for a mesh.
   * @return Closest RayHit if any entity was hit, or std::nullopt.
   */
  [[nodiscard]] static std::optional<RayHit> pick_entity(
    const Ray& ray,
    ECS::Registry& registry,
    const MeshLookupFn& mesh_lookup = {});
};

} // namespace KanVerse::Kreator
