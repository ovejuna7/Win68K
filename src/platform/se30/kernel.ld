ENTRY(_start)
PHDRS {
    core PT_LOAD FLAGS(5);
    writable PT_LOAD FLAGS(6);
    desktop PT_LOAD FLAGS(5);
}
SECTIONS {
    /* Loaded by both desktop paths. All zero-initialized objects
       still share the normal kernel BSS and are cleared at startup. */
    .desk 0x340000 : {
        __desk = .;
        /* Place the guest scheduler in the existing boot transfer's
           unused tail. Keep both independent load limits unchanged. */
        EXCLUDE_FILE (*guest-desk.o) *desk.o(.text* .rodata* .data*)
        *(.deskart)
        . = ALIGN(512);
        __desk_end = .;
    } :desktop
    ASSERT(SIZEOF(.desk) <= 0x40000, "desktop extension too large")
    . = 0x100000;
    .text : { *(.start) *(.text*) *(.rodata*) } :core
    .data : { *(.data*) } :writable
    ASSERT(. <= 0x10f7fc, "kernel exceeds 124 sector transfer size")
    .bss 0x200000 (NOLOAD) : {
        __zero = .; *(.bss*) *(COMMON) . = ALIGN(4); __end = .;
    }
    ASSERT(. <= 0x300000, "globals overlap native application slot")
}
