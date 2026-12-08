/**
 * @file Registry.hpp
 * @brief Central ECS Registry managing entity lifecycles, pools, and deferred deletions.
 *
 * Defines KanVerse::ECS::Registry, coordinating generational EntityID allocation
 * and recycling, per-type SparseSet<T> component pools, multi-component View
 * queries, and frame-boundary deferred deletion flushing.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/ECS/ComponentEventBus.hpp>
#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/ECS/SparseSet.hpp>
#include <KanVerse/ECS/View.hpp>

#include <cstdint>
#include <memory>
#include <string_view>
#include <tuple>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace KanVerse::ECS {

class Entity;

/**
 * @class Registry
 * @brief Central data-oriented container for entities and component pools.
 */
class Registry final {
public:
  /**
   * @brief Default-constructs an empty ECS Registry.
   */
  Registry() noexcept = default;

  /**
   * @brief Default destructor releasing all component pools.
   */
  ~Registry() = default;

  Registry(const Registry&) = delete;
  Registry& operator=(const Registry&) = delete;
  Registry(Registry&&) noexcept = default;
  Registry& operator=(Registry&&) noexcept = default;

  /**
   * @brief Allocates or recycles a generational EntityID.
   *
   * @return Newly created or recycled valid EntityID.
   */
  [[nodiscard]] EntityID create();

  /**
   * @brief Creates a new entity with a TagComponent and returns an Entity handle.
   *
   * @param tag Initial display name for TagComponent.
   * @return Ergonomic Entity handle bound to this Registry.
   */
  [[nodiscard]] Entity create_entity(std::string_view tag = "Entity");

  /**
   * @brief Subscribes a callback invoked whenever component T is added.
   *
   * @tparam T Component type.
   * @param callback Callback receiving (EntityID, T&).
   */
  template <typename T>
  void on_component_added(ComponentEventBus::ComponentCallback<T> callback) {
    m_event_bus.subscribe_on_added<T>(std::move(callback));
  }

  /**
   * @brief Subscribes a callback invoked before component T is removed.
   *
   * @tparam T Component type.
   * @param callback Callback receiving (EntityID, T&).
   */
  template <typename T>
  void on_component_removed(ComponentEventBus::ComponentCallback<T> callback) {
    m_event_bus.subscribe_on_removed<T>(std::move(callback));
  }

  /**
   * @brief Returns the Registry's component lifecycle event bus.
   *
   * @return Reference to ComponentEventBus.
   */
  [[nodiscard]] ComponentEventBus& get_event_bus() noexcept {
    return m_event_bus;
  }

  /**
   * @brief Immediately destroys an entity, removes its components, and bumps version.
   *
   * @param entity Target EntityID (no-op if invalid or already destroyed).
   */
  void destroy(EntityID entity);

  /**
   * @brief Queues an entity for safe destruction at the next flush_deferred() call.
   *
   * @param entity Target EntityID to queue.
   */
  void destroy_deferred(EntityID entity);

  /**
   * @brief Executes all queued deferred deletions and clears the queue.
   */
  void flush_deferred();

  /**
   * @brief Checks whether an EntityID is currently alive with matching generation.
   *
   * @param entity EntityID to validate.
   * @return true if alive and generation matches, false otherwise.
   */
  [[nodiscard]] bool is_valid(EntityID entity) const noexcept;

  /**
   * @brief Returns the number of currently alive entities.
   *
   * @return Active entity count.
   */
  [[nodiscard]] std::size_t get_alive_count() const noexcept;

  /**
   * @brief Emplaces or replaces a component of type T onto a valid entity.
   *
   * @tparam T Component type.
   * @tparam Args Constructor argument types for T.
   * @param entity Target alive EntityID.
   * @param args Forwarded constructor arguments.
   * @return Reference to the emplaced component.
   */
  template <typename T, typename... Args>
  T& emplace(EntityID entity, Args&&... args) {
    KV_CORE_ASSERT(is_valid(entity), "Cannot emplace component onto invalid/stale entity!");
    T& component = get_or_create_pool<T>().emplace(entity, std::forward<Args>(args)...);
    m_event_bus.emit_added<T>(entity, component);
    return component;
  }

