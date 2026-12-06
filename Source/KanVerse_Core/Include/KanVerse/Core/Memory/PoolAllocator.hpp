/**
 * @file PoolAllocator.hpp
 * @brief O(1) fixed-size block allocator using an intrusive free-list.
 *
 * Pre-allocates a contiguous aligned slab of uniform memory blocks and embeds
 * singly-linked free-list pointers directly inside unallocated blocks for
 * zero-fragmentation, constant-time allocation and deallocation.
 *
 * @author KanVerse Engine Core Team
 * @date 2026
 */

#pragma once

#include <cstddef>

namespace KanVerse::Core::Memory {

/**
 * @class PoolAllocator
 * @brief Fixed-block memory pool with O(1) allocation and deallocation.
 *
 * Suitable for persistent engine entities, handles, and fixed-size nodes
 * that are allocated and freed in arbitrary order without heap fragmentation.
 */
class PoolAllocator final {
public:
    /**
     * @brief Constructs a PoolAllocator and links all blocks into the free-list.
     *
     * @param block_size Minimum size of each block in bytes.
     * @param block_count Total number of blocks in the pool.
     * @param alignment Required alignment per block in bytes (default: 8).
     */
    explicit PoolAllocator(std::size_t block_size,
                           std::size_t block_count,
                           std::size_t alignment = 8) noexcept;

    /**
     * @brief Releases the contiguous pool slab deterministically.
     */
    ~PoolAllocator() noexcept;

    /// Non-copyable pool resource.
    PoolAllocator(const PoolAllocator&) = delete;
    /// Non-copyable pool resource.
    PoolAllocator& operator=(const PoolAllocator&) = delete;
    /// Non-movable pool resource.
    PoolAllocator(PoolAllocator&&) = delete;
    /// Non-movable pool resource.
    PoolAllocator& operator=(PoolAllocator&&) = delete;

    /**
     * @brief Pops a free block from the intrusive free-list in O(1) time.
     *
     * @return Pointer to an aligned block of size >= block_size, or nullptr if exhausted.
     */
    [[nodiscard]] void* allocate_block() noexcept;

    /**
     * @brief Validates and returns a previously allocated block to the pool in O(1) time.
     *
     * @param ptr Pointer previously returned by allocate_block(). Passing nullptr is a no-op.
     */
    void free_block(void* ptr) noexcept;

    /**
     * @brief Returns the number of blocks currently allocated from the pool.
     *
     * @return Active block count.
     */
    [[nodiscard]] std::size_t get_active_count() const noexcept;

    /**
     * @brief Returns the total number of blocks managed by the pool.
     *
     * @return Total block capacity.
     */
    [[nodiscard]] std::size_t get_capacity() const noexcept;

    /**
     * @brief Returns the peak number of simultaneously active blocks.
     *
     * @return High-watermark active block count.
     */
    [[nodiscard]] std::size_t get_peak_count() const noexcept;

    /**
     * @brief Returns the aligned stride of each block in bytes.
     *
     * @return Effective block size in bytes.
     */
    [[nodiscard]] std::size_t get_block_size() const noexcept;

private:
    /**
     * @struct FreeNode
     * @brief Intrusive singly-linked list node stored inside free blocks.
     */
    struct FreeNode {
        /// Pointer to the next available block in the free-list.
        FreeNode* next{nullptr};
    };

    /// Owning pointer to the contiguous aligned pool slab.
    std::byte* m_buffer{nullptr};

    /// Head of the intrusive singly-linked free-list.
    FreeNode* m_free_head{nullptr};

    /// Aligned byte stride of a single block.
    std::size_t m_block_size{0};

    /// Total number of blocks in the pool.
    std::size_t m_block_count{0};

    /// Total byte size of the backing slab (m_block_size * m_block_count).
    std::size_t m_capacity_bytes{0};

    /// Alignment used for the backing slab and each block.
    std::size_t m_alignment{8};

    /// Number of currently allocated blocks.
    std::size_t m_active_count{0};

    /// Highest active block count observed since construction.
    std::size_t m_peak_count{0};
};

} // namespace KanVerse::Core::Memory
