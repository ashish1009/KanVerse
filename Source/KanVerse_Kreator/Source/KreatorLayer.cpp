/**
 * @file KreatorLayer.cpp
 * @brief Implementation of KanVerse::Kreator::KreatorLayer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Concurrency/TaskScheduler.hpp>
#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/ECS/ComponentEventBus.hpp>
#include <KanVerse/ECS/Components.hpp>
#include <KanVerse/ECS/ECS.hpp>
#include <KanVerse/ECS/RelationshipComponent.hpp>
#include <KanVerse/ECS/SceneGraph.hpp>
#include <KanVerse/ECS/ScriptableEntity.hpp>
#include <KanVerse/ECS/Systems/NativeScriptSystem.hpp>
#include <KanVerse/Kreator/KreatorLayer.hpp>
#include <KanVerse/Math/Math.hpp>
#include <KanVerse/Platform/Clipboard.hpp>
#include <KanVerse/Platform/Input.hpp>
#include <KanVerse/Renderer/Shaders/BasicShaderSource.hpp>
#include <KanVerse/Renderer/VertexLayout.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>

namespace KanVerse::Kreator {

namespace {

/**
 * @struct TransformUniforms
 * @brief 64-byte MVP uniform payload bound to vertex shader buffer(1).
 */
struct alignas(16) TransformUniforms {
  /// Combined Model-View-Projection matrix.
  KanVerse::Math::Mat4x4 mvp{};
};
static_assert(sizeof(TransformUniforms) == 64, "TransformUniforms must be 64 bytes");

/**
 * @struct TransientFramePacket
 * @brief Per-frame scratch payload allocated from EngineContext::get_frame_arena().
 */
struct alignas(64) TransientFramePacket {
  /// Monotonic frame counter.
  std::uint64_t frame_index{0};
  /// Frame delta time in seconds.
  double delta_seconds{0.0};
};

/**
 * @brief Creates the GPU vertex buffer for the 24-vertex colored unit cube.
 *
 * @param device Initialized MetalDevice.
 * @return MetalBuffer containing the cube vertices.
 */
[[nodiscard]] KanVerse::Renderer::Metal::MetalBuffer create_cube_vertex_buffer(
  KanVerse::Renderer::Metal::MetalDevice& device) {
  using KanVerse::Math::Vec3;
  using KanVerse::Math::Vec4;

  const KanVerse::Renderer::Vertex cube_vertices[] = {
    // Front (+Z, Red)
    { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.25f, 0.25f, 1.0f} },
    { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.95f, 0.35f, 0.25f, 1.0f} },
    { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.45f, 0.30f, 1.0f} },
    { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.90f, 0.20f, 0.20f, 1.0f} },
    // Back (-Z, Cyan)
    { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.90f, 1.0f} },
    { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.15f, 0.85f, 0.95f, 1.0f} },
    { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.25f, 0.90f, 1.00f, 1.0f} },
    { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.10f, 0.75f, 0.85f, 1.0f} },
    // Left (-X, Green)
    { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.85f, 0.35f, 1.0f} },
    { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.25f, 0.90f, 0.40f, 1.0f} },
    { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.35f, 0.95f, 0.45f, 1.0f} },
    { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.15f, 0.80f, 0.30f, 1.0f} },
    // Right (+X, Magenta)
    { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.85f, 0.25f, 0.85f, 1.0f} },
    { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.90f, 0.30f, 0.90f, 1.0f} },
    { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{0.95f, 0.40f, 0.95f, 1.0f} },
    { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{0.80f, 0.20f, 0.80f, 1.0f} },
    // Top (+Y, Yellow)
    { Vec3{-0.5f,  0.5f,  0.5f}, Vec4{0.95f, 0.85f, 0.20f, 1.0f} },
    { Vec3{ 0.5f,  0.5f,  0.5f}, Vec4{1.00f, 0.90f, 0.25f, 1.0f} },
    { Vec3{ 0.5f,  0.5f, -0.5f}, Vec4{1.00f, 0.95f, 0.35f, 1.0f} },
    { Vec3{-0.5f,  0.5f, -0.5f}, Vec4{0.90f, 0.80f, 0.15f, 1.0f} },
    // Bottom (-Y, Blue)
    { Vec3{-0.5f, -0.5f, -0.5f}, Vec4{0.20f, 0.40f, 0.95f, 1.0f} },
    { Vec3{ 0.5f, -0.5f, -0.5f}, Vec4{0.25f, 0.45f, 1.00f, 1.0f} },
    { Vec3{ 0.5f, -0.5f,  0.5f}, Vec4{0.35f, 0.55f, 1.00f, 1.0f} },
    { Vec3{-0.5f, -0.5f,  0.5f}, Vec4{0.15f, 0.35f, 0.90f, 1.0f} }
  };

  return KanVerse::Renderer::Metal::MetalBuffer{
    device,
    cube_vertices,
    sizeof(cube_vertices),
    KanVerse::Renderer::Metal::BufferType::Vertex
  };
}

