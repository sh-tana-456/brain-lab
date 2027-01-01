// SPDX-License-Identifier: GPL-2.0+
/* PW-SH3 boot selector. Preferences are stored on the boot SD. */
#include <common.h>
#include <mmc.h>
#include <asm/global_data.h>
#include <asm/arch/clock.h>
#include <version.h>
#include "brain_board.h"
#include <command.h>
#include <env.h>
#include <fs.h>
#include <part.h>
#include <fat.h>
#include <cpu_func.h>
#include <asm/u-boot-arm.h>
#include <sort.h>
#include <asm/cache.h>
#include <video.h>
#include <malloc.h>
#include <asm/gpio.h>
#include <asm/arch/iomux-mx28.h>
#include <linux/delay.h>

DECLARE_GLOBAL_DATA_PTR;

enum choice { WINDOWS, MONITOR, LINUX_BOOT, BARE_METAL, COUNT };

/* Build defaults apply when BRNSETUP.INI is absent. */
#ifndef BRAIN_FONT
#define BRAIN_FONT 8
#define BRAIN_MENU 3
#define BRAIN_FIRST 1
#endif
#if (BRAIN_FONT != 8 && BRAIN_FONT != 12) || (BRAIN_MENU != 2 && BRAIN_MENU != 3)
#error "Use BRAIN_FONT 8 or 12 and BRAIN_MENU 2 or 3"
#endif
#if BRAIN_FIRST < 0 || BRAIN_FIRST > 3
#error "BRAIN_FIRST must be between 0 and 3"
#endif
enum option { TEXT_SIZE, MENU_SIZE, FIRST, SPLASH, STARTUP_SCRIPT, SCRIPT_FILE, OPTIONS };
#define SCRIPT_NAME_MAX 31

struct setup_config {
	int option[SCRIPT_FILE]; /* The final row is text, not a choice index. */
	char filename[SCRIPT_NAME_MAX + 1];
};

static const struct setup_config defaults = {
	.option = { (BRAIN_FONT - 8) / 4, BRAIN_MENU - 2, BRAIN_FIRST, 1, 0 },
	.filename = "AUTOEXEC.CMD",
};
static struct setup_config settings;

#include "menu_graphics.h"
#include "bootlogo.h"

static void paint_logo(void)
{
	int i;

	box(0, 0, W, H, 0);
	/* Open book, rendered at native resolution. */
	for (i = 0; i < 5; i++) {
		box(200 + i * 10, 189 + i * 4, 10, 87, ACCENT);
		box(264 + (4 - i) * 10, 189 + i * 4, 10, 87, ACCENT);
	}
	text_cells(348, 185, "Brain", 52, WHITE_TEXT);
	box(200, 316, 408, 2, SHADOW);
	text_cells(200, 335, BRAIN_MODEL, 12, ACCENT);
	text_cells(536, 335, "U-BOOT", 12, WHITE_TEXT);
}

#define SETUP_FILE "BRNSETUP.INI"

static const char *const keys[OPTIONS] = {
	"console_font", "ui_font", "start_item", "boot_logo", "startup_script", "startup_script_file"
};
static const char *const choices[SCRIPT_FILE][COUNT] = {
	{"8x16", "12x24"},
	{"8x16", "12x24"},
	/* Preserve the on-disk value for existing BRNSETUP.INI files. */
	{"windows_ce", "console", "linux", "apps"},
	{"disabled", "enabled"},
	{"disabled", "enabled"}
};

static int open_sd(void)
{
	return fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT);
}

static char *trim_value(char *s)
{
	char *end;

	while (*s == ' ' || *s == '\t')
		s++;
	end = s + strlen(s);
	while (end > s && (end[-1] == ' ' || end[-1] == '\t'))
		*--end = 0;
	return s;
}

