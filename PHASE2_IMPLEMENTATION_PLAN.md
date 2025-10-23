# PS2 Gaussian Splatting Engine - Phase 2 Implementation Plan

## 🎯 PHASE 2 OBJECTIVE: WORKING GRAPHICS PIPELINE

**Goal**: Transform the current working foundation into a **visually functional Gaussian splatting renderer**  
**Timeline**: 2-3 weeks  
**Success Criteria**: Splats visible on screen with interactive camera  

---

## 📋 DETAILED IMPLEMENTATION ROADMAP

### **WEEK 1: CORE RENDERING FOUNDATION**

#### **Day 1-2: Splat Rasterization System**
**File**: `src/rendering.c` (new)

```c
// Core splat rendering functions
typedef struct {
    float screen_x, screen_y;    // Screen coordinates
    float depth;                 // Z-depth for sorting
    float radius;                // Splat radius in pixels
    u32 color_rgba;             // Packed RGBA color
    float alpha;                // Alpha transparency
} screen_splat_t;

// Main rendering functions to implement:
int splat_project_to_screen(splat_t* world_splat, screen_splat_t* screen_splat, 
                           float* view_matrix, float* proj_matrix);
void splat_rasterize_gaussian(screen_splat_t* splat, u16* framebuffer, 
                             u16* zbuffer, int screen_width, int screen_height);
void render_splat_list(splat_t* splats, int count, u16* framebuffer);
```

**Implementation Steps**:
1. **World-to-Screen Projection**: Transform 3D splat positions to 2D screen coordinates
2. **Gaussian Kernel**: Implement 2D Gaussian evaluation for splat shape
3. **Alpha Blending**: Proper transparency compositing
4. **Bounds Checking**: Clip splats to screen boundaries

#### **Day 3-4: Depth Sorting & Z-Buffer**
**File**: `src/depth_sort.c` (new)

```c
// Depth sorting and Z-buffer management
typedef struct {
    int splat_index;
    float depth;
} depth_entry_t;

// Functions to implement:
void depth_sort_splats(splat_t* splats, int count, depth_entry_t* sorted_indices);
void zbuffer_clear(u16* zbuffer, int width, int height);
int zbuffer_test(u16* zbuffer, int x, int y, float depth);
void zbuffer_write(u16* zbuffer, int x, int y, float depth);
```

**Implementation Steps**:
1. **Quick Sort**: Efficient depth sorting algorithm for splats
2. **Z-Buffer Management**: 16-bit depth buffer allocation and management
3. **Depth Testing**: Per-pixel depth comparison
4. **Memory Optimization**: Efficient Z-buffer access patterns

#### **Day 5-7: Basic Display Output**
**File**: `src/display.c` (new)

```c
// Display and framebuffer management
void display_init_framebuffer(int width, int height);
void display_clear_screen(u32 color);
void display_flip_buffers(void);
void display_present_frame(u16* framebuffer);
```

**Implementation Steps**:
1. **Framebuffer Setup**: Double-buffered 16-bit color framebuffer
2. **Screen Clearing**: Fast screen clear with solid color
3. **Buffer Flipping**: VSync-synchronized buffer swapping
4. **GS Integration**: Connect framebuffer to Graphics Synthesizer

---

### **WEEK 2: VU INTEGRATION & OPTIMIZATION**

#### **Day 8-10: VU Program Execution**
**File**: `src/vu_renderer.c` (new)

```c
// VU-accelerated rendering functions
typedef struct {
    u32 vu_program_id;
    void* input_data;
    void* output_data;
    u32 data_size;
} vu_render_job_t;

// VU rendering pipeline:
void vu_upload_splat_data(splat_t* splats, int count);
void vu_execute_projection(int splat_count);
void vu_execute_rasterization(int splat_count);
void vu_download_results(screen_splat_t* results, int count);
```

**Implementation Steps**:
1. **Data Upload**: Transfer splat data to VU memory
2. **Program Execution**: Execute VU0/VU1 microcode
3. **Synchronization**: Wait for VU completion
4. **Result Download**: Retrieve processed data from VU

#### **Day 11-12: DMA Display Lists**
**File**: `src/dma_renderer.c` (new)

