// SPDX-License-Identifier: GPL-2.0+
/* PW-SH3 layout: linux-brain a9f534c7, imx28-pwsh3.dts.
 * Scan reference: brain-kbd-gpio.c (Takumi Sueda). See docs/development.md. */
#include <common.h>
#include <command.h>
#include <env.h>
#include <init.h>
#include <stdio_dev.h>
#include <asm/gpio.h>
#include <asm/arch/iomux-mx28.h>
#include <linux/delay.h>

static const iomux_cfg_t rows[] = {
	MX28_PAD_ENET0_MDC__GPIO_4_0, MX28_PAD_ENET0_MDIO__GPIO_4_1,
	MX28_PAD_ENET0_RX_EN__GPIO_4_2, MX28_PAD_ENET0_RXD0__GPIO_4_3,
	MX28_PAD_ENET0_RXD1__GPIO_4_4, MX28_PAD_ENET0_TX_EN__GPIO_4_6,
	MX28_PAD_ENET0_TXD0__GPIO_4_7,
};
static const iomux_cfg_t cols[] = {
	MX28_PAD_SSP2_SCK__GPIO_2_16, MX28_PAD_SSP2_MOSI__GPIO_2_17,
	MX28_PAD_SSP2_MISO__GPIO_2_18, MX28_PAD_SSP2_SS0__GPIO_2_19,
	MX28_PAD_SSP2_SS1__GPIO_2_20, MX28_PAD_SSP2_SS2__GPIO_2_21,
	MX28_PAD_ENET0_TXD1__GPIO_4_8,
};

static const char normal[7][7] = {
	{0, 27, '\t', 0, 0, 127}, "qwetyui", "asdghop", "zxcbjkl",
	{0, 'r', 'f', 0, 'n', 'm', '-'},
	{'v', 0, ' ', 2, 16, 14, 6}, /* readline: left, up, down, right */
	{0, 0, 0, 27, '\r', 0, '\b'},
};
static const char symbol[7][7] = {
	[1] = "1235678",
	[2] = {0, 0, 96, '\\', ';', '9', '0'},
	[3] = {0, 0, 0, 0, 39, '[', ']'},
	[4] = {0, '4', '=', 0, ',', '.', '/'},
};

#define KEYBIT(r, c) (1ULL << (7 * (r) + (c)))

static int translate(u64 keys, int r, int c)
{
	int ch = normal[r][c];
	const char *p;
	const char *plain = "1234567890-=,./;[]\\";
	const char *upper = "!@#$%^&*()_+<>?:{}|";

	if ((keys & KEYBIT(4, 3)) && symbol[r][c])
		ch = symbol[r][c];
	if (!ch)
		return 0;
	if ((keys & KEYBIT(5, 1)) && ch >= 'a' && ch <= 'z')
		return ch - 'a' + 1;
	if (!(keys & KEYBIT(4, 0)))
		return ch;
	if (ch >= 'a' && ch <= 'z')
		return ch - 'a' + 'A';
	if (ch == 39 || ch == 96)
		return ch == 39 ? '"' : '~';
	p = strchr(plain, ch);
	return p ? upper[p - plain] : ch;
}

static inline void matrix_drive(unsigned c, int low)
{
	if (low)
		gpio_direction_output(cols[c], 0);
	else
		gpio_direction_input(cols[c]);
}

static inline unsigned matrix_low_rows(void)
{
	unsigned r, bits = 0;

	for (r = 0; r < ARRAY_SIZE(rows); ++r)
		if (!gpio_get_value(rows[r]))
			bits |= 1u << r;
	return bits;
}

static inline void matrix_settle(void)
{
	udelay(100);
}

#include "keyboard_matrix.h"

static unsigned char pending;
static bool trace_keys;

static int brain_tstc(struct stdio_dev *dev)
{
	static u64 candidate, held;
	static ulong last, changed;
	ulong now = get_timer(0);
	u64 keys, down;
	int r, c;

	if (pending)
		return 1;
	if (now - last < 4)
		return 0;
	last = now;
	keys = matrix_scan();
	if (keys != candidate) {
		candidate = keys;
		changed = now;
		return 0;
	}
	if (keys == held || now - changed < 12)
		return 0;
	if (trace_keys) {
		for (r = 0; r < 7; r++) {
			for (c = 0; c < 7; c++) {
				u64 bit = KEYBIT(r, c);

				if ((keys ^ held) & bit)
					printf("%s %d,%d\n",
					       keys & bit ? "DOWN" : "UP", r, c);
			}
		}
	}
	down = keys & ~held;
	held = keys;
	for (r = 0; r < 7; r++) {
		for (c = 0; c < 7; c++) {
			if (!(down & KEYBIT(r, c)))
				continue;
			pending = translate(keys, r, c);
			if (pending)
				return 1;
		}
	}
	return 0;
}

static int brain_getc(struct stdio_dev *dev)
{
	int ch;

	while (!brain_tstc(dev))
		udelay(100);
	ch = pending;
	pending = 0;
	return ch;
}

int board_late_init(void)
{
	struct stdio_dev kbd = {
		.name = "brainkbd",
		.flags = DEV_FLAGS_INPUT,
		.tstc = brain_tstc,
		.getc = brain_getc,
	};
	int i;

	/* Idle low, including the SD enable line on GPIO2_21. */
	for (i = 0; i < ARRAY_SIZE(cols); i++) {
		gpio_direction_output(cols[i], 0);
		mxs_iomux_setup_pad(cols[i] | MXS_PAD_CTRL);
	}
	for (i = 0; i < ARRAY_SIZE(rows); i++) {
		gpio_direction_input(rows[i]);
		mxs_iomux_setup_pad(rows[i] | MXS_PAD_4MA | MXS_PAD_3V3 |
				    MXS_PAD_PULLUP);
	}
	if (stdio_register(&kbd) || env_set("stdin", "serial,brainkbd"))
		puts("Keyboard registration failed; serial only\n");
	else
		puts("Input: serial,brainkbd\n");
	return 0;
}


static int do_keytest(struct cmd_tbl *cmdtp, int flag, int argc,
		      char *const argv[])
{
	ulong start = get_timer(0);

	puts("Matrix: row,col | ASCII in hex | Q or Ctrl+C exits (60 s)\n");
	trace_keys = true;
	while (get_timer(start) < 60000) {
		int ch;

		if (!tstc()) {
			udelay(500);
			continue;
		}
		ch = getchar();
		if (ch == 'q' || ch == 'Q' || ch == 3)
			break;
		printf("  ASCII 0x%02x", ch);
		if (ch >= 32 && ch < 127)
			printf(" '%c'", ch);
		putc('\n');
	}
	trace_keys = false;
	puts("Key test ended\n");
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(keytest, 1, 0, do_keytest,
	   "trace PW-SH3 key presses, releases and console characters",
	   "Press Q or Ctrl+C to exit. Stops after 60 seconds.");