static bool script_char(int ch)
{
	return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
	       (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' || ch == '.';
}

static bool valid_script_name(const char *name)
{
	size_t i, len = strlen(name);

	if (!len || len > SCRIPT_NAME_MAX || name[0] == '.' || name[len - 1] == '.')
		return false;
	for (i = 0; i < len; i++)
		if (!script_char(name[i]))
			return false;
	return true;
}

static bool same_setup(const struct setup_config *a, const struct setup_config *b)
{
	return !memcmp(a->option, b->option, sizeof(a->option)) &&
	       !strcmp(a->filename, b->filename);
}

/* Only accept complete Brain configurations, never partial changes. */
static bool parse_setup(char *data, struct setup_config *result)
{
	char *line, *key;
	unsigned int seen = 0;
	bool header = false;
	int i, j;

	while ((line = strsep(&data, "\r\n"))) {
		line = trim_value(line);
		if (!*line || *line == ';' || *line == '#')
			continue;
		if (!header) {
			if (strcmp(line, "[Brain]"))
				return false;
			header = true;
			continue;
		}
		key = trim_value(strsep(&line, "="));
		if (!line)
			return false;
		line = trim_value(line);
		for (i = 0; i < OPTIONS && strcmp(key, keys[i]); i++)
			;
		if (i == OPTIONS || (seen & (1U << i)))
			return false;
		seen |= 1U << i;
		if (i == SCRIPT_FILE) {
			if (!valid_script_name(line))
				return false;
			strcpy(result->filename, line);
			continue;
		}
		for (j = 0; j < COUNT && choices[i][j]; j++) {
			if (!strcmp(line, choices[i][j]))
				break;
		}
		if (j == COUNT || !choices[i][j])
			return false;
		result->option[i] = j;
	}
	return seen == (1U << OPTIONS) - 1;
}

static char filebuf[1024] __attribute__((aligned(ARCH_DMA_MINALIGN)));

static bool read_sd_text(const char *name, char *data, size_t capacity)
{
	loff_t size, got;

	if (open_sd() || fs_size(name, &size) || size <= 0 ||
	    size >= (loff_t)capacity || open_sd() ||
	    fs_read(name, (ulong)data, 0, size, &got) || got != size)
		return false;
	data[size] = 0;
	return strlen(data) == size;
}

static bool read_config(const char *name)
{
	return read_sd_text(name, filebuf, sizeof(filebuf));
}

static int format_setup(const struct setup_config *edit)
{
	int i, len;

	len = sprintf(filebuf, "[Brain]\r\n");
	for (i = 0; i < SCRIPT_FILE; i++)
		len += sprintf(filebuf + len, "%s=%s\r\n", keys[i], choices[i][edit->option[i]]);
	len += sprintf(filebuf + len, "%s=%s\r\n", keys[SCRIPT_FILE], edit->filename);
	return len;
}

static bool save_config(const struct setup_config *edit)
{
	struct setup_config check;
	int len = format_setup(edit);
	loff_t got;

	return !open_sd() && !fs_write(SETUP_FILE, (ulong)filebuf, 0, len, &got) &&
	       got == len && read_config(SETUP_FILE) && parse_setup(filebuf, &check) &&
	       same_setup(&check, edit);
}

static char *boot_script;

/* With no edits, load settings before attempting the JPEG. */
static bool setup_io(const struct setup_config *edit)
{
	struct setup_config parsed;
	const char *input = env_get("stdin");
	char *saved = strdup(input ? input : "serial");
	bool ok = false;

	if (!edit)
		settings = defaults;
	if (!saved || env_set("stdin", "serial"))
		goto out;
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	if (edit) {
		ok = save_config(edit);
		goto restore;
	}
	if (read_config(SETUP_FILE) && parse_setup(filebuf, &parsed))
		settings = parsed;
	if (settings.option[SPLASH])
		ok = brain_load_logo(canvas);
	if (settings.option[STARTUP_SCRIPT] && read_config(settings.filename))
		boot_script = strdup(filebuf);
restore:
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	env_set("stdin", saved);
out:
	free(saved);
	return ok;
}

static const char *run_startup_script(void)
{
	char *script = boot_script, *rest = script, *line;
	const char *result = "Startup Script complete.";
	ulong start;

	boot_script = NULL;
	if (!settings.option[STARTUP_SCRIPT])
		return NULL;
	if (!script)
		return "Cannot read startup script.";
	ui_width = 8 + 4 * settings.option[MENU_SIZE];
	box(0, 0, W, H, INK);
	label(36, 210, "Startup Script: press any key to skip", WHITE_TEXT);
	brain_blit(canvas, 0, H);
	start = get_timer(0);
	while (get_timer(start) < 2000) {
		if (tstc()) {
			getchar();
			result = "Startup Script skipped.";
			goto out;
		}
		mdelay(5);
	}
	while ((line = strsep(&rest, "\r\n"))) {
		line = trim_value(line);
		if (!*line || *line == '#' || *line == ';')
			continue;
		if (strlen(line) >= CONFIG_SYS_CBSIZE || run_command(line, 0)) {
			result = "Startup Script stopped on error.";
			break;
		}
	}
out:
	free(script);
	return result;
}
static bool internal_setup(const struct setup_config *edit);

static const char *startup_logo(void)
{
	static bool shown;
	ulong start;
	bool loaded = false;

	if (shown)
		return NULL;
	shown = true;
	if (BRAIN_INTERNAL_BOOT)
		internal_setup(NULL);
	else
		loaded = setup_io(NULL);
	if (!settings.option[SPLASH])
		return run_startup_script();
	if (!loaded)
		paint_logo();
	if (brain_blit(canvas, 0, H)) {
		free(boot_script);
		boot_script = NULL;
		return "Display error.";
	}
	start = get_timer(0);
	while (get_timer(start) < 1500) {
		if (tstc()) {
			getchar();
			break;
		}
		mdelay(5);
	}
	return run_startup_script();
}

static const char *const fields[] = {
	"Console font", "UI font", "Start item", "Boot logo", "Startup Script", "Startup Script File"
};
static const char *const values[][COUNT] = {
	{"8x16", "12x24"},
	{"8x16", "12x24"},
	{"Windows CE", "U-Boot Command Console", "Linux", "Bare Metal"},
	{"Disabled", "Enabled"},
	{"Disabled", "Enabled"}
};

static void draw_setup(int row, const struct setup_config *edit)
{
	static const char *const grid[] = {
		"106 cols x 30 rows", "71 cols x 20 rows"
	};
	bool advanced = row >= STARTUP_SCRIPT;
	int first = advanced ? STARTUP_SCRIPT : 0;
	int end = advanced ? OPTIONS : STARTUP_SCRIPT;
	int i;

	ui_width = 8 + 4 * edit->option[MENU_SIZE];
	layout(advanced ? ADVANCED_TAB : SETUP_TAB);
	for (i = first; i < end; i++) {
		int y = ROW_Y + (i - first) * ROW_STEP;
		char buf[SCRIPT_NAME_MAX + 3];
		const char *value = i == SCRIPT_FILE ? edit->filename :
				    values[i][edit->option[i]];

		if (advanced) {
			snprintf(buf, sizeof(buf), "[%s]", value);
			value = buf;
		}
		box(30, y, SPLIT - 44, ROW_HEIGHT, row == i ? INK : PAPER);
		label(44, y + 1, fields[i], row == i ? WHITE_TEXT : INK);
		if (i == SCRIPT_FILE && strlen(value) > 14)
			label(44, y + ROW_STEP + 1, value, INK);
		else
			label(446 - ui_width * strlen(value), y + 1, value,
			      row == i ? WHITE_TEXT : INK);
	}
	if (BRAIN_INTERNAL_BOOT) {
		help_text(advanced ? "Startup script in\nBrainLILO folder.\nTrusted files only.\nAny key skips it.\n\nEnter: edit value" :
			  "Apply saves to\nBrainLILO folder:\nBRNSETUP.INI", INK);
	} else if (row == STARTUP_SCRIPT) {
		help_text("Run commands from\nSD once at boot.\nTrusted cards only.\nAny key skips it.", INK);
	} else if (row == SCRIPT_FILE) {
		help_text("Enter: edit name\nSD root only.\n\nLetters, digits,\ndot, dash and _\nMax 31 characters.\n\nDefault:\nAUTOEXEC.CMD", INK);
	} else if (row == SPLASH) {
		help_text("Show logo at boot.\n\nApply saves\nthis option to SD.\nTakes effect on\nnext startup.", INK);
	} else if (row == MENU_SIZE) {
		help_text("Resize menu text,\nhelp and key hints.\n\nApply saves to SD.", INK);
		label(488, ROW_Y + 5 * ROW_STEP, "AaBb 012345", INK);
	} else if (row == FIRST) {
		help_text("Highlight this item\nwhen opening Boot.\n\nNo automatic boot.\nApply saves to SD.", INK);
	} else {
		int w = 8 + 4 * edit->option[row];
		const char *text = "=> help   AaBb 012";

		help_text("Set the console\ncharacter size.\n\nApply saves to SD.", INK);
		label(488, ROW_Y + 5 * ROW_STEP, grid[edit->option[row]], SHADOW);
		text_cells(488, ROW_Y + 6 * ROW_STEP + 2, text, w, INK);
	}
}

static void draw_choices(int row, int pos)
{
	int i, count = row == FIRST ? COUNT : 2;
	int h = BAR + 12 + count * ROW_STEP, top = (H - h) / 2;

	int width = row == FIRST ? 22 * ui_width + 48 : 264;
	int x = (W - width) / 2;

	box(x + 4, top + 4, width, h, SHADOW);
	box(x, top, width, h, PAPER);
	frame(x, top, width, h);
	box(x, top, width, BAR, INK);
	label(427 - strlen(fields[row]) * ui_width / 2, top + 3, fields[row], WHITE_TEXT);
	for (i = 0; i < count; i++) {
		int y = top + BAR + 6 + i * ROW_STEP;

		if (i == pos)
			box(x + 6, y, width - 12, ROW_HEIGHT, INK);
		label(x + 18, y + 1, values[row][i],
		      i == pos ? WHITE_TEXT : INK);
	}
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(22, FOOT_Y + 3, "Up/Down", "Move");
	shortcut(302, FOOT_Y + 3, "Enter", "Accept");
	shortcut(602, FOOT_Y + 3, "Esc", "Cancel");
}

static void choose_value(int row, struct setup_config *edit)
{
	int pos = edit->option[row], count = row == FIRST ? COUNT : 2;

	for (;;) {
		draw_choices(row, pos);
		brain_blit(canvas, 0, H);
		switch (getchar()) {
		case 16: case 'k': case 'K':
			pos = (pos + count - 1) % count;
			break;
		case 14: case 'j': case 'J':
			pos = (pos + 1) % count;
			break;
		case '\r': case '\n':
			edit->option[row] = pos;
			return;
		case 27: case 'q': case 'Q': case 3:
			return;
		}
	}
}

static void draw_script_name(const char *name, int cursor, bool selected,
			     const char *error)
{
	int x = 127, y = (H - 5 * BAR - 32) / 2;
	int field = y + BAR + 12;

	box(x + 4, y + 4, 600, 5 * BAR + 32, SHADOW);
	box(x, y, 600, 5 * BAR + 32, PAPER);
	frame(x, y, 600, 5 * BAR + 32);
	box(x, y, 600, BAR, INK);
	label(x + 18, y + 3, fields[SCRIPT_FILE], WHITE_TEXT);
	box(x + 16, field, 568, BAR, WHITE_TEXT);
	if (selected)
		box(x + 22, field, strlen(name) * ui_width, BAR, INK);
	else
		box(x + 22 + cursor * ui_width, field + BAR - 3, ui_width, 2, INK);
	label(x + 22, field + 3, name, selected ? WHITE_TEXT : INK);
	label(x + 18, field + BAR + 4, error ? error :
	      selected ? "Type to replace, Left/Right to edit" :
			 "Left/Right: move   Backspace/Delete: erase",
	      error ? ALERT : INK);
	label(x + 18, field + 2 * BAR + 4, "Letters, digits, . - _   Max 31 characters", INK);
	label(x + 18, field + 3 * BAR + 4, "Enter: accept   Esc: cancel   Ctrl+U: clear", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(16, FOOT_Y + 3, "Left/Right", "Move");
	shortcut(326, FOOT_Y + 3, "Enter", "Accept");
	shortcut(630, FOOT_Y + 3, "Esc", "Cancel");
}

static void edit_script_name(char *filename)
{
	char name[SCRIPT_NAME_MAX + 1];
	int pos = strlen(filename);
	bool selected = true;
	const char *error = NULL;

	strcpy(name, filename);
	for (;;) {
		int key, len = strlen(name);

		draw_script_name(name, pos, selected, error);
		brain_blit(canvas, 0, H);
		key = getchar();
		error = NULL;
		switch (key) {
		case 27: case 3:
			return;
		case '\r': case '\n':
			if (!valid_script_name(name)) {
				error = "Enter a name without leading/trailing dots.";
				continue;
			}
			strcpy(filename, name);
			return;
		case 2:
			if (pos)
				pos--;
			break;
		case 6:
			if (pos < len)
				pos++;
			break;
		case 21: case '\b': case 127:
			if (selected || key == 21) {
				pos = 0;
				name[0] = 0;
			} else if (key == '\b' && pos) {
				memmove(name + pos - 1, name + pos, len - pos + 1);
				pos--;
			} else if (key == 127 && pos < len) {
				memmove(name + pos, name + pos + 1, len - pos);
			}
			break;
		default:
			if (!script_char(key)) {
				error = "Use letters, digits, . - _ only.";
				continue;
			}
			if (selected) {
				name[0] = 0;
				pos = len = 0;
			}
			if (len == SCRIPT_NAME_MAX) {
				error = "Maximum length reached.";
				continue;
			}
			memmove(name + pos + 1, name + pos, len - pos + 1);
			name[pos++] = key;
		}
		selected = false;
	}
}

static int edit_setup(int *pos, int tab)
{
	bool advanced = tab == ADVANCED_TAB;
	int first = advanced ? STARTUP_SCRIPT : 0;
	int end = advanced ? OPTIONS : STARTUP_SCRIPT;
	struct setup_config edit = settings;
	int row = first, key;
	bool reset = false;

	for (;;) {
		draw_setup(row, &edit);
		brain_blit(canvas, 0, H);
		key = getchar();
		switch (key) {
		case 16: case 'k': case 'K':
			row = row == first ? end - 1 : row - 1;
			break;
		case 14: case 'j': case 'J':
			row = row + 1 == end ? first : row + 1;
			break;
		case 2: case 6: case '\t':
			if ((reset || !same_setup(&edit, &settings)) &&
			    !(BRAIN_INTERNAL_BOOT ? internal_setup(&edit) : setup_io(&edit))) {
				draw_setup(row, &edit);
				help_text("Cannot save setup.\nCheck storage and\nBRNSETUP.INI.\n\nPress any key.", ALERT);
				brain_blit(canvas, 0, H);
				getchar();
				break;
			}
			settings = edit;
			*pos = settings.option[FIRST];
			if (advanced)
				return key == 2 ? SETUP_TAB : INFO_TAB;
			return key == 2 ? BOOT_TAB : ADVANCED_TAB;
		case '\r': case '\n':
			if (row == SCRIPT_FILE)
				edit_script_name(edit.filename);
			else
				choose_value(row, &edit);
			break;
		case 'd': case 'D':
			reset = true;
			if (advanced) {
				edit.option[STARTUP_SCRIPT] = defaults.option[STARTUP_SCRIPT];
				strcpy(edit.filename, defaults.filename);
			} else {
				memcpy(edit.option, defaults.option, STARTUP_SCRIPT * sizeof(int));
			}
			break;
		case 27: case 'q': case 'Q': case 3:
			return false;
		}
	}
}

static void clear_screen(void)
{
	video_clear();
	video_position_cursor(0, 0);
}

#include "info.h"
#include "tools_tab.h"
#include "internal_storage.h"
#ifndef BRAIN_MENU_HOST
static void jump_binary(ulong address, ulong size)
{
	flush_cache(address, ALIGN(size, CONFIG_SYS_CACHELINE_SIZE));
	cleanup_before_linux();
	((void (*)(void))address)();
	for (;;)
		;
}
#define BINARY_BASE 0x42000000UL
#endif
#include "baremetal_menu.h"

static bool read_internal_text(const char *path)
{
	loff_t size, got;

	if (fat_size(path, &size) || size <= 0 || size >= (loff_t)sizeof(filebuf) ||
	    file_fat_read_at(path, 0, filebuf, size, &got) || got != size)
		return false;
	filebuf[size] = 0;
	return strlen(filebuf) == size;
}

static bool internal_setup(const struct setup_config *edit)
{
	struct setup_config parsed;
	char path[64];
	loff_t size, written;
	int len;

	if (!edit)
		settings = defaults;
	/* Only search at boot. Revalidate the same volume before saving. */
	if (open_internal(!edit))
		return false;
	snprintf(path, sizeof(path), "%s/BrainLILO/u-boot.bin", internal.folder);
	if (fat_size(path, &size) || size <= 0)
		return false;
	snprintf(path, sizeof(path), "%s/BrainLILO/" SETUP_FILE, internal.folder);
	if (edit) {
		len = format_setup(edit);
		if (file_fat_write(path, filebuf, 0, len, &written) || written != len)
			return false;
	}
	if (!read_internal_text(path) || !parse_setup(filebuf, &parsed))
		return false;
	if (edit)
		return same_setup(&parsed, edit);
	settings = parsed;
	if (settings.option[STARTUP_SCRIPT]) {
		snprintf(path, sizeof(path), "%s/BrainLILO/%s", internal.folder, settings.filename);
		if (read_internal_text(path))
			boot_script = strdup(filebuf);
	}
	return true;
}

static int do_brainmenu(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	int pos, old = -1, tab;
	const char *message = NULL;

	canvas = malloc(W * H * sizeof(*canvas));
	if (!canvas) {
		puts("Menu buffer unavailable. Opening console.\n");
		return CMD_RET_FAILURE;
	}
	message = startup_logo();
	pos = settings.option[FIRST];
	for (;;) {
		int ch;

		if (old < 0) {
			paint_menu(pos, message);
			if (brain_blit(canvas, 0, H)) {
				free(canvas);
				puts("No 854x480 LCD. Opening console.\n");
				return CMD_RET_FAILURE;
			}
			message = NULL;
		} else if (old != pos) {
			menu_row(old, 0);
			menu_row(pos, 1);
			menu_help(pos, NULL);
			brain_blit(canvas, HELP_Y, HELP_H);
		}
		old = pos;
		ch = getchar();
		switch (ch) {
		case 16: case 'k': case 'K':
			pos = (pos + COUNT - 1) % COUNT;
			break;
		case 14: case 'j': case 'J':
			pos = (pos + 1) % COUNT;
			break;
		case 2: case 6: case '\t': case 's': case 'S': case 'i': case 'I':
			tab = ch == 2 ? TOOLS_TAB : ch == 'i' || ch == 'I' ? INFO_TAB : SETUP_TAB;
			while (tab != BOOT_TAB)
				tab = tab == INFO_TAB ? info_tab() :
				      tab == TOOLS_TAB ? tools_tab() : edit_setup(&pos, tab);
			old = -1;
			break;
		case 3: case 'q': case 'Q':
			goto console;
		case '\r': case '\n':
			if (pos == MONITOR)
				goto console;
			old = -1;
			if (pos == LINUX_BOOT) {
				message = "Linux boot is not implemented yet.";
			} else if (pos == BARE_METAL) {
				browse_programs();
			} else if (pos == WINDOWS) {
				paint_ce();
				brain_blit(canvas, 0, H);
				ch = getchar();
				if (ch == 'y' || ch == 'Y') {
					run_command("reset", 0);
					message = "Use the hardware reset button.";
				}
			}
			break;
		}
	}
console:
	free(canvas);
	canvas = NULL;
	brain_set_font(8 + settings.option[TEXT_SIZE] * 4);
	clear_screen();
	puts("U-Boot Command Console | Type brainmenu to return to the menu.\n");
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(brainmenu, 1, 0, do_brainmenu,
	   "open the Brain boot menu", "Left/Right switches tabs. Enter selects or changes.");
