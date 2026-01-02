/*
 * Cardputer ADV - Memory Pool Implementation
 */

#include "core/memory_pool.hpp"
#include "esp_log.h"
#include <cstring>

static const char* TAG = "MemoryPool";

namespace memory {

void MemoryPoolManager::init(const PoolConfig& config) {
    if (initialized_) {
        ESP_LOGW(TAG, "Memory Pool ya inicializado");
        return;
    }

    config_ = config;
    memset(&stats_, 0, sizeof(stats_));

    ESP_LOGI(TAG, "Memory Pool iniciado:");
    ESP_LOGI(TAG, "  Small: %d x %d bytes = %d KB",
             config.small_block_count, config.small_block_size,
             (config.small_block_count * config.small_block_size) / 1024);
    ESP_LOGI(TAG, "  Medium: %d x %d bytes = %d KB",
             config.medium_block_count, config.medium_block_size,
             (config.medium_block_count * config.medium_block_size) / 1024);
    ESP_LOGI(TAG, "  Large: %d x %d bytes = %d KB",
             config.large_block_count, config.large_block_size,
             (config.large_block_count * config.large_block_size) / 1024);
    ESP_LOGI(TAG, "  XLarge: %d x %d bytes = %d KB",
             config.xlarge_block_count, config.xlarge_block_size,
             (config.xlarge_block_count * config.xlarge_block_size) / 1024);

    size_t total = getTotalMemory();
    ESP_LOGI(TAG, "  Total pool: %d KB", total / 1024);

    initialized_ = true;
}

void MemoryPoolManager::deinit() {
    initialized_ = false;
    ESP_LOGI(TAG, "Memory Pool destruido");
}

void* MemoryPoolManager::allocate(size_t size) {
    if (!initialized_) {
        ESP_LOGE(TAG, "Memory Pool no inicializado");
        return nullptr;
    }

    void* ptr = nullptr;

    // Buscar el pool adecuado
    if (size <= config_.small_block_size) {
        ptr = small_pool_.allocate();
        ESP_LOGD(TAG, "Alloc: %zu bytes -> small pool", size);
    } else if (size <= config_.medium_block_size) {
        ptr = medium_pool_.allocate();
        ESP_LOGD(TAG, "Alloc: %zu bytes -> medium pool", size);
    } else if (size <= config_.large_block_size) {
        ptr = large_pool_.allocate();
        ESP_LOGD(TAG, "Alloc: %zu bytes -> large pool", size);
    } else if (size <= config_.xlarge_block_size) {
        ptr = xlarge_pool_.allocate();
        ESP_LOGD(TAG, "Alloc: %zu bytes -> xlarge pool", size);
    } else {
        // Demasiado grande, usar malloc estándar
        ptr = malloc(size);
        ESP_LOGW(TAG, "Alloc: %zu bytes -> malloc (too big)", size);
    }

    if (ptr) {
        stats_.allocation_count++;
        stats_.total_allocated += size;
    } else {
        ESP_LOGE(TAG, "Alloc failed: %zu bytes", size);
        stats_.fragmentation_count++;
    }

    return ptr;
}

void MemoryPoolManager::deallocate(void* ptr) {
    if (!ptr || !initialized_) return;

    stats_.free_count++;

    // Intentar liberar en cada pool
    if (small_pool_.contains(ptr)) {
        small_pool_.deallocate(ptr);
        ESP_LOGD(TAG, "Free: small pool");
    } else if (medium_pool_.contains(ptr)) {
        medium_pool_.deallocate(ptr);
        ESP_LOGD(TAG, "Free: medium pool");
    } else if (large_pool_.contains(ptr)) {
        large_pool_.deallocate(ptr);
        ESP_LOGD(TAG, "Free: large pool");
    } else if (xlarge_pool_.contains(ptr)) {
        xlarge_pool_.deallocate(ptr);
        ESP_LOGD(TAG, "Free: xlarge pool");
    } else {
        // No está en los pools, fue allocado con malloc
        free(ptr);
        ESP_LOGD(TAG, "Free: malloc");
    }
}

PoolStats MemoryPoolManager::getStats() const {
    PoolStats stats = stats_;

    stats.total_free = getFreeMemory();
    stats.total_free += small_pool_.getFreeCount() * config_.small_block_size;
    stats.total_free += medium_pool_.getFreeCount() * config_.medium_block_size;
    stats.total_free += large_pool_.getFreeCount() * config_.large_block_size;
    stats.total_free += xlarge_pool_.getFreeCount() * config_.xlarge_block_size;

    return stats;
}

void MemoryPoolManager::printStats() const {
    if (!initialized_) {
        ESP_LOGI(TAG, "Memory Pool no inicializado");
        return;
    }

    ESP_LOGI(TAG, "=== Memory Pool Stats ===");
    ESP_LOGI(TAG, "Small:   %d/%d free (%d/%d KB)",
             small_pool_.getFreeCount(), small_pool_.getTotalBlocks(),
             small_pool_.getFreeCount() * config_.small_block_size / 1024,
             small_pool_.getTotalBlocks() * config_.small_block_size / 1024);

    ESP_LOGI(TAG, "Medium:  %d/%d free (%d/%d KB)",
             medium_pool_.getFreeCount(), medium_pool_.getTotalBlocks(),
             medium_pool_.getFreeCount() * config_.medium_block_size / 1024,
             medium_pool_.getTotalBlocks() * config_.medium_block_size / 1024);

    ESP_LOGI(TAG, "Large:   %d/%d free (%d/%d KB)",
             large_pool_.getFreeCount(), large_pool_.getTotalBlocks(),
             large_pool_.getFreeCount() * config_.large_block_size / 1024,
             large_pool_.getTotalBlocks() * config_.large_block_size / 1024);

    ESP_LOGI(TAG, "XLarge:  %d/%d free (%d/%d KB)",
             xlarge_pool_.getFreeCount(), xlarge_pool_.getTotalBlocks(),
             xlarge_pool_.getFreeCount() * config_.xlarge_block_size / 1024,
             xlarge_pool_.getTotalBlocks() * config_.xlarge_block_size / 1024);

    ESP_LOGI(TAG, "Total allocs: %zu, frees: %u", stats_.allocation_count, stats_.free_count);
    ESP_LOGI(TAG, "Fragmentations: %zu", stats_.fragmentation_count);

    // Heap general
    ESP_LOGI(TAG, "System heap: %d KB free, %d KB total",
             ESP.getFreeHeap() / 1024, ESP.getHeapSize() / 1024);
}

bool MemoryPoolManager::compact() {
    if (!initialized_) return false;

    ESP_LOGI(TAG, "Compactando memory pool...");

    // Para pools fijos no hay fragmentación, solo reportar stats
    printStats();

    return true;
}

size_t MemoryPoolManager::getLargestFreeBlock() {
    size_t largest = 0;

    if (xlarge_pool_.getFreeCount() > 0) {
        largest = config_.xlarge_block_size;
    } else if (large_pool_.getFreeCount() > 0) {
        largest = config_.large_block_size;
    } else if (medium_pool_.getFreeCount() > 0) {
        largest = config_.medium_block_size;
    } else if (small_pool_.getFreeCount() > 0) {
        largest = config_.small_block_size;
    }

    return largest;
}

size_t MemoryPoolManager::getTotalMemory() const {
    return config_.small_block_count * config_.small_block_size +
           config_.medium_block_count * config_.medium_block_size +
           config_.large_block_count * config_.large_block_size +
           config_.xlarge_block_count * config_.xlarge_block_size;
}

size_t MemoryPoolManager::getUsedMemory() const {
    return small_pool_.getAllocatedCount() * config_.small_block_size +
           medium_pool_.getAllocatedCount() * config_.medium_block_size +
           large_pool_.getAllocatedCount() * config_.large_block_size +
           xlarge_pool_.getAllocatedCount() * config_.xlarge_block_size;
}

size_t MemoryPoolManager::getFreeMemory() const {
    return getTotalMemory() - getUsedMemory();
}

} // namespace memory
