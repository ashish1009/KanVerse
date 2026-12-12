/**
 * @file SceneSerializer.cpp
 * @brief Implementation of `.kan` JSON and `.kanbin` binary scene serialization.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Serialization/SceneSerializer.hpp>

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/Entity.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>

#include <array>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace KanVerse::Serialization {

namespace {

constexpr std::array<char, 4U> k_kanbin_magic{'K', 'A', 'N', 'B'};
constexpr std::uint32_t k_kanbin_version{1U};

enum ComponentMaskBits : std::uint32_t {
  CompBit_Transform        = 1U << 0,
  CompBit_Relationship     = 1U << 1,
  CompBit_RigidBody3D      = 1U << 2,
  CompBit_Collider         = 1U << 3,
  CompBit_DirectionalLight = 1U << 4,
  CompBit_PointLight       = 1U << 5,
  CompBit_MeshRenderer     = 1U << 6
};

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

template <typename T>
void write_pod(std::ofstream& out, const T& value) {
  out.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
[[nodiscard]] bool read_pod(std::ifstream& in, T& out_value) {
  return static_cast<bool>(in.read(reinterpret_cast<char*>(&out_value), sizeof(T)));
}

void write_string(std::ofstream& out, const std::string& str) {
  const std::uint32_t len = static_cast<std::uint32_t>(str.size());
  write_pod(out, len);
  if (len > 0U) {
    out.write(str.data(), len);
  }
}

[[nodiscard]] bool read_string(std::ifstream& in, std::string& out_str) {
  std::uint32_t len = 0U;
  if (!read_pod(in, len) || len > (16U * 1024U * 1024U)) {
    return false;
  }
  out_str.resize(len);
  if (len > 0U) {
    return static_cast<bool>(in.read(out_str.data(), len));
  }
  return true;
}

void write_vec3(std::ofstream& out, const Math::Vec3& v,
                const Math::Vec3& fallback = Math::Vec3::zero()) {
  const Math::Vec3 s = sanitize_vec3(v, fallback);
  write_pod(out, s.x);
  write_pod(out, s.y);
  write_pod(out, s.z);
}

[[nodiscard]] bool read_vec3(std::ifstream& in,
                             Math::Vec3& out_v,
                             const Math::Vec3& fallback = Math::Vec3::zero()) {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  if (!read_pod(in, x) || !read_pod(in, y) || !read_pod(in, z)) {
    return false;
  }
  out_v = sanitize_vec3(Math::Vec3{x, y, z}, fallback);
  return true;
}

void write_quat(std::ofstream& out, const Math::Quat& q) {
  const Math::Quat s = sanitize_quat(q);
  write_pod(out, s.x);
  write_pod(out, s.y);
  write_pod(out, s.z);
  write_pod(out, s.w);
}

[[nodiscard]] bool read_quat(std::ifstream& in, Math::Quat& out_q) {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 1.0f;
  if (!read_pod(in, x) || !read_pod(in, y) || !read_pod(in, z) || !read_pod(in, w)) {
    return false;
  }
  out_q = sanitize_quat(Math::Quat{x, y, z, w});
  return true;
}

[[nodiscard]] SerializationResult save_scene_json(
  ECS::Registry& registry,
  const std::filesystem::path& filepath) {
  JsonValue::Array entities_arr;

  registry.view<ECS::TagComponent>().each(
    [&](ECS::EntityID id, const ECS::TagComponent& tag) {
      JsonValue::Object ent;
      ent.emplace("id", JsonValue{std::to_string(id)});
      ent.emplace("name", JsonValue{tag.tag});

      if (registry.has<ECS::TransformComponent>(id)) {
        const auto& tr = registry.get<ECS::TransformComponent>(id);
        JsonValue::Object tr_obj;
        tr_obj.emplace("position", vec3_to_json(tr.translation));
        tr_obj.emplace("rotation", quat_to_json(tr.rotation));
        tr_obj.emplace("scale", vec3_to_json(tr.scale, Math::Vec3::one()));
        ent.emplace("transform", JsonValue{std::move(tr_obj)});
      }

      if (registry.has<ECS::RelationshipComponent>(id)) {
        const auto& rel = registry.get<ECS::RelationshipComponent>(id);
        if (rel.parent != ECS::k_null_entity) {
          ent.emplace("parent", JsonValue{std::to_string(rel.parent)});
        }
      }

      if (registry.has<Physics::RigidBody3DComponent>(id)) {
        const auto& rb = registry.get<Physics::RigidBody3DComponent>(id);
        JsonValue::Object rb_obj;
        rb_obj.emplace("type", JsonValue{static_cast<int>(rb.type)});
        rb_obj.emplace("mass", JsonValue{sanitize_float(rb.mass, 1.0f)});
        rb_obj.emplace("linear_damping", JsonValue{sanitize_float(rb.linear_damping, 0.05f)});
        rb_obj.emplace("angular_damping", JsonValue{sanitize_float(rb.angular_damping, 0.05f)});
        rb_obj.emplace("restitution", JsonValue{sanitize_float(rb.restitution, 0.2f)});
        rb_obj.emplace("friction", JsonValue{sanitize_float(rb.friction, 0.5f)});
        rb_obj.emplace("use_gravity", JsonValue{rb.use_gravity});
        rb_obj.emplace("linear_velocity", vec3_to_json(rb.linear_velocity));
        rb_obj.emplace("angular_velocity", vec3_to_json(rb.angular_velocity));
        ent.emplace("rigidbody3d", JsonValue{std::move(rb_obj)});
      }

      if (registry.has<Physics::ColliderComponent>(id)) {
        const auto& col = registry.get<Physics::ColliderComponent>(id);
        JsonValue::Object col_obj;
        col_obj.emplace("shape_type", JsonValue{static_cast<int>(col.shape.type)});
        col_obj.emplace(
          "half_extents",
          vec3_to_json(col.shape.box.half_extents, Math::Vec3{0.5f, 0.5f, 0.5f}));
        col_obj.emplace("radius", JsonValue{sanitize_float(col.shape.sphere.radius, 0.5f)});
        col_obj.emplace(
          "plane_normal",
          vec3_to_json(col.shape.plane.normal, Math::Vec3::up()));
        col_obj.emplace(
          "plane_distance",
          JsonValue{sanitize_float(col.shape.plane.distance, 0.0f)});
        col_obj.emplace("offset", vec3_to_json(col.offset));
        col_obj.emplace("layer", JsonValue{col.layer});
        col_obj.emplace("is_trigger", JsonValue{col.is_trigger});
        ent.emplace("collider", JsonValue{std::move(col_obj)});
      }

      if (registry.has<ECS::DirectionalLightComponent>(id)) {
        const auto& dl = registry.get<ECS::DirectionalLightComponent>(id);
        JsonValue::Object dl_obj;
        dl_obj.emplace("direction", vec3_to_json(dl.direction, Math::Vec3{0.0f, -1.0f, 0.0f}));
        dl_obj.emplace("color", vec3_to_json(dl.color, Math::Vec3::one()));
        dl_obj.emplace("intensity", JsonValue{sanitize_float(dl.intensity, 1.0f)});
        ent.emplace("directional_light", JsonValue{std::move(dl_obj)});
      }

      if (registry.has<ECS::PointLightComponent>(id)) {
        const auto& pl = registry.get<ECS::PointLightComponent>(id);
        JsonValue::Object pl_obj;
        pl_obj.emplace("color", vec3_to_json(pl.color, Math::Vec3::one()));
        pl_obj.emplace("intensity", JsonValue{sanitize_float(pl.intensity, 1.0f)});
        pl_obj.emplace("radius", JsonValue{sanitize_float(pl.radius, 10.0f)});
        pl_obj.emplace("falloff", JsonValue{sanitize_float(pl.falloff, 1.0f)});
        ent.emplace("point_light", JsonValue{std::move(pl_obj)});
      }

      if (registry.has<ECS::MeshRendererComponent>(id)) {
        const auto& mr = registry.get<ECS::MeshRendererComponent>(id);
        JsonValue::Object mr_obj;
        JsonValue::Array col_arr;
        col_arr.emplace_back(sanitize_float(mr.color.x, 1.0f));
        col_arr.emplace_back(sanitize_float(mr.color.y, 1.0f));
        col_arr.emplace_back(sanitize_float(mr.color.z, 1.0f));
        col_arr.emplace_back(sanitize_float(mr.color.w, 1.0f));
        mr_obj.emplace("color", JsonValue{std::move(col_arr)});
        mr_obj.emplace("is_visible", JsonValue{mr.is_visible});
        mr_obj.emplace("index_count", JsonValue{mr.index_count});
        mr_obj.emplace("metallic", JsonValue{sanitize_float(mr.metallic, 0.0f)});
        mr_obj.emplace("roughness", JsonValue{sanitize_float(mr.roughness, 0.5f)});
        mr_obj.emplace("ao", JsonValue{sanitize_float(mr.ao, 1.0f)});
        mr_obj.emplace("depth_scale", JsonValue{sanitize_float(mr.depth_scale, 0.05f)});
        mr_obj.emplace("tiling", JsonValue{sanitize_float(mr.tiling, 1.0f)});
        mr_obj.emplace("albedo_path", JsonValue{mr.albedo_path});
        mr_obj.emplace("normal_path", JsonValue{mr.normal_path});
        mr_obj.emplace("metallic_path", JsonValue{mr.metallic_path});
        mr_obj.emplace("roughness_path", JsonValue{mr.roughness_path});
        mr_obj.emplace("ao_path", JsonValue{mr.ao_path});
        mr_obj.emplace("depth_path", JsonValue{mr.depth_path});
        ent.emplace("mesh_renderer", JsonValue{std::move(mr_obj)});
      }

      entities_arr.emplace_back(std::move(ent));
    });

  JsonValue::Object root;
  root.emplace("version", JsonValue{1});
  root.emplace("entities", JsonValue{std::move(entities_arr)});

  std::ofstream file(filepath, std::ios::out | std::ios::trunc);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open scene file for writing: " + filepath.string());
  }

  file << dump_json(JsonValue{std::move(root)}, 2);
  if (!file.good()) {
    return SerializationResult::fail("I/O error while writing scene file: " + filepath.string());
  }

  return SerializationResult::ok();
}

[[nodiscard]] SerializationResult save_scene_binary(
  ECS::Registry& registry,
  const std::filesystem::path& filepath) {
  std::vector<ECS::EntityID> entity_ids;
  registry.view<ECS::TagComponent>().each(
    [&](ECS::EntityID id, const ECS::TagComponent& /*tag*/) {
      entity_ids.push_back(id);
    });

  std::ofstream file(filepath, std::ios::out | std::ios::binary | std::ios::trunc);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open binary scene file for writing: " + filepath.string());
  }

  file.write(k_kanbin_magic.data(), k_kanbin_magic.size());
  write_pod(file, k_kanbin_version);
  const std::uint32_t count = static_cast<std::uint32_t>(entity_ids.size());
  write_pod(file, count);

  for (ECS::EntityID id : entity_ids) {
    write_pod(file, id);
    write_string(file, registry.get<ECS::TagComponent>(id).tag);

    std::uint32_t mask = 0U;
    if (registry.has<ECS::TransformComponent>(id)) { mask |= CompBit_Transform; }
    if (registry.has<ECS::RelationshipComponent>(id)) { mask |= CompBit_Relationship; }
    if (registry.has<Physics::RigidBody3DComponent>(id)) { mask |= CompBit_RigidBody3D; }
    if (registry.has<Physics::ColliderComponent>(id)) { mask |= CompBit_Collider; }
    if (registry.has<ECS::DirectionalLightComponent>(id)) { mask |= CompBit_DirectionalLight; }
    if (registry.has<ECS::PointLightComponent>(id)) { mask |= CompBit_PointLight; }
    if (registry.has<ECS::MeshRendererComponent>(id)) { mask |= CompBit_MeshRenderer; }
    write_pod(file, mask);

    if (mask & CompBit_Transform) {
      const auto& tr = registry.get<ECS::TransformComponent>(id);
      write_vec3(file, tr.translation);
      write_quat(file, tr.rotation);
      write_vec3(file, tr.scale, Math::Vec3::one());
    }

    if (mask & CompBit_Relationship) {
      write_pod(file, registry.get<ECS::RelationshipComponent>(id).parent);
    }

    if (mask & CompBit_RigidBody3D) {
      const auto& rb = registry.get<Physics::RigidBody3DComponent>(id);
      const std::uint8_t btype = static_cast<std::uint8_t>(rb.type);
      const std::uint8_t grav = rb.use_gravity ? 1U : 0U;
      write_pod(file, btype);
      write_pod(file, sanitize_float(rb.mass, 1.0f));
      write_pod(file, sanitize_float(rb.linear_damping, 0.05f));
      write_pod(file, sanitize_float(rb.angular_damping, 0.05f));
      write_pod(file, sanitize_float(rb.restitution, 0.2f));
      write_pod(file, sanitize_float(rb.friction, 0.5f));
      write_pod(file, grav);
      write_vec3(file, rb.linear_velocity);
      write_vec3(file, rb.angular_velocity);
    }

    if (mask & CompBit_Collider) {
      const auto& col = registry.get<Physics::ColliderComponent>(id);
      const std::uint8_t stype = static_cast<std::uint8_t>(col.shape.type);
      const std::uint8_t trig = col.is_trigger ? 1U : 0U;
      write_pod(file, stype);
      write_vec3(file, col.shape.box.half_extents, Math::Vec3{0.5f, 0.5f, 0.5f});
      write_pod(file, sanitize_float(col.shape.sphere.radius, 0.5f));
      write_vec3(file, col.shape.plane.normal, Math::Vec3::up());
      write_pod(file, sanitize_float(col.shape.plane.distance, 0.0f));
      write_vec3(file, col.offset);
      write_pod(file, col.layer);
      write_pod(file, trig);
    }

    if (mask & CompBit_DirectionalLight) {
      const auto& dl = registry.get<ECS::DirectionalLightComponent>(id);
      write_vec3(file, dl.direction, Math::Vec3{0.0f, -1.0f, 0.0f});
      write_vec3(file, dl.color, Math::Vec3::one());
      write_pod(file, sanitize_float(dl.intensity, 1.0f));
    }

    if (mask & CompBit_PointLight) {
      const auto& pl = registry.get<ECS::PointLightComponent>(id);
      write_vec3(file, pl.color, Math::Vec3::one());
      write_pod(file, sanitize_float(pl.intensity, 1.0f));
      write_pod(file, sanitize_float(pl.radius, 10.0f));
      write_pod(file, sanitize_float(pl.falloff, 1.0f));
    }

    if (mask & CompBit_MeshRenderer) {
      const auto& mr = registry.get<ECS::MeshRendererComponent>(id);
      write_pod(file, sanitize_float(mr.color.x, 1.0f));
      write_pod(file, sanitize_float(mr.color.y, 1.0f));
      write_pod(file, sanitize_float(mr.color.z, 1.0f));
      write_pod(file, sanitize_float(mr.color.w, 1.0f));
      const std::uint8_t vis = mr.is_visible ? 1U : 0U;
      write_pod(file, vis);
      write_pod(file, mr.index_count);
    }
  }

  if (!file.good()) {
    return SerializationResult::fail("I/O error while writing binary scene: " + filepath.string());
  }
  return SerializationResult::ok();
}

