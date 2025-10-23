/*
 * SPLATSTORM X - Memory Management System
 * Fixed-address memory layout with robustness checks
 */

#include "splatstorm_x.h"
#include "splatstorm_debug.h"
#include <string.h>

// Memory Pool Structure
typedef struct memory_pool {
    void* base_addr;
    u32 size;
    u32 used;
    u32 peak_used;
    const char* name;
    u32 alignment;
} memory_pool_t;

// Memory Pools (Fixed Layout)
static memory_pool_t memory_pools[] = {
    {(void*)EE_CODE_BASE,        16*1024,    0, 0, "Code",           16},
    {(void*)EE_DOUBLE_BUFFER_A,  128*1024,   0, 0, "DMA Buffer A",   128},
    {(void*)EE_DOUBLE_BUFFER_B,  128*1024,   0, 0, "DMA Buffer B",   128},
    {(void*)EE_INDEX_BUFFER,     8*1024,     0, 0, "Index Buffer",   16},
    {(void*)EE_MUTATION_STREAM,  4*1024,     0, 0, "Mutation Stream", 16},
    {(void*)EE_STACK_HEAP,       64*1024,    0, 0, "Stack/Heap",     16},
    {(void*)EE_IOP_MODULES,      40*1024,    0, 0, "IOP Modules",    16},
    {NULL, 0, 0, 0, NULL, 0}
};

// VRAM Pools
static memory_pool_t vram_pools[] = {
    {(void*)VRAM_SPLAT_ATLAS,    64*1024,    0, 0, "Splat Atlas",    2048},
    {(void*)VRAM_OCTREE_MAP,     256*1024,   0, 0, "Octree Map",     2048},
    {(void*)VRAM_LIGHT_PROBE,    1*1024,     0, 0, "Light Probe",    256},
    {(void*)VRAM_ZBUFFER,        384*1024,   0, 0, "Z-Buffer",       2048},
    {(void*)VRAM_FRAMEBUFFER,    1152*1024,  0, 0, "Framebuffer",    2048},
    {(void*)VRAM_GS_CONTEXT,     16*1024,    0, 0, "GS Context",     256},
    {NULL, 0, 0, 0, NULL, 0}
};

// Memory Statistics
static u32 total_ee_allocated = 0;
static u32 total_vram_allocated = 0;
static u32 allocation_count = 0;

// Memory Guard Pattern
#define MEMORY_GUARD_PATTERN    0xDEADBEEF
#define MEMORY_GUARD_SIZE       16

typedef struct allocation_header {
    u32 guard_start;
    u32 size;
    u32 pool_id;
    u32 magic;
    // User data follows
    // Guard pattern at end
} allocation_header_t;

int memory_init(void)
{
    int i;
    memory_pool_t* pool;
    
    debug_log_info("Initializing memory management system...");
    
    // Clear all pools
    for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        pool = &memory_pools[i];
        memset(pool->base_addr, 0, pool->size);
        pool->used = 0;
        pool->peak_used = 0;
        debug_log_verbose("EE Pool '%s': 0x%08X - 0x%08X (%d KB)", 
            pool->name, (u32)pool->base_addr, 
            (u32)pool->base_addr + pool->size, pool->size / 1024);
    }
    
    for (i = 0; vram_pools[i].base_addr != NULL; i++) {
        pool = &vram_pools[i];
        // Don't clear VRAM - it's managed by GS
        pool->used = 0;
        pool->peak_used = 0;
        debug_log_verbose("VRAM Pool '%s': 0x%08X - 0x%08X (%d KB)", 
            pool->name, (u32)pool->base_addr, 
            (u32)pool->base_addr + pool->size, pool->size / 1024);
    }
    
    total_ee_allocated = 0;
    total_vram_allocated = 0;
    allocation_count = 0;
    
    debug_log_info("Memory system initialized");
    return 0;
}

void* splatstorm_alloc_aligned(u32 size, u32 alignment)
{
    if (size == 0) {
        debug_log_error("Attempted to allocate 0 bytes");
        return NULL;
    }
    
    // Add space for header and guard
    u32 total_size = sizeof(allocation_header_t) + size + MEMORY_GUARD_SIZE;
    
    // Find suitable pool
    memory_pool_t* best_pool = NULL;
    memory_pool_t* pool;
    int i;
    
    for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        pool = &memory_pools[i];
        
        // Check if pool has enough space and suitable alignment
        if (pool->used + total_size <= pool->size && alignment <= pool->alignment) {
            if (!best_pool || pool->size < best_pool->size) {
                best_pool = pool;
            }
        }
    }
    
    if (!best_pool) {
        debug_log_error("Out of memory: requested %d bytes with %d alignment", size, alignment);
        splatstorm_set_error(SPLATSTORM_ERROR_MEMORY, "Out of memory");
        return NULL;
    }
    
    // Allocate from pool
    u8* pool_ptr = (u8*)best_pool->base_addr + best_pool->used;
    
    // Align pointer
    u32 aligned_addr = ((u32)pool_ptr + alignment - 1) & ~(alignment - 1);
    u32 padding = aligned_addr - (u32)pool_ptr;
    
    if (best_pool->used + padding + total_size > best_pool->size) {
        debug_log_error("Alignment caused allocation to exceed pool size");
        return NULL;
    }
    
    // Set up allocation header
    allocation_header_t* header = (allocation_header_t*)(aligned_addr);
    header->guard_start = MEMORY_GUARD_PATTERN;
    header->size = size;
    header->pool_id = best_pool - memory_pools;
    header->magic = 0x53504C54;  // 'SPLT'
    
    // Set up end guard
    u32* end_guard = (u32*)((u8*)header + sizeof(allocation_header_t) + size);
    int j;
    for (j = 0; j < MEMORY_GUARD_SIZE / 4; j++) {
        end_guard[j] = MEMORY_GUARD_PATTERN;
    }
    
    // Update pool statistics
    best_pool->used += padding + total_size;
    if (best_pool->used > best_pool->peak_used) {
        best_pool->peak_used = best_pool->used;
    }
    
    total_ee_allocated += size;
    allocation_count++;
    
    void* user_ptr = (u8*)header + sizeof(allocation_header_t);
    
    debug_log_verbose("Allocated %d bytes at 0x%08X (pool: %s)", 
        size, (u32)user_ptr, best_pool->name);
    
    return user_ptr;
}

