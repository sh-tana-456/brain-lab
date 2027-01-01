/* SPDX-License-Identifier: GPL-2.0+ */
/* PW-SH3 setup utility, 854 x 480 RGB565. */
#include <video_font_data.h>

#define W 854
#define H 480
#define RGB(r,g,b) (((r) >> 3 << 11) | ((g) >> 2 << 5) | ((b) >> 3))
#define INK RGB(0,0,150)
#define PAPER RGB(224,224,224)
#define WHITE_TEXT RGB(255,255,255)
#define SHADOW RGB(0,0,96)
#define ACCENT RGB(130,255,255)
#define ALERT RGB(136,34,10)
#define SPLIT 472
#define FONT_H (2 * ui_width)
#define BAR (FONT_H + 6)
#define PANEL_Y (2 * BAR + 6)
#define HELP_Y (PANEL_Y + BAR + 2)
#define ROW_Y (HELP_Y + 5)
#define ROW_HEIGHT (FONT_H + 2)
#define ROW_STEP ROW_HEIGHT
#define FOOT_Y (H - BAR)
#define HELP_H (FOOT_Y - 8 - HELP_Y)

static u16 *canvas;
#define BOOT_WARNING "Warning! No return\nto BIOS after start.\nReset to restart."
static const char *const names[] = {"Windows CE", "U-Boot Command Console", "Linux", "Bare Metal"};

static void box(int x, int y, int w, int h, u16 color)
{
	int j, i;

	if (x < 0 || y < 0 || x + w > W || y + h > H)
		return;
	for (j = y; j < y + h; j++)
		for (i = x; i < x + w; i++)
			canvas[j * W + i] = color;
}



static int ui_width;

/* y is the top of the text cell. */
static void text_cells(int x, int y, const char *s, int width, u16 color)
{
	int i, j;

	for (; *s; s++, x += width) {
		const u8 *glyph = video_fontdata + (u8)*s * 16;

		for (j = 0; j < 2 * width; j++) {
			u8 bits = glyph[j * 8 / width];

			for (i = 0; i < width; i++)
				if (bits & (128 >> (i * 8 / width)))
					box(x + i, y + j, 1, 1, color);
		}
	}
}

static void label(int x, int y, const char *s, u16 color)
{
	text_cells(x, y, s, ui_width, color);
}

static void frame(int x, int y, int w, int h)
{
	box(x, y, w, 2, INK);
	box(x, y + h - 2, w, 2, INK);
	box(x, y, 2, h, INK);
	box(x + w - 2, y, 2, h, INK);
}

static void shortcut(int x, int y, const char *key, const char *action)
{
	label(x, y, key, ACCENT);
	label(x + ui_width * (strlen(key) + 1), y, action, WHITE_TEXT);
}

enum menu_tab { BOOT_TAB, SETUP_TAB, ADVANCED_TAB, INFO_TAB, TOOLS_TAB };