/**
 * @brief Creates the GPU index buffer for the 36-index unit cube.
 *
 * @param device Initialized MetalDevice.
 * @return MetalBuffer containing the cube indices.
 */
[[nodiscard]] KanVerse::Renderer::Metal::MetalBuffer create_cube_index_buffer(
  KanVerse::Renderer::Metal::MetalDevice& device) {
  const std::uint16_t cube_indices[] = {
     0,  1,  2,   0,  2,  3,
     4,  5,  6,   4,  6,  7,
     8,  9, 10,   8, 10, 11,
    12, 13, 14,  12, 14, 15,
    16, 17, 18,  16, 18, 19,
    20, 21, 22,  20, 22, 23
  };

  return KanVerse::Renderer::Metal::MetalBuffer{
    device,
    cube_indices,
    sizeof(cube_indices),
    KanVerse::Renderer::Metal::BufferType::Index
  };
}

struct MockPosition {
  float x{0.0f};
  float y{0.0f};
  float z{0.0f};
};

struct MockVelocity {
  float vx{0.0f};
  float vy{0.0f};
  float vz{0.0f};
};

void verify_ecs_subsystem() {
  using namespace KanVerse::ECS;

  static_assert(sizeof(EntityID) == 8, "EntityID must be 64 bits");
  KV_LOG_INFO("ECS registry initialized. Verifying generational sparse sets...");

  Registry registry;
  constexpr std::size_t k_test_count = 10000;
  std::vector<EntityID> entities;
  entities.reserve(k_test_count);

  for (std::size_t i = 0; i < k_test_count; ++i) {
    Entity entity{registry.create(), &registry};
    entity.add<MockPosition>(static_cast<float>(i), 0.0f, 0.0f);
    entity.add<MockVelocity>(1.0f, 0.5f, -0.25f);
    entities.push_back(entity.get_id());
  }

  std::size_t visited = 0;
  registry.view<MockPosition, MockVelocity>().each(
    [&visited](EntityID /*id*/, MockPosition& pos, const MockVelocity& vel) {
      pos.x += vel.vx;
      pos.y += vel.vy;
      pos.z += vel.vz;
      ++visited;
    });
  KV_CORE_ASSERT(visited == k_test_count, "ECS View did not visit all 10,000 entities!");

  // Verify generational reuse on index 0
  const EntityID original_zero = entities[0];
  KV_CORE_ASSERT(get_entity_index(original_zero) == 0, "Expected first entity index 0!");
  KV_CORE_ASSERT(get_entity_version(original_zero) == 1, "Expected initial version 1!");

  registry.destroy(original_zero);
  KV_CORE_ASSERT(!registry.is_valid(original_zero), "Destroyed entity should be invalid!");
  KV_CORE_ASSERT(!registry.has<MockPosition>(original_zero), "Stale handle must not resolve!");

  const EntityID recycled = registry.create();
  KV_CORE_ASSERT(get_entity_index(recycled) == 0, "Expected recycled index 0!");
  KV_CORE_ASSERT(get_entity_version(recycled) == 2, "Expected incremented version 2!");
  registry.emplace<MockPosition>(recycled, 42.0f, 0.0f, 0.0f);
  registry.emplace<MockVelocity>(recycled, 0.0f, 0.0f, 0.0f);

  // Enqueue deferred deletions mid-iteration and flush at boundary
  std::size_t deferred_count = 0;
  registry.view<MockPosition>().each(
    [&registry, &deferred_count](EntityID id, const MockPosition& /*pos*/) {
      if ((get_entity_index(id) % 2U) == 0U) {
        registry.destroy_deferred(id);
        ++deferred_count;
      }
    });
  KV_CORE_ASSERT(registry.get_alive_count() == k_test_count,
                 "Deferred deletions must not mutate alive count before flush!");

  registry.flush_deferred();
  KV_CORE_ASSERT(registry.get_alive_count() == (k_test_count - deferred_count),
                 "Deferred flush failed to destroy queued entities!");

  // Verify SceneGraph cycle detection guard
  SceneGraph test_graph{registry};
  const EntityID node_a = registry.create();
  const EntityID node_b = registry.create();
  test_graph.set_parent(node_b, node_a);
  test_graph.set_parent(node_a, node_b);
  KV_CORE_ASSERT(!test_graph.is_descendant_of(node_a, node_b),
                 "SceneGraph cycle guard failed to block cyclic parenting!");

  KV_LOG_INFO(
    "ECS verification passed: 10,000 entities processed, generational reuse and deferred flush operational.");
}

