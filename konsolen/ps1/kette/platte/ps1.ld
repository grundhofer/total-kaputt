/* 2 MB RAM, die ersten 64 KB gehoeren dem BIOS. Der Stapel waechst vom Ende nach unten. */
OUTPUT_FORMAT("elf32-littlemips")
ENTRY(_start)
MEMORY { ram (rwx) : ORIGIN = 0x80010000, LENGTH = 0x1f0000 - 0x4000 }
SECTIONS {
  .text : { *(.start) *(.text .text.*) } > ram
  .rodata : ALIGN(4) { *(.rodata .rodata.*) } > ram
  .data : ALIGN(4) { *(.data .data.*) } > ram
  _gp = ALIGN(16) + 0x7ff0;
  .sdata : { *(.sdata .sdata.*) . = ALIGN(4); } > ram
  _daten_ende = .;
  .sbss (NOLOAD) : ALIGN(4) { _bss_anfang = .; *(.sbss .sbss.* .scommon) } > ram
  .bss (NOLOAD) : ALIGN(4) { *(.bss .bss.* COMMON) . = ALIGN(4); _bss_ende = .; } > ram
  _stapel = 0x801fff00;
  /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.eh_frame*) *(.note*) *(.gnu.attributes) }
}