[[nodiscard]] SerializationResult load_scene_json(
  const std::filesystem::path& filepath,
  ECS::Registry& out_registry) {
  std::ifstream file(filepath, std::ios::in);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open scene file: " + filepath.string());
  }

  std::ostringstream buffer;
  buffer << file.rdbuf();

  JsonValue root;
  std::string parse_error;
  if (!parse_json(buffer.str(), root, parse_error) || !root.is_object()) {
    return SerializationResult::fail("Invalid .kan JSON: " + parse_error);
  }

  const JsonValue* entities_val = root.find("entities");
  if (entities_val == nullptr || !entities_val->is_array()) {
    return SerializationResult::fail("Scene JSON missing 'entities' array.");
  }

  std::unordered_map<std::uint64_t, ECS::EntityID> id_remap;
  struct PendingParent {
    ECS::EntityID child{ECS::k_null_entity};
    std::uint64_t old_parent{0ULL};
  };
  std::vector<PendingParent> pending_parents;

  for (const JsonValue& ent_val : *entities_val->as_array()) {
    if (!ent_val.is_object()) {
      continue;
    }

    const std::uint64_t old_id = ent_val.find("id")
      ? ent_val.find("id")->as_uint64(0ULL)
      : 0ULL;
    const std::string name = ent_val.find("name")
      ? ent_val.find("name")->as_string("Entity")
      : std::string{"Entity"};

    ECS::Entity entity = out_registry.create_entity(name);
    if (old_id != 0ULL) {
      id_remap[old_id] = entity.get_id();
    }

    if (const JsonValue* tr_val = ent_val.find("transform")) {
      const Math::Vec3 pos = json_to_vec3(tr_val->find("position"), Math::Vec3::zero());
      const Math::Quat rot = json_to_quat(tr_val->find("rotation"));
      const Math::Vec3 scl = json_to_vec3(tr_val->find("scale"), Math::Vec3::one());
      entity.add<ECS::TransformComponent>(pos, rot, scl);
    }

    if (const JsonValue* parent_val = ent_val.find("parent")) {
      const std::uint64_t old_parent = parent_val->as_uint64(0ULL);
      if (old_parent != 0ULL && old_parent != ECS::k_null_entity) {
        pending_parents.push_back(PendingParent{entity.get_id(), old_parent});
      }
    }

    if (const JsonValue* rb_val = ent_val.find("rigidbody3d")) {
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
      rb.linear_velocity = json_to_vec3(rb_val->find("linear_velocity"));
      rb.angular_velocity = json_to_vec3(rb_val->find("angular_velocity"));
    }

    if (const JsonValue* col_val = ent_val.find("collider")) {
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
      col.shape.plane.normal = json_to_vec3(col_val->find("plane_normal"), Math::Vec3::up());
      if (const JsonValue* v = col_val->find("plane_distance")) {
        col.shape.plane.distance = v->as_float(0.0f);
      }
      col.offset = json_to_vec3(col_val->find("offset"));
      if (const JsonValue* v = col_val->find("layer")) {
        col.layer = static_cast<std::uint32_t>(v->as_uint64(0xFFFFFFFFULL));
      }
      if (const JsonValue* v = col_val->find("is_trigger")) {
        col.is_trigger = v->as_bool(false);
      }
    }

    if (const JsonValue* mr_val = ent_val.find("mesh_renderer")) {
      auto& mr = entity.add<ECS::MeshRendererComponent>();
      if (const JsonValue* col_val = mr_val->find("color")) {
        if (const auto* arr = col_val->as_array(); arr != nullptr && arr->size() >= 4U) {
          mr.color = Math::Vec4{
            (*arr)[0].as_float(1.0f),
            (*arr)[1].as_float(1.0f),
            (*arr)[2].as_float(1.0f),
            (*arr)[3].as_float(1.0f)
          };
        }
      }
      if (const JsonValue* v = mr_val->find("is_visible")) {
        mr.is_visible = v->as_bool(true);
      }
      if (const JsonValue* v = mr_val->find("index_count")) {
        mr.index_count = static_cast<std::uint32_t>(v->as_uint64(0ULL));
      }
      if (const JsonValue* v = mr_val->find("metallic")) {
        mr.metallic = v->as_float(0.0f);
      }
      if (const JsonValue* v = mr_val->find("roughness")) {
        mr.roughness = v->as_float(0.5f);
      }
      if (const JsonValue* v = mr_val->find("ao")) {
        mr.ao = v->as_float(1.0f);
      }
      if (const JsonValue* v = mr_val->find("depth_scale")) {
        mr.depth_scale = v->as_float(0.05f);
      }
      if (const JsonValue* v = mr_val->find("tiling")) {
        mr.tiling = v->as_float(1.0f);
      }
      if (const JsonValue* v = mr_val->find("albedo_path")) { mr.albedo_path = v->as_string(); }
      if (const JsonValue* v = mr_val->find("normal_path")) { mr.normal_path = v->as_string(); }
      if (const JsonValue* v = mr_val->find("metallic_path")) { mr.metallic_path = v->as_string(); }
      if (const JsonValue* v = mr_val->find("roughness_path")) { mr.roughness_path = v->as_string(); }
      if (const JsonValue* v = mr_val->find("ao_path")) { mr.ao_path = v->as_string(); }
      if (const JsonValue* v = mr_val->find("depth_path")) { mr.depth_path = v->as_string(); }
    }

    if (const JsonValue* dl_val = ent_val.find("directional_light")) {
      const Math::Vec3 dir = json_to_vec3(
        dl_val->find("direction"),
        Math::Vec3{0.0f, -1.0f, 0.0f});
      const Math::Vec3 color = json_to_vec3(dl_val->find("color"), Math::Vec3::one());
      const float intensity = dl_val->find("intensity")
        ? dl_val->find("intensity")->as_float(1.0f)
        : 1.0f;
      entity.add<ECS::DirectionalLightComponent>(dir, color, intensity);
    }

    if (const JsonValue* pl_val = ent_val.find("point_light")) {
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
  }

  ECS::SceneGraph scene_graph{out_registry};
  for (const PendingParent& pp : pending_parents) {
    const auto it = id_remap.find(pp.old_parent);
    if (it != id_remap.end()) {
      scene_graph.set_parent(pp.child, it->second, false);
    }
  }
  scene_graph.update_transforms();

  return SerializationResult::ok();
}

