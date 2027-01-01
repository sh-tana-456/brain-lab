/* SPDX-License-Identifier: MIT */
#include "brain_api.h"

int app_main(const struct brain_api *api)
{
    api->print("Hello from ARM!\nPress Q to return to U-Boot.\n");
    for (;;) {
        int k = api->key();
        if (k == 'q' || k == 'Q' || k == 27)
            return 0;
        api->delay_us(5000);
    }
}
