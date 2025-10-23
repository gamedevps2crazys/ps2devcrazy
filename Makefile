# SPLATSTORM X - Complete PS2DEV Build System
# Robust build with all subsystems, assets, and Memory Card deployment

# PS2DEV environment
PS2DEV = /usr/local/ps2dev
PS2SDK = $(PS2DEV)/ps2sdk
GSKIT = $(PS2DEV)/gsKit

# Toolchain - auto-detect container version
ifeq ($(shell which ee-gcc 2>/dev/null),)
    # Latest container uses longer names
    EE_CC = mips64r5900el-ps2-elf-gcc
    EE_AS = mips64r5900el-ps2-elf-as
    EE_LD = mips64r5900el-ps2-elf-ld
    EE_OBJCOPY = mips64r5900el-ps2-elf-objcopy
else
    # v1.0 container uses short names
    EE_CC = ee-gcc
    EE_AS = ee-as
    EE_LD = ee-ld
    EE_OBJCOPY = ee-objcopy
endif
VU_AS = dvp-as

# Directories
SRC_DIR = src
VU_DIR = vu
TOOLS_DIR = tools
BUILD_DIR = build
ASSETS_DIR = assets
OUTPUT_DIR = output
INCLUDE_DIR = include

# Compiler flags optimized for PS2
EE_CFLAGS = -O3 -G0 -Wall -ffast-math -funroll-loops -fomit-frame-pointer \
            -I$(PS2SDK)/common/include -I$(PS2SDK)/ee/include -I$(INCLUDE_DIR) \
            -mno-check-zero-division -mgpopt -fno-common

EE_LDFLAGS = -L$(PS2SDK)/ee/lib -L$(GSKIT)/lib -T linker.ld
EE_LIBS = -lpad -lkernel -lc -lm -lmc

# Debug flags
DEBUG_CFLAGS = -DDEBUG -g -O0 -DDEBUG_ENABLED=1

# Release flags  
RELEASE_CFLAGS = -DNDEBUG -Os -ffunction-sections -fdata-sections -Wl,--gc-sections

# Source files (expanded for robust engine)
EE_OBJS = $(BUILD_DIR)/main.o $(BUILD_DIR)/gs.o $(BUILD_DIR)/dma.o \
          $(BUILD_DIR)/vu.o $(BUILD_DIR)/input.o $(BUILD_DIR)/mc.o \
          $(BUILD_DIR)/mutation.o $(BUILD_DIR)/iop.o $(BUILD_DIR)/debug.o \
          $(BUILD_DIR)/memory.o $(BUILD_DIR)/fixed_math.o \
          $(BUILD_DIR)/missing_stubs.o $(BUILD_DIR)/ps2_stubs.o

VU_OBJS = $(BUILD_DIR)/splatstorm_x_vu0.o $(BUILD_DIR)/splatstorm_x_vu1.o

# Asset files
ASSET_FILES = $(ASSETS_DIR)/scene.splat $(ASSETS_DIR)/octree.idx \
              $(ASSETS_DIR)/atlas_t0.raw $(ASSETS_DIR)/atlas_t1.raw \
              $(ASSETS_DIR)/atlas_t2.raw $(ASSETS_DIR)/atlas_t3.raw

# Main target
TARGET = SPLATSTORM_X.ELF
PS2_IMAGE = $(OUTPUT_DIR)/SPLATSTORM_X.PS2

# Build targets
.PHONY: all clean install debug release assets test verify deploy help directories

all: directories $(TARGET) assets memory_card_image

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR) $(ASSETS_DIR) $(OUTPUT_DIR)

# Main executable
$(TARGET): $(EE_OBJS) $(VU_OBJS)
	@echo "Linking SPLATSTORM X executable..."
	$(EE_CC) $(EE_CFLAGS) $(EE_LDFLAGS) -o $@ $^ $(EE_LIBS)
	@echo "ELF size: $$(stat -c%s $(TARGET) 2>/dev/null || echo 'unknown') bytes"
	@echo "Build complete: $(TARGET)"

# EE object files with dependency tracking
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | directories
	@echo "Compiling: $<"
	$(EE_CC) $(EE_CFLAGS) -MMD -MP -c $< -o $@

# Include dependency files
-include $(EE_OBJS:.o=.d)

# VU microcode
$(BUILD_DIR)/splatstorm_x_vu0.o: $(VU_DIR)/splatstorm_x.vu0 | directories
	@echo "Assembling VU0 microcode: $<"
	$(VU_AS) $< -o $@

$(BUILD_DIR)/splatstorm_x_vu1.o: $(VU_DIR)/splatstorm_x.vu1 | directories
	@echo "Assembling VU1 microcode: $<"
	$(VU_AS) $< -o $@

# Asset generation
assets: $(ASSET_FILES)

$(ASSETS_DIR)/scene.splat: $(TOOLS_DIR)/generate_test_scene.py | directories
	@echo "Generating test scene..."
	cd $(TOOLS_DIR) && python3 generate_test_scene.py --output ../$(ASSETS_DIR) --count 16000

