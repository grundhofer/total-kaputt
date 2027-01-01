/* Wie kette/platte/ps1.ld, aber mit Ueberlagerung: .einmal (Bilder, Paletten, Ruhezustaende) liegt in der EXE genau dort, wo spaeter .bss steht.
   start.S loescht nur _bss_anfang bis _bss_ende. kleid_laden() bringt .einmal ins VRAM und loescht danach _spaet_anfang bis _spaet_ende. */
OUTPUT_FORMAT("elf32-littlemips")
ENTRY(_start)
MEMORY { ram (rwx) : ORIGIN = 0x80010000, LENGTH = 0x1f0000 - 0x4000 }
SECTIONS {
  /* Der Befehlscache hat 4 KB und nur einen Platz je Zeile: Die Lage der heissen Teile zueinander macht beim Begehen bis zu 7 % aus (Kontor 98 oder 105 %).
     Darum stehen die Module, die mit der Sprachfrage groesser wurden, auf ihren frueheren, ausgemessenen Plaetzen, und Seltenes (KALT, welt.h) liegt ganz hinten.
     Wird ein Modul groesser als sein Platz, rueckt der Rest einfach weiter (MAX); dann Kontor und affe_menue.py neu messen */
  .text : { *(.start) */start.o(.text .text.*) */ps1.o(.text .text.*) */haupt.o(.text .text.*) */ablauf.o(.text .text.*) . = MAX(ABSOLUTE(.), 0x80014298); */bild.o(.text .text.*) . = MAX(ABSOLUTE(.), 0x8001827c); */anzeige.o(.text .text.*) */szene.o(.text .text.*) */pad.o(.text .text.*) */karte.o(.text .text.*) . = MAX(ABSOLUTE(.), 0x8001dc44); */spiel.o(.text .text.*) *(.text .text.*) *(.kalt) } > ram
  .rodata : ALIGN(4) { *(.rodata .rodata.*) } > ram
  .data : ALIGN(4) { *(.data .data.*) } > ram
  _gp = ALIGN(16) + 0x7ff0;
  .sdata : { *(.sdata .sdata.*) . = ALIGN(4); } > ram
  .sbss (NOLOAD) : ALIGN(4) { _bss_anfang = .; *(.sbss .sbss.* .scommon) *ps1.o(.bss .bss.* COMMON) *start.o(.bss .bss.* COMMON) . = ALIGN(4); _bss_ende = .; } > ram
  _daten_ende = .;
  .bss (NOLOAD) : ALIGN(4) { _spaet_anfang = .; *(.bss .bss.* COMMON) . = ALIGN(4); _spaet_ende = .; } > ram
  .einmal ADDR(.bss) : { KEEP(*(.einmal)) . = ALIGN(4); _einmal_ende = .; }
  ASSERT(_einmal_ende < 0x801f0000, "Startdaten zu gross")
  _stapel = 0x801fff00;
  /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.eh_frame*) *(.note*) *(.gnu.attributes) }
}
