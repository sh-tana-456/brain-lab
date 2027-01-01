/* SPDX-License-Identifier: MIT */
.syntax unified
.cpu arm926ej-s
.arm
.section .text.startup.entry,"ax",%progbits
.global _start
.type _start,%function
_start:
    msr cpsr_c, #0xd3       @ SVC, IRQ and FIQ masked
    ldr sp, =__stack_top
    ldr r0, =__bss_start
    ldr r1, =__bss_end
    mov r2, #0
1:  cmp r0, r1
    strlo r2, [r0], #4
    blo 1b
    bl main
2:  b 2b
.ltorg
.section .note.GNU-stack,"",%progbits
