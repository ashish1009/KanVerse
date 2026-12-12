/**
 * @file KreatorLayer.cpp
 * @brief Implementation of KanVerse::Kreator::KreatorLayer.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include "Editor/ModeManager.hpp"
#include "Editor/TransformGizmo.hpp"
#include "Editor/UndoStack.hpp"
#include "Editor/ViewportPicker.hpp"

#include <KanVerse/Physics/ECS/PhysicsComponents.hpp>
#include <KanVerse/Physics/PhysicsWorld.hpp>

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Concurrency/TaskScheduler.hpp>
#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Events/KeyEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Version.hpp>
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
#include <KanVerse/Platform/PlatformDialogs.hpp>
#include <KanVerse/Renderer/Mesh/MeshLoader.hpp>
#include <KanVerse/Renderer/Mesh/MeshPrimitives.hpp>
#include <KanVerse/Renderer/Shaders/BasicShaderSource.hpp>
#include <KanVerse/Renderer/VertexLayout.hpp>
#include "../../KanVerse_Serialization/Include/KanVerse/Serialization/SceneSerializer.hpp"
#include <KanVerse/UI/Dockspace.hpp>
#include <KanVerse/UI/IconAtlas.hpp>
#include <KanVerse/UI/ImGuiLayer.hpp>
#include <KanVerse/UI/Theme.hpp>

#include "Panels/ConsolePanel.hpp"
#include "Panels/InspectorPanel.hpp"
#include "Panels/NodeEditorPanel.hpp"
#include "Panels/ProfilerPanel.hpp"
#include "Panels/SceneHierarchyPanel.hpp"
#include "Panels/ViewportPanel.hpp"
#include "Project/ProjectManager.hpp"
#include "UI/EditorTitleBar.hpp"
#include "UI/WelcomeScreen.hpp"

#include <imgui.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>

namespace KanVerse::Kreator {

namespace {

/**
 * @struct ObjectUniforms
 * @brief 144-byte MVP + Model + surface tint payload bound to vertex buffer(1).
 */
struct alignas(16) ObjectUniforms {
  /// Combined Model-View-Projection matrix.
  KanVerse::Math::Mat4x4 mvp{};

  /// Object-to-world model matrix for world-space lighting & shadows.
  KanVerse::Math::Mat4x4 model{KanVerse::Math::Mat4x4::identity()};

  /// Linear RGBA surface tint color.
  KanVerse::Math::Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
};
static_assert(sizeof(ObjectUniforms) == 144, "ObjectUniforms must be 144 bytes");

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
  , m_pipeline(
      m_device,
      KanVerse::Renderer::Shaders::k_forward_lighting_shader_source,
      KanVerse::Renderer::Metal::PipelineConfig{"forward_vertex_main", "forward_fragment_main"})
  , m_depth_state(m_device, true)
  , m_shadow_pass(m_device) {
  KV_CORE_ASSERT(m_pipeline.is_valid(), "Forward lighting pipeline failed to compile!");
  KV_CORE_ASSERT(m_depth_state.get_native_depth_state() != nullptr, "Depth state invalid!");
  KV_CORE_ASSERT(m_shadow_pass.is_valid(), "ShadowPass failed to initialize!");
}

KreatorLayer::~KreatorLayer() = default;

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
  using namespace KanVerse::Renderer::Mesh;

  const MeshData cube_data = MeshPrimitives::create_cube(1.0f);
  const MeshData plane_data = MeshPrimitives::create_plane(10.0f, 10.0f, 10, 10);
  const MeshData sphere_data = MeshPrimitives::create_sphere(0.6f, 32, 16);
  const MeshData torus_data = MeshPrimitives::create_torus(0.65f, 0.2f, 32, 16);
  const MeshData cylinder_data = MeshPrimitives::create_cylinder(0.45f, 1.2f, 32);

  m_cube_mesh = Mesh::create_from_data(m_device, cube_data);
  m_plane_mesh = Mesh::create_from_data(m_device, plane_data);
  m_sphere_mesh = Mesh::create_from_data(m_device, sphere_data);
  m_torus_mesh = Mesh::create_from_data(m_device, torus_data);
  m_cylinder_mesh = Mesh::create_from_data(m_device, cylinder_data);

  m_mesh_data_cache.clear();
  m_mesh_data_cache.reserve(5U);
  m_mesh_data_cache.emplace_back(m_cube_mesh->get_vertex_buffer().get(), cube_data);
  m_mesh_data_cache.emplace_back(m_plane_mesh->get_vertex_buffer().get(), plane_data);
  m_mesh_data_cache.emplace_back(m_sphere_mesh->get_vertex_buffer().get(), sphere_data);
  m_mesh_data_cache.emplace_back(m_torus_mesh->get_vertex_buffer().get(), torus_data);
  m_mesh_data_cache.emplace_back(m_cylinder_mesh->get_vertex_buffer().get(), cylinder_data);

  KV_LOG_INFO(
    "Created procedural meshes: Plane ({} tris), Sphere ({} tris), Torus ({} tris), Cylinder ({} tris)",
    plane_data.indices.size() / 3U,
    sphere_data.indices.size() / 3U,
    torus_data.indices.size() / 3U,
    cylinder_data.indices.size() / 3U);

  m_white_texture = KanVerse::Renderer::Texture2D::create_white_texture(m_device);
  m_checkerboard_texture =
    KanVerse::Renderer::Texture2D::create_checkerboard(m_device, 256U, 256U, 32U);
  KanVerse::Renderer::Renderer2D::init(m_device);

  KanVerse::UI::Theme::load_fonts();
  KanVerse::UI::Theme::apply_obsidian_theme();
  KanVerse::UI::IconAtlas::init(m_device);

  m_viewport_framebuffer.init(m_device, 1280U, 720U);
  m_viewport_panel = std::make_unique<ViewportPanel>();
  m_inspector_panel = std::make_unique<InspectorPanel>();
  m_node_editor_panel = std::make_unique<NodeEditorPanel>();
  m_scene_hierarchy_panel = std::make_unique<SceneHierarchyPanel>();
  m_profiler_panel = std::make_unique<ProfilerPanel>();
  m_console_panel = std::make_unique<ConsolePanel>();
  m_selection_manager = std::make_unique<SelectionManager>();
  m_command_history = std::make_unique<CommandHistory>();
  m_mode_manager = std::make_unique<ModeManager>();
  m_physics_world = std::make_unique<KanVerse::Physics::PhysicsWorld>();
  m_transform_gizmo = std::make_unique<TransformGizmo>();

  m_title_bar = std::make_unique<UI::EditorTitleBar>();
  m_title_bar->init(m_window, &m_device);

  m_welcome_screen = std::make_unique<UI::WelcomeScreen>();
  m_welcome_screen->set_window(m_window);
  m_welcome_screen->init(
    m_device,
    [this](const ProjectMetadata& project) {
      open_project(project);
    });

  const auto& args = KanVerse::Core::Application::get().get_specification().command_line_args;
  for (int i = 1; i < args.count; ++i) {
    const char* raw_arg = args.get_arg(i);
    if (raw_arg == nullptr) {
      continue;
    }
    const std::string_view arg{raw_arg};
    std::string_view proj_path;
    if (arg.starts_with("--project=")) {
      proj_path = arg.substr(10);
    } else if (arg == "--project" && (i + 1) < args.count) {
      proj_path = args.get_arg(++i);
    }
    if (!proj_path.empty()) {
      if (auto opened = ProjectManager::open_project(std::filesystem::path{proj_path})) {
        open_project(*opened);
      }
      break;
    }
  }

  m_registry.on_component_added<TagComponent>(
    [this](EntityID /*id*/, TagComponent& /*tag*/) {
      if (!m_suppress_dirty_tracking) {
        m_is_scene_dirty = true;
      }
    });
  m_registry.on_component_removed<TagComponent>(
    [this](EntityID /*id*/, TagComponent& /*tag*/) {
      if (!m_suppress_dirty_tracking) {
        m_is_scene_dirty = true;
      }
    });
  m_registry.on_component_added<MeshRendererComponent>(
    [this](EntityID id, MeshRendererComponent& /*mesh*/) {
      if (!m_suppress_dirty_tracking) {
        m_is_scene_dirty = true;
      }
      const std::string& tag = m_registry.has<TagComponent>(id)
        ? m_registry.get<TagComponent>(id).tag
        : "Entity";
      KV_LOG_INFO("Spawned Entity '{}' [ID: 0x{:016X}] with Transform & MeshRenderer",
                  tag,
                  id);
    });

  clear_active_scene();

  if (m_show_welcome_screen && m_window != nullptr) {
    m_window->set_transparent_mode(true);
    m_window->set_size_and_center(860U, 530U);
  }

  if (m_console_panel != nullptr) {
    m_console_panel->push_log(
      KanVerse::Core::LogLevel::Info,
      "KanVerse Studio initialized: Metal forward pipeline, ECS, and ImGui docking ready.");
    m_console_panel->push_log(
      KanVerse::Core::LogLevel::Trace,
      "LinearArena frame allocator & 200-depth CommandHistory active.");
  }

  KV_LOG_INFO("Pushed Layer: '{}'", get_name());
}

