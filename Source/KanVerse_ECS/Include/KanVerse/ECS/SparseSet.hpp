/**
 * @file SparseSet.hpp
 * @brief Cache-friendly type-erased and templated SparseSet component storage.
 *
 * Defines ISparseSet and SparseSet<T> under KanVerse::ECS, packing active
 * components contiguously in memory with O(1) lookup and swap-and-pop removal.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/ECS/EntityID.hpp>

#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace KanVerse::ECS {

/**
 * @class ISparseSet
 * @brief Type-erased interface for heterogeneous component storage pools.
 */
class ISparseSet {
public:
  /**
   * @brief Virtual destructor for polymorphic pool ownership.
   */
  virtual ~ISparseSet() = default;

  /**
   * @brief Removes an entity's component from the pool if present.
   *
   * @param entity Target EntityID.
   */
  virtual void remove(EntityID entity) = 0;

  /**
   * @brief Queries whether an entity currently owns a component in this pool.
   *
   * @param entity Target EntityID.
   * @return true if present with matching generation, false otherwise.
   */
  [[nodiscard]] virtual bool has(EntityID entity) const = 0;

  /**
   * @brief Returns the number of active components in the dense array.
   *
   * @return Active component count.
   */
  [[nodiscard]] virtual std::size_t size() const noexcept = 0;

  /**
   * @brief Returns the contiguous dense array of owning EntityIDs.
   *
   * @return Const reference to the dense entity vector.
   */
  [[nodiscard]] virtual const std::vector<EntityID>& dense_entities() const noexcept = 0;

  /**
   * @brief Clears all entries from sparse and dense storage.
   */
  virtual void clear() = 0;
};

/**
 * @class SparseSet
 * @brief Contiguous dense component array indexed by a sparse entity-index map.
 *
 * @tparam T Component payload type stored contiguously in m_dense_components.
 */
template <typename T>
class SparseSet final : public ISparseSet {
public:
  /// Sentinel sparse slot value indicating no dense mapping.
  static constexpr std::size_t k_invalid_index = std::numeric_limits<std::size_t>::max();

  /**
   * @brief Constructs or replaces a component on an entity in-place.
   *
   * @tparam Args Constructor argument types for T.
   * @param entity Owning EntityID.
   * @param args Forwarded constructor arguments.
   * @return Reference to the stored component instance.
   */
  template <typename... Args>
  T& emplace(EntityID entity, Args&&... args) {
    KV_CORE_ASSERT(entity != k_null_entity, "Cannot emplace component onto null entity!");

    const std::size_t index = static_cast<std::size_t>(get_entity_index(entity));
    if (has(entity)) {
      T& existing = m_dense_components[m_sparse[index]];
      existing = T(std::forward<Args>(args)...);
      return existing;
    }

    if (index >= m_sparse.size()) {
      m_sparse.resize(index + 1, k_invalid_index);
    }

    const std::size_t dense_idx = m_dense_entities.size();
    m_sparse[index] = dense_idx;
    m_dense_entities.push_back(entity);
    m_dense_components.emplace_back(std::forward<Args>(args)...);
    return m_dense_components.back();
  }

  /**
   * @brief Removes an entity's component in O(1) via swap-and-pop.
   *
   * @param entity Target EntityID.
   */
  void remove(EntityID entity) override {
    if (!has(entity)) {
      return;
    }

    const std::size_t index = static_cast<std::size_t>(get_entity_index(entity));
    const std::size_t dense_idx = m_sparse[index];
    const std::size_t last_idx = m_dense_entities.size() - 1;

    if (dense_idx != last_idx) {
      const EntityID moved_entity = m_dense_entities[last_idx];
      m_dense_entities[dense_idx] = moved_entity;
      m_dense_components[dense_idx] = std::move(m_dense_components[last_idx]);
      m_sparse[static_cast<std::size_t>(get_entity_index(moved_entity))] = dense_idx;
    }

    m_dense_entities.pop_back();
    m_dense_components.pop_back();
    m_sparse[index] = k_invalid_index;
  }

  /**
   * @brief Checks in O(1) whether the exact EntityID is stored in this pool.
   *
   * @param entity Target EntityID.
   * @return true if present with matching generation version, false otherwise.
   */
  [[nodiscard]] bool has(EntityID entity) const override {
    if (entity == k_null_entity) {
      return false;
    }

    const std::size_t index = static_cast<std::size_t>(get_entity_index(entity));
    if (index >= m_sparse.size()) {
      return false;
    }

    const std::size_t dense_idx = m_sparse[index];
    return dense_idx < m_dense_entities.size() && m_dense_entities[dense_idx] == entity;
  }

  /**
   * @brief Returns a mutable reference to an entity's component.
   *
   * @param entity Target EntityID (must own T).
   * @return Mutable reference to T.
   */
  [[nodiscard]] T& get(EntityID entity) {
    KV_CORE_ASSERT(has(entity), "Entity does not own requested component!");
    return m_dense_components[m_sparse[static_cast<std::size_t>(get_entity_index(entity))]];
  }

  /**
   * @brief Returns a const reference to an entity's component.
   *
   * @param entity Target EntityID (must own T).
   * @return Const reference to T.
   */
  [[nodiscard]] const T& get(EntityID entity) const {
    KV_CORE_ASSERT(has(entity), "Entity does not own requested component!");
    return m_dense_components[m_sparse[static_cast<std::size_t>(get_entity_index(entity))]];
  }

  /**
   * @brief Returns the number of active components in this pool.
   *
   * @return Dense component count.
   */
  [[nodiscard]] std::size_t size() const noexcept override {
    return m_dense_components.size();
  }

  /**
   * @brief Returns a raw pointer to the contiguous component array.
   *
   * @return Pointer to dense T storage, or nullptr if empty.
   */
  [[nodiscard]] T* data() noexcept {
    return m_dense_components.data();
  }

  /**
   * @brief Returns the contiguous dense array of owning EntityIDs.
   *
   * @return Const reference to m_dense_entities.
   */
  [[nodiscard]] const std::vector<EntityID>& dense_entities() const noexcept override {
    return m_dense_entities;
  }

  /**
   * @brief Clears all sparse mappings and dense component payloads.
   */
  void clear() override {
    m_sparse.clear();
    m_dense_entities.clear();
    m_dense_components.clear();
  }

private:
  /// Sparse map from entity index -> dense array index.
  std::vector<std::size_t> m_sparse;

  /// Contiguous array of active EntityIDs.
  std::vector<EntityID> m_dense_entities;

  /// Contiguous array of component payloads aligned with m_dense_entities.
  std::vector<T> m_dense_components;
};

} // namespace KanVerse::ECS
