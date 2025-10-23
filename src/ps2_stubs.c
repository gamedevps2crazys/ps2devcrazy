/*
 * SPLATSTORM X - PS2 Function Stubs
 * Minimal implementations for missing PS2SDK functions
 */

#include "splatstorm_x.h"

// GS Functions - moved to missing_stubs.c
// VU Functions - moved to missing_stubs.c

// SIF Functions
int SifIopReset(const char* arg, int mode) {
    // Reset IOP - simplified implementation
    *(volatile u32*)0x1000F000 = 0x01;  // IOP reset
    return 1;
}

int SifIopSync(void) {
    // Wait for IOP sync - simplified implementation
    volatile u32* iop_status = (volatile u32*)0x1000F004;
    while (*iop_status & 0x01) {
        // Wait for IOP ready
    }
    return 1;
}