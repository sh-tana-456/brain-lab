/* SPDX-License-Identifier: MIT */
#include "lcd.h"

int main(void)
{
    static const uint16_t colors[] = {
        0xffff, 0xffe0, 0x07ff, 0x07e0, 0xf81f, 0xf800, 0x001f, 0x0000
    };
    volatile uint16_t *pixels = lcd_pixels();

    if (pixels)
        for (unsigned y = 0; y < LCD_HEIGHT; ++y)
            for (unsigned x = 0; x < LCD_WIDTH; ++x)
                *pixels++ = colors[x * 8 / LCD_WIDTH];

    for (;;)
        ;
}
