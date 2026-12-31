ENTRY(_start)
PHDRS { program PT_LOAD FLAGS(5); }
SECTIONS {
    . = 0;
    .text : { *(.start) *(.text*) *(.rodata*) } :program
    .data : { *(.data*) *(.bss*) *(COMMON) }
    ASSERT(SIZEOF(.data) == 0, "no writable globals in single CODE segment")
    ASSERT(SIZEOF(.text) < 32764, "segment too large")
}
