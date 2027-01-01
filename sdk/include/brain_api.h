/* SPDX-License-Identifier: MIT */
#ifndef BRAIN_API_H
#define BRAIN_API_H

/* ARM AAPCS, 32-bit little endian. Valid only during app_main(). */
struct brain_api {
	unsigned version;
	void (*print)(const char *);
	int (*key)(void); /* -1 if idle */
	unsigned long (*millis)(unsigned long base);
	void (*delay_us)(unsigned long);
	int (*present)(const unsigned short *, unsigned y, unsigned rows);
	unsigned width, height;
};
int app_main(const struct brain_api *api);
#endif
