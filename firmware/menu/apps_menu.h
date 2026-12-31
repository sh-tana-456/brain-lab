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

static int scan_apps(struct app_item **items)
{
	struct fs_dir_stream *dir = NULL;
	struct fs_dirent *file;
	const char *in = env_get("stdin");
	char *saved = strdup(in ? in : "serial");
	int count = -1, capacity = 0;

	*items = NULL;
	if (!saved || env_set("stdin", "serial"))
		goto out;
	/* The SD and the keyboard matrix share a GPIO. */
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	if (open_sd() || !(dir = fs_opendir("/")))
		goto restore;
	count = 0;
	while ((file = fs_readdir(dir))) {
		struct app_item item = {0};

		if (file->type != FS_DT_REG || !app_name(file->name, item.name))
			continue;
		if (count == capacity) {
			struct app_item *next;

			capacity = capacity ? capacity * 2 : 16;
			next = realloc(*items, capacity * sizeof(item));
			if (!next) {
				count = -1;
				break;
			}
			*items = next;
		}
		item.bytes = file->size;
		(*items)[count++] = item;
	}
	fs_closedir(dir);
restore:
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	if (env_set("stdin", saved))
		count = -1;
out:
	free(saved);
	if (count > 1)
		qsort(*items, count, sizeof(**items), compare_apps);
	return count;
}

static void draw_apps(const struct app_item *items, int count, int pos, bool failed)
{
	char buf[128];
	int i, rows, first;

	layout(0);
	rows = (HELP_Y + HELP_H - ROW_Y) / ROW_STEP;
	first = pos / rows * rows;
	box(20, PANEL_Y + 2, SPLIT - 24, BAR - 2, PAPER);
	label(30, PANEL_Y + 3, "Boot / Apps", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(16, FOOT_Y + 3, "Up/Dn", "Move");
	shortcut(220, FOOT_Y + 3, "Enter", "Run");
	shortcut(424, FOOT_Y + 3, "R", "Refresh");
	shortcut(628, FOOT_Y + 3, "Esc", "Back");
	if (count <= 0) {
		label(44, ROW_Y + 1, count ? "Cannot read SD" : "No apps found", INK);
		help_text(count ? "Check the boot SD.\nPress R to retry." :
			  "Copy .app files to\nthe SD root.\n\nUse 1-8 letters or\ndigits for names.",
			  count ? ALERT : INK);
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
	bool failed;
	char cmd[16];

refresh:
	pos = 0;
	failed = false;
	count = scan_apps(&items);
	for (;;) {
		draw_apps(items, count, pos, failed);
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
		case 'r': case 'R':
			free(items);
			goto refresh;
		case '\r': case '\n':
			if (count > 0) {
				snprintf(cmd, sizeof(cmd), "app %s", items[pos].name);
				brain_set_font(8 + settings[TEXT_SIZE] * 4);
				clear_screen();
				failed = run_command(cmd, 0) != 0;
			}
			break;
		case 27: case 'q': case 'Q': case 3: case '\b':
			free(items);
			return;
		}
	}
}
