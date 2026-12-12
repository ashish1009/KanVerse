/**
 * @file PrefabSerializer.cpp
 * @brief Implementation of `.kanprefab` entity subtree serialization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Serialization/PrefabSerializer.hpp>

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>

#include <fstream>
#include <sstream>
#include <vector>

namespace KanVerse::Serialization {

namespace {

[[nodiscard]] JsonValue vec3_to_json(const Math::Vec3& v,
                                     const Math::Vec3& fallback = Math::Vec3::zero()) {
  const Math::Vec3 s = sanitize_vec3(v, fallback);
  JsonValue::Array arr;
  arr.emplace_back(s.x);
  arr.emplace_back(s.y);
  arr.emplace_back(s.z);
  return JsonValue{std::move(arr)};
}

[[nodiscard]] Math::Vec3 json_to_vec3(const JsonValue* val,
                                       const Math::Vec3& fallback = Math::Vec3::zero()) noexcept {
  if (val == nullptr) {
    return fallback;
  }
  const auto* arr = val->as_array();
  if (arr == nullptr || arr->size() < 3U) {
    return fallback;
  }
  return Math::Vec3{
    (*arr)[0].as_float(fallback.x),
    (*arr)[1].as_float(fallback.y),
    (*arr)[2].as_float(fallback.z)
  };
}

[[nodiscard]] JsonValue quat_to_json(const Math::Quat& q) {
  const Math::Quat s = sanitize_quat(q);
  JsonValue::Array arr;
  arr.emplace_back(s.x);
  arr.emplace_back(s.y);
  arr.emplace_back(s.z);
  arr.emplace_back(s.w);
  return JsonValue{std::move(arr)};
}

[[nodiscard]] Math::Quat json_to_quat(const JsonValue* val) noexcept {
  if (val == nullptr) {
    return Math::Quat::identity();
  }
  const auto* arr = val->as_array();
  if (arr == nullptr || arr->size() < 4U) {
    return Math::Quat::identity();
  }
  return sanitize_quat(Math::Quat{
    (*arr)[0].as_float(0.0f),
    (*arr)[1].as_float(0.0f),
    (*arr)[2].as_float(0.0f),
    (*arr)[3].as_float(1.0f)
  });
}

void collect_subtree(ECS::Registry& registry,
                     const ECS::SceneGraph& scene_graph,
                     ECS::EntityID entity_id,
                     int parent_local_index,
                     JsonValue::Array& out_nodes) {
  if (!registry.is_valid(entity_id)) {
    return;
  }

  const int current_index = static_cast<int>(out_nodes.size());
  JsonValue::Object node;
  node.emplace("parent_index", JsonValue{parent_local_index});

  const std::string tag = registry.has<ECS::TagComponent>(entity_id)
    ? registry.get<ECS::TagComponent>(entity_id).tag
    : std::string{"Entity"};
  node.emplace("name", JsonValue{tag});

  if (registry.has<ECS::TransformComponent>(entity_id)) {
    const auto& tr = registry.get<ECS::TransformComponent>(entity_id);
    JsonValue::Object tr_obj;
    tr_obj.emplace("position", vec3_to_json(tr.translation));
    tr_obj.emplace("rotation", quat_to_json(tr.rotation));
    tr_obj.emplace("scale", vec3_to_json(tr.scale, Math::Vec3::one()));
    node.emplace("transform", JsonValue{std::move(tr_obj)});
  }

  if (registry.has<Physics::RigidBody3DComponent>(entity_id)) {
    const auto& rb = registry.get<Physics::RigidBody3DComponent>(entity_id);
    JsonValue::Object rb_obj;
    rb_obj.emplace("type", JsonValue{static_cast<int>(rb.type)});
    rb_obj.emplace("mass", JsonValue{sanitize_float(rb.mass, 1.0f)});
    rb_obj.emplace("linear_damping", JsonValue{sanitize_float(rb.linear_damping, 0.05f)});
    rb_obj.emplace("angular_damping", JsonValue{sanitize_float(rb.angular_damping, 0.05f)});
    rb_obj.emplace("restitution", JsonValue{sanitize_float(rb.restitution, 0.2f)});
    rb_obj.emplace("friction", JsonValue{sanitize_float(rb.friction, 0.5f)});
    rb_obj.emplace("use_gravity", JsonValue{rb.use_gravity});
    node.emplace("rigidbody3d", JsonValue{std::move(rb_obj)});
  }

  if (registry.has<Physics::ColliderComponent>(entity_id)) {
    const auto& col = registry.get<Physics::ColliderComponent>(entity_id);
    JsonValue::Object col_obj;
    col_obj.emplace("shape_type", JsonValue{static_cast<int>(col.shape.type)});
    col_obj.emplace(
      "half_extents",
      vec3_to_json(col.shape.box.half_extents, Math::Vec3{0.5f, 0.5f, 0.5f}));
    col_obj.emplace("radius", JsonValue{sanitize_float(col.shape.sphere.radius, 0.5f)});
    col_obj.emplace("offset", vec3_to_json(col.offset));
    col_obj.emplace("layer", JsonValue{col.layer});
    col_obj.emplace("is_trigger", JsonValue{col.is_trigger});
    node.emplace("collider", JsonValue{std::move(col_obj)});
  }

  if (registry.has<ECS::DirectionalLightComponent>(entity_id)) {
    const auto& dl = registry.get<ECS::DirectionalLightComponent>(entity_id);
    JsonValue::Object dl_obj;
    dl_obj.emplace("direction", vec3_to_json(dl.direction, Math::Vec3{0.0f, -1.0f, 0.0f}));
    dl_obj.emplace("color", vec3_to_json(dl.color, Math::Vec3::one()));
    dl_obj.emplace("intensity", JsonValue{sanitize_float(dl.intensity, 1.0f)});
    node.emplace("directional_light", JsonValue{std::move(dl_obj)});
  }

  if (registry.has<ECS::PointLightComponent>(entity_id)) {
    const auto& pl = registry.get<ECS::PointLightComponent>(entity_id);
    JsonValue::Object pl_obj;
    pl_obj.emplace("color", vec3_to_json(pl.color, Math::Vec3::one()));
    pl_obj.emplace("intensity", JsonValue{sanitize_float(pl.intensity, 1.0f)});
    pl_obj.emplace("radius", JsonValue{sanitize_float(pl.radius, 10.0f)});
    pl_obj.emplace("falloff", JsonValue{sanitize_float(pl.falloff, 1.0f)});
    node.emplace("point_light", JsonValue{std::move(pl_obj)});
  }

  out_nodes.emplace_back(std::move(node));

  const std::vector<ECS::EntityID> children = scene_graph.get_children(entity_id);
  for (ECS::EntityID child_id : children) {
    collect_subtree(registry, scene_graph, child_id, current_index, out_nodes);
  }
}

} // namespace

SerializationResult save_prefab(const ECS::Registry& registry,
                                  ECS::EntityID root_entity,
                                  const std::filesystem::path& filepath,
                                  const std::filesystem::path& project_root) {
  (void)project_root;
  auto& mutable_registry = const_cast<ECS::Registry&>(registry);
  if (!mutable_registry.is_valid(root_entity)) {
    return SerializationResult::fail("Cannot save prefab from invalid root entity.");
  }

  std::error_code ec;
  if (filepath.has_parent_path()) {
    std::filesystem::create_directories(filepath.parent_path(), ec);
  }

  ECS::SceneGraph scene_graph{mutable_registry};
  JsonValue::Array nodes;
  collect_subtree(mutable_registry, scene_graph, root_entity, -1, nodes);

  JsonValue::Object root;
  root.emplace("version", JsonValue{1});
  root.emplace("nodes", JsonValue{std::move(nodes)});

  std::ofstream file(filepath, std::ios::out | std::ios::trunc);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open prefab file for writing: " + filepath.string());
  }

  file << dump_json(JsonValue{std::move(root)}, 2);
  if (!file.good()) {
    return SerializationResult::fail("I/O error while writing prefab file: " + filepath.string());
  }

  return SerializationResult::ok();
}

SerializationResult instantiate_prefab(const std::filesystem::path& filepath,
                                         ECS::Registry& target_registry,
                                         ECS::EntityID& out_root_entity,
                                         const std::filesystem::path& project_root) {
  (void)project_root;
  out_root_entity = ECS::k_null_entity;

  std::ifstream file(filepath, std::ios::in);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open prefab file: " + filepath.string());
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();

  JsonValue root;
  std::string parse_error;
  if (!parse_json(buffer.str(), root, parse_error) || !root.is_object()) {
    return SerializationResult::fail("Invalid .kanprefab JSON: " + parse_error);
  }

  const JsonValue* nodes_val = root.find("nodes");
  if (nodes_val == nullptr || !nodes_val->is_array() || nodes_val->as_array()->empty()) {
    return SerializationResult::fail("Prefab JSON missing 'nodes' array.");
  }

  const auto& nodes = *nodes_val->as_array();
  std::vector<ECS::EntityID> spawned_ids;
  spawned_ids.reserve(nodes.size());
  ECS::SceneGraph scene_graph{target_registry};

  for (const JsonValue& node_val : nodes) {
    if (!node_val.is_object()) {
      spawned_ids.push_back(ECS::k_null_entity);
      continue;
    }

    const std::string name = node_val.find("name")
      ? node_val.find("name")->as_string("Entity")
      : std::string{"Entity"};

    ECS::Entity entity = target_registry.create_entity(name);
    spawned_ids.push_back(entity.get_id());

    if (const JsonValue* tr_val = node_val.find("transform")) {
      const Math::Vec3 pos = json_to_vec3(tr_val->find("position"), Math::Vec3::zero());
      const Math::Quat rot = json_to_quat(tr_val->find("rotation"));
      const Math::Vec3 scl = json_to_vec3(tr_val->find("scale"), Math::Vec3::one());
      entity.add<ECS::TransformComponent>(pos, rot, scl);
    }

    if (const JsonValue* rb_val = node_val.find("rigidbody3d")) {
      auto& rb = entity.add<Physics::RigidBody3DComponent>();
      if (const JsonValue* v = rb_val->find("type")) {
        rb.type = static_cast<Physics::BodyType>(v->as_int(1));
      }
      if (const JsonValue* v = rb_val->find("mass")) {
        rb.set_mass(v->as_float(1.0f));
      } else {
        rb.set_mass(1.0f);
      }
      if (const JsonValue* v = rb_val->find("linear_damping")) {
        rb.linear_damping = v->as_float(0.05f);
      }
      if (const JsonValue* v = rb_val->find("angular_damping")) {
        rb.angular_damping = v->as_float(0.05f);
      }
      if (const JsonValue* v = rb_val->find("restitution")) {
        rb.restitution = v->as_float(0.2f);
      }
      if (const JsonValue* v = rb_val->find("friction")) {
        rb.friction = v->as_float(0.5f);
      }
      if (const JsonValue* v = rb_val->find("use_gravity")) {
        rb.use_gravity = v->as_bool(true);
      }
    }

    if (const JsonValue* col_val = node_val.find("collider")) {
      auto& col = entity.add<Physics::ColliderComponent>();
      if (const JsonValue* v = col_val->find("shape_type")) {
        col.shape.type = static_cast<Physics::ColliderType>(v->as_int(0));
      }
      col.shape.box.half_extents = json_to_vec3(
        col_val->find("half_extents"),
        Math::Vec3{0.5f, 0.5f, 0.5f});
      if (const JsonValue* v = col_val->find("radius")) {
        col.shape.sphere.radius = v->as_float(0.5f);
      }
      col.offset = json_to_vec3(col_val->find("offset"));
      if (const JsonValue* v = col_val->find("layer")) {
        col.layer = static_cast<std::uint32_t>(v->as_uint64(0xFFFFFFFFULL));
      }
      if (const JsonValue* v = col_val->find("is_trigger")) {
        col.is_trigger = v->as_bool(false);
      }
    }

    if (const JsonValue* dl_val = node_val.find("directional_light")) {
      const Math::Vec3 dir = json_to_vec3(
        dl_val->find("direction"),
        Math::Vec3{0.0f, -1.0f, 0.0f});
      const Math::Vec3 color = json_to_vec3(dl_val->find("color"), Math::Vec3::one());
      const float intensity = dl_val->find("intensity")
        ? dl_val->find("intensity")->as_float(1.0f)
        : 1.0f;
      entity.add<ECS::DirectionalLightComponent>(dir, color, intensity);
    }

    if (const JsonValue* pl_val = node_val.find("point_light")) {
      const Math::Vec3 color = json_to_vec3(pl_val->find("color"), Math::Vec3::one());
      const float intensity = pl_val->find("intensity")
        ? pl_val->find("intensity")->as_float(1.0f)
        : 1.0f;
      const float radius = pl_val->find("radius")
        ? pl_val->find("radius")->as_float(10.0f)
        : 10.0f;
      const float falloff = pl_val->find("falloff")
        ? pl_val->find("falloff")->as_float(1.0f)
        : 1.0f;
      entity.add<ECS::PointLightComponent>(color, intensity, radius, falloff);
    }

    const int parent_idx = node_val.find("parent_index")
      ? static_cast<int>(node_val.find("parent_index")->as_int(-1))
      : -1;
    if (parent_idx >= 0 && static_cast<std::size_t>(parent_idx) < spawned_ids.size()) {
      const ECS::EntityID parent_id = spawned_ids[static_cast<std::size_t>(parent_idx)];
      if (parent_id != ECS::k_null_entity) {
        scene_graph.set_parent(entity.get_id(), parent_id, false);
      }
    }
  }

  scene_graph.update_transforms();
  out_root_entity = spawned_ids.front();
  return SerializationResult::ok();
}

} // namespace KanVerse::Serialization