void splatstorm_free_aligned(void* ptr)
{
    if (!ptr) return;
    
    // Get allocation header
    allocation_header_t* header = (allocation_header_t*)((u8*)ptr - sizeof(allocation_header_t));
    
    // Verify header integrity
    if (header->guard_start != MEMORY_GUARD_PATTERN || header->magic != 0x53504C54) {
        debug_log_error("Memory corruption detected in allocation header at 0x%08X", (u32)ptr);
        splatstorm_emergency_shutdown();
        return;
    }
    
    // Verify end guard
    u32* end_guard = (u32*)((u8*)ptr + header->size);
    int k; for (k = 0; k < MEMORY_GUARD_SIZE / 4; k++) {
        if (end_guard[k] != MEMORY_GUARD_PATTERN) {
            debug_log_error("Memory corruption detected in end guard at 0x%08X", (u32)ptr);
            splatstorm_emergency_shutdown();
            return;
        }
    }
    
    // Clear memory (security)
    memset(ptr, 0xCC, header->size);  // Fill with debug pattern
    
    total_ee_allocated -= header->size;
    allocation_count--;
    
    debug_log_verbose("Freed %d bytes at 0x%08X", header->size, (u32)ptr);
    
    // Note: We don't actually free from pools in this simple allocator
    // In a real implementation, we'd have a more sophisticated free list
}

u32 splatstorm_get_memory_usage(void)
{
    return total_ee_allocated;
}

u32 splatstorm_get_vram_usage(void)
{
    return total_vram_allocated;
}

int splatstorm_check_memory_integrity(void)
{
    debug_log_verbose("Checking memory integrity...");
    
    // Check all pools for corruption
    int i; for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        memory_pool_t* pool = &memory_pools[i];
        
        // Basic bounds check
        if (pool->used > pool->size) {
            debug_log_error("Pool '%s' usage exceeds size: %d > %d", 
                pool->name, pool->used, pool->size);
            return -1;
        }
    }
    
    debug_log_verbose("Memory integrity check passed");
    return 0;
}

void memory_dump_stats(void)
{
    debug_log_info("=== MEMORY STATISTICS ===");
    debug_log_info("Total EE allocated: %d KB", total_ee_allocated / 1024);
    debug_log_info("Total VRAM used: %d KB", total_vram_allocated / 1024);
    debug_log_info("Active allocations: %d", allocation_count);
    
    debug_log_info("EE Memory Pools:");
    int i; for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        memory_pool_t* pool = &memory_pools[i];
        u32 usage_percent = (pool->used * 100) / pool->size;
        debug_log_info("  %-15s: %6d/%6d KB (%3d%%) Peak: %6d KB", 
            pool->name, pool->used/1024, pool->size/1024, 
            usage_percent, pool->peak_used/1024);
    }
    
    debug_log_info("VRAM Pools:");
    int j; for (j = 0; vram_pools[j].base_addr != NULL; j++) {
        memory_pool_t* pool = &vram_pools[j];
        u32 usage_percent = (pool->used * 100) / pool->size;
        debug_log_info("  %-15s: %6d/%6d KB (%3d%%) Peak: %6d KB", 
            pool->name, pool->used/1024, pool->size/1024, 
            usage_percent, pool->peak_used/1024);
    }
    debug_log_info("========================");
}

void* memory_get_pool_base(const char* pool_name)
{
    int i; for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        if (strcmp(memory_pools[i].name, pool_name) == 0) {
            return memory_pools[i].base_addr;
        }
    }
    
    int j; for (j = 0; vram_pools[j].base_addr != NULL; j++) {
        if (strcmp(vram_pools[j].name, pool_name) == 0) {
            return vram_pools[j].base_addr;
        }
    }
    
    return NULL;
}

u32 memory_get_pool_free(const char* pool_name)
{
    int i; for (i = 0; memory_pools[i].base_addr != NULL; i++) {
        if (strcmp(memory_pools[i].name, pool_name) == 0) {
            return memory_pools[i].size - memory_pools[i].used;
        }
    }
    
    int j; for (j = 0; vram_pools[j].base_addr != NULL; j++) {
        if (strcmp(vram_pools[j].name, pool_name) == 0) {
            return vram_pools[j].size - vram_pools[j].used;
        }
    }
    
    return 0;
}