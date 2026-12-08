/**
 * @file RelationshipComponent.hpp
 * @brief Intrusive linked-tree hierarchy component for ECS parent-child graphs.
 *
 * Defines KanVerse::ECS::RelationshipComponent storing parent, first-child,
 * and doubly-linked sibling EntityIDs for zero-allocation hierarchy traversal.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>

#include <cstddef>

namespace KanVerse::ECS {

/**
 * @struct RelationshipComponent
 * @brief Intrusive tree links representing an entity's position in a SceneGraph.
 */
struct RelationshipComponent {
  /// Parent EntityID, or k_null_entity if this entity is a scene root.
  EntityID parent{k_null_entity};

  /// Head of the intrusive child linked list, or k_null_entity if leaf.
  EntityID first_child{k_null_entity};

  /// Previous sibling under the same parent, or k_null_entity if first child.
  EntityID prev_sibling{k_null_entity};

  /// Next sibling under the same parent, or k_null_entity if last child.
  EntityID next_sibling{k_null_entity};

  /// Total number of direct children attached to this entity.
  std::size_t children_count{0};

  /**
   * @brief Checks whether this entity currently has any attached children.
   *
   * @return true if first_child != k_null_entity.
   */
  [[nodiscard]] constexpr bool has_children() const noexcept {
    return first_child != k_null_entity;
  }

  /**
   * @brief Checks whether this entity is attached to a parent entity.
   *
   * @return true if parent != k_null_entity.
   */
  [[nodiscard]] constexpr bool has_parent() const noexcept {
    return parent != k_null_entity;
  }
};

} // namespace KanVerse::ECS