  /**
   * @brief Returns a mutable reference to an entity's component of type T.
   *
   * @tparam T Component type.
   * @param entity Target alive EntityID.
   * @return Mutable reference to T.
   */
  template <typename T>
  [[nodiscard]] T& get(EntityID entity) {
    KV_CORE_ASSERT(is_valid(entity), "Cannot get component from invalid/stale entity!");
    SparseSet<T>* pool = find_pool<T>();
    KV_CORE_ASSERT(pool != nullptr, "Requested component pool does not exist!");
    return pool->get(entity);
  }

  /**
   * @brief Returns a const reference to an entity's component of type T.
   *
   * @tparam T Component type.
   * @param entity Target alive EntityID.
   * @return Const reference to T.
   */
  template <typename T>
  [[nodiscard]] const T& get(EntityID entity) const {
    KV_CORE_ASSERT(is_valid(entity), "Cannot get component from invalid/stale entity!");
    const SparseSet<T>* pool = find_pool<T>();
    KV_CORE_ASSERT(pool != nullptr, "Requested component pool does not exist!");
    return pool->get(entity);
  }

  /**
   * @brief Checks whether a valid entity currently owns a component of type T.
   *
   * @tparam T Component type.
   * @param entity Target EntityID.
   * @return true if entity is alive and owns T, false otherwise.
   */
  template <typename T>
  [[nodiscard]] bool has(EntityID entity) const {
    if (!is_valid(entity)) {
      return false;
    }
    const SparseSet<T>* pool = find_pool<T>();
    return pool != nullptr && pool->has(entity);
  }

  /**
   * @brief Removes component T from an entity if present.
   *
   * @tparam T Component type.
   * @param entity Target EntityID.
   */
  template <typename T>
  void remove(EntityID entity) {
    if (!is_valid(entity)) {
      return;
    }
    SparseSet<T>* pool = find_pool<T>();
    if (pool != nullptr && pool->has(entity)) {
      m_event_bus.emit_removed<T>(entity, pool->get(entity));
      pool->remove(entity);
    }
  }

  /**
   * @brief Creates a multi-component View over entities owning all listed types.
   *
   * @tparam Components Component types to query.
   * @return View<Components...> iterating the smallest matching pool.
   */
  template <typename... Components>
  [[nodiscard]] View<Components...> view() {
    return View<Components...>{
      std::tuple<SparseSet<Components>*...>{find_pool<Components>()...}
    };
  }

private:
  template <typename T>
  [[nodiscard]] SparseSet<T>& get_or_create_pool() {
    const std::type_index key{typeid(T)};
    auto it = m_pools.find(key);
    if (it == m_pools.end()) {
      auto pool = std::make_unique<SparseSet<T>>();
      SparseSet<T>* raw = pool.get();
      m_pools.emplace(key, std::move(pool));
      return *raw;
    }
    return *static_cast<SparseSet<T>*>(it->second.get());
  }

  template <typename T>
  [[nodiscard]] SparseSet<T>* find_pool() noexcept {
    const auto it = m_pools.find(std::type_index{typeid(T)});
    if (it == m_pools.end()) {
      return nullptr;
    }
    return static_cast<SparseSet<T>*>(it->second.get());
  }

  template <typename T>
  [[nodiscard]] const SparseSet<T>* find_pool() const noexcept {
    const auto it = m_pools.find(std::type_index{typeid(T)});
    if (it == m_pools.end()) {
      return nullptr;
    }
    return static_cast<const SparseSet<T>*>(it->second.get());
  }

  /// Type-erased component pools keyed by std::type_index.
  std::unordered_map<std::type_index, std::unique_ptr<ISparseSet>> m_pools;

  /// Generation counters indexed by entity slot index (starts at 1).
  std::vector<std::uint32_t> m_versions;

  /// LIFO free-list of recycled entity slot indices.
  std::vector<std::uint32_t> m_free_indices;

  /// Queue of entities marked for end-of-frame destruction.
  std::vector<EntityID> m_deferred_deletions;

  /// Lifecycle event bus notifying subscribers of component add/remove events.
  ComponentEventBus m_event_bus;
};

} // namespace KanVerse::ECS
