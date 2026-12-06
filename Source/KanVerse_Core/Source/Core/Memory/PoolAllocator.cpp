/**
 * @file PoolAllocator.cpp
 * @brief Implementation of KanVerse::Core::Memory::PoolAllocator.
 *
 * Implements contiguous slab allocation, intrusive free-list initialization,
 * O(1) block allocation/deallocation, and pointer boundary validation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Memory/PoolAllocator.hpp>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <new>

namespace KanVerse::Core::Memory {

namespace {

/**
 * @brief Checks whether a value is a non-zero power of two.
 *
 * @param value Integer to test.
 * @return true if value > 0 and has exactly one set bit, false otherwise.
 */
[[nodiscard]] constexpr bool is_power_of_two(std::size_t value) noexcept {
    return value != 0 && (value & (value - 1)) == 0;
}

/**
 * @brief Rounds size up to the nearest multiple of alignment.
 *
 * @param size Raw byte size.
 * @param alignment Power-of-two alignment boundary.
 * @return Aligned size >= size.
 */
[[nodiscard]] constexpr std::size_t align_up(std::size_t size, std::size_t alignment) noexcept {
    return (size + (alignment - 1)) & ~(alignment - 1);
}

} // namespace

PoolAllocator::PoolAllocator(std::size_t block_size,
                             std::size_t block_count,
                             std::size_t alignment) noexcept
    : m_block_count(block_count) {
    const std::size_t valid_alignment = is_power_of_two(alignment) ? alignment : alignof(FreeNode*);
    m_alignment = std::max(valid_alignment, alignof(FreeNode*));

    const std::size_t min_block = std::max(block_size, sizeof(FreeNode));
    m_block_size = align_up(min_block, m_alignment);
    m_capacity_bytes = m_block_size * m_block_count;

    if (m_block_count == 0 || m_block_size == 0) {
        KV_LOG_ERROR("PoolAllocator initialized with zero block count or size.");
        return;
    }

    m_buffer = static_cast<std::byte*>(
        ::operator new(m_capacity_bytes, std::align_val_t{m_alignment}, std::nothrow));

    if (m_buffer == nullptr) {
        KV_LOG_ERROR("PoolAllocator failed to allocate {} bytes ({} blocks of {} bytes).",
                     m_capacity_bytes,
                     m_block_count,
                     m_block_size);
        m_block_count = 0;
        m_capacity_bytes = 0;
        return;
    }

    // Link all blocks in reverse order so the first allocation returns block 0.
    m_free_head = nullptr;
    for (std::size_t i = m_block_count; i > 0; --i) {
        std::byte* block_ptr = m_buffer + ((i - 1) * m_block_size);
        auto* node = reinterpret_cast<FreeNode*>(block_ptr);
        node->next = m_free_head;
        m_free_head = node;
    }
}

PoolAllocator::~PoolAllocator() noexcept {
    if (m_active_count != 0) {
        KV_LOG_ERROR("PoolAllocator destroyed with {} active unfreed blocks.", m_active_count);
    }

    if (m_buffer != nullptr) {
        ::operator delete(m_buffer, std::align_val_t{m_alignment});
        m_buffer = nullptr;
    }

    m_free_head = nullptr;
    m_block_count = 0;
    m_capacity_bytes = 0;
    m_active_count = 0;
}

void* PoolAllocator::allocate_block() noexcept {
    if (m_free_head == nullptr) {
        KV_LOG_ERROR("PoolAllocator exhausted (capacity: {} blocks).", m_block_count);
        return nullptr;
    }

    FreeNode* node = m_free_head;
    m_free_head = node->next;
    ++m_active_count;
    m_peak_count = std::max(m_peak_count, m_active_count);

    return static_cast<void*>(node);
}

void PoolAllocator::free_block(void* ptr) noexcept {
    if (ptr == nullptr) {
        return;
    }

    if (m_buffer == nullptr) {
        KV_LOG_ERROR("PoolAllocator::free_block called on uninitialized pool.");
        return;
    }

    const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
    const auto start = reinterpret_cast<std::uintptr_t>(m_buffer);
    const auto end = start + m_capacity_bytes;

    if (addr < start || addr >= end || ((addr - start) % m_block_size) != 0) {
        KV_LOG_ERROR("PoolAllocator::free_block received out-of-bounds or misaligned pointer.");
        assert(false && "PoolAllocator::free_block invalid pointer");
        return;
    }

    auto* node = static_cast<FreeNode*>(ptr);
    node->next = m_free_head;
    m_free_head = node;
    --m_active_count;
}

std::size_t PoolAllocator::get_active_count() const noexcept {
    return m_active_count;
}

std::size_t PoolAllocator::get_capacity() const noexcept {
    return m_block_count;
}

std::size_t PoolAllocator::get_peak_count() const noexcept {
    return m_peak_count;
}

std::size_t PoolAllocator::get_block_size() const noexcept {
    return m_block_size;
}

} // namespace KanVerse::Core::Memory
