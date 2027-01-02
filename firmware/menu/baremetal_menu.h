/* SPDX-License-Identifier: GPL-2.0+ */
/* Included by the boot selector to share its canvas and keyboard. */
#define PROGRAM_NAME_SIZE sizeof(((struct fs_dirent *)0)->name)

struct program_item {
	char name[PROGRAM_NAME_SIZE];
	unsigned int bytes;
};

static int compare_programs(const void *a, const void *b)
{
	const struct program_item *left = a, *right = b;

	return strcasecmp(left->name, right->name);
}

/* Keep the exact FAT filename, including the extension, for loading. */
static bool program_name(const char *file)
{
	size_t n = strlen(file);

	return n > 4 && !strcasecmp(file + n - 4, ".arm");
}

/* Preserve both ends so similarly named builds can be distinguished. */
static void program_label(char *out, const char *name, int cells)
{
	int n = strlen(name);
	int tail = (cells - 3) / 2;
	int head = cells - 3 - tail;

	if (n <= cells) {
		memcpy(out, name, n + 1);
		return;
	}
	memcpy(out, name, head);
	memcpy(out + head, "...", 3);
	memcpy(out + head + 3, name + n - tail, tail + 1);
}

static int list_programs(struct program_item **items, bool emmc)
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
		struct program_item item = {0};

		if (emmc) {
			if (fat_readdir(dir, &file))
				break;
		} else if (!(file = fs_readdir(dir))) {
			break;
		}
		if (file->type != FS_DT_REG || !program_name(file->name))
			continue;
		if (count == capacity) {
			struct program_item *next;

			capacity = capacity ? capacity * 2 : 16;
			next = realloc(*items, capacity * sizeof(item));
			if (!next) {
				count = STORAGE_ERROR;
				break;
			}
			*items = next;
		}
		strcpy(item.name, file->name);
		item.bytes = file->size;
		(*items)[count++] = item;
	}
	if (emmc)
		fat_closedir(dir);
	else
		fs_closedir(dir);
	if (count > 1)
		qsort(*items, count, sizeof(**items), compare_programs);
	return count;
}

#define BINARY_LIMIT (2 * 1024 * 1024)

static int read_binary(const char *path, bool emmc)
{
	loff_t size, got;

	if (emmc ? fat_size(path, &size) : (open_sd() || fs_size(path, &size)))
		return STORAGE_ERROR;
	if (size < 4 || size > BINARY_LIMIT)
		return STORAGE_ERROR;
	if (emmc) {
		if (file_fat_read_at(path, 0, (void *)BINARY_BASE, size, &got))
			return STORAGE_ERROR;
	} else if (open_sd() || fs_read(path, BINARY_BASE, 0, size, &got)) {
		return STORAGE_ERROR;
	}
	return got == size ? (int)size : STORAGE_ERROR;
}

static int sd_files(struct program_item **items, const char *path)
{
	const char *in;
	char *saved;
	int count;

	/* Only SD access shares a GPIO with the keyboard matrix. */
	in = env_get("stdin");
	saved = strdup(in ? in : "serial");
	if (!saved || env_set("stdin", "serial")) {
		free(saved);
		return STORAGE_ERROR;
	}
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	count = path ? read_binary(path, false) : list_programs(items, false);
	if (env_set("stdin", saved))
		count = STORAGE_ERROR;
	free(saved);
	return count;
}

static int scan_programs(struct program_item **items, bool emmc)
{
	*items = NULL;
	return emmc ? list_programs(items, true) : sd_files(items, NULL);
}

enum { SD_NOT_READY = -4 };

/* The board reports card-present unconditionally. Only R may probe an
 * uninitialized card or retry after an SD error, even across menu visits. */
static int refresh_programs(struct program_item **items, bool emmc, bool retry)
{
	static bool sd_failed;
	struct mmc *sd;
	int count;

	if (emmc)
		return scan_programs(items, true);
	sd = find_mmc_device(1);
	if (!sd || (!retry && (sd_failed || !sd->has_init))) {
		*items = NULL;
		return SD_NOT_READY;
	}
	count = scan_programs(items, false);
	sd_failed = count < 0;
	return count;
}

static int run_selected_program(const char *name, bool emmc)
{
	char path[sizeof(internal.folder) + PROGRAM_NAME_SIZE];
	int size;

	if (emmc) {
		if (open_internal(false))
			return CMD_RET_FAILURE;
		snprintf(path, sizeof(path), "%s/%s", internal.folder, name);
		size = read_binary(path, true);
	} else {
		size = sd_files(NULL, name);
	}
	if (size < 0)
		return CMD_RET_FAILURE;
	jump_binary(BINARY_BASE, size);
	return 0;
}

static void draw_programs(const struct program_item *items, int count, int pos, bool failed, bool emmc)
{
	char buf[160], title[21];
	int i, rows, first;

	layout(0);
	rows = (HELP_Y + HELP_H - ROW_Y) / ROW_STEP;
	first = pos / rows * rows;
	box(20, PANEL_Y + 2, SPLIT - 24, BAR - 2, PAPER);
	label(30, PANEL_Y + 3, emmc ? "Bare Metal / Internal" : "Bare Metal / SD", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(10, FOOT_Y + 3, "Up/Dn", "Move");
	shortcut(146, FOOT_Y + 3, "Left/Right", "Storage");
	shortcut(394, FOOT_Y + 3, "Enter", "Run");
	shortcut(532, FOOT_Y + 3, "R", "Refresh");
	shortcut(690, FOOT_Y + 3, "Esc", "Back");
	if (count <= 0) {
		const char *status = "No programs found";
		const char *help = emmc ? "Copy .arm files to\nthe app folder on\ninternal storage." :
					 "Copy .arm files to\nthe SD root.";

		if (count == SD_NOT_READY) {
			status = "SD not ready";
			help = "Insert an SD card.\nPress R to detect.";
		} else if (count == NO_VOLUME) {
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
		buf[0] = i == pos ? '>' : ' ';
		buf[1] = ' ';
		program_label(buf + 2, items[i].name, (SPLIT - 64) / ui_width - 2);
		label(46, y + 1, buf, i == pos ? WHITE_TEXT : INK);
	}
	program_label(title, items[pos].name, sizeof(title) - 1);
	snprintf(buf, sizeof(buf), "%s\n%u bytes\n\n%s", title,
		 items[pos].bytes, failed ? "Launch failed.\nCheck the binary." :
		 "Enter to run.\n\n" BOOT_WARNING);
	help_text(buf, failed ? ALERT : INK);
}

static void browse_programs(void)
{
	struct program_item *items;
	int count, pos;
	bool failed, retry = false, emmc = BRAIN_INTERNAL_BOOT;

refresh:
	pos = 0;
	failed = false;
	count = refresh_programs(&items, emmc, retry);
	retry = false;
	for (;;) {
		draw_programs(items, count, pos, failed, emmc);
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
			retry = true;
			free(items);
			goto refresh;
		case '\r': case '\n':
			if (count > 0) {
				failed = run_selected_program(items[pos].name, emmc) != 0;
			}
			break;
		case 27: case 'q': case 'Q': case 3: case '\b':
			free(items);
			return;
		}
	}
}