$(ASSETS_DIR)/octree.idx: $(ASSETS_DIR)/scene.splat $(TOOLS_DIR)/splat_to_atlas.py
	@echo "Building octree index and texture atlas..."
	cd $(TOOLS_DIR) && python3 splat_to_atlas.py ../$(ASSETS_DIR)/scene.splat -o ../$(ASSETS_DIR)

# Memory Card image generation
memory_card_image: $(TARGET) assets | directories
	@echo "Creating Memory Card image..."
	cd $(TOOLS_DIR) && python3 build_mc.py ../$(TARGET) -a ../$(ASSETS_DIR) -o ../$(PS2_IMAGE)
	@echo "Memory Card image: $(PS2_IMAGE)"

# Debug build
debug: EE_CFLAGS += $(DEBUG_CFLAGS)
debug: clean $(TARGET)
	@echo "Debug build complete with symbols"

# Release build
release: EE_CFLAGS += $(RELEASE_CFLAGS)
release: clean $(TARGET) assets memory_card_image
	@echo "Release build complete - optimized for size and speed"

# Test build and run
test: debug
	@echo "Running tests..."
	@if command -v pcsx2 >/dev/null 2>&1; then \
		echo "Testing with PCSX2..."; \
		pcsx2 --elf=$(TARGET); \
	else \
		echo "PCSX2 not found - manual testing required"; \
	fi

# Verify build integrity
verify: $(TARGET)
	@echo "Verifying build..."
	@python3 verify.py
	@echo "Build verification complete"

# Deploy to PCSX2
deploy: memory_card_image
	@echo "Deploying to PCSX2..."
	@if [ -d "$(PCSX2_DIR)" ]; then \
		cp $(PS2_IMAGE) $(PCSX2_DIR)/memcards/; \
		echo "Deployed to PCSX2 memory cards"; \
	else \
		echo "PCSX2_DIR not set - copy $(PS2_IMAGE) manually"; \
	fi

# Install to real PS2 (via network/USB)
install_ps2: memory_card_image
	@echo "Installing to real PS2..."
	@if command -v ps2client >/dev/null 2>&1; then \
		ps2client execee host:$(TARGET); \
	else \
		echo "ps2client not found - use uLaunchELF to copy $(PS2_IMAGE)"; \
	fi

# Size analysis
analyze_size: $(TARGET)
	@echo "=== SIZE ANALYSIS ==="
	@echo "ELF size: $$(stat -c%s $(TARGET) 2>/dev/null || echo 'unknown') bytes"
	@if command -v ee-size >/dev/null 2>&1; then \
		ee-size $(TARGET); \
	fi
	@echo "=== SECTION BREAKDOWN ==="
	@if command -v ee-objdump >/dev/null 2>&1; then \
		ee-objdump -h $(TARGET); \
	fi

# Clean all build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(BUILD_DIR) $(TARGET) $(OUTPUT_DIR)/*.PS2 $(OUTPUT_DIR)/*.ELF
	rm -rf $(ASSETS_DIR)/*.splat $(ASSETS_DIR)/*.idx $(ASSETS_DIR)/*.raw $(ASSETS_DIR)/*.json
	rm -rf temp_ps2_build/
	@echo "Clean complete"

# Deep clean including generated assets
distclean: clean
	rm -rf $(ASSETS_DIR) $(OUTPUT_DIR) debug/
	@echo "Deep clean complete"

# Help target
help:
	@echo "SPLATSTORM X Build System"
	@echo "========================"
	@echo ""
	@echo "Main targets:"
	@echo "  all              - Build everything (default)"
	@echo "  debug            - Debug build with symbols"
	@echo "  release          - Optimized release build"
	@echo "  test             - Build and test with PCSX2"
	@echo "  clean            - Remove build artifacts"
	@echo "  distclean        - Remove everything including assets"
	@echo ""
	@echo "Asset targets:"
	@echo "  assets           - Generate test assets"
	@echo ""
	@echo "Deployment targets:"
	@echo "  memory_card_image - Create PS2 Memory Card image"
	@echo "  deploy           - Deploy to PCSX2"
	@echo "  install_ps2      - Install to real PS2"
	@echo ""
	@echo "Analysis targets:"
	@echo "  verify           - Verify build integrity"
	@echo "  analyze_size     - Analyze executable size"
	@echo ""
	@echo "Environment variables:"
	@echo "  PS2SDK           - PS2SDK installation path"
	@echo "  PCSX2_DIR        - PCSX2 installation directory"

# Build info
info:
	@echo "=== BUILD INFORMATION ==="
	@echo "PS2SDK: $(PS2SDK)"
	@echo "Compiler: $(EE_CC)"
	@echo "Flags: $(EE_CFLAGS)"
	@echo "Target: $(TARGET)"
	@echo "Objects: $(words $(EE_OBJS)) C files, $(words $(VU_OBJS)) VU files"
	@echo "=========================="