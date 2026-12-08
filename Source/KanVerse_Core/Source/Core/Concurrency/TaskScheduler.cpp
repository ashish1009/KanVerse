/**
 * @file TaskScheduler.cpp
 * @brief Implementation of KanVerse::Core::Concurrency::TaskScheduler.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Concurrency/TaskScheduler.hpp>
#include <KanVerse/Core/Logger.hpp>

#include <chrono>
#include <pthread.h>
#include <string>

namespace KanVerse::Core::Concurrency {

namespace {

/// Per-thread worker index (-1 for non-worker/main threads).
thread_local std::int32_t t_worker_index{-1};

constexpr std::uint32_t k_invalid_worker{0xFFFF'FFFFU};

} // namespace

void TaskHandle::wait() const {
  TaskScheduler::get().wait(*this);
}

TaskScheduler& TaskScheduler::get() noexcept {
  static TaskScheduler instance;
  return instance;
}

TaskScheduler::~TaskScheduler() {
  shutdown();
}

void TaskScheduler::initialize(std::uint32_t thread_count) {
  if (m_running.load(std::memory_order_acquire)) {
    return;
  }

  const std::uint32_t hw_threads = std::thread::hardware_concurrency();
  const std::uint32_t default_workers = (hw_threads > 1U) ? (hw_threads - 1U) : 1U;
  const std::uint32_t count = (thread_count > 0U) ? thread_count : default_workers;

  m_queues.clear();
  m_queues.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    m_queues.push_back(std::make_unique<WorkerQueue>());
  }

  m_running.store(true, std::memory_order_release);

  m_workers.clear();
  m_workers.reserve(count);
  for (std::uint32_t i = 0; i < count; ++i) {
    m_workers.emplace_back([this, i]() {
      worker_loop(i);
    });
  }

  KV_LOG_INFO("TaskScheduler initialized with {} worker threads.", count);
}

void TaskScheduler::shutdown() {
  if (!m_running.exchange(false, std::memory_order_acq_rel)) {
    return;
  }

  m_wake_cv.notify_all();

  for (std::thread& worker : m_workers) {
    if (worker.joinable()) {
      worker.join();
    }
  }

  m_workers.clear();
  m_queues.clear();

  {
    std::lock_guard<std::mutex> lock(m_main_mutex);
    m_main_queue.clear();
  }

  KV_LOG_INFO("TaskScheduler shut down.");
}

void TaskScheduler::submit(std::function<void()>&& work) {
  submit_with_counter(std::move(work), nullptr);
}

TaskHandle TaskScheduler::submit_task(std::function<void()>&& work) {
  auto counter = std::make_shared<std::atomic<std::uint32_t>>(1U);
  submit_with_counter(std::move(work), counter);
  return TaskHandle{std::move(counter)};
}

void TaskScheduler::wait(const TaskHandle& handle) {
  const std::uint32_t preferred = (t_worker_index >= 0)
    ? static_cast<std::uint32_t>(t_worker_index)
    : k_invalid_worker;

  while (!handle.is_complete()) {
    if (!execute_one_task(preferred)) {
      std::this_thread::yield();
    }
  }
}

void TaskScheduler::submit_to_main_thread(std::function<void()>&& work) {
  std::lock_guard<std::mutex> lock(m_main_mutex);
  m_main_queue.push_back(std::move(work));
}

void TaskScheduler::pump_main_thread() {
  std::vector<std::function<void()>> pending;
  {
    std::lock_guard<std::mutex> lock(m_main_mutex);
    if (m_main_queue.empty()) {
      return;
    }
    pending.swap(m_main_queue);
  }

  for (auto& work : pending) {
    if (work) {
      work();
    }
  }
}

std::uint32_t TaskScheduler::get_worker_count() const noexcept {
  return static_cast<std::uint32_t>(m_workers.size());
}

void TaskScheduler::submit_with_counter(
  std::function<void()>&& work,
  std::shared_ptr<std::atomic<std::uint32_t>> counter) {
  if (!m_running.load(std::memory_order_acquire) || m_queues.empty()) {
    if (work) {
      work();
    }
    if (counter != nullptr) {
      counter->fetch_sub(1U, std::memory_order_release);
    }
    return;
  }

  const std::uint32_t queue_count = static_cast<std::uint32_t>(m_queues.size());
  const std::uint32_t target = (t_worker_index >= 0)
    ? static_cast<std::uint32_t>(t_worker_index)
    : (m_next_queue.fetch_add(1U, std::memory_order_relaxed) % queue_count);

  {
    std::lock_guard<std::mutex> lock(m_queues[target]->mutex);
    m_queues[target]->tasks.push_back(TaskItem{std::move(work), std::move(counter)});
  }

  m_wake_cv.notify_one();
}

void TaskScheduler::worker_loop(std::uint32_t worker_index) {
  t_worker_index = static_cast<std::int32_t>(worker_index);

  const std::string thread_name = "KanVerse_Worker_" + std::to_string(worker_index);
  pthread_setname_np(thread_name.c_str());

  while (m_running.load(std::memory_order_acquire)) {
    if (execute_one_task(worker_index)) {
      continue;
    }

    std::unique_lock<std::mutex> lock(m_wake_mutex);
    m_wake_cv.wait_for(lock, std::chrono::milliseconds(2), [this]() {
      return !m_running.load(std::memory_order_acquire);
    });
  }

  t_worker_index = -1;
}

bool TaskScheduler::try_pop_local(std::uint32_t worker_index, TaskItem& out_task) {
  if (worker_index >= m_queues.size()) {
    return false;
  }

  std::lock_guard<std::mutex> lock(m_queues[worker_index]->mutex);
  auto& tasks = m_queues[worker_index]->tasks;
  if (tasks.empty()) {
    return false;
  }

  // LIFO pop from tail for temporal cache locality.
  out_task = std::move(tasks.back());
  tasks.pop_back();
  return true;
}

bool TaskScheduler::try_steal(std::uint32_t thief_index, TaskItem& out_task) {
  const std::uint32_t queue_count = static_cast<std::uint32_t>(m_queues.size());
  if (queue_count == 0U) {
    return false;
  }

  const std::uint32_t start = (thief_index == k_invalid_worker) ? 0U : (thief_index + 1U);
  for (std::uint32_t offset = 0U; offset < queue_count; ++offset) {
    const std::uint32_t victim = (start + offset) % queue_count;
    if (victim == thief_index) {
      continue;
    }

    std::unique_lock<std::mutex> lock(m_queues[victim]->mutex, std::try_to_lock);
    if (!lock.owns_lock()) {
      continue;
    }

    auto& tasks = m_queues[victim]->tasks;
    if (tasks.empty()) {
      continue;
    }

    // FIFO steal from head for fairness and minimal contention with owner tail.
    out_task = std::move(tasks.front());
    tasks.pop_front();
    return true;
  }

  return false;
}

bool TaskScheduler::execute_one_task(std::uint32_t preferred_worker) {
  TaskItem task;
  const bool acquired =
    try_pop_local(preferred_worker, task) ||
    try_steal(preferred_worker, task);

  if (!acquired) {
    return false;
  }

  if (task.work) {
    task.work();
  }
  if (task.counter != nullptr) {
    task.counter->fetch_sub(1U, std::memory_order_release);
  }
  return true;
}

} // namespace KanVerse::Core::Concurrency
