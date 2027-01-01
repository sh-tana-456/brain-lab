/* SPDX-License-Identifier: MIT */
#include "brain_api.h"
extern unsigned __zero[], __end[];

__attribute__((section(".entry")))
int start(const struct brain_api *api)
{
    for (unsigned *p = __zero; p < __end; ++p)
        *p = 0;
    if (!api || api->version != 1)
        return 1;
    return app_main(api);
}
