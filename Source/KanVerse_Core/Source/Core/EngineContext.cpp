/**
 * @file EngineContext.cpp
 * @brief Implementation of KanVerse::Core::EngineContext.
 *
 * Coordinates deterministic subsystem initialization, per-frame clock ticking,
 * dynamic clear-color pass encoding, transient arena resets, frame-rate pacing,
 * and reverse LIFO shutdown verification.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/EngineContext.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <cassert>
#include <cmath>

namespace KanVerse::Core {

EngineContext::EngineContext(const EngineConfig& config,
                             void* native_window_handle) noexcept
  : m_config(config)
  , m_frame_arena(config.transient_arena_size, Memory::LinearArena::DEFAULT_BASE_ALIGNMENT)
  , m_entity_pool(config.pool_block_size, config.pool_block_count, 64UZ)
  , m_metal_device()
  , m_swapchain(m_metal_device, native_window_handle)
  , m_renderer(m_metal_device, m_swapchain) {
  KV_LOG_INFO("EngineContext initialized successfully (TargetFPS: {:.1f}, Arena: {} MB, Pool: {}x{} B).",
        m_config.target_fps,
        m_frame_arena.get_capacity() / (1024UZ * 1024UZ),
        m_entity_pool.get_capacity(),
        m_entity_pool.get_block_size());
}

EngineContext::~EngineContext() noexcept {
  KV_LOG_INFO("EngineContext shutting down after {} frames (Arena: {}B / {}MB, Peak: {}B, PoolActive: {}/{}).",
        m_frame_count,
        m_frame_arena.get_allocated_bytes(),
        m_frame_arena.get_capacity() / (1024UZ * 1024UZ),
        m_frame_arena.get_peak_bytes(),
        m_entity_pool.get_active_count(),
        m_entity_pool.get_capacity());

  assert(m_frame_arena.get_allocated_bytes() == 0 && "Transient arena leaked bytes at shutdown");
  assert(m_entity_pool.get_active_count() == 0 && "PoolAllocator has unfreed blocks at shutdown");
}

void EngineContext::begin_frame() noexcept {
  m_clock.tick();
  ++m_frame_count;

  const double t = m_clock.get_elapsed_seconds();
  const double r = std::sin(t) * std::sin(t);
  const double g = std::sin(t + 2.0) * std::sin(t + 2.0);
  const double b = std::sin(t + 4.0) * std::sin(t + 4.0);

  m_renderer.begin_frame(r, g, b, 1.0);
}

void EngineContext::end_frame() noexcept {
  m_renderer.end_frame();

  m_frame_arena.reset();
  assert(m_frame_arena.get_allocated_bytes() == 0);

  m_clock.wait_for_target_frame_rate(m_config.target_fps);
}

bool EngineContext::is_running() const noexcept {
  return m_is_running;
}

void EngineContext::request_shutdown() noexcept {
  m_is_running = false;
}

std::uint64_t EngineContext::get_frame_count() const noexcept {
  return m_frame_count;
}

Clock& EngineContext::get_clock() noexcept {
  return m_clock;
}

Memory::LinearArena& EngineContext::get_frame_arena() noexcept {
  return m_frame_arena;
}

Memory::PoolAllocator& EngineContext::get_entity_pool() noexcept {
  return m_entity_pool;
}

Graphics::Metal::MetalDevice& EngineContext::get_metal_device() noexcept {
  return m_metal_device;
}

Graphics::Metal::MetalSwapchain& EngineContext::get_swapchain() noexcept {
  return m_swapchain;
}

Graphics::Metal::MetalRenderer& EngineContext::get_renderer() noexcept {
  return m_renderer;
}

} // namespace KanVerse::Core
