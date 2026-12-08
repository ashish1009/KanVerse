/**
 * @file TaskScheduler.hpp
 * @brief Work-stealing multithreaded TaskScheduler and parallel_for foundation.
 *
 * Defines KanVerse::Core::Concurrency::TaskHandle and TaskScheduler, providing
 * per-worker LIFO/FIFO work-stealing queues, active-assist waiting, batched
 * parallel_for execution, and main-thread continuation pumping.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace KanVerse::Core::Concurrency {

/**
 * @struct TaskHandle
 * @brief Lightweight synchronization handle tracking completion of one or more tasks.
 */
struct TaskHandle {
  /// Shared atomic counter decremented as associated tasks finish.
  std::shared_ptr<std::atomic<std::uint32_t>> remaining{nullptr};

  /**
   * @brief Queries whether all tasks associated with this handle have completed.
   *
   * @return true if complete (or null handle), false if work is still pending.
   */
  [[nodiscard]] bool is_complete() const noexcept {
    return remaining == nullptr ||
           remaining->load(std::memory_order_acquire) == 0U;
  }

  /**
   * @brief Actively waits until all tasks tracked by this handle finish.
   */
  void wait() const;
};

/**
 * @class TaskScheduler
 * @brief Work-stealing thread pool with active-assist waiting and main-thread queue.
 */
class TaskScheduler final {
public:
  /**
   * @brief Returns the global TaskScheduler singleton instance.
   *
   * @return Reference to TaskScheduler.
   */
  [[nodiscard]] static TaskScheduler& get() noexcept;

  TaskScheduler(const TaskScheduler&) = delete;
  TaskScheduler& operator=(const TaskScheduler&) = delete;
  TaskScheduler(TaskScheduler&&) = delete;
  TaskScheduler& operator=(TaskScheduler&&) = delete;

  /**
   * @brief Spawns worker threads and initializes work-stealing queues.
   *
   * @param thread_count Worker thread count (0 selects max(1, hardware_concurrency - 1)).
   */
  void initialize(std::uint32_t thread_count = 0);

  /**
   * @brief Signals all worker threads to exit, joins them, and clears queues.
   */
  void shutdown();

  /**
   * @brief Submits fire-and-forget work to the worker pool.
   *
   * @param work Callable task payload.
   */
  void submit(std::function<void()>&& work);

  /**
   * @brief Submits tracked work and returns a TaskHandle for synchronization.
   *
   * @param work Callable task payload.
   * @return TaskHandle tracking completion of the submitted task.
   */
  [[nodiscard]] TaskHandle submit_task(std::function<void()>&& work);

  /**
   * @brief Actively assists in executing queued tasks until `handle` completes.
   *
   * @param handle TaskHandle to wait on.
   */
  void wait(const TaskHandle& handle);

  /**
   * @brief Executes `[0, count)` in parallel batches across worker threads.
   *
   * @tparam Func Callable accepting `(std::size_t index)`.
   * @param count Total iteration count.
   * @param batch_size Number of iterations per scheduled task batch.
   * @param func Per-element callable invoked concurrently across batches.
   */
  template <typename Func>
  void parallel_for(std::size_t count, std::size_t batch_size, Func&& func) {
    if (count == 0) {
      return;
    }

    const std::size_t clamped_batch = std::max<std::size_t>(1, batch_size);
    const std::size_t num_batches = (count + clamped_batch - 1) / clamped_batch;

    if (!m_running.load(std::memory_order_acquire) || num_batches <= 1) {
      for (std::size_t i = 0; i < count; ++i) {
        func(i);
      }
      return;
    }

    auto remaining = std::make_shared<std::atomic<std::uint32_t>>(
      static_cast<std::uint32_t>(num_batches));

    for (std::size_t batch = 0; batch < num_batches; ++batch) {
      const std::size_t start = batch * clamped_batch;
      const std::size_t end = std::min(start + clamped_batch, count);

      submit_with_counter(
        [start, end, &func]() {
          for (std::size_t i = start; i < end; ++i) {
            func(i);
          }
        },
        remaining);
    }

    wait(TaskHandle{std::move(remaining)});
  }

  /**
   * @brief Enqueues a callback to be executed on the main thread during pump_main_thread().
   *
   * @param work Main-thread callable (e.g., Cocoa/AppKit or Metal main-queue work).
   */
  void submit_to_main_thread(std::function<void()>&& work);

  /**
   * @brief Drains and executes all queued main-thread callbacks.
   */
  void pump_main_thread();

  /**
   * @brief Returns the number of active worker threads.
   *
   * @return Worker thread count.
   */
  [[nodiscard]] std::uint32_t get_worker_count() const noexcept;

private:
  struct TaskItem {
    std::function<void()> work;
    std::shared_ptr<std::atomic<std::uint32_t>> counter;
  };

  struct WorkerQueue {
    std::mutex mutex;
    std::deque<TaskItem> tasks;
  };

  TaskScheduler() = default;
  ~TaskScheduler();

  void submit_with_counter(std::function<void()>&& work,
                           std::shared_ptr<std::atomic<std::uint32_t>> counter);

  void worker_loop(std::uint32_t worker_index);

  [[nodiscard]] bool try_pop_local(std::uint32_t worker_index, TaskItem& out_task);
  [[nodiscard]] bool try_steal(std::uint32_t thief_index, TaskItem& out_task);
  [[nodiscard]] bool execute_one_task(std::uint32_t preferred_worker);

  /// Per-worker LIFO/FIFO work-stealing queues.
  std::vector<std::unique_ptr<WorkerQueue>> m_queues;

  /// Active worker threads.
  std::vector<std::thread> m_workers;

  /// Synchronization for idle worker sleep/wakeup.
  std::mutex m_wake_mutex;
  std::condition_variable m_wake_cv;

  /// Main-thread continuation queue and guard.
  std::mutex m_main_mutex;
  std::vector<std::function<void()>> m_main_queue;

  /// Round-robin counter for external thread submissions.
  std::atomic<std::uint32_t> m_next_queue{0};

  /// Indicates whether the worker pool is currently active.
  std::atomic<bool> m_running{false};
};

} // namespace KanVerse::Core::Concurrency
