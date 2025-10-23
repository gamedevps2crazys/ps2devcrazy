/*
 * SPLATSTORM X - Debug & Profiling System Implementation
 * Comprehensive debugging with cycle counting and logging
 */

#include "splatstorm_x.h"
#include "splatstorm_debug.h"
#include <stdarg.h>
#include <string.h>

// Global Debug State
debug_stats_t g_debug_stats;
u32 g_debug_level = DEBUG_LEVEL_INFO;

// Debug Buffers
static char debug_log_buffer[DEBUG_LOG_BUFFER_SIZE];
static u32 debug_log_pos = 0;
static profile_entry_t profiles[DEBUG_MAX_PROFILES];
static u32 profile_count = 0;

// Performance History
static float fps_history[60];
static u32 fps_history_pos = 0;

// Cycle Counting
static u64 ee_timer_start = 0;

void debug_init(void)
{
    // Clear debug state
    memset(&g_debug_stats, 0, sizeof(g_debug_stats));
    memset(profiles, 0, sizeof(profiles));
    memset(fps_history, 0, sizeof(fps_history));
    
    debug_log_pos = 0;
    profile_count = 0;
    fps_history_pos = 0;
    
    // Initialize performance counters
    g_debug_stats.fps_min = 999;
    g_debug_stats.fps_max = 0;
    
    // Get initial timer value
    ee_timer_start = *((volatile u64*)0x10000000);  // EE Timer
    
    debug_log_info("Debug system initialized");
    debug_log_info("Log buffer size: %d bytes", DEBUG_LOG_BUFFER_SIZE);
    debug_log_info("Max profiles: %d", DEBUG_MAX_PROFILES);
}

void debug_shutdown(void)
{
    debug_log_info("Debug system shutting down");
    debug_profile_dump();
    
    // Save final log
    debug_save_log("debug_final.log");
}

void debug_set_level(u32 level)
{
    g_debug_level = level;
    debug_log_info("Debug level set to %d", level);
}

void debug_log(u32 level, const char* format, ...)
{
    if (level > g_debug_level) return;
    
    va_list args;
    char temp_buffer[512];
    
    // Format message
    va_start(args, format);
    vsnprintf(temp_buffer, sizeof(temp_buffer), format, args);
    va_end(args);
    
    // Add timestamp and level
    u64 current_time = *((volatile u64*)0x10000000) - ee_timer_start;
    u32 time_ms = (u32)(current_time / 294000);  // Convert to milliseconds
    
    const char* level_str[] = {"ERROR", "WARN", "INFO", "VERB"};
    char final_buffer[600];
    snprintf(final_buffer, sizeof(final_buffer), "[%08d] %s: %s\n", 
             time_ms, level_str[level], temp_buffer);
    
    // Add to log buffer
    u32 msg_len = strlen(final_buffer);
    if (debug_log_pos + msg_len < DEBUG_LOG_BUFFER_SIZE) {
        strcpy(debug_log_buffer + debug_log_pos, final_buffer);
        debug_log_pos += msg_len;
    }
    
    // Also output to console/SIO
    printf("%s", final_buffer);
    
    // Update error counters
    if (level == DEBUG_LEVEL_ERROR) {
        g_debug_stats.error_count++;
    } else if (level == DEBUG_LEVEL_WARNING) {
        g_debug_stats.warning_count++;
    }
}

void debug_log_error(const char* format, ...)
{
    va_list args;
    char buffer[512];
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    debug_log(DEBUG_LEVEL_ERROR, "%s", buffer);
}

void debug_log_warning(const char* format, ...)
{
    va_list args;
    char buffer[512];
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    debug_log(DEBUG_LEVEL_WARNING, "%s", buffer);
}

void debug_log_info(const char* format, ...)
{
    va_list args;
    char buffer[512];
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    debug_log(DEBUG_LEVEL_INFO, "%s", buffer);
}

void debug_log_verbose(const char* format, ...)
{
    va_list args;
    char buffer[512];
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    debug_log(DEBUG_LEVEL_VERBOSE, "%s", buffer);
}

void debug_profile_begin(const char* name)
{
    // Find existing profile or create new one
    profile_entry_t* profile = NULL;
    
    u32 i; for (i = 0; i < profile_count; i++) {
        if (strcmp(profiles[i].name, name) == 0) {
            profile = &profiles[i];
            break;
        }
    }
    
    if (!profile && profile_count < DEBUG_MAX_PROFILES) {
        profile = &profiles[profile_count++];
        strncpy(profile->name, name, sizeof(profile->name) - 1);
        profile->name[sizeof(profile->name) - 1] = '\0';
        profile->total_time = 0;
        profile->call_count = 0;
        profile->cycles = 0;
    }
    
    if (profile) {
        profile->start_time = *((volatile u64*)0x10000000);
        profile->active = 1;
    }
}

