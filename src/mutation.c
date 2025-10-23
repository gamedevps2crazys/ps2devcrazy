// SPLATSTORM X - Mutation Engine (26 LOC)
// Stream parser, gameplay logic, splat mutations

#include <kernel.h>
#include <math.h>

extern void vu_kick_render(void *splat_data, int count);
extern int splat_count;
extern void *scene_data;

static float time_acc = 0.0f;
static int mutation_phase = 0;

// mutation_update moved to missing_stubs.c to avoid duplicate definition

void mutation_update_internal(void)
{
    time_acc += 0.0083f;  // ~120 FPS delta
    
    // Phase-based mutations
    switch (mutation_phase) {
        case 0:  // Rotation storm
            if (time_acc > 5.0f) {
                mutation_phase = 1;
                time_acc = 0.0f;
            }
            break;
            
        case 1:  // Color shift
            if (time_acc > 3.0f) {
                mutation_phase = 2;
                time_acc = 0.0f;
            }
            break;
            
        case 2:  // Scale pulse
            if (time_acc > 4.0f) {
                mutation_phase = 0;
                time_acc = 0.0f;
            }
            break;
    }
    
    // Kick render with current mutation state
    vu_kick_render(scene_data, splat_count);
}