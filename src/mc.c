// SPLATSTORM X - Memory Card Loader (30 LOC)
// Scene data loading via fioLoad

#include "splatstorm_x.h"
// #include <fileio.h>  // Has io_common.h dependency issues
// #include <kernel.h>  // Already included in splatstorm_x.h
// #include <stdio.h>   // Already included in splatstorm_x.h

#define SCENE_ADDR 0x01000000
// MAX_SPLATS already defined in splatstorm_x.h

// splat_t already defined in splatstorm_x.h

// scene_data and splat_count are declared as extern in header

int mc_init(void)
{
    // Initialize memory card system
    scene_data = NULL;
    splat_count = 0;
    return 0;
}

int mc_load_scene(void)
{
    int fd, size;
    
    // Try to load from memory card first
    fd = fioOpen("mc0:/SPLATSTORM/scene.splat", O_RDONLY);
    if (fd < 0) {
        // Fallback to host
        fd = fioOpen("host:scene.splat", O_RDONLY);
        if (fd < 0) {
            printf("Scene file not found\n");
            return 0;
        }
    }
    
    scene_data = (splat_t*)SCENE_ADDR;
    size = fioRead(fd, scene_data, MAX_SPLATS * sizeof(splat_t));
    fioClose(fd);
    
    if (size <= 0) {
        printf("Scene read failed\n");
        return 0;
    }
    
    splat_count = size / sizeof(splat_t);
    printf("Loaded %d splats\n", splat_count);
    return 1;
}