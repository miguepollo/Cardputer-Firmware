/*
 * Cardputer ADV - Memory Pool
 * Allocator personalizado para reducir fragmentación de heap
 */

#ifndef MEMORY_POOL_HPP
#define MEMORY_POOL_HPP

#include <stddef.h>
#include <stdint.h>

namespace memory {

// Configuración del memory pool
struct PoolConfig {
    size_t small_block_size = 64;     // 64 bytes
    size_t small_block_count = 32;

    size_t medium_block_size = 256;   // 256 bytes
    size_t medium_block_count = 16;

    size_t large_block_size = 1024;   // 1KB
    size_t large_block_count = 8;

    size_t xlarge_block_size = 4096;  // 4KB
    size_t xlarge_block_count = 2;
};

// Stats del memory pool
struct PoolStats {
    size_t total_allocated;
    size_t total_free;
    size_t fragmentation_count;
    size_t allocation_count;
    size_t free_count;
};

// Memory Pool para tamaños fijos
template<size_t BLOCK_SIZE, size_t BLOCK_COUNT>
class FixedSizePool {
public:
    FixedSizePool() : allocated_count_(0) {
        // Inicializar bitmap de bloques libres
        for (size_t i = 0; i < (BLOCK_COUNT + 31) / 32; i++) {
            free_bitmap_[i] = 0xFFFFFFFF;
        }
    }

    void* allocate() {
        // Buscar primer bloque libre
        for (size_t i = 0; i < BLOCK_COUNT; i++) {
            size_t word = i / 32;
            size_t bit = i % 32;

            if (free_bitmap_[word] & (1U << bit)) {
                // Marcar como ocupado
                free_bitmap_[word] &= ~(1U << bit);
                allocated_count_++;

                // Calcular dirección del bloque
                size_t offset = i * BLOCK_SIZE;
                return static_cast<uint8_t*>(pool_) + offset;
            }
        }

        // No hay bloques libres
        return nullptr;
    }

    void deallocate(void* ptr) {
        if (!ptr) return;

        // Calcular índice del bloque
        size_t offset = static_cast<uint8_t*>(ptr) - static_cast<uint8_t*>(pool_);
        size_t index = offset / BLOCK_SIZE;

        if (index >= BLOCK_COUNT) return;

        // Marcar como libre
        size_t word = index / 32;
        size_t bit = index % 32;
        free_bitmap_[word] |= (1U << bit);

        allocated_count_--;
    }

    bool contains(void* ptr) const {
        size_t offset = static_cast<const uint8_t*>(ptr) -
                        static_cast<const uint8_t*>(pool_);
        return offset < BLOCK_SIZE * BLOCK_COUNT;
    }

    size_t getAllocatedCount() const { return allocated_count_; }
    size_t getFreeCount() const { return BLOCK_COUNT - allocated_count_; }
    size_t getTotalBlocks() const { return BLOCK_COUNT; }
    size_t getBlockSize() const { return BLOCK_SIZE; }

    void* getPoolAddress() { return pool_; }

private:
    // Alineación a 4 bytes
    alignas(4) uint8_t pool_[BLOCK_SIZE * BLOCK_COUNT];
    uint32_t free_bitmap_[(BLOCK_COUNT + 31) / 32];
    size_t allocated_count_;
};

// Memory Pool Manager (Singleton)
class MemoryPoolManager {
public:
    static MemoryPoolManager& getInstance() {
        static MemoryPoolManager instance;
        return instance;
    }

    // No copiable
    MemoryPoolManager(const MemoryPoolManager&) = delete;
    MemoryPoolManager& operator=(const MemoryPoolManager&) = delete;

    void init(const PoolConfig& config = PoolConfig());
    void deinit();

    // Allocators
    void* allocate(size_t size);
    void deallocate(void* ptr);

    // Stats
    PoolStats getStats() const;
    void printStats() const;

    // Compactación (defragmentación)
    bool compact();
    size_t getLargestFreeBlock();

    // Utilidades
    size_t getTotalMemory() const;
    size_t getUsedMemory() const;
    size_t getFreeMemory() const;

private:
    MemoryPoolManager() = default;
    ~MemoryPoolManager() = default;

    PoolConfig config_;
    PoolStats stats_;

    // Pools de diferentes tamaños
    FixedSizePool<64, 32> small_pool_;
    FixedSizePool<256, 16> medium_pool_;
    FixedSizePool<1024, 8> large_pool_;
    FixedSizePool<4096, 2> xlarge_pool_;

    bool initialized_ = false;
};

// Allocator estilo C++ para usar con STL
template<typename T>
class PoolAllocator {
public:
    using value_type = T;

    PoolAllocator() = default;

    template<typename U>
    PoolAllocator(const PoolAllocator<U>&) {}

    T* allocate(size_t n) {
        size_t size = n * sizeof(T);
        return static_cast<T*>(MemoryPoolManager::getInstance().allocate(size));
    }

    void deallocate(T* ptr, size_t n) {
        (void)n;
        MemoryPoolManager::getInstance().deallocate(ptr);
    }

    bool operator==(const PoolAllocator&) const { return true; }
    bool operator!=(const PoolAllocator&) const { return false; }
};

// Macros para usar memory pool en lugar de new/delete
#define POOL_ALLOC(Type) static_cast<Type*>(memory::MemoryPoolManager::getInstance().allocate(sizeof(Type)))
#define POOL_FREE(ptr) memory::MemoryPoolManager::getInstance().deallocate(ptr)

// Arena allocator para allocations temporales
class ArenaAllocator {
public:
    ArenaAllocator(void* buffer, size_t size)
        : buffer_(static_cast<uint8_t*>(buffer)),
          size_(size),
          offset_(0) {}

    void* allocate(size_t size, size_t alignment = 4) {
        // Alinear offset
        size_t aligned_offset = (offset_ + alignment - 1) & ~(alignment - 1);

        if (aligned_offset + size > size_) {
            return nullptr;  // No hay espacio suficiente
        }

        void* ptr = buffer_ + aligned_offset;
        offset_ = aligned_offset + size;

        return ptr;
    }

    void reset() {
        offset_ = 0;
    }

    size_t getUsedSpace() const { return offset_; }
    size_t getFreeSpace() const { return size_ - offset_; }

private:
    uint8_t* buffer_;
    size_t size_;
    size_t offset_;
};

// Arena en stack para allocations temporales pequeños
template<size_t SIZE>
class StackArena {
public:
    StackArena() : arena_(buffer_, SIZE) {}

    void* allocate(size_t size, size_t alignment = 4) {
        return arena_.allocate(size, alignment);
    }

    void reset() {
        arena_.reset();
    }

    ArenaAllocator& getArena() { return arena_; }

private:
    alignas(4) uint8_t buffer_[SIZE];
    ArenaAllocator arena_;
};

} // namespace memory

#endif // MEMORY_POOL_HPP
