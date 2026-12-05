MEMORY { ROM (rx) : ORIGIN = 0, LENGTH = 62K  RAM (rwx) : ORIGIN = 0x10000000, LENGTH = 16K }
SECTIONS { .text : { *(.text*) *(.rodata*) } > ROM  .data : { *(.data*) } > RAM  .bss : { *(.bss*) } > RAM }
ENTRY(main)
