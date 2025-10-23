// SPLATSTORM X - Vector Unit Manager (25 LOC)
// VU0/VU1 kick, sync, microcode loading

#include "splatstorm_x.h"
// #include <libvu0.h>  // May not exist in PS2SDK

extern u32 splatstorm_x_vu0_start __attribute__((section(".vudata")));
extern u32 splatstorm_x_vu0_end __attribute__((section(".vudata")));
extern u32 splatstorm_x_vu1_start __attribute__((section(".vudata")));
extern u32 splatstorm_x_vu1_end __attribute__((section(".vudata")));

void vu_init(void)
{
    // Reset VU units
    vu0_reset();
    vu1_reset();
    
    // Upload VU0 microcode (octree traversal)
    vu0_upload_microcode(&splatstorm_x_vu0_start, &splatstorm_x_vu0_end);
    
    // Upload VU1 microcode (65-cycle renderer)
    vu1_upload_microcode(&splatstorm_x_vu1_start, &splatstorm_x_vu1_end);
}

void vu_kick_render(void *splat_data, int count)
{
    // Kick VU0 for culling
    vu0_start_program(0, splat_data);
    
    // Wait and kick VU1 for rendering
    vu0_wait_program();
    vu1_start_program(0, (void*)0x11004000);  // Culled data
}