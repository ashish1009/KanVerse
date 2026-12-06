/**
 * @file EngineContext.hpp
 * @brief Master Core subsystem orchestrator and lifecycle manager.
 *
 * Declares KanVerse::Core::EngineConfig and KanVerse::Core::EngineContext,
 * unifying Clock, LinearArena, and PoolAllocator under deterministic
 * initialization and reverse LIFO teardown with zero rendering dependencies.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <KanVerse/Core/Clock.hpp>
#include <KanVerse/Core/Memory/LinearArena.hpp>
#include <KanVerse/Core/Memory/PoolAllocator.hpp>

#include <cstddef>
#include <cstdint>

namespace KanVerse::Core {

/**
 * @struct EngineConfig
 * @brief Startup configuration parameters for EngineContext.
 */
struct EngineConfig final {
  /// Initial logical window width in points.
  std::uint32_t window_width{1280};

  /// Initial logical window height in points.
  std::uint32_t window_height{720};

  /// UTF-8 window title string.
  const char* window_title{"KanVerse Kreator"};

  /// Target presentation frame rate in frames per second.
  double target_fps{60.0};

  /// Capacity of the per-frame transient LinearArena in bytes (64 MiB default).
  std::size_t transient_arena_size{64UZ * 1024UZ * 1024UZ};

  /// Block size in bytes for the persistent entity PoolAllocator.
  std::size_t pool_block_size{64UZ};

  /// Number of blocks pre-allocated in the persistent entity PoolAllocator.
  std::size_t pool_block_count{1024UZ};
};

/**
 * @class EngineContext
 * @brief Unified lifecycle owner and service locator for core engine subsystems.
 *
 * Initializes Clock, LinearArena, and PoolAllocator in strict dependency order,
 * manages per-frame timing and transient arena resets, and tears down
 * subsystems in reverse LIFO order on destruction.
 */
class EngineContext final {
public:
  /**
   * @brief Initializes all core subsystems in dependency order.
   *
   * @param config Engine startup configuration parameters.
   */
  explicit EngineContext(const EngineConfig& config) noexcept;

  /**
   * @brief Logs memory telemetry and tears down subsystems in reverse LIFO order.
   */
  ~EngineContext() noexcept;

  /// Non-copyable engine context.
  EngineContext(const EngineContext&) = delete;
  /// Non-copyable engine context.
  EngineContext& operator=(const EngineContext&) = delete;
  /// Non-movable engine context.
  EngineContext(EngineContext&&) = delete;
  /// Non-movable engine context.
  EngineContext& operator=(EngineContext&&) = delete;

  /**
   * @brief Advances the frame clock and increments the frame counter.
   */
  void begin_frame() noexcept;

  /**
   * @brief Resets the transient frame arena and paces to the target frame rate.
   */
  void end_frame() noexcept;

  /**
   * @brief Indicates whether the engine main loop should continue running.
   *
   * @return true if shutdown has not been requested, false otherwise.
   */
  [[nodiscard]] bool is_running() const noexcept;

  /**
   * @brief Signals the engine loop to exit cleanly after the current frame.
   */
  void request_shutdown() noexcept;

  /**
   * @brief Returns the total number of frames begun since EngineContext creation.
   *
   * @return Monotonic frame counter.
   */
  [[nodiscard]] std::uint64_t get_frame_count() const noexcept;

  /**
   * @brief Returns a mutable reference to the engine monotonic Clock.
   *
   * @return Reference to Clock.
   */
  [[nodiscard]] Clock& get_clock() noexcept;

  /**
   * @brief Returns a mutable reference to the per-frame transient LinearArena.
   *
   * @return Reference to LinearArena.
   */
  [[nodiscard]] Memory::LinearArena& get_frame_arena() noexcept;

  /**
   * @brief Returns a mutable reference to the persistent entity PoolAllocator.
   *
   * @return Reference to PoolAllocator.
   */
  [[nodiscard]] Memory::PoolAllocator& get_entity_pool() noexcept;

private:
  /// Startup configuration snapshot.
  EngineConfig m_config{};

  /// Monotonic high-resolution clock and frame pacer.
  Clock m_clock{};

  /// Transient per-frame linear scratch allocator.
  Memory::LinearArena m_frame_arena;

  /// Persistent fixed-block entity pool allocator.
  Memory::PoolAllocator m_entity_pool;

  /// Running state flag controlled by request_shutdown().
  bool m_is_running{true};

  /// Total frames executed since initialization.
  std::uint64_t m_frame_count{0};
};

} // namespace KanVerse::Core
