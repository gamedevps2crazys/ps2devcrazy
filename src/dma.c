// SPLATSTORM X - DMA Chain Manager (22 LOC)
// DMA10 chain, double buffer management

#include "splatstorm_x.h"
// #include <dma.h>     // Has qword_t dependency issues
// #include <kernel.h>  // Already included in splatstorm_x.h

static u128 *dma_buf[2];
static int current_buf = 0;
static u128 *dma_ptr;

void dma_init(void)
{
    // Allocate double buffers in UCAB
    dma_buf[0] = (u128*)0x11000000;  // 16MB
    dma_buf[1] = (u128*)0x11800000;  // 24MB
    
    dma_ptr = dma_buf[0];
    
    // Reset DMA channel 10 (VIF1)
    *(volatile u32*)0x10009010 = 0;  // D10_CHCR
    *(volatile u32*)D10_MADR = 0;
    *(volatile u32*)D10_QWC = 0;
}

void dma_kick_frame(void)
{
    // Wait for previous DMA
    while (*(volatile u32*)0x10009010 & 0x100);  // D10_CHCR
    
    // Kick current buffer
    *(volatile u32*)D10_MADR = (u32)dma_buf[current_buf];
    *(volatile u32*)D10_QWC = ((u32)dma_ptr - (u32)dma_buf[current_buf]) >> 4;
    *(volatile u32*)0x10009010 = 0x101;  // D10_CHCR - Start DMA
    
    // Swap buffers
    current_buf ^= 1;
    dma_ptr = dma_buf[current_buf];
}