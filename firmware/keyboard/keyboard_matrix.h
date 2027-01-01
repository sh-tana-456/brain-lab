/* SPDX-License-Identifier: MIT */
#pragma once

/* PW-SH3 wiring and low idle state: brain-hackers/linux-brain a9f534c7,
 * imx28-pwsh3.dts and drivers/input/keyboard/brain-kbd-gpio.c.
 * Unlike that driver we never drive high. Row pull-ups provide the high
 * level when a column is released. See docs/development.md. */
static inline unsigned long long matrix_scan(void)
{
    unsigned active = matrix_low_rows();
    unsigned unresolved = active;
    unsigned long long keys = 0;
    unsigned c, r;

    if (!active)
        return 0;
    for (c = 0; c < 7; ++c) {
        unsigned high;

        matrix_drive(c, 0);
        matrix_settle();
        high = active & ~matrix_low_rows();
        matrix_drive(c, 1);
        unresolved &= ~high;
        for (r = 0; r < 7; ++r)
            if (high & (1u << r))
                keys |= 1ULL << (7 * r + c);
    }

    /* Multiple keys in a row keep it low throughout the first pass.
     * Probe with one low column at a time to identify each switch. */
    if (unresolved) {
        for (c = 0; c < 7; ++c)
            matrix_drive(c, 0);
        for (c = 0; c < 7; ++c) {
            unsigned low;

            matrix_drive(c, 1);
            matrix_settle();
            low = unresolved & matrix_low_rows();
            matrix_drive(c, 0);
            for (r = 0; r < 7; ++r)
                if (low & (1u << r))
                    keys |= 1ULL << (7 * r + c);
        }
        for (c = 0; c < 7; ++c)
            matrix_drive(c, 1);
    }
    return keys;
}
