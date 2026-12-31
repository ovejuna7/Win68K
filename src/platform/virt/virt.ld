ENTRY(_start)
SECTIONS {
    . = 0x10000;
    .text : { *(.start) *(.text*) *(.rodata*) }
    .data : { *(.data*) }
    .bss : { *(.bss*) *(COMMON) }
    ASSERT(. < 0x100000, "program overlaps framebuffer")
}
