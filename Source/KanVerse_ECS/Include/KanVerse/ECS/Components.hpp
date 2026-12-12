/**
 * @file Components.hpp
 * @brief Core scene graph, rendering, camera, and lighting ECS components.
 *
 * Defines TagComponent, TransformComponent, MeshRendererComponent,
 * CameraComponent, DirectionalLightComponent, and PointLightComponent under
 * KanVerse::ECS.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Math/Mat4x4.hpp>
#include <KanVerse/Math/Quat.hpp>
#include <KanVerse/Math/Vec3.hpp>
#include <KanVerse/Math/Vec4.hpp>
#include <KanVerse/Renderer/Camera/Camera.hpp>
#include <KanVerse/Renderer/Metal/MetalBuffer.hpp>
#include <KanVerse/Renderer/Metal/MetalTexture.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace KanVerse::ECS {

class ScriptableEntity;

/**
 * @struct TagComponent
 * @brief Human-readable debug and editor name attached to an entity.
 */
struct TagComponent {
  /// Display name of the entity.
  std::string tag{"Entity"};

  /**
   * @brief Default-constructs a TagComponent named "Entity".
   */
  TagComponent() = default;

  /**
   * @brief Constructs a TagComponent with an explicit name.
   *
   * @param in_tag Entity display name.
   */
  explicit TagComponent(std::string in_tag)
    : tag(std::move(in_tag)) {}
};

/**
 * @struct TransformComponent
 * @brief 3D affine transform (Translation * Rotation * Scale) with dirty caching.
 */
struct TransformComponent {
  /// Local-space position offset.
  Math::Vec3 translation{0.0f, 0.0f, 0.0f};

  /// Local-space unit orientation quaternion.
  Math::Quat rotation{Math::Quat::identity()};

  /// Local-space non-uniform scale factors.
  Math::Vec3 scale{1.0f, 1.0f, 1.0f};

  /// Cached local-space T * R * S affine matrix.
  mutable Math::Mat4x4 local_transform{Math::Mat4x4::identity()};

  /// Cached world-space hierarchical transform matrix solved by SceneGraph.
  Math::Mat4x4 world_transform{Math::Mat4x4::identity()};

  /// Dirty flag indicating local or hierarchical transforms need recomputation.
  mutable bool is_dirty{true};

  /**
   * @brief Default-constructs an identity TransformComponent.
   */
  TransformComponent() noexcept = default;

  /**
   * @brief Constructs a TransformComponent with an initial translation.
   *
   * @param in_translation Initial position vector.
   */
  explicit TransformComponent(const Math::Vec3& in_translation) noexcept
    : translation(in_translation) {}

  /**
   * @brief Constructs a TransformComponent with initial translation and scale.
   *
   * @param in_translation Initial position vector.
   * @param in_scale Initial scale vector.
   */
  TransformComponent(const Math::Vec3& in_translation,
                     const Math::Vec3& in_scale) noexcept
    : translation(in_translation)
    , scale(in_scale) {}

  /**
   * @brief Constructs a TransformComponent with explicit T, R, and S.
   *
   * @param in_translation Initial position vector.
   * @param in_rotation Initial unit orientation quaternion.
   * @param in_scale Initial scale vector.
   */
  TransformComponent(const Math::Vec3& in_translation,
                     const Math::Quat& in_rotation,
                     const Math::Vec3& in_scale) noexcept
    : translation(in_translation)
    , rotation(in_rotation)
    , scale(in_scale) {}

  /**
   * @brief Sets translation and marks the cached matrix dirty.
   *
   * @param in_translation New translation vector.
   */
  void set_translation(const Math::Vec3& in_translation) noexcept {
    translation = in_translation;
    is_dirty = true;
  }

  /**
   * @brief Sets quaternion orientation and marks the cached matrix dirty.
   *
   * @param in_rotation New orientation quaternion.
   */
  void set_rotation(const Math::Quat& in_rotation) noexcept {
    rotation = in_rotation;
    is_dirty = true;
  }

