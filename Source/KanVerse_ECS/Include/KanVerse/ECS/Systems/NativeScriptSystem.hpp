/**
 * @file NativeScriptSystem.hpp
 * @brief ECS system driving instantiation, updates, and cleanup of C++ scripts.
 *
 * Defines KanVerse::ECS::Systems::NativeScriptSystem for ticking all entities
 * carrying a NativeScriptComponent.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/TimeStep.hpp>
#include <KanVerse/ECS/Registry.hpp>

namespace KanVerse::ECS::Systems {

/**
 * @class NativeScriptSystem
 * @brief Stateless system managing ScriptableEntity lifecycles in a Registry.
 */
class NativeScriptSystem final {
public:
  NativeScriptSystem() = delete;

  /**
   * @brief Instantiates pending scripts and ticks all active ScriptableEntities.
   *
   * @param registry Host ECS Registry.
   * @param ts Frame delta duration.
   */
  static void on_update(Registry& registry, Core::TimeStep ts);

  /**
   * @brief Invokes on_destroy() and frees all active ScriptableEntity instances.
   *
   * @param registry Host ECS Registry.
   */
  static void on_destroy(Registry& registry);
};

} // namespace KanVerse::ECS::Systems
