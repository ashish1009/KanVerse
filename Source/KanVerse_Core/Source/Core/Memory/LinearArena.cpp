/**
 * @file LinearArena.cpp
 * @brief Implementation of KanVerse::Core::Memory::LinearArena.
 *
 * Manages aligned backing storage allocation, bitwise alignment arithmetic,
 * capacity bounds validation with KV_LOG_ERROR reporting, and instant reset.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#include <KanVerse/Core/Logger.hpp>
#include <KanVerse/Core/Memory/LinearArena.hpp>

#include <algorithm>
#include <cassert>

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

} // namespace

LinearArena::LinearArena(std::size_t capacity_bytes,
                         std::size_t base_alignment) noexcept
    : m_capacity(capacity_bytes)
    , m_base_alignment(is_power_of_two(base_alignment) ? base_alignment : DEFAULT_BASE_ALIGNMENT) {
    if (m_capacity == 0) {
        KV_LOG_ERROR("LinearArena initialized with zero capacity.");
        return;
    }

    m_buffer = static_cast<std::byte*>(
        ::operator new(m_capacity, std::align_val_t{m_base_alignment}, std::nothrow));

    if (m_buffer == nullptr) {
        KV_LOG_ERROR("LinearArena failed to allocate {} bytes (alignment {}).",
                     m_capacity,
                     m_base_alignment);
        m_capacity = 0;
    }
}

LinearArena::~LinearArena() noexcept {
    if (m_buffer != nullptr) {
        ::operator delete(m_buffer, std::align_val_t{m_base_alignment});
        m_buffer = nullptr;
    }
    m_capacity = 0;
    m_offset = 0;
}

void* LinearArena::allocate(std::size_t size, std::size_t alignment) noexcept {
    if (m_buffer == nullptr || size == 0) {
        return nullptr;
    }

    if (!is_power_of_two(alignment)) {
        KV_LOG_ERROR("LinearArena::allocate invalid non-power-of-two alignment: {}.", alignment);
        assert(false && "LinearArena alignment must be a power of two");
        return nullptr;
    }

    const std::size_t aligned_offset = (m_offset + (alignment - 1)) & ~(alignment - 1);

    if (aligned_offset < m_offset || size > m_capacity || aligned_offset > m_capacity - size) {
        KV_LOG_ERROR("LinearArena out of memory: requested {} bytes (aligned offset {}), capacity {} bytes.",
                     size,
                     aligned_offset,
                     m_capacity);
        assert(false && "LinearArena capacity exceeded");
        return nullptr;
    }

    void* result = m_buffer + aligned_offset;
    m_offset = aligned_offset + size;
    m_peak_bytes = std::max(m_peak_bytes, m_offset);
    return result;
}

void LinearArena::reset() noexcept {
    m_offset = 0;
}

std::size_t LinearArena::get_allocated_bytes() const noexcept {
    return m_offset;
}

std::size_t LinearArena::get_capacity() const noexcept {
    return m_capacity;
}

std::size_t LinearArena::get_peak_bytes() const noexcept {
    return m_peak_bytes;
}

} // namespace KanVerse::Core::Memory
