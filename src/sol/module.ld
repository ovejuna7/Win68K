#include "se30_layout.h"
ENTRY(sol_main)
PHDRS {
  code PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
}
SECTIONS {
  . = SE30_NATIVE;
  .text : { KEEP(*(.entry)) *(.text*) *(.rodata*) } :code
  .data : { *(.data*) } :data
  ASSERT(sol_main == SE30_NATIVE, "unexpected application entry")
  __sol_file_end = .;
  ASSERT(. <= SE30_NATIVE + SE30_NATIVE_FILE, "Solitaire image exceeds module slot")
  .bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(4); __sol_end = .; }
  ASSERT(. <= SE30_DESKTOP, "Solitaire data exceeds module slot")
}