void KreatorLayer::on_detach() {
  if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().IniFilename != nullptr) {
    ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
  }
  KanVerse::ECS::Systems::NativeScriptSystem::on_destroy(m_registry);
  m_viewport_framebuffer.shutdown();
  KanVerse::UI::IconAtlas::shutdown();
  KanVerse::Renderer::Renderer2D::shutdown();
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

  const bool viewport_active =
    !m_show_welcome_screen &&
    m_viewport_panel != nullptr &&
    (m_viewport_panel->is_hovered() || m_viewport_panel->is_focused());

  const bool gizmo_using =
    (m_transform_gizmo != nullptr) && m_transform_gizmo->is_using();

  if (!gizmo_using && (viewport_active || m_fly_camera.is_active())) {
    if (!m_fly_camera.is_active() && !m_use_fly_camera) {
      m_fly_camera.sync_from_view(
        m_camera.get_position(),
        m_camera.get_forward_direction());
    }
    m_fly_camera.on_update(ts);

    const bool alt_pressed =
      Input::is_key_pressed(KeyCode::LeftAlt) ||
      Input::is_key_pressed(KeyCode::RightAlt);
    const bool frame_pressed = Input::is_key_pressed(KeyCode::F);

    if (m_fly_camera.is_active()) {
      m_use_fly_camera = true;
    } else if (viewport_active) {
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
  }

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
  if (m_title_bar != nullptr && m_mode_manager != nullptr && m_physics_world != nullptr) {
    const bool title_playing = m_title_bar->is_playing();
    const bool title_paused = m_title_bar->is_paused();
    if (title_playing != m_prev_title_playing) {
      if (title_playing) {
        m_mode_manager->enter_simulator(m_registry, *m_physics_world);
      } else {
        m_mode_manager->stop_and_restore(m_registry, *m_physics_world, m_scene_graph);
      }
    }
    if (title_paused != m_prev_title_paused && m_mode_manager->is_playing()) {
      m_mode_manager->set_paused(title_paused);
    }
    m_prev_title_playing = title_playing;
    m_prev_title_paused = title_paused;
  }

  const bool single_step =
    (m_mode_manager != nullptr) && m_mode_manager->consume_single_step();
  const bool sim_active =
    (m_mode_manager != nullptr) &&
    m_mode_manager->is_playing() &&
    (!m_mode_manager->is_paused() || single_step);

  if (sim_active) {
    const float sim_dt = single_step
      ? KanVerse::Physics::PhysicsWorld::k_fixed_dt
      : ts.get_seconds();
    m_cube_angle += m_rotation_speed * sim_dt;

    if (m_physics_world != nullptr) {
      if (m_physics_world->get_body_count() == 0U) {
        sync_ecs_to_physics();
      }
      (void)m_physics_world->step(sim_dt);
      sync_physics_to_ecs();
    }

    KanVerse::ECS::Systems::NativeScriptSystem::on_update(
      m_registry,
      KanVerse::Core::TimeStep{sim_dt});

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
  }

  m_scene_graph.update_transforms();

  if (m_profiler_panel != nullptr) {
    m_profiler_panel->push_sample(TelemetrySample{
      static_cast<float>(clock.get_smoothed_fps()),
      ts.get_milliseconds(),
      static_cast<float>(m_renderer.get_last_cpu_encode_time_ms()),
      static_cast<float>(m_renderer.get_last_gpu_execution_time_ms()),
      arena.get_allocated_bytes(),
      arena.get_peak_bytes(),
      arena.get_capacity(),
      m_registry.get_alive_count(),
      m_visible_count,
      m_culled_count,
      m_visible_count + 1U
    });
  }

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

  if (m_show_welcome_screen) {
    m_renderer.begin_frame(0.0, 0.0, 0.0, 0.0);
    if (m_imgui_layer != nullptr) {
      const float dt = static_cast<float>(clock.get_delta_time_seconds());
      m_imgui_layer->begin(dt, m_renderer.get_current_render_pass_descriptor());
      for (KanVerse::Core::Layer* layer :
           KanVerse::Core::Application::get().get_layer_stack()) {
        layer->on_imgui_render();
      }
      m_imgui_layer->end(
        m_renderer.get_current_encoder(),
        m_renderer.get_current_command_buffer());
    }
    m_renderer.end_frame();
    return;
  }

  // Synchronize off-screen framebuffer and cameras to ViewportPanel dimensions.
  if (m_viewport_panel != nullptr) {
    const KanVerse::Math::Vec2 vp_size = m_viewport_panel->get_content_size();
    const std::uint32_t vp_w = static_cast<std::uint32_t>(std::max(vp_size.x, 1.0f));
    const std::uint32_t vp_h = static_cast<std::uint32_t>(std::max(vp_size.y, 1.0f));
    if (vp_w != m_viewport_framebuffer.get_width() ||
        vp_h != m_viewport_framebuffer.get_height()) {
      m_viewport_framebuffer.resize(vp_w, vp_h);
      m_camera.set_viewport_size(vp_w, vp_h);
      m_fly_camera.set_viewport_size(vp_w, vp_h);
    }
  }

  // Populate LightingUniforms from active ECS light components.
  KanVerse::Renderer::LightingUniforms lighting{};
  lighting.debug_mode = m_render_debug_mode;

  m_registry.view<KanVerse::ECS::DirectionalLightComponent>().each(
    [&lighting, t](KanVerse::ECS::EntityID /*id*/,
                   KanVerse::ECS::DirectionalLightComponent& dir_light) {
      const float sun_x = std::cos(static_cast<float>(t) * 0.25f) * 0.6f;
      const float sun_z = std::sin(static_cast<float>(t) * 0.25f) * 0.6f;
      dir_light.direction = KanVerse::Math::Vec3{sun_x, -1.0f, sun_z}.normalized();
      lighting.dir_light.direction = KanVerse::Math::Vec4{dir_light.direction, 0.0f};
      lighting.dir_light.color = KanVerse::Math::Vec4{dir_light.color, 1.0f};
      lighting.dir_light.intensity = dir_light.intensity;
    });

  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::ECS::PointLightComponent>().each(
    [&lighting](KanVerse::ECS::EntityID /*id*/,
                const KanVerse::ECS::TransformComponent& tr,
                const KanVerse::ECS::PointLightComponent& pl) {
      if (lighting.point_light_count >= KanVerse::Renderer::k_max_point_lights) {
        return;
      }
      auto& dst = lighting.point_lights[lighting.point_light_count++];
      dst.position = KanVerse::Math::Vec4{tr.translation, 1.0f};
      dst.color = KanVerse::Math::Vec4{pl.color, 1.0f};
      dst.intensity = pl.intensity;
      dst.radius = pl.radius;
      dst.falloff = pl.falloff;
    });

  const KanVerse::Math::Vec3 sun_dir{
    lighting.dir_light.direction.x,
    lighting.dir_light.direction.y,
    lighting.dir_light.direction.z
  };
  lighting.light_view_proj =
    KanVerse::Renderer::ShadowPass::compute_light_view_proj(sun_dir);

  const KanVerse::Math::Vec3 cam_pos = m_use_fly_camera
    ? m_fly_camera.get_position()
    : m_camera.get_position();
  lighting.camera_position = KanVerse::Math::Vec4{cam_pos, 1.0f};

  // Pass 1: 2048x2048 Directional Shadow Map Pass
  m_shadow_pass.begin_pass(m_device, lighting.light_view_proj);
  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::ECS::MeshRendererComponent>().each(
    [this](KanVerse::ECS::EntityID /*id*/,
           const KanVerse::ECS::TransformComponent& transform,
           const KanVerse::ECS::MeshRendererComponent& mesh) {
      if (!mesh.is_visible ||
          mesh.vertex_buffer == nullptr ||
          mesh.index_buffer == nullptr ||
          mesh.index_count == 0U) {
        return;
      }
      m_shadow_pass.draw_mesh(
        *mesh.vertex_buffer,
        *mesh.index_buffer,
        mesh.index_count,
        transform.world_transform);
    });
  m_shadow_pass.end_pass();

  // Pass 2: Off-Screen Viewport Render Pass (3D Scene + Infinite Grid + 2D HUD)
  const KanVerse::Math::Mat4x4& view_proj = m_use_fly_camera
    ? m_fly_camera.get_view_projection()
    : m_camera.get_view_projection();
  const KanVerse::Math::Frustum frustum = m_use_fly_camera
    ? m_fly_camera.get_frustum()
    : m_camera.get_frustum();

  void* offscreen_encoder = m_viewport_framebuffer.begin_pass(m_device);
  if (offscreen_encoder != nullptr) {
    m_viewport_framebuffer.set_pipeline(m_pipeline);
    m_viewport_framebuffer.set_depth_state(m_depth_state);
    m_viewport_framebuffer.set_cull_mode(KanVerse::Renderer::CullMode::Back);
    m_viewport_framebuffer.bind_shadow_map(m_shadow_pass, 1U, 1U);
    m_viewport_framebuffer.set_fragment_uniform(&lighting, sizeof(lighting), 2U);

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
        const float bound_radius = (mesh.index_count > 100U && max_scale >= 1.0f)
          ? 5.5f * max_scale
          : k_cube_bound_half_extent * max_scale;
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
        const ObjectUniforms uniforms{view_proj * world, world, mesh.color};
        m_viewport_framebuffer.set_vertex_buffer(*mesh.vertex_buffer, 0, 0);
        m_viewport_framebuffer.set_vertex_uniform(&uniforms, sizeof(uniforms), 1);
        m_viewport_framebuffer.set_fragment_texture(
          mesh.texture != nullptr ? *mesh.texture : *m_white_texture,
          0U);
        m_viewport_framebuffer.draw_indexed_primitives(
          KanVerse::Renderer::PrimitiveType::Triangle,
          mesh.index_count,
          *mesh.index_buffer,
          0,
          true);
      });

    m_visible_count = visible_count;
    m_culled_count = culled_count;

    if (m_viewport_panel == nullptr || m_viewport_panel->is_grid_enabled()) {
      m_viewport_framebuffer.draw_infinite_grid(view_proj, cam_pos);
    }

    KanVerse::Renderer::Renderer2D::begin_scene(KanVerse::Math::Mat4x4::identity());
    KanVerse::Renderer::Renderer2D::draw_quad(
      KanVerse::Math::Vec2{0.0f, 0.0f},
      KanVerse::Math::Vec2{0.025f, 0.003f},
      KanVerse::Math::Vec4{1.0f, 1.0f, 1.0f, 0.85f});
    KanVerse::Renderer::Renderer2D::draw_quad(
      KanVerse::Math::Vec2{0.0f, 0.0f},
      KanVerse::Math::Vec2{0.003f, 0.04f},
      KanVerse::Math::Vec4{1.0f, 1.0f, 1.0f, 0.85f});
    KanVerse::Renderer::Renderer2D::end_scene(offscreen_encoder);

    m_viewport_framebuffer.end_pass();
  }

  // Pass 3: Main Swapchain ImGui Pass
  const auto& bg_win = KanVerse::UI::ThemeManager::Get().GetPalette().bgWindow;
  m_renderer.begin_frame(bg_win.x, bg_win.y, bg_win.z, 1.0);
  if (m_imgui_layer != nullptr) {
    const float dt = static_cast<float>(clock.get_delta_time_seconds());
    m_imgui_layer->begin(dt, m_renderer.get_current_render_pass_descriptor());
    for (KanVerse::Core::Layer* layer :
         KanVerse::Core::Application::get().get_layer_stack()) {
      layer->on_imgui_render();
    }
    m_imgui_layer->end(
      m_renderer.get_current_encoder(),
      m_renderer.get_current_command_buffer());
  }

  m_renderer.end_frame();
}

