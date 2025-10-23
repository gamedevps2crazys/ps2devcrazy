/*
 * SPLATSTORM X - Main Engine Loop
 * Robust boot sequence, subsystem init, main loop with error handling
 */

#include "splatstorm_x.h"
#include "splatstorm_debug.h"

// Global engine state
engine_state_t g_engine_state;

// Forward declarations
int splatstorm_init_all_systems(void);
void splatstorm_main_loop(void);
void splatstorm_shutdown_all_systems(void);

int main(void)
{
    // Initialize debug system first
    debug_init();
    debug_log_info("SPLATSTORM X v%d.%d.%d - Starting up...", 
        SPLATSTORM_VERSION_MAJOR, SPLATSTORM_VERSION_MINOR, SPLATSTORM_VERSION_PATCH);
    
    // Clear engine state
    memset(&g_engine_state, 0, sizeof(g_engine_state));
    g_engine_state.frame_start_time = *((volatile u64*)0x10000000);
    
    // Initialize all systems
    if (splatstorm_init_all_systems() != SPLATSTORM_OK) {
        debug_log_error("System initialization failed");
        splatstorm_emergency_shutdown();
        return -1;
    }
    
    debug_log_info("All systems initialized successfully");
    debug_log_info("Target FPS: %d, Max Splats: %d", TARGET_FPS, MAX_SPLATS);
    
    // Main loop
    splatstorm_main_loop();
    
    // Clean shutdown
    splatstorm_shutdown_all_systems();
    
    debug_log_info("SPLATSTORM X - Clean shutdown complete");
    debug_shutdown();
    
    return 0;
}

int splatstorm_init_all_systems(void)
{
    PROFILE_BEGIN("system_init");
    
    debug_log_info("Initializing memory management...");
    if (memory_init() != 0) {
        splatstorm_set_error(SPLATSTORM_ERROR_MEMORY, "Memory system initialization failed");
        return SPLATSTORM_ERROR_MEMORY;
    }
    
    debug_log_info("Initializing fixed-point math...");
    fixed_math_init();
    
    debug_log_info("Loading IOP modules...");
    if (iop_init_modules() != 0) {
        splatstorm_set_error(SPLATSTORM_ERROR_INIT, "IOP module loading failed");
        return SPLATSTORM_ERROR_INIT;
    }
    
    debug_log_info("Initializing Graphics Synthesizer...");
    if (gs_init_robust() != 0) {
        splatstorm_set_error(SPLATSTORM_ERROR_GS, "GS initialization failed");
        return SPLATSTORM_ERROR_GS;
    }
    
    debug_log_info("Initializing DMA system...");
    if (dma_init_robust() != 0) {
        splatstorm_set_error(SPLATSTORM_ERROR_DMA, "DMA initialization failed");
        return SPLATSTORM_ERROR_DMA;
    }
    
    debug_log_info("Initializing Vector Units...");
    if (vu_init_robust() != 0) {
        splatstorm_set_error(SPLATSTORM_ERROR_VU, "VU initialization failed");
        return SPLATSTORM_ERROR_VU;
    }
    
    debug_log_info("Initializing input system...");
    if (input_init_robust() != 0) {
        debug_log_warning("Input initialization failed - continuing without controller");
    }
    
    debug_log_info("Initializing Memory Card system...");
    if (mc_init_robust() != 0) {
        debug_log_warning("Memory Card initialization failed - using default scene");
    }
    
    debug_log_info("Loading assets...");
    if (asset_load_splats("mc0:/SPLATSTORM/scene.splat") != 0) {
        debug_log_warning("Failed to load scene from Memory Card, generating test scene");
        if (asset_generate_test_scene(1000) != 0) {
            splatstorm_set_error(SPLATSTORM_ERROR_ASSET, "Failed to generate test scene");
            return SPLATSTORM_ERROR_ASSET;
        }
    }
    
    PROFILE_END("system_init");
    return SPLATSTORM_OK;
}

