#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <list>
#include <memory>
#include <new>
#include <vector>

class MemoryPool {
    struct Block {
        std::size_t element_size;
        std::size_t alignment;
        std::vector<bool> used;
        std::byte* memory;

        Block(std::size_t size, std::size_t align, std::size_t count)
            : element_size(size), alignment(align), used(count),
              memory(static_cast<std::byte*>(::operator new(size * count, std::align_val_t(align)))) {}

        Block(const Block&) = delete;
        Block& operator=(const Block&) = delete;

        ~Block() {
            ::operator delete(memory, std::align_val_t(alignment));
        }

        void* allocate(std::size_t count) {
            std::size_t free_count = 0;
            for (std::size_t i = 0; i < used.size(); ++i) {
                if (used[i]) {
                    free_count = 0;
                } else if (++free_count == count) {
                    const std::size_t first = i + 1 - count;
                    for (std::size_t slot = first; slot <= i; ++slot) {
                        used[slot] = true;
                    }
                    return memory + first * element_size;
                }
            }
            return nullptr;
        }

        bool deallocate(void* pointer, std::size_t count) noexcept {
            for (std::size_t i = 0; i < used.size(); ++i) {
                if (memory + i * element_size == pointer) {
                    for (std::size_t slot = i; slot < i + count; ++slot) {
                        used[slot] = false;
                    }
                    return true;
                }
            }
            return false;
        }
    };

public:
    void* allocate(std::size_t size, std::size_t alignment,
                   std::size_t count, std::size_t block_size) {
        const std::size_t capacity = std::max(count, block_size);
        if (capacity > std::numeric_limits<std::size_t>::max() / size) {
            throw std::bad_array_new_length();
        }

        for (auto& block : blocks) {
            if (block.element_size == size && block.alignment == alignment) {
                if (void* pointer = block.allocate(count)) {
                    return pointer;
                }
            }
        }

        blocks.emplace_back(size, alignment, capacity);
        return blocks.back().allocate(count);
    }

    void deallocate(void* pointer, std::size_t count) noexcept {
        for (auto& block : blocks) {
            if (block.deallocate(pointer, count)) {
                return;
            }
        }
    }

private:
    std::list<Block> blocks;
};

template <typename T, std::size_t BlockSize>
class PoolAllocator {
    static_assert(BlockSize > 0);

    template <typename, std::size_t>
    friend class PoolAllocator;

public:
    using value_type = T;

    template <typename U>
    struct rebind {
        using other = PoolAllocator<U, BlockSize>;
    };

    PoolAllocator() : pool(std::make_shared<MemoryPool>()) {}
    PoolAllocator(const PoolAllocator&) noexcept = default;
    PoolAllocator& operator=(const PoolAllocator&) noexcept = default;

    template <typename U>
    PoolAllocator(const PoolAllocator<U, BlockSize>& other) noexcept : pool(other.pool) {}

    T* allocate(std::size_t count) {
        if (count == 0) {
            return nullptr;
        }
        return static_cast<T*>(pool->allocate(sizeof(T), alignof(T), count, BlockSize));
    }

    void deallocate(T* pointer, std::size_t count) noexcept {
        if (count != 0) {
            pool->deallocate(pointer, count);
        }
    }

    template <typename U>
    bool operator==(const PoolAllocator<U, BlockSize>& other) const noexcept {
        return pool == other.pool;
    }

private:
    std::shared_ptr<MemoryPool> pool;
};
