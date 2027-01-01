#include "se30_layout.h"
ENTRY(_start)
PHDRS {
    core PT_LOAD FLAGS(5);
    writable PT_LOAD FLAGS(6);
    desktop PT_LOAD FLAGS(5);
}
SECTIONS {
    /* Loaded by both desktop paths. All zero-initialized objects
       still share the normal kernel BSS and are cleared at startup. */
    .desk SE30_DESKTOP : {
        __desk = .;
        /* Place the guest scheduler in the existing boot transfer's
           unused tail. Keep both independent load limits unchanged. */
        EXCLUDE_FILE (*guest-desk.o) *desk.o(.text* .rodata* .data*)
        *(.deskart)
        . = ALIGN(SE30_SECTOR);
        __desk_end = .;
    } :desktop
    ASSERT(SIZEOF(.desk) > 0 && SIZEOF(.desk) <= SE30_RESERVED - SE30_DESKTOP, "desktop extension too large")
    . = SE30_KERNEL;
    .text : { *(.start) *(.text*) *(.rodata*) } :core
    .data : { *(.data*) } :writable
    __kernel_file_end = .;
    ASSERT(. <= SE30_KERNEL + SE30_TRANSFER - 4, "kernel exceeds 124 sector transfer size")
    .bss SE30_GLOBALS (NOLOAD) : {
        __zero = .; *(.bss*) *(COMMON) . = ALIGN(4); __end = .;
    }
    ASSERT(. <= SE30_NATIVE, "globals overlap native application slot")
}
