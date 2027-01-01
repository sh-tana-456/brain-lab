/* SPDX-License-Identifier: MIT */
ENTRY(start)
MEMORY { RAM (rwx) : ORIGIN = 0x42000010, LENGTH = 0x1ffff0 }
SECTIONS {
 .text : { KEEP(*(.entry)) *(.text*) *(.rodata*) } > RAM
 .data : { *(.data*) } > RAM
 .bss (NOLOAD) : { . = ALIGN(4); __zero = .; *(.bss*) *(COMMON) . = ALIGN(4); __end = .; } > RAM
 /DISCARD/ : { *(.comment) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
ASSERT(start == ORIGIN(RAM), "bad entry")