void verify_task_scheduler() {
  using namespace KanVerse::Core::Concurrency;

  auto& scheduler = TaskScheduler::get();
  constexpr std::size_t k_element_count = 10000;
  constexpr std::size_t k_batch_size = 256;
  std::vector<float> values(k_element_count, 0.0f);

  const auto start_time = std::chrono::high_resolution_clock::now();
  scheduler.parallel_for(k_element_count, k_batch_size, [&values](std::size_t i) {
    values[i] = (static_cast<float>(i) * 2.0f) + 1.0f;
  });
  const auto end_time = std::chrono::high_resolution_clock::now();

  for (std::size_t i = 0; i < k_element_count; ++i) {
    const float expected = (static_cast<float>(i) * 2.0f) + 1.0f;
    KV_CORE_ASSERT(values[i] == expected, "TaskScheduler parallel_for data corruption!");
  }

  const double elapsed_ms =
    std::chrono::duration<double, std::milli>(end_time - start_time).count();
  KV_LOG_INFO(
    "TaskScheduler benchmark: parallel_for processed 10,000 elements across {} threads in {:.2f}ms.",
    scheduler.get_worker_count(),
    elapsed_ms);

  scheduler.submit_to_main_thread([]() {
    KV_LOG_TRACE("TaskScheduler main-thread continuation executed on main loop.");
  });
}

/**
 * @class RotatorScript
 * @brief Native C++ test script driving rotation and I/J/K/L translation on Sun.
 */
class RotatorScript final : public KanVerse::ECS::ScriptableEntity {
public:
  void on_create() override {
    const auto& tag = has_component<KanVerse::ECS::TagComponent>()
      ? get_component<KanVerse::ECS::TagComponent>().tag
      : std::string{"Entity"};
    m_initial_translation = get_component<KanVerse::ECS::TransformComponent>().translation;
    KV_LOG_INFO("[RotatorScript] on_create() called for entity '{}' [ID: 0x{:016X}]",
                tag,
                get_entity().get_id());
  }

  void on_update(KanVerse::Core::TimeStep ts) override {
    using KanVerse::Platform::Input;
    using KanVerse::Platform::KeyCode;

    auto& transform = get_component<KanVerse::ECS::TransformComponent>();
    const float dt = ts.get_seconds();
    m_angle += 0.8f * dt;
    transform.set_rotation(
      KanVerse::Math::Quat::from_axis_angle(KanVerse::Math::Vec3::up(), m_angle));

    constexpr float k_move_speed = 3.0f;
    KanVerse::Math::Vec3 move = KanVerse::Math::Vec3::zero();
    if (Input::is_key_pressed(KeyCode::I)) {
      move.z -= 1.0f;
    }
    if (Input::is_key_pressed(KeyCode::K)) {
      move.z += 1.0f;
    }
    if (Input::is_key_pressed(KeyCode::J)) {
      move.x -= 1.0f;
    }
    if (Input::is_key_pressed(KeyCode::L)) {
      move.x += 1.0f;
    }

    if (move.length_squared() > KanVerse::Math::EPSILON) {
      transform.set_translation(
        transform.translation + (move.normalized() * (k_move_speed * dt)));
    }
  }

  void on_destroy() override {
    KV_LOG_INFO("[RotatorScript] on_destroy() called for entity [ID: 0x{:016X}]",
                get_entity().get_id());
  }

private:
  KanVerse::Math::Vec3 m_initial_translation{KanVerse::Math::Vec3::zero()};
  float m_angle{0.0f};
};

} // namespace

