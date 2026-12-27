OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(Custom)
MEMORY {
  boot (rx) : ORIGIN = 0x1800, LENGTH = 0x60
  code (rx) : ORIGIN = 0x1860, LENGTH = 0x67a0
  ram (rw)  : ORIGIN = 0x40000e00, LENGTH = 0x1200
}
SECTIONS {
  .boot : { *(.boot) } > boot
  .text : { *(.text*) *(.rodata*) . = ALIGN(4); _etext = .; } > code
  .data : AT (_etext) { _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > ram
  .bss : { _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > ram
}
