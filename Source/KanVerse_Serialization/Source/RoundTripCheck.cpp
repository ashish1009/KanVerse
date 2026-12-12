/**
 * @file RoundTripCheck.cpp
 * @brief Implementation of KanVerse::Serialization::RunSceneRoundTripCheck.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Serialization/RoundTripCheck.hpp>
#include <KanVerse/Serialization/SceneSerializer.hpp>

#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/EntityID.hpp>
#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>

namespace KanVerse::Serialization {

namespace {

constexpr float k_roundtrip_eps{1e-4f};

[[nodiscard]] bool nearly_equal(float a, float b) noexcept {
  return std::isfinite(a) && std::isfinite(b) && std::fabs(a - b) <= k_roundtrip_eps;
}

[[nodiscard]] bool vec3_finite(const Math::Vec3& v) noexcept {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

[[nodiscard]] bool vec3_nearly_equal(const Math::Vec3& a, const Math::Vec3& b) noexcept {
  return nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) && nearly_equal(a.z, b.z);
}

[[nodiscard]] bool quat_finite(const Math::Quat& q) noexcept {
  return std::isfinite(q.x) && std::isfinite(q.y) &&
         std::isfinite(q.z) && std::isfinite(q.w);
}

[[nodiscard]] bool quat_nearly_equal(const Math::Quat& a, const Math::Quat& b) noexcept {
  if (!quat_finite(a) || !quat_finite(b)) {
    return false;
  }
  const bool sameSign =
    nearly_equal(a.x, b.x) && nearly_equal(a.y, b.y) &&
    nearly_equal(a.z, b.z) && nearly_equal(a.w, b.w);
  const bool negatedSign =
    nearly_equal(a.x, -b.x) && nearly_equal(a.y, -b.y) &&
    nearly_equal(a.z, -b.z) && nearly_equal(a.w, -b.w);
  return sameSign || negatedSign;
}

void collect_entities(ECS::Registry& reg, std::vector<ECS::EntityID>& outEntities) {
  outEntities.clear();
  auto view = reg.view<ECS::TagComponent>();
  for (const ECS::EntityID id : view) {
    outEntities.push_back(id);
  }
}

void diff_registries(const char* formatLabel,
                     ECS::Registry& src,
                     ECS::Registry& dst,
                     std::vector<std::string>& outMismatches) {
  if (src.get_alive_count() != dst.get_alive_count()) {
    outMismatches.push_back(std::format(
      "[{}] Entity count mismatch: expected {}, got {}.",
      formatLabel, src.get_alive_count(), dst.get_alive_count()));
    return;
  }

  std::vector<ECS::EntityID> srcIds;
  std::vector<ECS::EntityID> dstIds;
  collect_entities(src, srcIds);
  collect_entities(dst, dstIds);

  if (srcIds.size() != dstIds.size()) {
    outMismatches.push_back(std::format(
      "[{}] Tagged entity count mismatch: expected {}, got {}.",
      formatLabel, srcIds.size(), dstIds.size()));
    return;
  }

  for (std::size_t i = 0U; i < srcIds.size(); ++i) {
    const ECS::EntityID a = srcIds[i];
    const ECS::EntityID b = dstIds[i];

    const auto& tagA = src.get<ECS::TagComponent>(a);
    const auto& tagB = dst.get<ECS::TagComponent>(b);
    if (tagA.tag != tagB.tag) {
      outMismatches.push_back(std::format(
        "[{}] Entity #{} tag mismatch: '{}' vs '{}'.",
        formatLabel, i, tagA.tag, tagB.tag));
    }

    if (src.has<ECS::TransformComponent>(a) != dst.has<ECS::TransformComponent>(b)) {
      outMismatches.push_back(std::format(
        "[{}] Entity '{}' TransformComponent presence mismatch.",
        formatLabel, tagA.tag));
    } else if (src.has<ECS::TransformComponent>(a)) {
      const auto& tfA = src.get<ECS::TransformComponent>(a);
      const auto& tfB = dst.get<ECS::TransformComponent>(b);
      if (!vec3_finite(tfB.translation) || !quat_finite(tfB.rotation) || !vec3_finite(tfB.scale)) {
        outMismatches.push_back(std::format(
          "[{}] Entity '{}' reloaded Transform contains NaN/Inf.",
          formatLabel, tagA.tag));
      } else if (!vec3_nearly_equal(tfA.translation, tfB.translation) ||
                 !quat_nearly_equal(tfA.rotation, tfB.rotation) ||
                 !vec3_nearly_equal(tfA.scale, tfB.scale)) {
        outMismatches.push_back(std::format(
          "[{}] Entity '{}' Transform mismatch beyond epsilon 1e-4.",
          formatLabel, tagA.tag));
      }
    }

    if (src.has<Physics::RigidBody3DComponent>(a) != dst.has<Physics::RigidBody3DComponent>(b)) {
      outMismatches.push_back(std::format(
        "[{}] Entity '{}' RigidBody3DComponent presence mismatch.",
        formatLabel, tagA.tag));
    } else if (src.has<Physics::RigidBody3DComponent>(a)) {
      const auto& rbA = src.get<Physics::RigidBody3DComponent>(a);
      const auto& rbB = dst.get<Physics::RigidBody3DComponent>(b);
      if (rbA.type != rbB.type ||
          rbA.use_gravity != rbB.use_gravity ||
          !nearly_equal(rbA.mass, rbB.mass) ||
          !nearly_equal(rbA.restitution, rbB.restitution) ||
          !nearly_equal(rbA.friction, rbB.friction)) {
        outMismatches.push_back(std::format(
          "[{}] Entity '{}' RigidBody3DComponent field mismatch.",
          formatLabel, tagA.tag));
      }
    }

    if (src.has<Physics::ColliderComponent>(a) != dst.has<Physics::ColliderComponent>(b)) {
      outMismatches.push_back(std::format(
        "[{}] Entity '{}' ColliderComponent presence mismatch.",
        formatLabel, tagA.tag));
    } else if (src.has<Physics::ColliderComponent>(a)) {
      const auto& colA = src.get<Physics::ColliderComponent>(a);
      const auto& colB = dst.get<Physics::ColliderComponent>(b);
      bool shapeMatch = (colA.shape.type == colB.shape.type) &&
                        (colA.is_trigger == colB.is_trigger);
      if (shapeMatch) {
        switch (colA.shape.type) {
          case Physics::ColliderType::Box:
            shapeMatch = vec3_nearly_equal(colA.shape.box.half_extents,
                                           colB.shape.box.half_extents);
            break;
          case Physics::ColliderType::Sphere:
            shapeMatch = nearly_equal(colA.shape.sphere.radius, colB.shape.sphere.radius);
            break;
          case Physics::ColliderType::Plane:
            shapeMatch = vec3_nearly_equal(colA.shape.plane.normal, colB.shape.plane.normal) &&
                         nearly_equal(colA.shape.plane.distance, colB.shape.plane.distance);
            break;
          case Physics::ColliderType::Mesh:
            break;
        }
      }
      if (!shapeMatch) {
        outMismatches.push_back(std::format(
          "[{}] Entity '{}' ColliderComponent field mismatch.",
          formatLabel, tagA.tag));
      }
    }
  }
}

} // namespace

RoundTripReport RunSceneRoundTripCheck(
  const ECS::Registry& sourceRegistry,
  const std::filesystem::path& tempDir,
  const std::filesystem::path& projectRoot,
  std::span<const std::uint64_t> referencedAssetHandles) {
  RoundTripReport report{};
  report.entityCount = sourceRegistry.get_alive_count();

  for (std::size_t i = 0U; i < referencedAssetHandles.size(); ++i) {
    if (referencedAssetHandles[i] == 0ULL) {
      report.mismatches.push_back(std::format(
        "Referenced AssetHandle at index {} is invalid (0).", i));
    }
  }

  std::error_code ec;
  std::filesystem::create_directories(tempDir, ec);
  const std::filesystem::path jsonPath = tempDir / "__kanverse_roundtrip.kan";
  const std::filesystem::path binPath = tempDir / "__kanverse_roundtrip.kanbin";

  auto& mutableSrc = const_cast<ECS::Registry&>(sourceRegistry);

  {
    const auto t0 = std::chrono::steady_clock::now();
    const auto saveRes = save_scene(sourceRegistry, jsonPath, projectRoot);
    if (!saveRes.success) {
      report.mismatches.push_back(std::format("[JSON] Save failed: {}", saveRes.error_message));
    } else {
      ECS::Registry scratch;
      const auto loadRes = load_scene(jsonPath, scratch, projectRoot);
      if (!loadRes.success) {
        report.mismatches.push_back(std::format("[JSON] Load failed: {}", loadRes.error_message));
      } else {
        diff_registries("JSON", mutableSrc, scratch, report.mismatches);
      }
    }
    const auto t1 = std::chrono::steady_clock::now();
    report.jsonMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
  }

  {
    const auto t0 = std::chrono::steady_clock::now();
    const auto saveRes = save_scene(sourceRegistry, binPath, projectRoot);
    if (!saveRes.success) {
      report.mismatches.push_back(std::format("[BIN] Save failed: {}", saveRes.error_message));
    } else {
      ECS::Registry scratch;
      const auto loadRes = load_scene(binPath, scratch, projectRoot);
      if (!loadRes.success) {
        report.mismatches.push_back(std::format("[BIN] Load failed: {}", loadRes.error_message));
      } else {
        diff_registries("BIN", mutableSrc, scratch, report.mismatches);
      }
    }
    const auto t1 = std::chrono::steady_clock::now();
    report.binaryMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
  }

  std::filesystem::remove(jsonPath, ec);
  std::filesystem::remove(binPath, ec);

  report.passed = report.mismatches.empty();
  return report;
}

} // namespace KanVerse::Serialization