KreatorLayer::KreatorLayer(void* native_window_handle)
  : Layer("KreatorLayer")
  , m_swapchain(m_device, native_window_handle)
  , m_renderer(m_device, m_swapchain)
  , m_pipeline(m_device, KanVerse::Renderer::Shaders::k_basic_shader_source)
  , m_depth_state(m_device, true)
  , m_cube_vertex_buffer(std::make_shared<KanVerse::Renderer::Metal::MetalBuffer>(
      create_cube_vertex_buffer(m_device)))
  , m_cube_index_buffer(std::make_shared<KanVerse::Renderer::Metal::MetalBuffer>(
      create_cube_index_buffer(m_device))) {
  KV_CORE_ASSERT(m_pipeline.is_valid(), "Basic shader pipeline failed to compile!");
  KV_CORE_ASSERT(m_depth_state.get_native_depth_state() != nullptr, "Depth state invalid!");
  KV_CORE_ASSERT(m_cube_vertex_buffer->get_native_buffer() != nullptr, "Vertex buffer invalid!");
  KV_CORE_ASSERT(m_cube_index_buffer->get_native_buffer() != nullptr, "Index buffer invalid!");
}

void KreatorLayer::on_attach() {
  KV_LOG_INFO("Input subsystem initialized. Hardware polling operational.");

  KanVerse::Platform::Clipboard::set_text("KanVerse Engine Clipboard Test");
  KV_CORE_ASSERT(
    KanVerse::Platform::Clipboard::get_text() == "KanVerse Engine Clipboard Test",
    "Clipboard round-trip verification failed!");
  KV_LOG_INFO("Clipboard subsystem verified: Round-trip string matches.");

  verify_ecs_subsystem();
  verify_task_scheduler();

  m_camera = KanVerse::Renderer::Camera::OrbitCamera(
    KanVerse::Math::radians(60.0f),
    1280.0f / 720.0f);
  m_camera.set_viewport_size(
    m_swapchain.get_drawable_width(),
    m_swapchain.get_drawable_height());

  m_fly_camera = KanVerse::Renderer::Camera::FlyCamera(
    KanVerse::Math::radians(60.0f),
    1280.0f / 720.0f);
  m_fly_camera.set_viewport_size(
    m_swapchain.get_drawable_width(),
    m_swapchain.get_drawable_height());

  using namespace KanVerse::ECS;

  m_registry.on_component_added<MeshRendererComponent>(
    [this](EntityID id, MeshRendererComponent& /*mesh*/) {
      const std::string& tag = m_registry.has<TagComponent>(id)
        ? m_registry.get<TagComponent>(id).tag
        : "Entity";
      KV_LOG_INFO("Spawned Entity '{}' [ID: 0x{:016X}] with Transform & MeshRenderer",
                  tag,
                  id);
    });

  Entity sun = m_registry.create_entity("Sun");
  sun.add<TransformComponent>(KanVerse::Math::Vec3{0.0f, 0.0f, 0.0f});
  sun.add<MeshRendererComponent>(
    m_cube_vertex_buffer,
    m_cube_index_buffer,
    36U,
    KanVerse::Math::Vec4{1.0f, 0.85f, 0.2f, 1.0f});

  Entity earth = m_registry.create_entity("Earth");
  earth.add<TransformComponent>(
    KanVerse::Math::Vec3{3.0f, 0.0f, 0.0f},
    KanVerse::Math::Vec3{0.5f, 0.5f, 0.5f});
  earth.add<MeshRendererComponent>(
    m_cube_vertex_buffer,
    m_cube_index_buffer,
    36U,
    KanVerse::Math::Vec4{0.2f, 0.6f, 1.0f, 1.0f});

  Entity moon = m_registry.create_entity("Moon");
  moon.add<TransformComponent>(
    KanVerse::Math::Vec3{1.2f, 0.0f, 0.0f},
    KanVerse::Math::Vec3{0.3f, 0.3f, 0.3f});
  moon.add<MeshRendererComponent>(
    m_cube_vertex_buffer,
    m_cube_index_buffer,
    36U,
    KanVerse::Math::Vec4{0.8f, 0.8f, 0.85f, 1.0f});

  m_scene_graph.set_parent(earth, sun);
  m_scene_graph.set_parent(moon, earth);
  KV_LOG_INFO("Created hierarchy: 'Sun' (Root) -> 'Earth' (Child) -> 'Moon' (Grandchild)");

  sun.add<NativeScriptComponent>().bind<RotatorScript>();
  KV_LOG_INFO("NativeScriptSystem: Bound script 'RotatorScript' to entity 'Sun'");

  m_scene_graph.update_transforms();
  KV_LOG_INFO("HierarchyTransformSolver: Recomputed {} dirty transforms.",
              m_scene_graph.get_last_recomputed_count());

  KV_LOG_INFO("Pushed Layer: '{}'", get_name());
}