  /**
   * @brief Sets orientation from Euler angles in radians (pitch, yaw, roll).
   *
   * @param euler_rad Euler angles (x = pitch, y = yaw, z = roll) in radians.
   */
  void set_rotation_euler(const Math::Vec3& euler_rad) noexcept {
    rotation = Math::Quat::from_euler(euler_rad.x, euler_rad.y, euler_rad.z);
    is_dirty = true;
  }

  /**
   * @brief Sets scale factors and marks the cached matrix dirty.
   *
   * @param in_scale New scale vector.
   */
  void set_scale(const Math::Vec3& in_scale) noexcept {
    scale = in_scale;
    is_dirty = true;
  }

  /**
   * @brief Recomputes local_transform if dirty or if T/R/S fields changed directly.
   *
   * @return true if local_transform was dirty or recomputed, false otherwise.
   */
  bool sync_local_transform() const noexcept {
    const bool fields_changed =
      (translation != m_last_translation) ||
      (rotation != m_last_rotation) ||
      (scale != m_last_scale);

    if (is_dirty || fields_changed) {
      local_transform =
        Math::Mat4x4::translate(translation) *
        rotation.to_mat4() *
        Math::Mat4x4::scale(scale);
      m_last_translation = translation;
      m_last_rotation = rotation;
      m_last_scale = scale;
      is_dirty = true;
      return true;
    }

    return false;
  }

  /**
   * @brief Computes or returns the cached column-major T * R * S local matrix.
   *
   * @return Column-major 4x4 affine local model matrix.
   */
  [[nodiscard]] Math::Mat4x4 get_transform() const noexcept {
    (void)sync_local_transform();
    return local_transform;
  }

private:
  mutable Math::Vec3 m_last_translation{0.0f, 0.0f, 0.0f};
  mutable Math::Quat m_last_rotation{Math::Quat::identity()};
  mutable Math::Vec3 m_last_scale{1.0f, 1.0f, 1.0f};
};

/**
 * @struct MeshRendererComponent
 * @brief GPU vertex/index buffer references and surface tint for mesh draw calls.
 */
struct MeshRendererComponent {
  /// Shared Metal GPU vertex buffer.
  std::shared_ptr<Renderer::Metal::MetalBuffer> vertex_buffer{};

  /// Shared Metal GPU index buffer.
  std::shared_ptr<Renderer::Metal::MetalBuffer> index_buffer{};

  /// Optional albedo Texture2D bound to fragment slot 0.
  std::shared_ptr<Renderer::Texture2D> texture{};

  /// Optional tangent-space normal Texture2D.
  std::shared_ptr<Renderer::Texture2D> normal_texture{};

  /// Optional metallic Texture2D.
  std::shared_ptr<Renderer::Texture2D> metallic_texture{};

  /// Optional roughness Texture2D.
  std::shared_ptr<Renderer::Texture2D> roughness_texture{};

  /// Optional ambient occlusion Texture2D.
  std::shared_ptr<Renderer::Texture2D> ao_texture{};

  /// Optional height/depth Texture2D for parallax/displacement.
  std::shared_ptr<Renderer::Texture2D> depth_texture{};

  /// Virtual/disk paths for serialized PBR texture slots.
  std::string albedo_path{};
  std::string normal_path{};
  std::string metallic_path{};
  std::string roughness_path{};
  std::string ao_path{};
  std::string depth_path{};

  /// Number of indices to draw from index_buffer.
  std::uint32_t index_count{0};

