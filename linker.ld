/* SPLATSTORM X - Complete PS2 Memory Layout */
/* PS2 EE memory map with all required symbols */

ENTRY(_start)

MEMORY {
    ram : ORIGIN = 0x00100000, LENGTH = 30M
    vu0 : ORIGIN = 0x11000000, LENGTH = 4K  
    vu1 : ORIGIN = 0x11004000, LENGTH = 16K
}

SECTIONS {
    .text : { 
        *(.text)
        *(.init)
        *(.fini)
    } > ram
    
    .rodata : { 
        *(.rodata)
        *(.rodata.*)
    } > ram
    
    .data : { 
        *(.data)
        *(.sdata)
    } > ram
    
    .ctors : {
        *(.ctors)
    } > ram
    
    .dtors : {
        *(.dtors)
    } > ram
    
    .jcr : {
        *(.jcr)
    } > ram
    
    .bss : { 
        _fbss = .;
        *(.bss)
        *(.sbss)
        _end = .;
    } > ram
    
    .vutext : {
        *(.vutext)
    } > ram
    
    .vudata : {
        splatstorm_x_vu0_start = .;
        *(splatstorm_x_vu0)
        splatstorm_x_vu0_end = .;
        splatstorm_x_vu1_start = .;
        *(splatstorm_x_vu1) 
        splatstorm_x_vu1_end = .;
        *(.vudata.1)
        *(.vudata.2)
    } > ram
    
    .vubss : {
        *(.vubss)
    } > ram
    
    /* Stack and heap setup */
    _stack_size = 0x100000;  /* 1MB stack */
    _stack = 0x02000000 - _stack_size;
    _heap_size = 0x100000;   /* 1MB heap */
    _gp = ALIGN(16);
}