static void layout(int tab)
{
	bool setup = tab == SETUP_TAB || tab == ADVANCED_TAB;

	if (!setup)
		ui_width = 8 + 4 * settings.option[MENU_SIZE];
	box(0, 0, W, H, PAPER);
	box(0, 0, W, BAR, INK);
	label(16, 3, "Brain Setup Utility", WHITE_TEXT);
	label(W - 16 - 6 * ui_width, 3, BRAIN_MODEL, ACCENT);

	box(0, BAR, W, BAR, SHADOW);
	box(16 + 112 * tab, BAR + 2, 112, BAR - 2, PAPER);
	label(72 - 2 * ui_width, BAR + 4, "Boot", tab == BOOT_TAB ? INK : WHITE_TEXT);
	label(184 - 5 * ui_width / 2, BAR + 4, "Setup", tab == SETUP_TAB ? INK : WHITE_TEXT);

	label(296 - 4 * ui_width, BAR + 4, "Advanced", tab == ADVANCED_TAB ? INK : WHITE_TEXT);
	label(408 - 2 * ui_width, BAR + 4, "Info", tab == INFO_TAB ? INK : WHITE_TEXT);

	label(520 - 5 * ui_width / 2, BAR + 4, "Tools", tab == TOOLS_TAB ? INK : WHITE_TEXT);
	frame(16, PANEL_Y, 822, FOOT_Y - 6 - PANEL_Y);
	box(SPLIT, PANEL_Y, 2, FOOT_Y - 6 - PANEL_Y, INK);
	box(16, HELP_Y - 2, 822, 2, INK);
	label(30, PANEL_Y + 3, tab == INFO_TAB ? "System Information" :
	      tab == ADVANCED_TAB ? "Startup Options" :
	      tab == TOOLS_TAB ? "Storage Diagnostics" : setup ? "System Setup" : "Boot Selection", INK);
	label(488, PANEL_Y + 3, tab == INFO_TAB ? "Board / Firmware" : "Item Help", INK);

	box(0, FOOT_Y, W, BAR, INK);
	if (tab == TOOLS_TAB) return;
	if (tab == INFO_TAB) {
		shortcut(12, FOOT_Y + 3, "Left/Right", "Tab");
		shortcut(340, FOOT_Y + 3, "R", "Refresh");
		shortcut(632, FOOT_Y + 3, "Esc", "Boot");
		return;
	}
	shortcut(12, FOOT_Y + 3, "Up/Dn", "Move");
	shortcut(166, FOOT_Y + 3, "Left/Right", setup ? "Apply" : "Tab");
	shortcut(382, FOOT_Y + 3, "Enter", setup ? "Open" : "Select");
	shortcut(550, FOOT_Y + 3, setup ? "Esc" : "Q", setup ? "Cancel" : "Console");
	shortcut(706, FOOT_Y + 3, setup ? "D" : "S", setup ? "Defaults" : "Setup");
}

/* Wrap on word boundaries, at most 20 character cells per line. */
static void help_text(const char *s, u16 color)
{
	int y = ROW_Y + 1;

	box(SPLIT + 4, HELP_Y, W - SPLIT - 24, HELP_H, PAPER);
	while (*s && y + FONT_H <= HELP_Y + HELP_H) {
		char line[21];
		int n = 0, space = 0;

		while (s[n] && s[n] != '\n' && n < 20) {
			if (s[n] == ' ')
				space = n;
			n++;
		}
		if (n == 20 && s[n] && s[n] != ' ' && s[n] != '\n' && space)
			n = space;
		memcpy(line, s, n);
		line[n] = 0;
		label(488, y, line, color);
		s += n;
		while (*s == ' ')
			s++;
		if (*s == '\n')
			s++;
		y += ROW_STEP;
	}
}

static void menu_help(int id, const char *error)
{
	static const char *const info[] = {
		"Start the original\ndictionary.\n\nRemove the SD card\nwhen prompted.",
		"Open the U-Boot\ncommand console.\n\nType brainmenu to\nreturn here.",
		"Linux boot is not\nconfigured yet.",
		"Browse .arm files.\nSD or internal.\n\n" BOOT_WARNING
	};

	help_text(error ? error : info[id], error ? ALERT : INK);
}

static void menu_row(int id, int active)
{
	int y = ROW_Y + id * ROW_STEP;


	box(30, y, SPLIT - 44, ROW_HEIGHT, active ? INK : PAPER);
	if (active)
		label(46, y + 1, ">", WHITE_TEXT);
	label(70, y + 1, names[id], active ? WHITE_TEXT : INK);
}

static void paint_menu(int pos, const char *msg)
{
	int i;

	layout(0);
	for (i = 0; i < COUNT; i++)
		menu_row(i, i == pos);
	menu_help(pos, msg);
}

static void paint_ce(void)
{
	int h = 3 * BAR + 20, y = (H - h) / 2;

	paint_menu(WINDOWS, NULL);
	box(191, y + 4, 480, h, SHADOW);
	box(187, y, 480, h, PAPER);
	frame(187, y, 480, h);
	box(187, y, 480, BAR, INK);
	label(427 - 5 * ui_width, y + 3, "Windows CE", WHITE_TEXT);
	label(208, y + BAR + 10, "1. Remove the SD card.", INK);
	label(208, y + 2 * BAR + 10, "2. Press Y to restart.", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(22, FOOT_Y + 3, "Y", "Restart");
	shortcut(302, FOOT_Y + 3, "Other key", "Cancel");
}
