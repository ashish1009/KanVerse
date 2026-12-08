/**
 * @file Application.cpp
 * @brief Implementation of KanVerse::Core::Application.
 *
 * Implements singleton registration, POSIX SIGINT/SIGTERM signal trapping,
 * frame-paced LayerStack update/render orchestration, and reverse event routing.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Application.hpp>
#include <KanVerse/Core/Assert.hpp>
#include <KanVerse/Core/Concurrency/TaskScheduler.hpp>
#include <KanVerse/Core/Events/ApplicationEvent.hpp>
#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/TimeStep.hpp>

#include <csignal>

namespace KanVerse::Core {

namespace {

/// Async-signal-safe flag set by SIGINT/SIGTERM handlers.
volatile std::sig_atomic_t g_signal_shutdown_requested{0};

/**
 * @brief POSIX signal handler setting the async-signal-safe shutdown flag.
 *
 * @param signal_number Signal identifier (SIGINT or SIGTERM).
 */
void handle_os_signal(int signal_number) noexcept {
  (void)signal_number;
  g_signal_shutdown_requested = 1;
}

/**
 * @brief Builds an EngineConfig from an ApplicationSpecification.
 *
 * @param spec Application startup specification.
 * @return Matching EngineConfig struct.
 */
[[nodiscard]] EngineConfig make_engine_config(const ApplicationSpecification& spec) noexcept {
  EngineConfig config{};
  config.window_width = spec.window_width;
  config.window_height = spec.window_height;
  config.window_title = spec.name.c_str();
  config.target_fps = spec.target_fps;
  config.transient_arena_size = spec.transient_arena_size;
  return config;
}

} // namespace

Application* Application::s_instance = nullptr;

Application& Application::get() noexcept {
  KV_CORE_ASSERT(s_instance != nullptr, "Application singleton accessed before construction!");
  return *s_instance;
}

Application::Application(const ApplicationSpecification& spec)
  : m_specification(spec)
  , m_engine_context(make_engine_config(spec)) {
  KV_CORE_ASSERT(s_instance == nullptr, "Application singleton already exists!");
  s_instance = this;

  g_signal_shutdown_requested = 0;
  std::signal(SIGINT, handle_os_signal);
  std::signal(SIGTERM, handle_os_signal);

  KV_LOG_INFO("Initializing KanVerse Application: '{}'", m_specification.name);
  Concurrency::TaskScheduler::get().initialize();
}

Application::~Application() {
  KV_LOG_INFO("Shutting down KanVerse Engine...");
  Concurrency::TaskScheduler::get().shutdown();
  if (s_instance == this) {
    s_instance = nullptr;
  }
}

void Application::run() {
  while (m_running) {
    if (g_signal_shutdown_requested != 0) {
      KV_LOG_WARN("Signal received. Initiating graceful shutdown...");
      m_running = false;
      break;
    }

    on_poll_events();
    if (!m_running) {
      break;
    }

    m_engine_context.begin_frame();
    Concurrency::TaskScheduler::get().pump_main_thread();
    const TimeStep ts(
      static_cast<float>(m_engine_context.get_clock().get_delta_time_seconds()));

    if (!m_minimized) {
      for (Layer* layer : m_layer_stack) {
        layer->on_update(ts);
      }
      for (Layer* layer : m_layer_stack) {
        layer->on_render();
      }
    }

    m_engine_context.end_frame();
  }

  on_shutdown();
}

void Application::close() noexcept {
  m_running = false;
}

void Application::on_event(Events::Event& event) {
  Events::EventDispatcher dispatcher(event);
  dispatcher.dispatch<Events::WindowCloseEvent>([this](Events::WindowCloseEvent&) {
    KV_LOG_INFO("WindowCloseEvent received. Shutting down Application.");
    close();
    return true;
  });

  dispatcher.dispatch<Events::WindowResizeEvent>([this](Events::WindowResizeEvent& e) {
    m_minimized = (e.get_width() == 0 || e.get_height() == 0);
    return false;
  });

  for (auto it = m_layer_stack.rbegin(); it != m_layer_stack.rend(); ++it) {
    if (event.handled) {
      break;
    }
    (*it)->on_event(event);
  }
}

void Application::push_layer(Layer* layer) {
  m_layer_stack.push_layer(layer);
}

void Application::push_overlay(Layer* overlay) {
  m_layer_stack.push_overlay(overlay);
}

LayerStack& Application::get_layer_stack() noexcept {
  return m_layer_stack;
}

EngineContext& Application::get_engine_context() noexcept {
  return m_engine_context;
}

const ApplicationSpecification& Application::get_specification() const noexcept {
  return m_specification;
}

} // namespace KanVerse::Core