void splatstorm_main_loop(void)
{
    debug_log_info("Entering main loop...");
    
    u32 frame_count = 0;
    u64 last_fps_time = 0;
    u32 fps_counter = 0;
    
    while (1) {
        PROFILE_BEGIN("frame");
        
        g_engine_state.frame_start_time = *((volatile u64*)0x10000000);
        
        // Memory integrity check (every 60 frames)
        if ((frame_count % 60) == 0) {
            PROFILE_BEGIN("memory_check");
            debug_check_stack_overflow();
            if (splatstorm_check_memory_integrity() != 0) {
                debug_log_error("Memory integrity check failed!");
                break;
            }
            PROFILE_END("memory_check");
        }
        
        // Input processing
        PROFILE_BEGIN("input");
        // Input processing would go here
        PROFILE_END("input");
        
        // Scene mutations
        PROFILE_BEGIN("mutations");
        mutation_update();
        PROFILE_END("mutations");
        
        // VU culling pass
        PROFILE_BEGIN("vu0_culling");
        vu_kick_culling();
        PROFILE_END("vu0_culling");
        
        // Clear screen
        PROFILE_BEGIN("screen_clear");
        gs_clear_screen();
        PROFILE_END("screen_clear");
        
        // VU rendering pass
        PROFILE_BEGIN("vu1_rendering");
        vu_kick_rendering();
        g_engine_state.visible_splats = vu_get_visible_count();
        PROFILE_END("vu1_rendering");
        
        // Flip screen
        PROFILE_BEGIN("screen_flip");
        gs_flip_screen();
        PROFILE_END("screen_flip");
        
        // Update performance counters
        g_engine_state.frame_end_time = *((volatile u64*)0x10000000);
        u64 frame_time = g_engine_state.frame_end_time - g_engine_state.frame_start_time;
        g_engine_state.frame_time_ms = (float)(frame_time / 294000.0f);  // Convert to ms
        
        // Calculate FPS
        fps_counter++;
        if (g_engine_state.frame_end_time - last_fps_time >= 294000000) {  // 1 second
            g_engine_state.fps = fps_counter;
            debug_update_fps(g_engine_state.fps);
            fps_counter = 0;
            last_fps_time = g_engine_state.frame_end_time;
            
            // Log performance every second
            debug_log_verbose("FPS: %.1f, Frame: %.2fms, Splats: %d/%d", 
                g_engine_state.fps, g_engine_state.frame_time_ms,
                g_engine_state.visible_splats, g_engine_state.splat_count);
        }
        
        // Update debug stats
        debug_update_memory(splatstorm_get_memory_usage(), splatstorm_get_vram_usage());
        debug_update_rendering(g_engine_state.splat_count, g_engine_state.visible_splats, 
                              g_engine_state.splat_count - g_engine_state.visible_splats);
        
        frame_count++;
        g_engine_state.frame_count = frame_count;
        
        // Exit conditions
        if (g_engine_state.last_error != SPLATSTORM_OK) {
            debug_log_error("Engine error detected, shutting down: %s", g_engine_state.error_message);
            break;
        }
        
        // Test exit after 10000 frames (for development)
        if (frame_count >= 10000) {
            debug_log_info("Test run complete after %d frames", frame_count);
            break;
        }
        
        PROFILE_END("frame");
        
        // Frame rate limiting (if running too fast)
        if (g_engine_state.frame_time_ms < (1000.0f / TARGET_FPS)) {
            // Small delay to prevent overwhelming the system
            // In real implementation, this would sync to VBlank
        }
    }
    
    debug_log_info("Main loop exited after %d frames", frame_count);
    debug_profile_dump();
}

void splatstorm_shutdown_all_systems(void)
{
    debug_log_info("Shutting down all systems...");
    
    // Shutdown in reverse order
    iop_shutdown();
    
    // Save final statistics
    memory_dump_stats();
    
    debug_log_info("System shutdown complete");
}

void splatstorm_set_error(int error_code, const char* message)
{
    g_engine_state.last_error = error_code;
    strncpy(g_engine_state.error_message, message, sizeof(g_engine_state.error_message) - 1);
    g_engine_state.error_message[sizeof(g_engine_state.error_message) - 1] = '\0';
    
    debug_log_error("Engine Error %d: %s", error_code, message);
}

engine_state_t* splatstorm_get_state(void)
{
    return &g_engine_state;
}

void splatstorm_emergency_shutdown(void)
{
    debug_log_error("EMERGENCY SHUTDOWN INITIATED");
    
    // Try to save debug log
    debug_save_log("emergency.log");
    
    // Minimal cleanup
    debug_shutdown();
    
    // Force exit
    ExitThread();
}