void KreatorLayer::on_imgui_render() {
  const auto& clock = KanVerse::Core::Application::get().get_engine_context().get_clock();
  const double fps = clock.get_smoothed_fps();
  const double frame_ms = clock.get_delta_time_seconds() * 1000.0;

  if (m_show_welcome_screen && m_welcome_screen != nullptr) {
    m_welcome_screen->render();
    return;
  }

  if (m_title_bar != nullptr) {
    const HierarchyCreationMeshes menu_creation_meshes{
      m_cube_mesh,
      m_sphere_mesh,
      m_plane_mesh,
      m_torus_mesh,
      m_cylinder_mesh,
      m_white_texture
    };
    m_title_bar->render(
      m_active_project_name,
      m_active_scene_name,
      m_is_scene_dirty,
      fps,
      m_command_history.get(),
      [this, &menu_creation_meshes]() {
        SceneHierarchyPanel::draw_entity_creation_menu_items(
          m_registry,
          m_scene_graph,
          m_selection_manager.get(),
          menu_creation_meshes,
          m_command_history.get());
      });

    if (m_title_bar->consume_new_scene_request()) {
      clear_active_scene();
      m_active_scene_path.clear();
      m_active_scene_name = "Untitled.kan";
    }
    if (m_title_bar->consume_open_scene_request()) {
      open_scene_dialog();
    }
    if (m_title_bar->consume_save_scene_request()) {
      save_scene();
    }
    if (m_title_bar->consume_save_scene_as_request()) {
      save_scene_as();
    }
    if (const int create_kind = m_title_bar->consume_create_entity_kind(); create_kind >= 0) {
      const HierarchyCreationMeshes creation_meshes{
        m_cube_mesh,
        m_sphere_mesh,
        m_plane_mesh,
        m_torus_mesh,
        m_cylinder_mesh,
        m_white_texture
      };
      SceneHierarchyPanel::spawn_scene_entity(
        static_cast<SceneEntityKind>(create_kind),
        m_registry,
        m_scene_graph,
        m_selection_manager.get(),
        creation_meshes,
        m_command_history.get());
    }
  }

  if (!ImGui::GetIO().WantTextInput) {
    using KanVerse::Platform::Input;
    using KanVerse::Platform::KeyCode;

    const bool hw_cmd =
      Input::is_key_pressed(KeyCode::LeftCommand) ||
      Input::is_key_pressed(KeyCode::RightCommand);
    const bool hw_shift =
      Input::is_key_pressed(KeyCode::LeftShift) ||
      Input::is_key_pressed(KeyCode::RightShift);

    const bool hw_s = Input::is_key_pressed(KeyCode::S);
    static bool s_hw_cmd_s_was_down = false;
    const bool hw_cmd_s = hw_cmd && hw_s;
    const bool hw_cmd_s_triggered = hw_cmd_s && !s_hw_cmd_s_was_down;
    s_hw_cmd_s_was_down = hw_cmd_s;

    const bool hw_o = Input::is_key_pressed(KeyCode::O);
    static bool s_hw_cmd_o_was_down = false;
    const bool hw_cmd_o = hw_cmd && hw_o;
    const bool hw_cmd_o_triggered = hw_cmd_o && !s_hw_cmd_o_was_down;
    s_hw_cmd_o_was_down = hw_cmd_o;

    const bool imgui_save =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiKey_S) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_S);
    const bool imgui_save_as =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiMod_Shift | ImGuiKey_S) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S);
    const bool imgui_open =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiKey_O) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_O);

    if (imgui_save_as || (hw_cmd_s_triggered && hw_shift)) {
      save_scene_as();
    } else if (imgui_save || (hw_cmd_s_triggered && !hw_shift)) {
      save_scene();
    } else if (imgui_open || hw_cmd_o_triggered) {
      open_scene_dialog();
    }
  }

  if (m_command_history != nullptr && !ImGui::GetIO().WantTextInput) {
    using KanVerse::Platform::Input;
    using KanVerse::Platform::KeyCode;

    const bool hw_cmd =
      Input::is_key_pressed(KeyCode::LeftCommand) ||
      Input::is_key_pressed(KeyCode::RightCommand);
    const bool hw_shift =
      Input::is_key_pressed(KeyCode::LeftShift) ||
      Input::is_key_pressed(KeyCode::RightShift);
    const bool hw_z = Input::is_key_pressed(KeyCode::Z);
    static bool s_hw_cmd_z_was_down = false;
    const bool hw_cmd_z = hw_cmd && hw_z;
    const bool hw_cmd_z_triggered = hw_cmd_z && !s_hw_cmd_z_was_down;
    s_hw_cmd_z_was_down = hw_cmd_z;

    const bool imgui_undo =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiKey_Z) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z);
    const bool imgui_redo =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiMod_Shift | ImGuiKey_Z) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y);

    if (imgui_redo || (hw_cmd_z_triggered && hw_shift)) {
      if (m_command_history->redo()) {
        m_is_scene_dirty = true;
      }
    } else if (imgui_undo || (hw_cmd_z_triggered && !hw_shift)) {
      if (m_command_history->undo()) {
        m_is_scene_dirty = true;
      }
    }
  }

  if (m_mode_manager != nullptr && m_physics_world != nullptr && !ImGui::GetIO().WantTextInput) {
    using KanVerse::Platform::Input;
    using KanVerse::Platform::KeyCode;

    const bool hw_cmd =
      Input::is_key_pressed(KeyCode::LeftCommand) ||
      Input::is_key_pressed(KeyCode::RightCommand);
    const bool hw_shift =
      Input::is_key_pressed(KeyCode::LeftShift) ||
      Input::is_key_pressed(KeyCode::RightShift);
    const bool hw_p = Input::is_key_pressed(KeyCode::P);
    static bool s_hw_cmd_p_was_down = false;
    const bool hw_cmd_p = hw_cmd && hw_p;
    const bool hw_cmd_p_triggered = hw_cmd_p && !s_hw_cmd_p_was_down;
    s_hw_cmd_p_was_down = hw_cmd_p;

    const bool imgui_play =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiKey_P) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_P);
    const bool imgui_pause =
      ImGui::IsKeyChordPressed(ImGuiMod_Super | ImGuiMod_Shift | ImGuiKey_P) ||
      ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_P);

    if (imgui_pause || (hw_cmd_p_triggered && hw_shift)) {
      m_mode_manager->toggle_pause();
    } else if (imgui_play || (hw_cmd_p_triggered && !hw_shift)) {
      if (m_mode_manager->is_playing()) {
        m_mode_manager->stop_and_restore(m_registry, *m_physics_world, m_scene_graph);
      } else {
        m_mode_manager->enter_simulator(m_registry, *m_physics_world);
      }
    } else if (m_mode_manager->get_mode() == EditorMode::Running &&
               ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
      m_mode_manager->stop_and_restore(m_registry, *m_physics_world, m_scene_graph);
    }
  }

  const bool chrome_visible =
    (m_mode_manager == nullptr) || m_mode_manager->is_editor_chrome_visible();

  KanVerse::UI::Dockspace::begin(UI::EditorTitleBar::k_title_bar_height);

  if (m_viewport_panel != nullptr) {
    const KanVerse::Math::Mat4x4& view_mat = m_use_fly_camera
      ? m_fly_camera.get_view_matrix()
      : m_camera.get_view_matrix();
    const KanVerse::Renderer::Camera::Camera& active_camera = m_use_fly_camera
      ? static_cast<const KanVerse::Renderer::Camera::Camera&>(m_fly_camera)
      : static_cast<const KanVerse::Renderer::Camera::Camera&>(m_camera);
    const std::vector<KanVerse::ECS::Entity>* selection_ptr =
      (m_selection_manager != nullptr)
      ? &m_selection_manager->get_selected_entities()
      : nullptr;

    const HierarchyCreationMeshes viewport_creation_meshes{
      m_cube_mesh,
      m_sphere_mesh,
      m_plane_mesh,
      m_torus_mesh,
      m_cylinder_mesh,
      m_white_texture
    };

    m_viewport_panel->render(
      m_viewport_framebuffer.get_color_texture(),
      view_mat,
      m_render_debug_mode,
      chrome_visible ? m_transform_gizmo.get() : nullptr,
      &m_registry,
      selection_ptr,
      &active_camera,
      &m_scene_graph,
      m_command_history.get(),
      m_selection_manager.get(),
      &viewport_creation_meshes);

    KanVerse::Math::Vec2 pick_mouse_pos{};
    bool multi_select = false;
    if (m_viewport_panel->consume_pick_request(pick_mouse_pos, multi_select)) {
      const Ray pick_ray = ViewportPicker::screen_to_world_ray(
        pick_mouse_pos,
        m_viewport_panel->get_image_origin(),
        m_viewport_panel->get_content_size(),
        active_camera,
        view_mat);

      const auto mesh_lookup =
        [this](const KanVerse::ECS::MeshRendererComponent& mesh)
          -> std::optional<PickableMeshView> {
        const auto* vb_ptr = mesh.vertex_buffer.get();
        for (const auto& [cached_vb, cached_data] : m_mesh_data_cache) {
          if (cached_vb == vb_ptr) {
            return PickableMeshView{
              cached_data.aabb,
              cached_data.vertices,
              cached_data.indices
            };
          }
        }
        return std::nullopt;
      };

      if (const std::optional<RayHit> hit =
            ViewportPicker::pick_entity(pick_ray, m_registry, mesh_lookup)) {
        if (m_selection_manager != nullptr) {
          m_selection_manager->select(hit->entity, multi_select);
        }
        const std::string tag = hit->entity.has<KanVerse::ECS::TagComponent>()
          ? hit->entity.get<KanVerse::ECS::TagComponent>().tag
          : std::string{"Entity"};
        const bool is_sel =
          m_selection_manager != nullptr && m_selection_manager->is_selected(hit->entity);
        KV_LOG_INFO("ViewportPicker: {} '{}' [ID: 0x{:016X}] at distance {:.2f}m",
                    is_sel ? "Selected" : "Deselected",
                    tag,
                    hit->entity.get_id(),
                    hit->distance);
      } else {
        if (m_selection_manager != nullptr) {
          m_selection_manager->select(KanVerse::ECS::Entity{}, multi_select);
        }
        if (!multi_select) {
          KV_LOG_INFO("ViewportPicker: Cleared selection (empty space)");
        }
      }
    }
  }

  if (chrome_visible) {
    if (m_node_editor_panel != nullptr) {
      m_node_editor_panel->on_imgui_render();
    }

    if (m_scene_hierarchy_panel != nullptr && m_selection_manager != nullptr) {
      const bool viewport_focused =
        (m_viewport_panel != nullptr) &&
        (m_viewport_panel->is_focused() || m_viewport_panel->is_hovered());
      m_scene_hierarchy_panel->on_imgui_render(
        m_registry,
        m_scene_graph,
        *m_selection_manager,
        HierarchyCreationMeshes{
          m_cube_mesh,
          m_sphere_mesh,
          m_plane_mesh,
          m_torus_mesh,
          m_cylinder_mesh,
          m_white_texture,
          &m_device
        },
        viewport_focused,
        m_command_history.get());
    }

    if (m_inspector_panel != nullptr && m_selection_manager != nullptr) {
      m_inspector_panel->on_imgui_render(
        m_registry,
        m_scene_graph,
        *m_selection_manager,
        HierarchyCreationMeshes{
          m_cube_mesh,
          m_sphere_mesh,
          m_plane_mesh,
          m_torus_mesh,
          m_cylinder_mesh,
          m_white_texture,
          &m_device
        },
        m_command_history.get());
    }

    ImGui::Begin("Content Browser");
    ImGui::TextColored(ImVec4(0.55f, 0.55f, 0.58f, 1.0f),
                       "Project Root: %s",
                       m_active_project_name.c_str());
    ImGui::End();

    if (m_show_profiler_panel && m_profiler_panel != nullptr) {
      m_profiler_panel->on_imgui_render(&m_show_profiler_panel);
    }

    if (m_show_console_panel && m_console_panel != nullptr) {
      m_console_panel->on_imgui_render(&m_show_console_panel);
    }
  }

  if (m_mode_manager != nullptr && m_physics_world != nullptr) {
    ImGui::Begin("Simulation");
    const char* status = m_mode_manager->get_status_label();
    const ImVec4 status_col =
      (m_mode_manager->is_paused()) ? ImVec4(0.95f, 0.72f, 0.22f, 1.0f) :
      (m_mode_manager->get_mode() == EditorMode::Simulator) ? ImVec4(0.32f, 0.78f, 0.45f, 1.0f) :
      (m_mode_manager->get_mode() == EditorMode::Running) ? ImVec4(0.23f, 0.51f, 0.96f, 1.0f) :
      ImVec4(0.60f, 0.62f, 0.68f, 1.0f);
    ImGui::TextColored(status_col, "[%s]", status);
    ImGui::SameLine();

    if (m_mode_manager->get_mode() != EditorMode::Simulator) {
      if (ImGui::SmallButton("Simulate (Cmd+P)")) {
        m_mode_manager->enter_simulator(m_registry, *m_physics_world);
      }
      ImGui::SameLine();
    }
    if (m_mode_manager->get_mode() != EditorMode::Running) {
      if (ImGui::SmallButton("Run Game")) {
        m_mode_manager->enter_running(m_registry, *m_physics_world);
      }
      ImGui::SameLine();
    }
    if (m_mode_manager->is_playing()) {
      if (ImGui::SmallButton(m_mode_manager->is_paused() ? "Resume" : "Pause")) {
        m_mode_manager->toggle_pause();
      }
      ImGui::SameLine();
      if (m_mode_manager->is_paused()) {
        if (ImGui::SmallButton("Step")) {
          m_mode_manager->request_single_step();
        }
        ImGui::SameLine();
      }
      ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.22f, 0.22f, 1.0f));
      if (ImGui::SmallButton("Stop")) {
        m_mode_manager->stop_and_restore(m_registry, *m_physics_world, m_scene_graph);
      }
      ImGui::PopStyleColor();
    }
    ImGui::End();
  }

  KanVerse::UI::Dockspace::end();

  const std::string status_project = (m_mode_manager != nullptr)
    ? (m_active_project_name + " [" + m_mode_manager->get_status_label() + "]")
    : m_active_project_name;

  KanVerse::UI::Dockspace::render_status_bar(
    fps,
    frame_ms,
    m_registry.get_alive_count(),
    (m_console_panel != nullptr) ? m_console_panel->get_warning_count() : 0U,
    (m_console_panel != nullptr) ? m_console_panel->get_error_count() : 0U,
    status_project);

  if (m_show_demo_window) {
    ImGui::ShowDemoWindow(&m_show_demo_window);
  }
}

