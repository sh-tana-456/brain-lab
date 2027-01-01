/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>

enum { LCD_WIDTH = 854, LCD_HEIGHT = 480 };

/* i.MX28 LCDIF_CUR_BUF. U-Boot leaves RGB565 scanout running. */
static inline volatile uint16_t *lcd_pixels(void)
{
    return (volatile uint16_t *)(uintptr_t)*(volatile uint32_t *)0x80030040u;
}
