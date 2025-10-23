/*
 * SPLATSTORM X - Master Engine Header (PS2SDK Only)
 * Real PS2 Gaussian Splat Engine using Official PS2SDK
 */

#ifndef SPLATSTORM_X_H
#define SPLATSTORM_X_H

// Official PS2SDK Headers Only
#include <tamtypes.h>
#include <kernel.h>
#include <dma.h>
#include <libpad.h>
#include <libmc.h>
#include <sifrpc.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// Engine Version
#define SPLATSTORM_VERSION_MAJOR 1
#define SPLATSTORM_VERSION_MINOR 0
#define SPLATSTORM_VERSION_PATCH 0

// Engine Constants
#define TARGET_FPS 60
#define MAX_SPLATS 16000
#define SCREEN_WIDTH 640
#define SCREEN_HEIGHT 480

// Return Codes
#define SPLATSTORM_OK 0
#define SPLATSTORM_ERROR_MEMORY -1
#define SPLATSTORM_ERROR_INIT -2
#define SPLATSTORM_ERROR_GS -3
#define SPLATSTORM_ERROR_DMA -4
#define SPLATSTORM_ERROR_VU -5
#define SPLATSTORM_ERROR_ASSET -6

// PS2 Hardware Definitions (UNCACHED_SEG already defined in kernel.h)

// GS Constants
#define GS_SET_CSR_RESET    0x00000200
#define GS_PSM_32           0x00
#define GS_PSM_24           0x01
#define GS_PSM_16           0x02

// GS Register Addresses
#define GS_FRAME_1          0x4C
#define GS_FRAME_2          0x4D
#define GS_ZBUF_1           0x4E
#define GS_ALPHA_1          0x42
#define GS_TEST_1           0x47

// DMA Channel 10 (GIF) Registers
#define D10_MADR            (volatile u32*)0x1000A000
#define D10_QWC             (volatile u32*)0x1000A020

// Memory Pool Base Addresses
#define EE_CODE_BASE        (void*)0x00100000
#define EE_DOUBLE_BUFFER_A  (void*)0x00200000
#define EE_DOUBLE_BUFFER_B  (void*)0x00300000
#define EE_INDEX_BUFFER     (void*)0x00400000
#define EE_MUTATION_STREAM  (void*)0x00500000
#define EE_STACK_HEAP       (void*)0x00600000
#define EE_IOP_MODULES      (void*)0x00700000

// VRAM Pool Base Addresses
#define VRAM_SPLAT_ATLAS    (void*)0x00000000
#define VRAM_OCTREE_MAP     (void*)0x00100000
#define VRAM_LIGHT_PROBE    (void*)0x00200000
#define VRAM_ZBUFFER        (void*)0x00300000
#define VRAM_FRAMEBUFFER    (void*)0x00400000
#define VRAM_GS_CONTEXT     (void*)0x00500000

// Fixed-point math types
typedef s32 fixed16_t;
#define FIXED16_ONE     0x10000
#define FLOAT_TO_FIXED16(f)   ((fixed16_t)((f) * 65536.0f))
#define FIXED16_TO_FLOAT(f)   ((float)(f) / 65536.0f)
#define FIXED16_HALF    0x8000

// Splat Structure
typedef struct {
    float pos[3];       // Position (x, y, z)
    float color[3];     // RGB color
    float alpha;        // Alpha transparency
    float scale[2];     // Scale (width, height)
    float rotation;     // Rotation angle
} splat_t;

// Engine State
typedef struct {
    u32 frame_count;
    u64 frame_start_time;
    u64 frame_end_time;
    float frame_time_ms;
    float fps;
    u32 splat_count;
    u32 visible_splats;
    int last_error;
    char error_message[256];
} engine_state_t;

// Global Engine State
extern engine_state_t g_engine_state;
extern splat_t* scene_data;
extern u32 splat_count;

// Core Engine Functions
int splatstorm_init_all_systems(void);
void splatstorm_main_loop(void);
void splatstorm_shutdown_all_systems(void);
void splatstorm_set_error(int error_code, const char* message);
void splatstorm_emergency_shutdown(void);

// Subsystem Initialization Functions
int memory_init(void);
void gs_init(void);
void dma_init(void);
void vu_init(void);
int input_init(void);
int mc_init(void);

// Robust Initialization Wrappers
int gs_init_robust(void);
int dma_init_robust(void);
int vu_init_robust(void);
int input_init_robust(void);
int mc_init_robust(void);

// New Graphics Functions (Simplified PS2SDK)
void gs_clear_screen(void);
void gs_flip_screen(void);
u32 gs_get_screen_width(void);
u32 gs_get_screen_height(void);

// New DMA Functions (Simplified PS2SDK)
void dma_send_chain(void* data, u32 size);
void dma_build_display_list(splat_t* splats, u32 count);

// New VU Functions (Simplified PS2SDK)
void vu_init_programs(void);

// Asset Functions
int asset_load_splats(const char* filename);
int asset_generate_test_scene(u32 count);

// Memory Management
void* splatstorm_alloc_aligned(u32 size, u32 alignment);
void splatstorm_free_aligned(void* ptr);

// VU Functions
void vu0_reset(void);
void vu1_reset(void);
void vu0_upload_microcode(u32* start, u32* end);
void vu1_upload_microcode(u32* start, u32* end);
// VU program functions moved to VU Functions section below
void vu_kick_culling(void);
void vu_kick_rendering(void);
u32 vu_get_visible_count(void);

// VU Program Symbols (will be linked from VU assembly)
extern u32 splatstorm_x_vu0_start;
extern u32 splatstorm_x_vu0_end;
extern u32 splatstorm_x_vu1_start;
extern u32 splatstorm_x_vu1_end;

// GS Functions (using PS2SDK libgs)
void gs_set_csr(u32 value);
u64 gs_setreg_frame_1(u32 fbp, u32 fbw, u32 psm, u32 fbmsk);
u64 gs_setreg_frame_2(u32 fbp, u32 fbw, u32 psm, u32 fbmsk);
u64 gs_setreg_zbuf_1(u32 zbp, u32 psm, u32 zmsk);
u64 gs_setreg_alpha_1(u32 a, u32 b, u32 c, u32 d, u32 fix);
u64 gs_setreg_test_1(u32 ate, u32 atst, u32 aref, u32 afail, u32 date, u32 datm, u32 zte, u32 ztst);

// SIF Functions (already in PS2SDK)
// int SifIopReset(const char* arg, int mode);
// int SifIopSync(void);

// IOP SBV Functions (already in PS2SDK)
// void sbv_patch_enable_lmb(void);
// void sbv_patch_disable_prefix_check(void);

// VU Functions
void vu0_start_program(int program_id, void* data);
void vu0_wait_program(void);
void vu1_start_program(int program_id, void* data);

// Fixed-Point Math Functions
fixed16_t fixed16_sin(fixed16_t angle);
fixed16_t fixed16_cos(fixed16_t angle);
fixed16_t fixed16_sqrt(fixed16_t value);
void fixed_math_init_tables(void);

// Debug Functions
void debug_log_info(const char* format, ...);
void debug_log_error(const char* format, ...);
void debug_shutdown(void);

#endif // SPLATSTORM_X_H