```c
// DMA packet generation for graphics
typedef struct {
    u64* packet_data;
    u32 packet_size;
    u32 packet_capacity;
} dma_packet_t;

// DMA rendering functions:
dma_packet_t* dma_create_packet(u32 max_size);
void dma_add_splat_primitive(dma_packet_t* packet, screen_splat_t* splat);
void dma_add_end_tag(dma_packet_t* packet);
void dma_send_to_gs(dma_packet_t* packet);
```

**Implementation Steps**:
1. **Packet Construction**: Build DMA packets with graphics primitives
2. **GS Programming**: Set GS registers for rendering state
3. **Primitive Generation**: Convert splats to GS-compatible primitives
4. **Batch Submission**: Send packets to Graphics Synthesizer

#### **Day 13-14: Performance Optimization**
**File**: `src/performance.c` (new)

```c
// Performance monitoring and optimization
typedef struct {
    u32 frame_count;
    u32 splat_count;
    u32 render_time_us;
    u32 vu_time_us;
    u32 dma_time_us;
} perf_stats_t;

// Performance functions:
void perf_begin_frame(void);
void perf_end_frame(void);
void perf_log_stats(perf_stats_t* stats);
void optimize_splat_culling(splat_t* splats, int* count);
```

**Implementation Steps**:
1. **Frame Timing**: Accurate frame time measurement
2. **Bottleneck Analysis**: Identify performance hotspots
3. **Culling Optimization**: Remove off-screen splats early
4. **Memory Bandwidth**: Optimize data access patterns

---

### **WEEK 3: CAMERA SYSTEM & INTEGRATION**

#### **Day 15-17: Camera System**
**File**: `src/camera.c` (new)

```c
// Camera and view management
typedef struct {
    float position[3];      // Camera position
    float target[3];        // Look-at target
    float up[3];           // Up vector
    float fov;             // Field of view
    float near_plane;      // Near clipping plane
    float far_plane;       // Far clipping plane
} camera_t;

// Camera functions:
void camera_init(camera_t* cam, float* pos, float* target);
void camera_update_input(camera_t* cam, pad_state_t* pad);
void camera_calculate_view_matrix(camera_t* cam, float* view_matrix);
void camera_calculate_proj_matrix(camera_t* cam, float* proj_matrix);
```

**Implementation Steps**:
1. **View Matrix**: Look-at matrix calculation
2. **Projection Matrix**: Perspective projection setup
3. **Input Handling**: Controller-based camera movement
4. **Smooth Movement**: Interpolated camera transitions

#### **Day 18-19: Scene Integration**
**File**: `src/scene_manager.c` (new)

```c
// Scene and object management
typedef struct {
    splat_t* splats;
    int splat_count;
    int max_splats;
    camera_t camera;
    float world_matrix[16];
} scene_t;

// Scene management:
void scene_init(scene_t* scene, int max_splats);
void scene_add_splat(scene_t* scene, splat_t* splat);
void scene_update(scene_t* scene, float delta_time);
void scene_render(scene_t* scene);
```

**Implementation Steps**:
1. **Scene Graph**: Hierarchical object management
2. **Transform System**: World/view/projection matrix chain
3. **Dynamic Updates**: Real-time splat modification
4. **Memory Management**: Efficient splat allocation

#### **Day 20-21: Final Integration & Testing**
**File**: `src/main.c` (updated)

```c
// Updated main loop with rendering
void splatstorm_main_loop(void) {
    scene_t scene;
    camera_t camera;
    perf_stats_t stats;
    
    // Initialize systems
    scene_init(&scene, MAX_SPLATS);
    camera_init(&camera, default_pos, default_target);
    
    while (1) {
        perf_begin_frame();
        
        // Update systems
        input_update();
        camera_update_input(&camera, &pad_state);
        scene_update(&scene, frame_delta);
        
        // Render frame
        display_clear_screen(0x000000);
        scene_render(&scene);
        display_flip_buffers();
        
        perf_end_frame();
        
        // Debug output
        if (frame_count % 60 == 0) {
            perf_log_stats(&stats);
        }
    }
}
```

**Integration Steps**:
1. **System Initialization**: Proper startup sequence
2. **Main Loop**: Frame-based update/render cycle
3. **Error Handling**: Graceful failure recovery
4. **Debug Output**: Performance monitoring

---

## 🛠️ TECHNICAL IMPLEMENTATION DETAILS