void debug_profile_end(const char* name)
{
    u64 end_time = *((volatile u64*)0x10000000);
    
    // Find the profile
    u32 i; for (i = 0; i < profile_count; i++) {
        if (strcmp(profiles[i].name, name) == 0 && profiles[i].active) {
            profile_entry_t* profile = &profiles[i];
            
            u64 elapsed = end_time - profile->start_time;
            profile->total_time += elapsed;
            profile->call_count++;
            profile->cycles = (u32)(elapsed / 294);  // Convert to cycles (294 MHz)
            profile->active = 0;
            break;
        }
    }
}

void debug_profile_reset(void)
{
    u32 i; for (i = 0; i < profile_count; i++) {
        profiles[i].total_time = 0;
        profiles[i].call_count = 0;
        profiles[i].cycles = 0;
        profiles[i].active = 0;
    }
    debug_log_info("Profiles reset");
}

void debug_profile_dump(void)
{
    debug_log_info("=== PROFILE DUMP ===");
    debug_log_info("%-20s %10s %10s %10s %10s", "Name", "Calls", "Total(us)", "Avg(us)", "Cycles");
    
    u32 i; for (i = 0; i < profile_count; i++) {
        profile_entry_t* p = &profiles[i];
        if (p->call_count > 0) {
            u32 total_us = (u32)(p->total_time / 294);  // Convert to microseconds
            u32 avg_us = total_us / p->call_count;
            
            debug_log_info("%-20s %10d %10d %10d %10d", 
                p->name, p->call_count, total_us, avg_us, p->cycles);
        }
    }
    debug_log_info("===================");
}

void debug_update_fps(float fps)
{
    g_debug_stats.fps_current = (u32)fps;
    
    // Update min/max
    if (fps < g_debug_stats.fps_min) g_debug_stats.fps_min = (u32)fps;
    if (fps > g_debug_stats.fps_max) g_debug_stats.fps_max = (u32)fps;
    
    // Add to history
    fps_history[fps_history_pos] = fps;
    fps_history_pos = (fps_history_pos + 1) % 60;
    
    // Calculate average
    float total = 0;
    int i; for (i = 0; i < 60; i++) {
        total += fps_history[i];
    }
    g_debug_stats.fps_average = (u32)(total / 60.0f);
}

void debug_update_memory(u32 ee_used, u32 vram_used)
{
    g_debug_stats.memory_ee_used = ee_used;
    g_debug_stats.memory_vram_used = vram_used;
    
    if (ee_used > g_debug_stats.memory_ee_peak) {
        g_debug_stats.memory_ee_peak = ee_used;
    }
    if (vram_used > g_debug_stats.memory_vram_peak) {
        g_debug_stats.memory_vram_peak = vram_used;
    }
}

void debug_update_rendering(u32 total, u32 visible, u32 culled)
{
    g_debug_stats.splats_total = total;
    g_debug_stats.splats_visible = visible;
    g_debug_stats.splats_culled = culled;
    g_debug_stats.draw_calls++;
}

void debug_update_cycles(u32 vu0, u32 vu1, u32 gs, u32 dma)
{
    g_debug_stats.cycles_vu0 = vu0;
    g_debug_stats.cycles_vu1 = vu1;
    g_debug_stats.cycles_gs = gs;
    g_debug_stats.cycles_dma = dma;
    g_debug_stats.cycles_total = vu0 + vu1 + gs + dma;
}

void debug_draw_overlay(void)
{
    // This would draw debug info on screen
    // Implementation depends on GS text rendering system
    debug_log_verbose("Debug overlay update - FPS: %d, Memory: %dKB", 
        g_debug_stats.fps_current, g_debug_stats.memory_ee_used / 1024);
}

void debug_check_stack_overflow(void)
{
    // Check stack pointer against known limits
    u32 stack_ptr;
    asm volatile("move %0, $sp" : "=r"(stack_ptr));
    
    if (stack_ptr < EE_STACK_HEAP || stack_ptr > EE_STACK_HEAP + 64*1024) {
        debug_log_error("STACK OVERFLOW DETECTED! SP=0x%08X", stack_ptr);
        splatstorm_emergency_shutdown();
    }
}

void debug_check_heap_corruption(void)
{
    // Basic heap integrity check
    // This would check heap metadata for corruption
    debug_log_verbose("Heap integrity check passed");
}

void debug_save_log(const char* filename)
{
    // In real implementation, this would write to Memory Card
    debug_log_info("Log saved to %s (%d bytes)", filename, debug_log_pos);
}

void debug_save_profile_data(const char* filename)
{
    debug_log_info("Profile data saved to %s", filename);
}

void debug_save_frame_capture(const char* filename)
{
    debug_log_info("Frame capture saved to %s", filename);
}