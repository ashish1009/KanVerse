/**
 * @file SceneGraph.cpp
 * @brief Implementation of KanVerse::ECS::SceneGraph hierarchy & transform solver.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>

#include <cmath>

namespace KanVerse::ECS {

namespace {

[[nodiscard]] Math::Quat rotation_from_matrix_columns(const Math::Vec3& c0,
                                                      const Math::Vec3& c1,
                                                      const Math::Vec3& c2) noexcept {
  const float trace = c0.x + c1.y + c2.z;
  if (trace > 0.0f) {
    const float s = std::sqrt(trace + 1.0f) * 2.0f;
    return Math::Quat{
      (c1.z - c2.y) / s,
      (c2.x - c0.z) / s,
      (c0.y - c1.x) / s,
      0.25f * s
    }.normalized();
  }
  if (c0.x > c1.y && c0.x > c2.z) {
    const float s = std::sqrt(1.0f + c0.x - c1.y - c2.z) * 2.0f;
    return Math::Quat{
      0.25f * s,
      (c1.x + c0.y) / s,
      (c2.x + c0.z) / s,
      (c1.z - c2.y) / s
    }.normalized();
  }
  if (c1.y > c2.z) {
    const float s = std::sqrt(1.0f + c1.y - c0.x - c2.z) * 2.0f;
    return Math::Quat{
      (c1.x + c0.y) / s,
      0.25f * s,
      (c2.y + c1.z) / s,
      (c2.x - c0.z) / s
    }.normalized();
  }
  const float s = std::sqrt(1.0f + c2.z - c0.x - c1.y) * 2.0f;
  return Math::Quat{
    (c2.x + c0.z) / s,
    (c2.y + c1.z) / s,
    0.25f * s,
    (c0.y - c1.x) / s
  }.normalized();
}

void apply_local_matrix_to_transform(TransformComponent& transform,
                                     const Math::Mat4x4& local_mat) noexcept {
  const Math::Vec3 translation{local_mat.m[3][0], local_mat.m[3][1], local_mat.m[3][2]};
  const Math::Vec3 col0{local_mat.m[0][0], local_mat.m[0][1], local_mat.m[0][2]};
  const Math::Vec3 col1{local_mat.m[1][0], local_mat.m[1][1], local_mat.m[1][2]};
  const Math::Vec3 col2{local_mat.m[2][0], local_mat.m[2][1], local_mat.m[2][2]};

  const float sx = col0.length();
  const float sy = col1.length();
  const float sz = col2.length();

  const Math::Vec3 r0 = (sx > Math::EPSILON) ? (col0 / sx) : Math::Vec3::right();
  const Math::Vec3 r1 = (sy > Math::EPSILON) ? (col1 / sy) : Math::Vec3::up();
  const Math::Vec3 r2 = (sz > Math::EPSILON) ? (col2 / sz) : Math::Vec3::back();

  transform.translation = translation;
  transform.scale = Math::Vec3{sx, sy, sz};
  transform.rotation = rotation_from_matrix_columns(r0, r1, r2);
  transform.local_transform = local_mat;
  transform.is_dirty = true;
}

} // namespace

SceneGraph::SceneGraph(Registry& registry) noexcept
  : m_registry(registry) {
  KV_LOG_INFO("SceneGraph initialized.");
}

void SceneGraph::set_parent(EntityID child,
                            EntityID parent,
                            bool preserve_world_transform) {
  if (!m_registry.is_valid(child)) {
    KV_LOG_WARN("SceneGraph::set_parent ignored: invalid child entity.");
    return;
  }

  if (parent == k_null_entity) {
    remove_parent(child, preserve_world_transform);
    return;
  }

  if (!m_registry.is_valid(parent)) {
    KV_LOG_WARN("SceneGraph::set_parent ignored: invalid parent entity.");
    return;
  }

  if (child == parent) {
    KV_LOG_WARN("SceneGraph::set_parent aborted: cannot parent entity to itself.");
    return;
  }

  if (is_descendant_of(parent, child)) {
    KV_LOG_WARN("SceneGraph::set_parent aborted: cyclic hierarchy detected!");
    return;
  }

  if (!m_registry.has<RelationshipComponent>(child)) {
    m_registry.emplace<RelationshipComponent>(child);
  }
  if (!m_registry.has<RelationshipComponent>(parent)) {
    m_registry.emplace<RelationshipComponent>(parent);
  }

  if (m_registry.get<RelationshipComponent>(child).parent == parent) {
    return;
  }

  Math::Mat4x4 preserved_world = Math::Mat4x4::identity();
  Math::Mat4x4 parent_world = Math::Mat4x4::identity();
  if (preserve_world_transform &&
      m_registry.has<TransformComponent>(child) &&
      m_registry.has<TransformComponent>(parent)) {
    update_transforms();
    preserved_world = m_registry.get<TransformComponent>(child).world_transform;
    parent_world = m_registry.get<TransformComponent>(parent).world_transform;
  }

  detach_from_parent(child);

  auto& parent_rel = m_registry.get<RelationshipComponent>(parent);
  auto& child_rel = m_registry.get<RelationshipComponent>(child);

  child_rel.parent = parent;
  child_rel.prev_sibling = k_null_entity;
  child_rel.next_sibling = parent_rel.first_child;

  if (parent_rel.first_child != k_null_entity) {
    m_registry.get<RelationshipComponent>(parent_rel.first_child).prev_sibling = child;
  }

  parent_rel.first_child = child;
  ++parent_rel.children_count;

  if (m_registry.has<TransformComponent>(child)) {
    auto& child_transform = m_registry.get<TransformComponent>(child);
    if (preserve_world_transform && m_registry.has<TransformComponent>(parent)) {
      const Math::Mat4x4 new_local = parent_world.inverse() * preserved_world;
      apply_local_matrix_to_transform(child_transform, new_local);
    } else {
      child_transform.is_dirty = true;
    }
  }
}

void SceneGraph::remove_parent(EntityID child, bool preserve_world_transform) {
  if (!m_registry.is_valid(child) || !m_registry.has<RelationshipComponent>(child)) {
    return;
  }

  if (!m_registry.get<RelationshipComponent>(child).has_parent()) {
    return;
  }

  Math::Mat4x4 preserved_world = Math::Mat4x4::identity();
  if (preserve_world_transform && m_registry.has<TransformComponent>(child)) {
    update_transforms();
    preserved_world = m_registry.get<TransformComponent>(child).world_transform;
  }

  detach_from_parent(child);

  if (m_registry.has<TransformComponent>(child)) {
    auto& child_transform = m_registry.get<TransformComponent>(child);
    if (preserve_world_transform) {
      apply_local_matrix_to_transform(child_transform, preserved_world);
    } else {
      child_transform.is_dirty = true;
    }
  }
}

bool SceneGraph::is_descendant_of(EntityID entity,
                                  EntityID potential_ancestor) const {
  if (!m_registry.is_valid(entity) || !m_registry.is_valid(potential_ancestor)) {
    return false;
  }

  EntityID cursor = entity;
  while (cursor != k_null_entity && m_registry.has<RelationshipComponent>(cursor)) {
    const EntityID parent = m_registry.get<RelationshipComponent>(cursor).parent;
    if (parent == potential_ancestor) {
      return true;
    }
    cursor = parent;
  }

  return false;
}

std::vector<EntityID> SceneGraph::get_children(EntityID parent) const {
  std::vector<EntityID> children;
  if (!m_registry.is_valid(parent) || !m_registry.has<RelationshipComponent>(parent)) {
    return children;
  }

  const auto& parent_rel = m_registry.get<RelationshipComponent>(parent);
  children.reserve(parent_rel.children_count);

  EntityID cursor = parent_rel.first_child;
  while (cursor != k_null_entity && m_registry.has<RelationshipComponent>(cursor)) {
    children.push_back(cursor);
    cursor = m_registry.get<RelationshipComponent>(cursor).next_sibling;
  }

  return children;
}

void SceneGraph::update_transforms() {
  std::size_t recomputed_count = 0;

  m_registry.view<TransformComponent>().each(
    [this, &recomputed_count](EntityID id, TransformComponent& /*transform*/) {
      const bool is_root =
        !m_registry.has<RelationshipComponent>(id) ||
        !m_registry.get<RelationshipComponent>(id).has_parent();

      if (is_root) {
        update_subtree(id, Math::Mat4x4::identity(), false, recomputed_count);
      }
    });

  m_last_recomputed_count = recomputed_count;
}

