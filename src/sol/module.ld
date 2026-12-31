ENTRY(sol_main)
PHDRS {
  code PT_LOAD FLAGS(5);
  data PT_LOAD FLAGS(6);
}
SECTIONS {
  . = 0x300000;
  .text : { KEEP(*(.entry)) *(.text*) *(.rodata*) } :code
  .data : { *(.data*) } :data
  ASSERT(sol_main == 0x300000, "unexpected application entry")
  ASSERT(. <= 0x320000, "Solitaire image exceeds module slot")
  .bss (NOLOAD) : { *(.bss*) *(COMMON) }
  ASSERT(. <= 0x340000, "Solitaire data exceeds module slot")
}
