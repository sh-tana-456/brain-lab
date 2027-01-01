/* SPDX-License-Identifier: MIT */
ENTRY(_start)
MEMORY { RAM (rwx) : ORIGIN = 0x42000000, LENGTH = 2M }
SECTIONS {
    .text : { KEEP(*(.text.startup.entry)) *(.text*) *(.rodata*) } > RAM
    .data : { *(.data*) } > RAM
    .bss (NOLOAD) : {
        . = ALIGN(4);
        __bss_start = .;
        *(.bss*) *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM
    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
    /DISCARD/ : { *(.comment) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
}
ASSERT(_start == ORIGIN(RAM), "entry must be at the beginning of the image")
ASSERT(__bss_end <= __stack_top - 64K, "reserve 64 KiB for the SVC stack")
