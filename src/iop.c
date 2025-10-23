/*
 * SPLATSTORM X - IOP Module Manager
 * Robust IRX loading and IOP communication
 */

#include "splatstorm_x.h"
#include "splatstorm_debug.h"
// #include <loadfile.h>    // Has loadfile-common.h dependency issues
// #include <iopheap.h>     // May not exist in PS2SDK
// #include <iopcontrol.h>  // May not exist in PS2SDK
#include <sbv_patches.h>

// IOP Module Information
typedef struct {
    const char* filename;
    const char* args;
    u32 required;
    u32 loaded;
} iop_module_t;

// Required IOP Modules
static iop_module_t iop_modules[] = {
    {"iomanx.irx", "", 1, 0},
    {"filexio.irx", "", 1, 0},
    {"sio2man.irx", "", 1, 0},
    {"mcserv.irx", "", 1, 0},
    {"padman.irx", "", 1, 0},
    {"libsd.irx", "", 0, 0},  // Optional for audio
    {NULL, NULL, 0, 0}
};

// IOP Status
static u32 iop_initialized = 0;
static u32 iop_modules_loaded = 0;

int iop_init_modules(void)
{
    int ret;
    
    debug_log_info("Initializing IOP modules...");
    
    // Reset IOP
    while (!SifIopReset("", 0)) {
        debug_log_warning("IOP reset failed, retrying...");
    }
    
    while (!SifIopSync()) {
        debug_log_verbose("Waiting for IOP sync...");
    }
    
    // Initialize SIF
    SifInitRpc(0);
    SifInitIopHeap();
    SifLoadFileInit();
    
    // Apply SBV patches for compatibility
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();
    
    // Load required modules
    int i; for (i = 0; iop_modules[i].filename != NULL; i++) {
        iop_module_t* module = &iop_modules[i];
        
        debug_log_info("Loading IOP module: %s", module->filename);
        
        // Try to load from different locations
        char module_path[256];
        
        // Try host: first
        snprintf(module_path, sizeof(module_path), "host:%s", module->filename);
        ret = SifLoadModule(module_path, 0, module->args);
        
        if (ret < 0) {
            // Try mc0: 
            snprintf(module_path, sizeof(module_path), "mc0:/SPLATSTORM/%s", module->filename);
            ret = SifLoadModule(module_path, 0, module->args);
        }
        
        if (ret < 0) {
            // Try cdrom0:
            snprintf(module_path, sizeof(module_path), "cdrom0:\\%s", module->filename);
            ret = SifLoadModule(module_path, 0, module->args);
        }
        
        if (ret < 0) {
            if (module->required) {
                debug_log_error("Failed to load required IOP module: %s", module->filename);
                splatstorm_set_error(SPLATSTORM_ERROR_INIT, "Required IOP module failed to load");
                return -1;
            } else {
                debug_log_warning("Optional IOP module not found: %s", module->filename);
            }
        } else {
            module->loaded = 1;
            iop_modules_loaded++;
            debug_log_info("IOP module loaded successfully: %s (ID: %d)", module->filename, ret);
        }
    }
    
    // Verify critical modules are loaded
    if (iop_modules_loaded < 4) {  // Need at least iomanx, filexio, sio2man, mcserv
        debug_log_error("Insufficient IOP modules loaded (%d/4 required)", iop_modules_loaded);
        return -1;
    }
    
    iop_initialized = 1;
    debug_log_info("IOP initialization complete (%d modules loaded)", iop_modules_loaded);
    
    return 0;
}

void iop_shutdown(void)
{
    if (!iop_initialized) return;
    
    debug_log_info("Shutting down IOP modules...");
    
    // Mark modules as unloaded
    int i; for (i = 0; iop_modules[i].filename != NULL; i++) {
        iop_modules[i].loaded = 0;
    }
    
    iop_modules_loaded = 0;
    iop_initialized = 0;
    
    debug_log_info("IOP shutdown complete");
}

u32 iop_get_module_count(void)
{
    return iop_modules_loaded;
}

int iop_is_module_loaded(const char* module_name)
{
    int i; for (i = 0; iop_modules[i].filename != NULL; i++) {
        if (strcmp(iop_modules[i].filename, module_name) == 0) {
            return iop_modules[i].loaded;
        }
    }
    return 0;
}

void iop_dump_status(void)
{
    debug_log_info("IOP Module Status:");
    debug_log_info("  Initialized: %s", iop_initialized ? "YES" : "NO");
    debug_log_info("  Modules loaded: %d", iop_modules_loaded);
    
    int i; for (i = 0; iop_modules[i].filename != NULL; i++) {
        iop_module_t* module = &iop_modules[i];
        debug_log_info("  %s: %s %s", 
            module->filename,
            module->loaded ? "LOADED" : "NOT LOADED",
            module->required ? "(REQUIRED)" : "(OPTIONAL)"
        );
    }
}