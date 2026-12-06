/**
 * @file LinearArena.hpp
 * @brief Cache-aligned linear bump allocator for transient per-frame memory.
 *
 * Provides O(1) pointer-bump allocation from a contiguous pre-allocated
 * memory block with arbitrary power-of-two alignment and instant O(1) reset
 * at frame boundaries, eliminating runtime heap fragmentation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace KanVerse::Core::Memory {

/**
 * @class LinearArena
 * @brief Monotonic bump-pointer allocator for transient scratch allocations.
 *
 * Owns a contiguous aligned memory block allocated once at construction and
 * releases it deterministically on destruction. Individual frees are not
 * supported; call reset() to reclaim all allocations in O(1).
 */
class LinearArena final {
public:
    /// Default backing storage capacity (4 MiB).
    static constexpr std::size_t DEFAULT_CAPACITY_BYTES{4UZ * 1024UZ * 1024UZ};

    /// Default base cache-line alignment for the backing buffer (64 bytes).
    static constexpr std::size_t DEFAULT_BASE_ALIGNMENT{64UZ};

    /**
     * @brief Constructs a LinearArena with a fixed contiguous byte capacity.
     *
     * @param capacity_bytes Total size of the backing buffer in bytes.
     * @param base_alignment Alignment of the backing buffer in bytes (must be a power of two).
     */
    explicit LinearArena(std::size_t capacity_bytes = DEFAULT_CAPACITY_BYTES,
                         std::size_t base_alignment = DEFAULT_BASE_ALIGNMENT) noexcept;

    /**
     * @brief Releases the contiguous backing storage deterministically.
     */
    ~LinearArena() noexcept;

    /// Non-copyable allocator resource.
    LinearArena(const LinearArena&) = delete;
    /// Non-copyable allocator resource.
    LinearArena& operator=(const LinearArena&) = delete;
    /// Non-movable allocator resource.
    LinearArena(LinearArena&&) = delete;
    /// Non-movable allocator resource.
    LinearArena& operator=(LinearArena&&) = delete;

    /**
     * @brief Allocates an aligned block of memory from the arena.
     *
     * Computes the aligned offset using bitwise masking:
     * `(offset + (alignment - 1)) & ~(alignment - 1)`.
     *
     * @param size Number of bytes to allocate (must be > 0).
     * @param alignment Required alignment in bytes (must be a power of two).
     * @return Pointer to the aligned memory block, or nullptr on invalid arguments or overflow.
     */
    [[nodiscard]] void* allocate(std::size_t size,
                                 std::size_t alignment = alignof(std::max_align_t)) noexcept;

    /**
     * @brief Allocates and constructs an object of type T in-place inside the arena.
     *
     * @tparam T Type to construct.
     * @tparam TArgs Constructor argument types.
     * @param args Arguments forwarded to T's constructor.
     * @return Pointer to the constructed T instance, or nullptr if allocation fails.
     * @note Destructors of emplaced types are not invoked on reset(); prefer trivially
     *       destructible types for transient frame data.
     */
    template <typename T, typename... TArgs>
    [[nodiscard]] T* emplace(TArgs&&... args) noexcept(std::is_nothrow_constructible_v<T, TArgs...>) {
        void* memory = allocate(sizeof(T), alignof(T));
        if (memory == nullptr) {
            return nullptr;
        }
        return std::construct_at(static_cast<T*>(memory), std::forward<TArgs>(args)...);
    }

    /**
     * @brief Resets the arena offset to zero without freeing backing storage.
     */
    void reset() noexcept;

    /**
     * @brief Returns the number of bytes currently allocated in the arena.
     *
     * @return Current byte offset from the start of the backing buffer.
     */
    [[nodiscard]] std::size_t get_allocated_bytes() const noexcept;

    /**
     * @brief Returns the total capacity of the arena in bytes.
     *
     * @return Total backing buffer size in bytes.
     */
    [[nodiscard]] std::size_t get_capacity() const noexcept;

    /**
     * @brief Returns the highest byte offset reached since construction.
     *
     * @return High-watermark allocation in bytes.
     */
    [[nodiscard]] std::size_t get_peak_bytes() const noexcept;

private:
    /// Owning pointer to the aligned backing memory block.
    std::byte* m_buffer{nullptr};

    /// Total capacity of the backing buffer in bytes.
    std::size_t m_capacity{0};

    /// Base alignment used when allocating and freeing m_buffer.
    std::size_t m_base_alignment{DEFAULT_BASE_ALIGNMENT};

    /// Current bump-pointer offset in bytes.
    std::size_t m_offset{0};

    /// Peak byte offset observed across the arena's lifetime.
    std::size_t m_peak_bytes{0};
};

} // namespace KanVerse::Core::Memory