[[nodiscard]] SerializationResult load_scene_binary(
  const std::filesystem::path& filepath,
  ECS::Registry& out_registry) {
  std::ifstream file(filepath, std::ios::in | std::ios::binary);
  if (!file.is_open()) {
    return SerializationResult::fail("Failed to open binary scene file: " + filepath.string());
  }

  std::array<char, 4U> magic{};
  if (!file.read(magic.data(), magic.size()) || magic != k_kanbin_magic) {
    return SerializationResult::fail("Invalid .kanbin magic header.");
  }

  std::uint32_t version = 0U;
  std::uint32_t count = 0U;
  if (!read_pod(file, version) || version != k_kanbin_version || !read_pod(file, count)) {
    return SerializationResult::fail("Unsupported or corrupt .kanbin header.");
  }

  std::unordered_map<std::uint64_t, ECS::EntityID> id_remap;
  struct PendingParent {
    ECS::EntityID child{ECS::k_null_entity};
    std::uint64_t old_parent{0ULL};
  };
  std::vector<PendingParent> pending_parents;

  for (std::uint32_t i = 0U; i < count; ++i) {
    std::uint64_t old_id = 0ULL;
    std::string name;
    std::uint32_t mask = 0U;
    if (!read_pod(file, old_id) || !read_string(file, name) || !read_pod(file, mask)) {
      return SerializationResult::fail("Corrupt entity record in .kanbin.");
    }

    ECS::Entity entity = out_registry.create_entity(name);
    id_remap[old_id] = entity.get_id();

    if (mask & CompBit_Transform) {
      Math::Vec3 pos{};
      Math::Quat rot{};
      Math::Vec3 scl{};
      if (!read_vec3(file, pos) ||
          !read_quat(file, rot) ||
          !read_vec3(file, scl, Math::Vec3::one())) {
        return SerializationResult::fail("Corrupt transform in .kanbin.");
      }
      entity.add<ECS::TransformComponent>(pos, rot, scl);
    }

    if (mask & CompBit_Relationship) {
      ECS::EntityID old_parent = ECS::k_null_entity;
      if (!read_pod(file, old_parent)) {
        return SerializationResult::fail("Corrupt relationship in .kanbin.");
      }
      if (old_parent != ECS::k_null_entity) {
        pending_parents.push_back(PendingParent{entity.get_id(), old_parent});
      }
    }

    if (mask & CompBit_RigidBody3D) {
      std::uint8_t btype = 1U;
      std::uint8_t grav = 1U;
      auto& rb = entity.add<Physics::RigidBody3DComponent>();
      if (!read_pod(file, btype) ||
          !read_pod(file, rb.mass) ||
          !read_pod(file, rb.linear_damping) ||
          !read_pod(file, rb.angular_damping) ||
          !read_pod(file, rb.restitution) ||
          !read_pod(file, rb.friction) ||
          !read_pod(file, grav) ||
          !read_vec3(file, rb.linear_velocity) ||
          !read_vec3(file, rb.angular_velocity)) {
        return SerializationResult::fail("Corrupt rigidbody3d in .kanbin.");
      }
      rb.type = static_cast<Physics::BodyType>(btype);
      rb.mass = sanitize_float(rb.mass, 1.0f);
      rb.linear_damping = sanitize_float(rb.linear_damping, 0.05f);
      rb.angular_damping = sanitize_float(rb.angular_damping, 0.05f);
      rb.restitution = sanitize_float(rb.restitution, 0.2f);
      rb.friction = sanitize_float(rb.friction, 0.5f);
      rb.use_gravity = (grav != 0U);
      rb.set_mass(rb.mass);
    }

    if (mask & CompBit_Collider) {
      std::uint8_t stype = 0U;
      std::uint8_t trig = 0U;
      auto& col = entity.add<Physics::ColliderComponent>();
      if (!read_pod(file, stype) ||
          !read_vec3(file, col.shape.box.half_extents, Math::Vec3{0.5f, 0.5f, 0.5f}) ||
          !read_pod(file, col.shape.sphere.radius) ||
          !read_vec3(file, col.shape.plane.normal, Math::Vec3::up()) ||
          !read_pod(file, col.shape.plane.distance) ||
          !read_vec3(file, col.offset) ||
          !read_pod(file, col.layer) ||
          !read_pod(file, trig)) {
        return SerializationResult::fail("Corrupt collider in .kanbin.");
      }
      col.shape.type = static_cast<Physics::ColliderType>(stype);
      col.shape.sphere.radius = sanitize_float(col.shape.sphere.radius, 0.5f);
      col.shape.plane.distance = sanitize_float(col.shape.plane.distance, 0.0f);
      col.is_trigger = (trig != 0U);
    }

    if (mask & CompBit_DirectionalLight) {
      Math::Vec3 dir{};
      Math::Vec3 col{};
      float intensity = 1.0f;
      if (!read_vec3(file, dir, Math::Vec3{0.0f, -1.0f, 0.0f}) ||
          !read_vec3(file, col, Math::Vec3::one()) ||
          !read_pod(file, intensity)) {
        return SerializationResult::fail("Corrupt directional light in .kanbin.");
      }
      entity.add<ECS::DirectionalLightComponent>(dir, col, sanitize_float(intensity, 1.0f));
    }

    if (mask & CompBit_PointLight) {
      Math::Vec3 col{};
      float intensity = 1.0f;
      float radius = 10.0f;
      float falloff = 1.0f;
      if (!read_vec3(file, col, Math::Vec3::one()) ||
          !read_pod(file, intensity) ||
          !read_pod(file, radius) ||
          !read_pod(file, falloff)) {
        return SerializationResult::fail("Corrupt point light in .kanbin.");
      }
      entity.add<ECS::PointLightComponent>(
        col,
        sanitize_float(intensity, 1.0f),
        sanitize_float(radius, 10.0f),
        sanitize_float(falloff, 1.0f));
    }

    if (mask & CompBit_MeshRenderer) {
      auto& mr = entity.add<ECS::MeshRendererComponent>();
      std::uint8_t vis = 1U;
      if (!read_pod(file, mr.color.x) ||
          !read_pod(file, mr.color.y) ||
          !read_pod(file, mr.color.z) ||
          !read_pod(file, mr.color.w) ||
          !read_pod(file, vis) ||
          !read_pod(file, mr.index_count)) {
        return SerializationResult::fail("Corrupt mesh_renderer in .kanbin.");
      }
      mr.color.x = sanitize_float(mr.color.x, 1.0f);
      mr.color.y = sanitize_float(mr.color.y, 1.0f);
      mr.color.z = sanitize_float(mr.color.z, 1.0f);
      mr.color.w = sanitize_float(mr.color.w, 1.0f);
      mr.is_visible = (vis != 0U);
    }
  }

  ECS::SceneGraph scene_graph{out_registry};
  for (const PendingParent& pp : pending_parents) {
    const auto it = id_remap.find(pp.old_parent);
    if (it != id_remap.end()) {
      scene_graph.set_parent(pp.child, it->second, false);
    }
  }
  scene_graph.update_transforms();

  return SerializationResult::ok();
}

} // namespace

SerializationResult save_scene(const ECS::Registry& registry,
                                 const std::filesystem::path& filepath,
                                 const std::filesystem::path& project_root) {
  (void)project_root;
  std::error_code ec;
  if (filepath.has_parent_path()) {
    std::filesystem::create_directories(filepath.parent_path(), ec);
  }

  auto& mutable_registry = const_cast<ECS::Registry&>(registry);
  if (filepath.extension() == ".kanbin") {
    return save_scene_binary(mutable_registry, filepath);
  }
  return save_scene_json(mutable_registry, filepath);
}

SerializationResult load_scene(const std::filesystem::path& filepath,
                                 ECS::Registry& out_registry,
                                 const std::filesystem::path& project_root) {
  (void)project_root;
  if (filepath.extension() == ".kanbin") {
    return load_scene_binary(filepath, out_registry);
  }
  return load_scene_json(filepath, out_registry);
}

} // namespace KanVerse::Serialization