void KreatorLayer::on_event(KanVerse::Core::Events::Event& event) {
  const bool viewport_active =
    !m_show_welcome_screen &&
    m_viewport_panel != nullptr &&
    (m_viewport_panel->is_hovered() || m_viewport_panel->is_focused());

  if (event.get_event_type() == KanVerse::Core::Events::EventType::WindowResize) {
    m_fly_camera.on_event(event);
    m_camera.on_event(event);
  } else if (viewport_active) {
    m_fly_camera.on_event(event);
    if (!m_fly_camera.is_active()) {
      if (event.get_event_type() == KanVerse::Core::Events::EventType::MouseScrolled) {
        m_use_fly_camera = false;
      }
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
    [this](KanVerse::Core::Events::KeyPressedEvent& e) {
      using KanVerse::Platform::KeyCode;
      const auto key = static_cast<KeyCode>(e.get_key_code());
      if (key == KeyCode::D1) {
        m_render_debug_mode = 0U;
        KV_LOG_INFO("Viewport Render Mode: Shaded (Forward Lighting + PCF Shadows)");
      } else if (key == KeyCode::D2) {
        m_render_debug_mode = 1U;
        KV_LOG_INFO("Viewport Render Mode: Surface Normals");
      } else if (key == KeyCode::D3) {
        m_render_debug_mode = 2U;
        KV_LOG_INFO("Viewport Render Mode: Unlit Albedo");
      } else if (key == KeyCode::D4) {
        m_render_debug_mode = 3U;
        KV_LOG_INFO("Viewport Render Mode: Shadow Depth Debug");
      }
      return false;
    });
}

void KreatorLayer::sync_ecs_to_physics() {
  if (m_physics_world == nullptr) {
    return;
  }

  m_physics_world->clear();

  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::Physics::RigidBody3DComponent>().each(
    [this](KanVerse::ECS::EntityID id,
           const KanVerse::ECS::TransformComponent& tr,
           KanVerse::Physics::RigidBody3DComponent& rb) {
      rb.set_mass(rb.mass);

      KanVerse::Physics::ColliderShape shape{};
      KanVerse::Math::Vec3 col_offset{KanVerse::Math::Vec3::zero()};
      std::uint32_t col_layer = 0xFFFFFFFFU;
      bool is_trigger = false;

      if (m_registry.has<KanVerse::Physics::ColliderComponent>(id)) {
        const auto& col = m_registry.get<KanVerse::Physics::ColliderComponent>(id);
        shape = col.shape;
        col_offset = col.offset;
        col_layer = col.layer;
        is_trigger = col.is_trigger;
      }

      if (rb.type == KanVerse::Physics::BodyType::Dynamic) {
        KanVerse::Math::Vec3 inertia{1.0f, 1.0f, 1.0f};
        if (shape.type == KanVerse::Physics::ColliderType::Sphere) {
          inertia = KanVerse::Physics::compute_sphere_inertia(rb.mass, shape.sphere.radius);
        } else {
          inertia = KanVerse::Physics::compute_box_inertia(rb.mass, shape.box.half_extents);
        }
        rb.set_local_inertia(inertia);
      } else {
        rb.set_local_inertia(KanVerse::Math::Vec3::zero());
      }

      const KanVerse::Math::Vec3 body_pos =
        tr.translation + tr.rotation.rotate_vector(col_offset);

      KanVerse::Physics::PhysicsBodyState state{};
      state.body_id = id;
      state.type = rb.type;
      state.position = body_pos;
      state.rotation = tr.rotation;
      state.scale = tr.scale;
      state.prev_position = body_pos;
      state.prev_rotation = tr.rotation;
      state.linear_velocity = rb.linear_velocity;
      state.angular_velocity = rb.angular_velocity;
      state.force_accumulator = rb.force_accumulator;
      state.torque_accumulator = rb.torque_accumulator;
      state.inv_mass = rb.inv_mass;
      state.inv_local_inertia = rb.inv_local_inertia;
      state.linear_damping = rb.linear_damping;
      state.angular_damping = rb.angular_damping;
      state.restitution = rb.restitution;
      state.friction = rb.friction;
      state.use_gravity = rb.use_gravity;
      state.is_sleeping = rb.is_sleeping;
      state.shape = shape;
      state.layer = col_layer;
      state.is_trigger = is_trigger;

      m_physics_world->add_or_update_body(state);
    });

  // Also register static ColliderComponents without a RigidBody3DComponent.
  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::Physics::ColliderComponent>().each(
    [this](KanVerse::ECS::EntityID id,
           const KanVerse::ECS::TransformComponent& tr,
           const KanVerse::Physics::ColliderComponent& col) {
      if (m_registry.has<KanVerse::Physics::RigidBody3DComponent>(id)) {
        return;
      }
      const KanVerse::Math::Vec3 body_pos =
        tr.translation + tr.rotation.rotate_vector(col.offset);

      KanVerse::Physics::PhysicsBodyState state{};
      state.body_id = id;
      state.type = KanVerse::Physics::BodyType::Static;
      state.position = body_pos;
      state.rotation = tr.rotation;
      state.scale = tr.scale;
      state.prev_position = body_pos;
      state.prev_rotation = tr.rotation;
      state.inv_mass = 0.0f;
      state.inv_local_inertia = KanVerse::Math::Vec3::zero();
      state.shape = col.shape;
      state.layer = col.layer;
      state.is_trigger = col.is_trigger;

      m_physics_world->add_or_update_body(state);
    });
}

void KreatorLayer::sync_physics_to_ecs() {
  if (m_physics_world == nullptr) {
    return;
  }

  m_registry.view<KanVerse::ECS::TransformComponent, KanVerse::Physics::RigidBody3DComponent>().each(
    [this](KanVerse::ECS::EntityID id,
           KanVerse::ECS::TransformComponent& tr,
           KanVerse::Physics::RigidBody3DComponent& rb) {
      if (rb.type != KanVerse::Physics::BodyType::Dynamic) {
        return;
      }

      const KanVerse::Physics::PhysicsBodyState* body = m_physics_world->get_body(id);
      if (body == nullptr) {
        return;
      }

      KanVerse::Math::Vec3 pos = body->position;
      KanVerse::Math::Quat rot = body->rotation;
      if (m_registry.has<KanVerse::Physics::ColliderComponent>(id)) {
        const auto& col = m_registry.get<KanVerse::Physics::ColliderComponent>(id);
        pos -= rot.rotate_vector(col.offset);
      }

      tr.set_translation(pos);
      tr.set_rotation(rot);
      rb.linear_velocity = body->linear_velocity;
      rb.angular_velocity = body->angular_velocity;
    });

  m_scene_graph.update_transforms();
}

void KreatorLayer::clear_active_scene() {
  m_suppress_dirty_tracking = true;

  KanVerse::ECS::Systems::NativeScriptSystem::on_destroy(m_registry);

  std::vector<KanVerse::ECS::EntityID> all_entities;
  m_registry.view<KanVerse::ECS::TagComponent>().each(
    [&](KanVerse::ECS::EntityID id, const KanVerse::ECS::TagComponent& /*tag*/) {
      all_entities.push_back(id);
    });
  for (const KanVerse::ECS::EntityID id : all_entities) {
    if (m_registry.is_valid(id)) {
      m_registry.destroy(id);
    }
  }
  m_registry.flush_deferred();

  if (m_selection_manager != nullptr) {
    m_selection_manager->clear_selection();
  }
  if (m_command_history != nullptr) {
    m_command_history->clear();
  }
  if (m_physics_world != nullptr) {
    m_physics_world->clear();
  }

  m_is_scene_dirty = false;
  m_suppress_dirty_tracking = false;
}

void KreatorLayer::populate_physics_playground_scene() {
  using namespace KanVerse::ECS;

  Entity sun = m_registry.create_entity("Sun");
  sun.add<TransformComponent>(KanVerse::Math::Vec3{0.0f, 0.0f, 0.0f});
  sun.add<MeshRendererComponent>(
    m_cube_mesh->get_vertex_buffer(),
    m_cube_mesh->get_index_buffer(),
    m_cube_mesh->get_index_count(),
    KanVerse::Math::Vec4{1.0f, 0.85f, 0.2f, 1.0f},
    true,
    m_checkerboard_texture);

  Entity earth = m_registry.create_entity("Earth");
  earth.add<TransformComponent>(
    KanVerse::Math::Vec3{3.0f, 0.0f, 0.0f},
    KanVerse::Math::Vec3{0.5f, 0.5f, 0.5f});
  earth.add<MeshRendererComponent>(
    m_cube_mesh->get_vertex_buffer(),
    m_cube_mesh->get_index_buffer(),
    m_cube_mesh->get_index_count(),
    KanVerse::Math::Vec4{0.2f, 0.6f, 1.0f, 1.0f},
    true,
    m_white_texture);

  Entity moon = m_registry.create_entity("Moon");
  moon.add<TransformComponent>(
    KanVerse::Math::Vec3{1.2f, 0.0f, 0.0f},
    KanVerse::Math::Vec3{0.3f, 0.3f, 0.3f});
  moon.add<MeshRendererComponent>(
    m_cube_mesh->get_vertex_buffer(),
    m_cube_mesh->get_index_buffer(),
    m_cube_mesh->get_index_count(),
    KanVerse::Math::Vec4{0.8f, 0.8f, 0.85f, 1.0f},
    true,
    m_white_texture);

  m_scene_graph.set_parent(earth, sun);
  m_scene_graph.set_parent(moon, earth);
  sun.add<NativeScriptComponent>().bind<RotatorScript>();

  Entity ground = m_registry.create_entity("Ground Plane");
  ground.add<TransformComponent>(KanVerse::Math::Vec3{0.0f, -1.5f, 0.0f});
  ground.add<MeshRendererComponent>(
    m_plane_mesh->get_vertex_buffer(),
    m_plane_mesh->get_index_buffer(),
    m_plane_mesh->get_index_count(),
    KanVerse::Math::Vec4{1.0f, 1.0f, 1.0f, 1.0f},
    true,
    m_checkerboard_texture);
  {
    auto& ground_rb = ground.add<KanVerse::Physics::RigidBody3DComponent>();
    ground_rb.type = KanVerse::Physics::BodyType::Static;
    ground_rb.set_mass(0.0f);
    ground_rb.use_gravity = false;
    ground_rb.restitution = 0.3f;
    auto& ground_col = ground.add<KanVerse::Physics::ColliderComponent>();
    ground_col.shape.type = KanVerse::Physics::ColliderType::Box;
    ground_col.shape.box.half_extents = KanVerse::Math::Vec3{5.0f, 0.05f, 5.0f};
    ground_col.offset = KanVerse::Math::Vec3{0.0f, -0.05f, 0.0f};
  }

  Entity sphere = m_registry.create_entity("Sphere");
  sphere.add<TransformComponent>(KanVerse::Math::Vec3{-2.5f, 1.2f, -2.5f});
  sphere.add<MeshRendererComponent>(
    m_sphere_mesh->get_vertex_buffer(),
    m_sphere_mesh->get_index_buffer(),
    m_sphere_mesh->get_index_count(),
    KanVerse::Math::Vec4{0.3f, 0.9f, 0.5f, 1.0f},
    true,
    m_checkerboard_texture);
  {
    auto& sphere_rb = sphere.add<KanVerse::Physics::RigidBody3DComponent>();
    sphere_rb.type = KanVerse::Physics::BodyType::Dynamic;
    sphere_rb.set_mass(1.0f);
    sphere_rb.use_gravity = true;
    sphere_rb.restitution = 0.45f;
    auto& sphere_col = sphere.add<KanVerse::Physics::ColliderComponent>();
    sphere_col.shape.type = KanVerse::Physics::ColliderType::Sphere;
    sphere_col.shape.sphere.radius = 0.6f;
  }

  Entity dir_sun = m_registry.create_entity("Directional Sun");
  dir_sun.add<DirectionalLightComponent>(
    KanVerse::Math::Vec3{-0.5f, -1.0f, -0.4f},
    KanVerse::Math::Vec3{1.0f, 0.98f, 0.92f},
    1.1f);

  m_scene_graph.update_transforms();
}

void KreatorLayer::rebind_loaded_meshes() {
  m_registry.view<KanVerse::ECS::MeshRendererComponent>().each(
    [this](KanVerse::ECS::EntityID id, KanVerse::ECS::MeshRendererComponent& mr) {
      if (mr.vertex_buffer != nullptr && mr.index_buffer != nullptr) {
        return;
      }

      std::shared_ptr<KanVerse::Renderer::Mesh::Mesh> mesh = m_cube_mesh;
      if (mr.index_count == m_plane_mesh->get_index_count()) {
        mesh = m_plane_mesh;
      } else if (mr.index_count == m_sphere_mesh->get_index_count()) {
        mesh = m_sphere_mesh;
      } else if (mr.index_count == m_torus_mesh->get_index_count()) {
        mesh = m_torus_mesh;
      } else if (mr.index_count == m_cylinder_mesh->get_index_count()) {
        mesh = m_cylinder_mesh;
      } else if (m_registry.has<KanVerse::ECS::TagComponent>(id)) {
        const std::string& tag = m_registry.get<KanVerse::ECS::TagComponent>(id).tag;
        if (tag.find("Sphere") != std::string::npos) {
          mesh = m_sphere_mesh;
        } else if (tag.find("Plane") != std::string::npos ||
                   tag.find("Ground") != std::string::npos) {
          mesh = m_plane_mesh;
        } else if (tag.find("Torus") != std::string::npos) {
          mesh = m_torus_mesh;
        } else if (tag.find("Cylinder") != std::string::npos) {
          mesh = m_cylinder_mesh;
        }
      }

      if (mesh != nullptr) {
        mr.vertex_buffer = mesh->get_vertex_buffer();
        mr.index_buffer = mesh->get_index_buffer();
        mr.index_count = mesh->get_index_count();
      }
      if (!mr.albedo_path.empty()) {
        mr.texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.albedo_path);
      }
      if (mr.texture == nullptr) {
        mr.texture = m_white_texture;
      }
      if (!mr.normal_path.empty()) {
        mr.normal_texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.normal_path);
      }
      if (!mr.metallic_path.empty()) {
        mr.metallic_texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.metallic_path);
      }
      if (!mr.roughness_path.empty()) {
        mr.roughness_texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.roughness_path);
      }
      if (!mr.ao_path.empty()) {
        mr.ao_texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.ao_path);
      }
      if (!mr.depth_path.empty()) {
        mr.depth_texture = KanVerse::Renderer::Texture2D::load_from_file(m_device, mr.depth_path);
      }
    });
}