void KreatorLayer::on_detach() {
  KanVerse::ECS::Systems::NativeScriptSystem::on_destroy(m_registry);
  KV_LOG_INFO("Detached Layer: '{}'", get_name());
}

void KreatorLayer::on_update(KanVerse::Core::TimeStep ts) {
  auto& engine = KanVerse::Core::Application::get().get_engine_context();
  auto& arena = engine.get_frame_arena();
  auto& clock = engine.get_clock();

  TransientFramePacket* packet =
    arena.emplace<TransientFramePacket>(engine.get_frame_count(), ts.get_seconds());
  KV_CORE_ASSERT(packet != nullptr, "LinearArena failed to emplace TransientFramePacket!");
  KV_CORE_ASSERT((reinterpret_cast<std::uintptr_t>(packet) % 64) == 0,
                 "TransientFramePacket misaligned!");

  using KanVerse::Platform::Input;
  using KanVerse::Platform::KeyCode;

  m_fly_camera.on_update(ts);

  const bool alt_pressed =
    Input::is_key_pressed(KeyCode::LeftAlt) ||
    Input::is_key_pressed(KeyCode::RightAlt);
  const bool frame_pressed = Input::is_key_pressed(KeyCode::F);

  if (m_fly_camera.is_active()) {
    m_use_fly_camera = true;
  } else {
    m_camera.on_update(ts);
    if (alt_pressed) {
      m_use_fly_camera = false;
    }
    if (frame_pressed && !m_frame_key_was_pressed) {
      m_camera.frame_target(KanVerse::Math::Vec3::zero());
      m_use_fly_camera = false;
    }
  }
  m_frame_key_was_pressed = frame_pressed;

  if (!m_fly_camera.is_active()) {
    m_rotation_speed = Input::is_key_pressed(KeyCode::Space) ? 4.0f : 1.0f;
    if (Input::is_key_pressed(KeyCode::W) || Input::is_key_pressed(KeyCode::Up)) {
      m_rotation_speed += 2.0f;
    }
    if (Input::is_key_pressed(KeyCode::S) || Input::is_key_pressed(KeyCode::Down)) {
      m_rotation_speed = -m_rotation_speed;
    }
  } else {
    m_rotation_speed = 1.0f;
  }
  m_cube_angle += m_rotation_speed * ts.get_seconds();

  KanVerse::ECS::Systems::NativeScriptSystem::on_update(m_registry, ts);

  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::ECS::TagComponent>().each(
    [this](KanVerse::ECS::EntityID /*id*/,
           KanVerse::ECS::TransformComponent& transform,
           const KanVerse::ECS::TagComponent& tag) {
      if (tag.tag == "Earth") {
        transform.set_rotation(
          KanVerse::Math::Quat::from_axis_angle(
            KanVerse::Math::Vec3{0.0f, 0.0f, 1.0f},
            m_cube_angle * 2.0f));
      } else if (tag.tag == "Moon") {
        transform.set_rotation(
          KanVerse::Math::Quat::from_axis_angle(KanVerse::Math::Vec3::up(), m_cube_angle * 3.0f));
      }
    });

  m_scene_graph.update_transforms();

  m_log_accumulator_seconds += static_cast<double>(ts.get_seconds());
  if (m_log_accumulator_seconds >= 1.0) {
    const std::size_t total_entities = m_registry.get_alive_count();
    KV_LOG_INFO("Active Scene Entities: {} | Rendered: {} / {} (Culled: {})",
                total_entities,
                m_visible_count,
                m_visible_count + m_culled_count,
                m_culled_count);
    KV_LOG_INFO("FPS: {:.1f} | CPU Encode: {:.3f}ms | GPU Exec: {:.3f}ms | Allocated: {}B / {}MB (Reset)",
          clock.get_smoothed_fps(),
          m_renderer.get_last_cpu_encode_time_ms(),
          m_renderer.get_last_gpu_execution_time_ms(),
          arena.get_allocated_bytes(),
          arena.get_capacity() / (1024UZ * 1024UZ));
    m_log_accumulator_seconds -= 1.0;
  }
}

