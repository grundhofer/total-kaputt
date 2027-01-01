PHDRS { t PT_LOAD; d PT_LOAD; }
SECTIONS { . = 0x80010000; .text : { *(.text*) } :t .rodata : { *(.rodata*) } :t . = ALIGN(16);
  .data : { *(.data*) *(.got*) *(.sdata*) } :d .bss : { *(.sbss*) *(.bss*) *(COMMON) } :d
  /DISCARD/ : { *(.pdr) *(.comment) *(.reginfo) *(.MIPS.abiflags) *(.mdebug*) *(.gnu.attributes) } }