void SceneGraph::detach_from_parent(EntityID child) {
  auto& child_rel = m_registry.get<RelationshipComponent>(child);
  const EntityID old_parent = child_rel.parent;
  if (old_parent == k_null_entity) {
    return;
  }

  if (m_registry.is_valid(old_parent) && m_registry.has<RelationshipComponent>(old_parent)) {
    auto& parent_rel = m_registry.get<RelationshipComponent>(old_parent);
    if (parent_rel.first_child == child) {
      parent_rel.first_child = child_rel.next_sibling;
    }
    if (parent_rel.children_count > 0) {
      --parent_rel.children_count;
    }
  }

  if (child_rel.prev_sibling != k_null_entity &&
      m_registry.has<RelationshipComponent>(child_rel.prev_sibling)) {
    m_registry.get<RelationshipComponent>(child_rel.prev_sibling).next_sibling =
      child_rel.next_sibling;
  }

  if (child_rel.next_sibling != k_null_entity &&
      m_registry.has<RelationshipComponent>(child_rel.next_sibling)) {
    m_registry.get<RelationshipComponent>(child_rel.next_sibling).prev_sibling =
      child_rel.prev_sibling;
  }

  child_rel.parent = k_null_entity;
  child_rel.prev_sibling = k_null_entity;
  child_rel.next_sibling = k_null_entity;
}

void SceneGraph::update_subtree(EntityID entity,
                                const Math::Mat4x4& parent_world,
                                bool parent_dirty,
                                std::size_t& recomputed_count) {
  if (!m_registry.is_valid(entity)) {
    return;
  }

  Math::Mat4x4 current_world = parent_world;
  bool current_dirty = parent_dirty;

  if (m_registry.has<TransformComponent>(entity)) {
    auto& transform = m_registry.get<TransformComponent>(entity);
    if (transform.sync_local_transform() || parent_dirty) {
      current_dirty = true;
    }

    if (current_dirty) {
      transform.world_transform = parent_world * transform.local_transform;
      transform.is_dirty = false;
      ++recomputed_count;
    }

    current_world = transform.world_transform;
  }

  if (m_registry.has<RelationshipComponent>(entity)) {
    EntityID child = m_registry.get<RelationshipComponent>(entity).first_child;
    while (child != k_null_entity) {
      const EntityID next = m_registry.has<RelationshipComponent>(child)
        ? m_registry.get<RelationshipComponent>(child).next_sibling
        : k_null_entity;
      update_subtree(child, current_world, current_dirty, recomputed_count);
      child = next;
    }
  }
}

} // namespace KanVerse::ECS
