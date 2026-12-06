/**
 * @file EngineContext.cpp
 * @brief Implementation of KanVerse::Core::EngineContext.
 *
 * Coordinates deterministic core subsystem initialization, per-frame clock
 * ticking, transient arena resets, frame-rate pacing, and reverse LIFO
 * shutdown verification.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/EngineContext.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <cassert>

namespace KanVerse::Core {

EngineContext::EngineContext(const EngineConfig& config) noexcept
  : m_config(config)
  , m_frame_arena(config.transient_arena_size, Memory::LinearArena::DEFAULT_BASE_ALIGNMENT)
  , m_entity_pool(config.pool_block_size, config.pool_block_count, 64UZ) {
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
}

void EngineContext::end_frame() noexcept {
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

} // namespace KanVerse::Core