void KreatorLayer::on_render() {
  const auto& clock = KanVerse::Core::Application::get().get_engine_context().get_clock();
  const double t = clock.get_elapsed_seconds();

  const double r = std::sin(t) * std::sin(t);
  const double g = std::sin(t + 2.0) * std::sin(t + 2.0);
  const double b = std::sin(t + 4.0) * std::sin(t + 4.0);

  const KanVerse::Math::Mat4x4& view_proj = m_use_fly_camera
    ? m_fly_camera.get_view_projection()
    : m_camera.get_view_projection();
  const KanVerse::Math::Frustum frustum = m_use_fly_camera
    ? m_fly_camera.get_frustum()
    : m_camera.get_frustum();

  m_renderer.begin_frame(r, g, b, 1.0);
  m_renderer.set_pipeline(m_pipeline);
  m_renderer.set_depth_state(m_depth_state);
  m_renderer.set_cull_mode(KanVerse::Renderer::CullMode::Back);

  std::uint32_t visible_count = 0;
  std::uint32_t culled_count = 0;
  constexpr float k_cube_bound_half_extent = 0.87f;

  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::ECS::MeshRendererComponent>().each(
    [&](KanVerse::ECS::EntityID /*id*/,
        const KanVerse::ECS::TransformComponent& transform,
        const KanVerse::ECS::MeshRendererComponent& mesh) {
      if (!mesh.is_visible ||
          mesh.vertex_buffer == nullptr ||
          mesh.index_buffer == nullptr ||
          mesh.index_count == 0) {
        return;
      }

      const KanVerse::Math::Mat4x4& world = transform.world_transform;
      const KanVerse::Math::Vec3 world_pos{
        world.columns[3].x,
        world.columns[3].y,
        world.columns[3].z
      };
      const float sx = KanVerse::Math::Vec3{world.m[0][0], world.m[0][1], world.m[0][2]}.length();
      const float sy = KanVerse::Math::Vec3{world.m[1][0], world.m[1][1], world.m[1][2]}.length();
      const float sz = KanVerse::Math::Vec3{world.m[2][0], world.m[2][1], world.m[2][2]}.length();
      const float max_scale = std::max(sx, std::max(sy, sz));
      const float bound_radius = k_cube_bound_half_extent * max_scale;
      const KanVerse::Math::Vec3 half_extents{bound_radius, bound_radius, bound_radius};
      const KanVerse::Math::AABB world_aabb{
        world_pos - half_extents,
        world_pos + half_extents
      };

      if (!frustum.is_on_frustum(world_aabb)) {
        ++culled_count;
        return;
      }

      ++visible_count;
      const TransformUniforms uniforms{view_proj * world};
      m_renderer.set_vertex_buffer(*mesh.vertex_buffer, 0, 0);
      m_renderer.set_vertex_uniform(&uniforms, sizeof(uniforms), 1);
      m_renderer.draw_indexed_primitives(
        KanVerse::Renderer::PrimitiveType::Triangle,
        mesh.index_count,
        *mesh.index_buffer,
        0,
        false);
    });

  m_visible_count = visible_count;
  m_culled_count = culled_count;

  m_renderer.end_frame();
}

void KreatorLayer::on_event(KanVerse::Core::Events::Event& event) {
  m_fly_camera.on_event(event);
  if (!m_fly_camera.is_active()) {
    if (event.get_event_type() == KanVerse::Core::Events::EventType::MouseScrolled) {
      m_use_fly_camera = false;
    }
    m_camera.on_event(event);
  } else {
    // Ensure resize still updates OrbitCamera projection even during active flight.
    if (event.get_event_type() == KanVerse::Core::Events::EventType::WindowResize) {
      m_camera.on_event(event);
    }
  }

  KanVerse::Core::Events::EventDispatcher dispatcher(event);
  dispatcher.dispatch<KanVerse::Core::Events::WindowResizeEvent>(
    [this](KanVerse::Core::Events::WindowResizeEvent& e) {
      KV_LOG_TRACE("Window resized: {}x{}", e.get_width(), e.get_height());
      m_swapchain.resize(e.get_width(), e.get_height());
      return false;
    });
  dispatcher.dispatch<KanVerse::Core::Events::KeyPressedEvent>(
    [](KanVerse::Core::Events::KeyPressedEvent& e) {
      KV_LOG_TRACE("Key pressed: {}", e.get_key_code());
      return false;
    });
}

} // namespace KanVerse::Kreator
