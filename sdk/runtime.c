/* SPDX-License-Identifier: MIT */
#include <stddef.h>

/* GCC may lower aggregate initialization to memset even with -ffreestanding. */
void *memset(void *dst, int value, size_t size)
{
    unsigned char *p = dst;
    while (size--) *p++ = (unsigned char)value;
    return dst;
}

/* ARM EABI division helper: no OS signal handler in this environment. */
int __aeabi_idiv0(int value) { (void)value; return 0; }
long long __aeabi_ldiv0(long long value) { (void)value; return 0; }