### **Gaussian Splat Rasterization Algorithm**

```c
void splat_rasterize_gaussian(screen_splat_t* splat, u16* framebuffer, 
                             u16* zbuffer, int screen_width, int screen_height) {
    // Calculate splat bounds
    int min_x = (int)(splat->screen_x - splat->radius);
    int max_x = (int)(splat->screen_x + splat->radius);
    int min_y = (int)(splat->screen_y - splat->radius);
    int max_y = (int)(splat->screen_y + splat->radius);
    
    // Clip to screen bounds
    min_x = MAX(0, min_x);
    max_x = MIN(screen_width - 1, max_x);
    min_y = MAX(0, min_y);
    max_y = MIN(screen_height - 1, max_y);
    
    // Rasterize pixels
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            // Calculate distance from splat center
            float dx = x - splat->screen_x;
            float dy = y - splat->screen_y;
            float dist_sq = dx * dx + dy * dy;
            
            // Evaluate Gaussian kernel
            float radius_sq = splat->radius * splat->radius;
            if (dist_sq <= radius_sq) {
                float gaussian = expf(-dist_sq / (2.0f * radius_sq));
                float alpha = splat->alpha * gaussian;
                
                // Z-buffer test
                int pixel_index = y * screen_width + x;
                if (zbuffer_test(zbuffer, x, y, splat->depth)) {
                    // Alpha blend with existing pixel
                    u16 existing = framebuffer[pixel_index];
                    u16 new_color = alpha_blend(existing, splat->color_rgba, alpha);
                    framebuffer[pixel_index] = new_color;
                    zbuffer_write(zbuffer, x, y, splat->depth);
                }
            }
        }
    }
}
```

### **VU Microcode Integration**

```assembly
# VU0 Projection Microcode (splatstorm_x.vu0)
.vu
.global vu0_project_splats

vu0_project_splats:
    # Load view and projection matrices
    lq.xyz vf01, 0(vi00)    # Load view matrix row 0
    lq.xyz vf02, 1(vi00)    # Load view matrix row 1
    lq.xyz vf03, 2(vi00)    # Load view matrix row 2
    lq.xyz vf04, 3(vi00)    # Load view matrix row 3
    
    # Load projection matrix
    lq.xyz vf05, 4(vi00)    # Load proj matrix row 0
    lq.xyz vf06, 5(vi00)    # Load proj matrix row 1
    lq.xyz vf07, 6(vi00)    # Load proj matrix row 2
    lq.xyz vf08, 7(vi00)    # Load proj matrix row 3
    
    # Process splats in loop
    iaddiu vi01, vi00, 8    # Splat data start address
    iaddiu vi02, vi00, 1000 # Splat count
    
splat_loop:
    # Load splat position
    lq.xyz vf10, 0(vi01)    # Load world position
    
    # Transform by view matrix
    mul.xyz vf11, vf10, vf01
    madd.xyz vf11, vf10, vf02
    madd.xyz vf11, vf10, vf03
    add.xyz vf11, vf11, vf04
    
    # Transform by projection matrix
    mul.xyz vf12, vf11, vf05
    madd.xyz vf12, vf11, vf06
    madd.xyz vf12, vf11, vf07
    add.xyz vf12, vf12, vf08
    
    # Perspective divide
    div q, vf00w, vf12w
    mul.xyz vf13, vf12, q
    
    # Store screen coordinates
    sq.xyz vf13, 0(vi03)    # Store to output buffer
    
    # Next splat
    iaddiu vi01, vi01, 4    # Next input splat
    iaddiu vi03, vi03, 4    # Next output slot
    isubiu vi02, vi02, 1    # Decrement counter
    ibne vi02, vi00, splat_loop
    
    # End program
    e
    nop
```

### **DMA Packet Generation**

