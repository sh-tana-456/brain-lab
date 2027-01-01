/* SPDX-License-Identifier: MIT */
/* Read-only i.MX28 PINCTRL snapshot. No pin mux or direction changes. */
#include "brain_api.h"

static unsigned read_reg(unsigned offset)
{
    return *(volatile const unsigned *)(0x80018000u + offset);
}

static void show(const struct brain_api *api, const char *name, unsigned pin,
                 unsigned mux, unsigned doe, unsigned din, unsigned dout)
{
    static char fields[] = "  0    0    0    0\n";
    fields[2] = '0' + ((mux >> (2 * (pin % 16))) & 3);
    fields[7] = '0' + ((doe >> pin) & 1);
    fields[12] = '0' + ((din >> pin) & 1);
    fields[17] = '0' + ((dout >> pin) & 1);
    api->print(name);
    api->print(fields);
}

int app_main(const struct brain_api *api)
{
    unsigned low = read_reg(0x160), high = read_reg(0x170);
    unsigned doe = read_reg(0xb30), din = read_reg(0x930), dout = read_reg(0x730);
    api->print("i.MX28  PINCTRL  |  Read only\n\n");
    api->print("Pad      GPIO   MUX  DOE  DIN  OUT\n");
    show(api, "TP301    3.02  ", 2, low, doe, din, dout);
    show(api, "TP302    3.03  ", 3, low, doe, din, dout);
    show(api, "PWM3     3.28  ", 28, high, doe, din, dout);
    show(api, "PWM4     3.29  ", 29, high, doe, din, dout);
    api->print("\nMUX 3 = GPIO, DOE 1 = GPIO output\n");
    api->print("TP301/302 MUX 2 = debug UART\n");
    api->print("PWM4 MUX 0 = PWM channel 4\n");
    api->print("A snapshot cannot prove a pin is free.\nQ to exit\n");
    for (;;) {
        int k = api->key();
        if (k == 'q' || k == 'Q' || k == 27)
            return 0;
        api->delay_us(5000);
    }
}
