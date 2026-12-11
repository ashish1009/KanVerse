/**
 * @file SceneGraph.hpp
 * @brief Hierarchical parent-child scene graph and dirty-flag transform solver.
 *
 * Defines KanVerse::ECS::SceneGraph, managing intrusive RelationshipComponent
 * links with cycle-detection guards, optional world-space reparenting, and
 * top-down hierarchical world matrix evaluation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/Registry.hpp>
#include <KanVerse/Math/Mat4x4.hpp>

#include <cstddef>
#include <vector>

namespace KanVerse::ECS {

/**
 * @class SceneGraph
 * @brief Manages parent-child entity hierarchies and hierarchical transform solving.
 */
class SceneGraph final {
public:
  /**
   * @brief Constructs a SceneGraph operating on the provided ECS Registry.
   *
   * @param registry Host Registry owning entity components.
   */
  explicit SceneGraph(Registry& registry) noexcept;

  /**
   * @brief Attaches `child` under `parent` (or detaches if parent == k_null_entity).
   *
   * Guards against self-parenting and cyclic ancestry loops.
   *
   * @param child Entity to attach.
   * @param parent New parent entity, or k_null_entity to make child a root.
   * @param preserve_world_transform If true, recomputes child's local transform
   *        so its world-space pose remains unchanged under the new parent.
   */
  void set_parent(EntityID child,
                  EntityID parent,
                  bool preserve_world_transform = false);

  /**
   * @brief Detaches `child` from its current parent, promoting it to a root.
   *
   * @param child Entity to detach.
   * @param preserve_world_transform If true, promotes world transform to local.
   */
  void remove_parent(EntityID child, bool preserve_world_transform = false);

  /**
   * @brief Checks whether `entity` is a descendant of `potential_ancestor`.
   *
   * @param entity Candidate descendant EntityID.
   * @param potential_ancestor Candidate ancestor EntityID.
   * @return true if walking up `entity`'s parent chain reaches `potential_ancestor`.
   */
  [[nodiscard]] bool is_descendant_of(EntityID entity,
                                      EntityID potential_ancestor) const;

  /**
   * @brief Collects all direct children of `parent` in sibling list order.
   *
   * @param parent Parent EntityID.
   * @return Vector of direct child EntityIDs.
   */
  [[nodiscard]] std::vector<EntityID> get_children(EntityID parent) const;

  /**
   * @brief Evaluates dirty local and world transforms across the scene hierarchy.
   */
  void update_transforms();

  /**
   * @brief Returns the number of dirty transforms recomputed in the last pass.
   *
   * @return Count of updated TransformComponents.
   */
  [[nodiscard]] std::size_t get_last_recomputed_count() const noexcept {
    return m_last_recomputed_count;
  }

private:
  void detach_from_parent(EntityID child);

  void update_subtree(EntityID entity,
                      const Math::Mat4x4& parent_world,
                      bool parent_dirty,
                      std::size_t& recomputed_count);

  /// Non-owning reference to the host Registry.
  Registry& m_registry;

  /// Number of transforms recomputed during the most recent update_transforms().
  std::size_t m_last_recomputed_count{0};
};

} // namespace KanVerse::ECS
