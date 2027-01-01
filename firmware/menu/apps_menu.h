/* SPDX-License-Identifier: GPL-2.0+ */
/* Included by the boot selector to share its canvas and keyboard. */
struct app_item {
	char name[9];
	unsigned int bytes;
};

static int compare_apps(const void *a, const void *b)
{
	const struct app_item *left = a, *right = b;

	return strcmp(left->name, right->name);
}

/* Only pass names accepted by the app command to the command parser. */
static bool app_name(const char *file, char *name)
{
	int i, n = strlen(file);

	if (n < 5 || n > 12 || strcasecmp(file + n - 4, ".app"))
		return false;
	for (i = 0; i < n - 4; i++) {
		char c = file[i];

		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
		if (!(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9'))
			return false;
		name[i] = c;
	}
	name[i] = 0;
	return true;
}

static int list_apps(struct app_item **items, bool emmc)
{
	struct fs_dir_stream *dir = NULL;
	struct fs_dirent *file;
	int count = 0, capacity = 0;

	if (emmc) {
		int rc = open_internal(true);

		if (rc)
			return rc;
		if (fat_opendir(internal.folder, &dir))
			return STORAGE_ERROR;
	} else if (open_sd() || !(dir = fs_opendir("/"))) {
		return STORAGE_ERROR;
	}
	for (;;) {
		struct app_item item = {0};

		if (emmc) {
			if (fat_readdir(dir, &file))
				break;
		} else if (!(file = fs_readdir(dir))) {
			break;
		}
		if (file->type != FS_DT_REG || !app_name(file->name, item.name))
			continue;
		if (count == capacity) {
			struct app_item *next;

			capacity = capacity ? capacity * 2 : 16;
			next = realloc(*items, capacity * sizeof(item));
			if (!next) {
				count = STORAGE_ERROR;
				break;
			}
			*items = next;
		}
		item.bytes = file->size;
		(*items)[count++] = item;
	}
	if (emmc)
		fat_closedir(dir);
	else
		fs_closedir(dir);
	if (count > 1)
		qsort(*items, count, sizeof(**items), compare_apps);
	return count;
}

static int scan_apps(struct app_item **items, bool emmc)
{
	const char *in;
	char *saved;
	int count;

	*items = NULL;
	if (emmc)
		return list_apps(items, true);

	/* Only SD access shares a GPIO with the keyboard matrix. */
	in = env_get("stdin");
	saved = strdup(in ? in : "serial");
	if (!saved || env_set("stdin", "serial")) {
		free(saved);
		return STORAGE_ERROR;
	}
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	count = list_apps(items, false);
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	if (env_set("stdin", saved))
		count = STORAGE_ERROR;
	free(saved);
	return count;
}

static int run_selected_app(const char *name, bool emmc)
{
	char path[32];

	if (emmc) {
		if (open_internal(false))
			return CMD_RET_FAILURE;
		snprintf(path, sizeof(path), "%s/%s.app", internal.folder, name);
		return brain_run_internal_app(path);
	}
	snprintf(path, sizeof(path), "app %s", name);
	return run_command(path, 0);
}

static void draw_apps(const struct app_item *items, int count, int pos, bool failed, bool emmc)
{
	char buf[128];
	int i, rows, first;

	layout(0);
	rows = (HELP_Y + HELP_H - ROW_Y) / ROW_STEP;
	first = pos / rows * rows;
	box(20, PANEL_Y + 2, SPLIT - 24, BAR - 2, PAPER);
	label(30, PANEL_Y + 3, emmc ? "Apps / Internal" : "Apps / SD", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(10, FOOT_Y + 3, "Up/Dn", "Move");
	shortcut(146, FOOT_Y + 3, "Left/Right", "Storage");
	shortcut(394, FOOT_Y + 3, "Enter", "Run");
	shortcut(532, FOOT_Y + 3, "R", "Refresh");
	shortcut(690, FOOT_Y + 3, "Esc", "Back");
	if (count <= 0) {
		const char *status = "No apps found";
		const char *help = emmc ? "Copy .app files to\nthe app folder on\ninternal storage." :
					 "Copy .app files to\nthe SD root.";

		if (count == NO_VOLUME) {
			status = "User volume not found";
			help = "Expected FAT16 with\nBOOK and the app\nfolder.";
		} else if (count == CANCEL_SEARCH) {
			status = "Search cancelled";
			help = "Press R to retry.";
		} else if (count < 0) {
			status = emmc ? "Cannot read internal storage" : "Cannot read SD";
			help = "Press R to retry.";
		}
		label(44, ROW_Y + 1, status, INK);
		snprintf(buf, sizeof(buf), "%s\n\nLeft/Right switches\nstorage.", help);
		help_text(buf, count < 0 ? ALERT : INK);
		return;
	}
	snprintf(buf, sizeof(buf), "%d/%d", pos + 1, count);
	label(444 - strlen(buf) * ui_width, PANEL_Y + 3, buf, INK);
	for (i = first; i < count && i < first + rows; i++) {
		int y = ROW_Y + (i - first) * ROW_STEP;

		if (i == pos)
			box(30, y, SPLIT - 44, ROW_HEIGHT, INK);
		snprintf(buf, sizeof(buf), "%s %s.app", i == pos ? ">" : " ", items[i].name);
		label(46, y + 1, buf, i == pos ? WHITE_TEXT : INK);
	}
	snprintf(buf, sizeof(buf), "%s.app\n%u bytes\n\n%s", items[pos].name,
		 items[pos].bytes, failed ? "Launch failed.\nCheck the app file." :
		 "Enter to run.\n\nExit the app to\nreturn here.");
	help_text(buf, failed ? ALERT : INK);
}

static void browse_apps(void)
{
	struct app_item *items;
	int count, pos;
	bool failed, emmc = BRAIN_INTERNAL_BOOT;

refresh:
	pos = 0;
	failed = false;
	count = scan_apps(&items, emmc);
	for (;;) {
		draw_apps(items, count, pos, failed, emmc);
		brain_blit(canvas, 0, H);
		failed = false;
		switch (getchar()) {
		case 16: case 'k': case 'K':
			if (count > 0)
				pos = (pos + count - 1) % count;
			break;
		case 14: case 'j': case 'J':
			if (count > 0)
				pos = (pos + 1) % count;
			break;
		case 2: case 6: case '\t':
			emmc = !emmc;
			free(items);
			goto refresh;
		case 'r': case 'R':
			free(items);
			goto refresh;
		case '\r': case '\n':
			if (count > 0) {
				brain_set_font(8 + settings.option[TEXT_SIZE] * 4);
				clear_screen();
				failed = run_selected_app(items[pos].name, emmc) != 0;
			}
			break;
		case 27: case 'q': case 'Q': case 3: case '\b':
			free(items);
			return;
		}
	}
}