void KreatorLayer::open_project(const ProjectMetadata& project) {
  if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().IniFilename != nullptr) {
    ImGui::SaveIniSettingsToDisk(ImGui::GetIO().IniFilename);
  }
  m_active_project_name = project.name;
  m_active_project_root = std::filesystem::path(project.path).parent_path();
  m_show_welcome_screen = false;

  if (m_window != nullptr) {
    m_window->set_transparent_mode(false);
    m_window->set_traffic_lights_visible(false);
    m_window->maximize();
  }

  if (!m_active_project_root.empty()) {
    std::error_code ec;
    std::filesystem::current_path(m_active_project_root, ec);
  }

  std::filesystem::path scene_path =
    KanVerse::Serialization::resolve_virtual_path(
      project.startup_scene, m_active_project_root);
  if (scene_path.is_relative() && !m_active_project_root.empty()) {
    scene_path = m_active_project_root / scene_path;
  }

  clear_active_scene();

  if (project.is_newly_created &&
      project.template_type == ProjectTemplate::PhysicsPlayground) {
    m_suppress_dirty_tracking = true;
    populate_physics_playground_scene();
    m_suppress_dirty_tracking = false;

    m_active_scene_path = scene_path;
    m_active_scene_name = scene_path.filename().string();
    save_scene();
    return;
  }

  m_suppress_dirty_tracking = true;
  const auto res = KanVerse::Serialization::load_scene(
    scene_path, m_registry, m_active_project_root);
  if (res.success) {
    rebind_loaded_meshes();
    m_scene_graph.update_transforms();
    m_active_scene_path = scene_path;
    m_active_scene_name = scene_path.filename().string();
    m_is_scene_dirty = false;
    KV_LOG_INFO("Loaded project '{}' scene '{}' ({} entities).",
                project.name,
                scene_path.string(),
                m_registry.get_alive_count());
  } else {
    KV_LOG_ERROR("Failed to load startup scene '{}': {}",
                 scene_path.string(),
                 res.error_message);
    m_active_scene_path = scene_path;
    m_active_scene_name = scene_path.filename().string();
    m_is_scene_dirty = false;
  }
  m_suppress_dirty_tracking = false;
}

