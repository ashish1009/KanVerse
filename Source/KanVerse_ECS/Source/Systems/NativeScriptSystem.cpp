/**
 * @file NativeScriptSystem.cpp
 * @brief Implementation of KanVerse::ECS::Systems::NativeScriptSystem.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/ScriptableEntity.hpp>
#include <KanVerse/ECS/Systems/NativeScriptSystem.hpp>

namespace KanVerse::ECS::Systems {

void NativeScriptSystem::on_update(Registry& registry, Core::TimeStep ts) {
  registry.view<NativeScriptComponent>().each(
    [&registry, ts](EntityID entity_id, NativeScriptComponent& nsc) {
      if (nsc.instance == nullptr) {
        if (nsc.instantiate_script == nullptr) {
          return;
        }
        nsc.instance = nsc.instantiate_script();
        nsc.instance->m_entity = Entity{entity_id, &registry};
        nsc.instance->on_create();
      }

      nsc.instance->on_update(ts);
    });
}

void NativeScriptSystem::on_destroy(Registry& registry) {
  registry.view<NativeScriptComponent>().each(
    [](EntityID /*entity_id*/, NativeScriptComponent& nsc) {
      if (nsc.instance == nullptr) {
        return;
      }

      nsc.instance->on_destroy();
      if (nsc.destroy_script != nullptr) {
        nsc.destroy_script(&nsc);
      } else {
        delete nsc.instance;
        nsc.instance = nullptr;
      }
    });
}

} // namespace KanVerse::ECS::Systems