```c
void dma_build_splat_packet(dma_packet_t* packet, screen_splat_t* splats, int count) {
    u64* p = packet->packet_data;
    
    // GS setup
    *p++ = DMA_TAG(1, 0, DMA_CNT, 0, 0, 0);
    *p++ = VIF_CODE(0, 0, VIF_NOP, 0) | ((u64)VIF_CODE(0, 0, VIF_DIRECT, 1) << 32);
    
    // Set GS registers for alpha blending
    *p++ = GS_SETREG_ALPHA(0, 1, 0, 1, 128);
    *p++ = GS_ALPHA_1;
    
    // Set frame buffer
    *p++ = GS_SETREG_FRAME(0x0, 640/64, GS_PSM_16, 0);
    *p++ = GS_FRAME_1;
    
    // Render each splat as a sprite
    for (int i = 0; i < count; i++) {
        screen_splat_t* splat = &splats[i];
        
        // Calculate sprite corners
        float x1 = splat->screen_x - splat->radius;
        float y1 = splat->screen_y - splat->radius;
        float x2 = splat->screen_x + splat->radius;
        float y2 = splat->screen_y + splat->radius;
        
        // Add sprite primitive
        *p++ = DMA_TAG(3, 0, DMA_CNT, 0, 0, 0);
        *p++ = VIF_CODE(0, 0, VIF_NOP, 0) | ((u64)VIF_CODE(0, 0, VIF_DIRECT, 3) << 32);
        
        // Sprite coordinates and color
        *p++ = GS_SETREG_XYZ2((u32)(x1 * 16), (u32)(y1 * 16), (u32)splat->depth);
        *p++ = GS_XYZ2;
        *p++ = GS_SETREG_RGBAQ(
            (splat->color_rgba >> 16) & 0xFF,  // R
            (splat->color_rgba >> 8) & 0xFF,   // G
            (splat->color_rgba >> 0) & 0xFF,   // B
            (u32)(splat->alpha * 255),         // A
            0                                  // Q
        );
        *p++ = GS_RGBAQ;
        *p++ = GS_SETREG_XYZ2((u32)(x2 * 16), (u32)(y2 * 16), (u32)splat->depth);
        *p++ = GS_XYZ2;
    }
    
    // End packet
    *p++ = DMA_TAG(0, 0, DMA_END, 0, 0, 0);
    *p++ = VIF_CODE(0, 0, VIF_NOP, 0) | ((u64)VIF_CODE(0, 0, VIF_NOP, 0) << 32);
    
    packet->packet_size = (p - packet->packet_data) * sizeof(u64);
}
```

---

## 📊 EXPECTED PERFORMANCE TARGETS

### **Frame Rate Goals**
- **Target**: 30 FPS minimum, 60 FPS optimal
- **Splat Count**: 1,000-5,000 splats per frame
- **Resolution**: 640x480 (standard PS2 resolution)
- **Memory Usage**: <16MB total (8MB for splats, 8MB for framebuffers)

### **Optimization Strategies**
1. **VU Acceleration**: Use VU0 for projection, VU1 for rasterization
2. **Frustum Culling**: Remove off-screen splats early
3. **Level-of-Detail**: Reduce splat complexity at distance
4. **Batch Processing**: Group splats for efficient DMA transfers
5. **Memory Bandwidth**: Optimize cache usage and data layout

---

## 🎯 SUCCESS CRITERIA

### **Phase 2 Complete When:**
1. ✅ **Visual Output**: Splats visible on screen (any shape/color)
2. ✅ **Interactive Camera**: Controller moves viewpoint
3. ✅ **Stable Performance**: 30+ FPS with 1000+ splats
4. ✅ **Proper Depth**: Splats sort correctly by depth
5. ✅ **Alpha Blending**: Transparent splats composite properly

### **Quality Metrics**
- **Build Success**: 100% compilation rate
- **Memory Safety**: No leaks or corruption
- **Visual Correctness**: Splats appear as expected
- **Performance**: Consistent frame rate
- **Stability**: No crashes during operation

---

## 🚀 PHASE 3 PREVIEW

After Phase 2 completion, Phase 3 will focus on:
- **VCL Assembly**: Convert to higher-level VU programming
- **Advanced Graphics**: Lighting, shadows, post-processing
- **Audio System**: SPU2 integration for sound
- **Menu System**: User interface and settings
- **Save System**: Game state persistence

---

## 🎉 CONCLUSION

Phase 2 represents the **critical transformation** from working foundation to **functional graphics engine**. Upon completion, the PS2 Gaussian Splatting Engine will be the **first working implementation** of Gaussian splatting on PlayStation 2 hardware.

**The foundation is ready. The rendering awaits. The future is bright.**

---

*Implementation plan created: October 23, 2024*  
*Target completion: November 15, 2024*  
*Phase 2 goal: Working visual output with interactive camera*