void KreatorLayer::save_scene() {
  if (m_active_scene_path.empty()) {
    save_scene_as();
    return;
  }

  const auto res = KanVerse::Serialization::save_scene(
    m_registry, m_active_scene_path, m_active_project_root);
  if (res.success) {
    m_is_scene_dirty = false;
    m_active_scene_name = m_active_scene_path.filename().string();
    KV_LOG_INFO("Saved scene '{}' ({} entities).",
                m_active_scene_path.string(),
                m_registry.get_alive_count());
  } else {
    KV_LOG_ERROR("Failed to save scene '{}': {}",
                 m_active_scene_path.string(),
                 res.error_message);
  }
}

void KreatorLayer::save_scene_as() {
  const std::string chosen =
    KanVerse::Platform::PlatformDialogs::save_file_dialog("kan");
  if (chosen.empty()) {
    return;
  }

  m_active_scene_path = std::filesystem::path{chosen};
  if (m_active_scene_path.extension().empty()) {
    m_active_scene_path.replace_extension(".kan");
  }
  save_scene();
}

void KreatorLayer::open_scene_dialog() {
  const std::string chosen =
    KanVerse::Platform::PlatformDialogs::open_file_dialog("kan");
  if (chosen.empty()) {
    return;
  }

  const std::filesystem::path scene_path{chosen};
  clear_active_scene();

  m_suppress_dirty_tracking = true;
  const auto res = KanVerse::Serialization::load_scene(
    scene_path, m_registry, m_active_project_root);
  if (res.success) {
    rebind_loaded_meshes();
    m_scene_graph.update_transforms();
    m_active_scene_path = scene_path;
    m_active_scene_name = scene_path.filename().string();
    m_is_scene_dirty = false;
    KV_LOG_INFO("Opened scene '{}' ({} entities).",
                scene_path.string(),
                m_registry.get_alive_count());
  } else {
    KV_LOG_ERROR("Failed to open scene '{}': {}",
                 scene_path.string(),
                 res.error_message);
  }
  m_suppress_dirty_tracking = false;
}

} // namespace KanVerse::Kreator
