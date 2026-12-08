/**
 * @file ComponentEventBus.hpp
 * @brief Type-safe lifecycle event bus for ECS component attachment and removal.
 *
 * Defines KanVerse::ECS::ComponentEventBus, enabling decoupled subsystems
 * (renderer, physics, audio) to react automatically when components are
 * emplaced onto or removed from entities.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/ECS/EntityID.hpp>

#include <functional>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace KanVerse::ECS {

/**
 * @class ComponentEventBus
 * @brief Dispatches typed component addition and removal notifications.
 */
class ComponentEventBus final {
public:
  /**
   * @brief Typed callback signature invoked on component lifecycle events.
   *
   * @tparam T Component type.
   */
  template <typename T>
  using ComponentCallback = std::function<void(EntityID, T&)>;

  /**
   * @brief Registers a listener invoked whenever component T is added to an entity.
   *
   * @tparam T Component type to observe.
   * @param callback Callback receiving (EntityID, T&).
   */
  template <typename T>
  void subscribe_on_added(ComponentCallback<T> callback) {
    auto wrapper = [cb = std::move(callback)](EntityID id, void* raw_component) {
      cb(id, *static_cast<T*>(raw_component));
    };
    m_added_listeners[std::type_index{typeid(T)}].push_back(std::move(wrapper));
  }

  /**
   * @brief Registers a listener invoked right before component T is removed.
   *
   * @tparam T Component type to observe.
   * @param callback Callback receiving (EntityID, T&).
   */
  template <typename T>
  void subscribe_on_removed(ComponentCallback<T> callback) {
    auto wrapper = [cb = std::move(callback)](EntityID id, void* raw_component) {
      cb(id, *static_cast<T*>(raw_component));
    };
    m_removed_listeners[std::type_index{typeid(T)}].push_back(std::move(wrapper));
  }

  /**
   * @brief Emits an addition event for component T on the specified entity.
   *
   * @tparam T Component type.
   * @param entity Owning EntityID.
   * @param component Reference to the newly emplaced component.
   */
  template <typename T>
  void emit_added(EntityID entity, T& component) const {
    const auto it = m_added_listeners.find(std::type_index{typeid(T)});
    if (it == m_added_listeners.end()) {
      return;
    }
    for (const auto& listener : it->second) {
      listener(entity, &component);
    }
  }

  /**
   * @brief Emits a removal event for component T on the specified entity.
   *
   * @tparam T Component type.
   * @param entity Owning EntityID.
   * @param component Reference to the component being removed.
   */
  template <typename T>
  void emit_removed(EntityID entity, T& component) const {
    const auto it = m_removed_listeners.find(std::type_index{typeid(T)});
    if (it == m_removed_listeners.end()) {
      return;
    }
    for (const auto& listener : it->second) {
      listener(entity, &component);
    }
  }

  /**
   * @brief Removes all registered component lifecycle listeners.
   */
  void clear() noexcept {
    m_added_listeners.clear();
    m_removed_listeners.clear();
  }

private:
  using ErasedCallback = std::function<void(EntityID, void*)>;

  /// Subscribers notified when components are emplaced.
  std::unordered_map<std::type_index, std::vector<ErasedCallback>> m_added_listeners;

  /// Subscribers notified before components are removed.
  std::unordered_map<std::type_index, std::vector<ErasedCallback>> m_removed_listeners;
};

} // namespace KanVerse::ECS