  /// Linear RGBA surface tint color.
  Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};

  /// Scalar PBR metallic factor in [0, 1] (used when metallic_texture is null).
  float metallic{0.0f};

  /// Scalar PBR roughness factor in [0.04, 1] (used when roughness_texture is null).
  float roughness{0.5f};

  /// Scalar ambient occlusion factor in [0, 1] (used when ao_texture is null).
  float ao{1.0f};

  /// Parallax depth scale when depth_texture is bound.
  float depth_scale{0.05f};

  /// Uniform UV tiling multiplier.
  float tiling{1.0f};

  /// Controls whether this mesh is submitted during rendering.
  bool is_visible{true};

  /**
   * @brief Default-constructs an empty MeshRendererComponent.
   */
  MeshRendererComponent() = default;

  /**
   * @brief Constructs a MeshRendererComponent with GPU buffers and tint color.
   *
   * @param in_vertex_buffer Shared vertex buffer.
   * @param in_index_buffer Shared index buffer.
   * @param in_index_count Index count to submit.
   * @param in_color Linear RGBA tint color.
   * @param in_visible Visibility flag.
   */
  MeshRendererComponent(std::shared_ptr<Renderer::Metal::MetalBuffer> in_vertex_buffer,
                        std::shared_ptr<Renderer::Metal::MetalBuffer> in_index_buffer,
                        std::uint32_t in_index_count,
                        const Math::Vec4& in_color = Math::Vec4{1.0f, 1.0f, 1.0f, 1.0f},
                        bool in_visible = true,
                        std::shared_ptr<Renderer::Texture2D> in_texture = nullptr)
    : vertex_buffer(std::move(in_vertex_buffer))
    , index_buffer(std::move(in_index_buffer))
    , texture(std::move(in_texture))
    , index_count(in_index_count)
    , color(in_color)
    , is_visible(in_visible) {}
};

/**
 * @struct CameraComponent
 * @brief Binds a Renderer Camera instance and primary viewport selection flags.
 */
struct CameraComponent {
  /// Marks this camera as the active primary scene camera.
  bool is_primary{true};

  /// Prevents automatic aspect-ratio updates on viewport resize when true.
  bool fixed_aspect_ratio{false};

  /// Shared polymorphic camera instance.
  std::shared_ptr<Renderer::Camera::Camera> camera{};
};

/**
 * @struct DirectionalLightComponent
 * @brief Infinite-distance directional light source (sun/sky key light).
 */
struct DirectionalLightComponent {
  /// World-space light propagation direction.
  Math::Vec3 direction{-0.5f, -1.0f, -0.3f};

  /// Linear RGB light color.
  Math::Vec3 color{1.0f, 1.0f, 1.0f};

  /// Luminous intensity multiplier.
  float intensity{1.0f};
};

/**
 * @struct PointLightComponent
 * @brief Omnidirectional local point light with attenuation radius and falloff.
 */
struct PointLightComponent {
  /// Linear RGB light color.
  Math::Vec3 color{1.0f, 1.0f, 1.0f};

  /// Luminous intensity multiplier.
  float intensity{1.0f};

  /// Maximum effective attenuation radius in meters.
  float radius{10.0f};

  /// Distance falloff exponent.
  float falloff{1.0f};
};

/**
 * @struct NativeScriptComponent
 * @brief Binds a heap-allocated C++ ScriptableEntity subclass to an entity.
 */
struct NativeScriptComponent {
  /// Active script instance (nullptr until first NativeScriptSystem tick).
  ScriptableEntity* instance{nullptr};

  /// Factory function pointer allocating the bound ScriptableEntity subclass.
  ScriptableEntity* (*instantiate_script)(){nullptr};

  /// Destructor function pointer releasing the bound ScriptableEntity instance.
  void (*destroy_script)(NativeScriptComponent*){nullptr};

  /**
   * @brief Binds a ScriptableEntity-derived script type T to this component.
   *
   * @tparam T Script class deriving from KanVerse::ECS::ScriptableEntity.
   */
  template <typename T>
  void bind() noexcept {
    instantiate_script = []() -> ScriptableEntity* {
      return static_cast<ScriptableEntity*>(new T());
    };
    destroy_script = [](NativeScriptComponent* nsc) {
      delete static_cast<T*>(nsc->instance);
      nsc->instance = nullptr;
    };
  }
};

} // namespace KanVerse::ECS
