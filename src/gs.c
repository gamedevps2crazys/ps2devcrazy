// SPLATSTORM X - Graphics Synthesizer Setup (28 LOC)
// GS init, Z-buffer, alpha blending

#include "splatstorm_x.h"
// #include <gs_psm.h>  // May not exist in PS2SDK
// #include <gs_gp.h>   // May not exist in PS2SDK
// #include <dma.h>     // Has qword_t dependency issues

// Define GS constants locally
#define GS_PSM_24    0x01
#define SCREEN_WIDTH  640
#define SCREEN_HEIGHT 448

#define ZBUF_PSM      GS_PSM_24

static u64 *gs_p;

void gs_init(void)
{
    // Reset GS
    GS_SET_CSR(GS_SET_CSR_RESET);
    GS_SET_CSR(0);
    
    // Frame buffer setup - double buffered
    gs_p = (u64*)UNCACHED_SEG(0x12000000);
    
    *gs_p++ = GS_SETREG_FRAME_1(0x0, SCREEN_WIDTH/64, GS_PSM_32, 0);
    *gs_p++ = GS_FRAME_1;
    *gs_p++ = GS_SETREG_FRAME_2(0x8C0, SCREEN_WIDTH/64, GS_PSM_32, 0);
    *gs_p++ = GS_FRAME_2;
    
    // Z-buffer - 24-bit depth
    *gs_p++ = GS_SETREG_ZBUF_1(0x130, ZBUF_PSM, 0);
    *gs_p++ = GS_ZBUF_1;
    
    // Alpha blending for splats
    *gs_p++ = GS_SETREG_ALPHA_1(0, 1, 0, 1, 0);
    *gs_p++ = GS_ALPHA_1;
    
    // Test settings
    *gs_p++ = GS_SETREG_TEST_1(1, 7, 0, 0, 0, 0, 1, 1);
    *gs_p++ = GS_TEST_1;
}