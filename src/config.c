#include "common.h"

struct config cfg;
struct wl_list binds;

static int parse_int(const char *s, int fallback, int lo, int hi) {
	char *end;
	long n;

	if (!s || !*s)
		return fallback;
	errno = 0;
	n = strtol(s, &end, 10);
	while (*end == ' ' || *end == '\t')
		end++;
	if (errno || *end || n < lo || n > hi)
		return fallback;
	return (int)n;
}

static uint32_t parse_mod_name(const char *s) {
	if (!strcmp(s, "alt")) return WLR_MODIFIER_ALT;
	if (!strcmp(s, "logo") || !strcmp(s, "super")) return WLR_MODIFIER_LOGO;
	if (!strcmp(s, "shift")) return WLR_MODIFIER_SHIFT;
	if (!strcmp(s, "ctrl") || !strcmp(s, "control")) return WLR_MODIFIER_CTRL;
	return 0;
}

static int is_all_digits(const char *s) {
	if (!*s) return 0;
	for (; *s; s++)
		if (*s < '0' || *s > '9')
			return 0;
	return 1;
}

static char *trim(char *s) {
	char *e;

	while (*s == ' ' || *s == '\t')
		s++;
	e = s + strlen(s);
	while (e > s && (e[-1] == ' ' || e[-1] == '\t' ||
	                 e[-1] == '\n' || e[-1] == '\r'))
		e--;
	*e = '\0';
	return s;
}

static void config_defaults(void) {
	cfg.def_w        = 800;
	cfg.def_h        = 600;
	cfg.min_w        = 100;
	cfg.min_h        = 80;
	cfg.repeat_rate  = 25;
	cfg.repeat_delay = 600;
	cfg.cursor_size  = 24;
	cfg.cursor_theme = NULL;
	cfg.wallpaper    = ".config/wall.ff";
	cfg.xkb_rules    = NULL;
	cfg.xkb_model    = NULL;
	cfg.xkb_layout   = "us,ru";
	cfg.xkb_variant  = NULL;
	cfg.xkb_options  = "grp:alt_shift_toggle";
}

static void bind_add(uint32_t mods, int is_button, uint32_t button,
                     xkb_keysym_t sym, enum bind_action action, const char *arg) {
	struct bind *b = ecalloc(1, sizeof(*b));

	b->mods = mods;
	b->is_button = is_button;
	b->button = button;
	b->sym = sym;
	b->action = action;
	b->arg = arg ? strdup(arg) : NULL;
	wl_list_insert(binds.prev, &b->link);
}

static void parse_bind(const char *value) {
	char buf[1024];
	char tokbuf[256];
	char *parts[16];
	int nparts = 0;
	char *tok, *save = NULL, *psave = NULL, *q;
	uint32_t mods = 0;
	int is_button = 0;
	uint32_t button = 0;
	xkb_keysym_t sym = XKB_KEY_NoSymbol;
	enum bind_action action;
	const char *arg = NULL;
	const char *key;

	snprintf(buf, sizeof(buf), "%s", value);

	tok = strtok_r(buf, " \t", &save);
	if (!tok) {
		wlr_log(WLR_ERROR, "bind: empty");
		return;
	}

	snprintf(tokbuf, sizeof(tokbuf), "%s", tok);
	for (q = strtok_r(tokbuf, "+", &psave); q && nparts < 16;
	     q = strtok_r(NULL, "+", &psave))
		parts[nparts++] = q;
	if (nparts == 0) {
		wlr_log(WLR_ERROR, "bind: missing key");
		return;
	}

	for (int i = 0; i < nparts - 1; i++) {
		uint32_t m = parse_mod_name(parts[i]);
		if (!m) {
			wlr_log(WLR_ERROR, "bind: unknown modifier '%s'", parts[i]);
			return;
		}
		mods |= m;
	}

	key = parts[nparts - 1];
	if (!strcmp(key, "left")) {
		is_button = 1;
		button = BTN_LEFT;
	} else if (!strcmp(key, "middle")) {
		is_button = 1;
		button = BTN_MIDDLE;
	} else if (!strcmp(key, "right")) {
		is_button = 1;
		button = BTN_RIGHT;
	} else {
		sym = xkb_keysym_from_name(key, XKB_KEYSYM_NO_FLAGS);
		if (sym != XKB_KEY_NoSymbol) {
			is_button = 0;
		} else if (is_all_digits(key)) {
			int n = parse_int(key, -1, 1, 0x2ff);
			if (n < 0) {
				wlr_log(WLR_ERROR, "bind: bad button '%s'", key);
				return;
			}
			is_button = 1;
			button = (uint32_t)n;
		} else {
			wlr_log(WLR_ERROR, "bind: unknown key '%s'", key);
			return;
		}
	}

	tok = strtok_r(NULL, " \t", &save);
	if (!tok) {
		wlr_log(WLR_ERROR, "bind: missing action");
		return;
	}

	if (!strcmp(tok, "spawn")) {
		action = ACT_SPAWN;
	} else if (!strcmp(tok, "kill")) {
		action = ACT_KILL;
	} else if (!strcmp(tok, "quit")) {
		action = ACT_QUIT;
	} else if (!strcmp(tok, "move")) {
		action = ACT_MOVE;
	} else if (!strcmp(tok, "resize")) {
		action = ACT_RESIZE;
	} else {
		wlr_log(WLR_ERROR, "bind: unknown action '%s'", tok);
		return;
	}

	if (action == ACT_SPAWN) {
		const char *rest = save;
		while (rest && (*rest == ' ' || *rest == '\t'))
			rest++;
		if (!rest || !*rest) {
			wlr_log(WLR_ERROR, "bind: spawn requires command");
			return;
		}
		arg = rest;
	}

	bind_add(mods, is_button, button, sym, action, arg);
}

static void apply_kv(const char *k, const char *v) {
	if (!strcmp(k, "def_w"))              cfg.def_w        = parse_int(v, cfg.def_w, 100, 10000);
	else if (!strcmp(k, "def_h"))         cfg.def_h        = parse_int(v, cfg.def_h, 80, 10000);
	else if (!strcmp(k, "min_w"))         cfg.min_w        = parse_int(v, cfg.min_w, 1, 10000);
	else if (!strcmp(k, "min_h"))         cfg.min_h        = parse_int(v, cfg.min_h, 1, 10000);
	else if (!strcmp(k, "repeat_rate"))   cfg.repeat_rate  = parse_int(v, cfg.repeat_rate, 0, 1000);
	else if (!strcmp(k, "repeat_delay"))  cfg.repeat_delay = parse_int(v, cfg.repeat_delay, 0, 10000);
	else if (!strcmp(k, "cursor_size"))   cfg.cursor_size  = parse_int(v, cfg.cursor_size, 1, 512);
	else if (!strcmp(k, "cursor_theme"))  cfg.cursor_theme = strdup(v);
	else if (!strcmp(k, "wallpaper"))     cfg.wallpaper    = strdup(v);
	else if (!strcmp(k, "xkb_rules"))     cfg.xkb_rules    = strdup(v);
	else if (!strcmp(k, "xkb_model"))     cfg.xkb_model    = strdup(v);
	else if (!strcmp(k, "xkb_layout"))    cfg.xkb_layout   = strdup(v);
	else if (!strcmp(k, "xkb_variant"))   cfg.xkb_variant  = strdup(v);
	else if (!strcmp(k, "xkb_options"))   cfg.xkb_options  = strdup(v);
	else wlr_log(WLR_ERROR, "config: unknown key '%s'", k);
}

static char *config_path(void) {
	static char path[4096];
	const char *xdg = getenv("XDG_CONFIG_HOME");
	const char *home = getenv("HOME");
	int n;

	if (xdg && *xdg)
		n = snprintf(path, sizeof(path), "%s/qqqwm/config", xdg);
	else if (home && *home)
		n = snprintf(path, sizeof(path), "%s/.config/qqqwm/config", home);
	else
		return NULL;
	if (n < 0 || (size_t)n >= sizeof(path))
		return NULL;
	return path;
}

void config_load(void) {
	char line[1024];
	FILE *f;
	char *path;

	config_defaults();
	wl_list_init(&binds);

	path = config_path();
	if (!path) {
		wlr_log(WLR_INFO, "config: cannot determine path, using defaults");
	} else {
		f = fopen(path, "r");
		if (!f) {
			wlr_log(WLR_INFO, "config: %s not found, using defaults", path);
		} else {
			while (fgets(line, sizeof(line), f)) {
				char *s = line, *eq, *k, *v, *hash;

				hash = strchr(s, '#');
				if (hash)
					*hash = '\0';

				s = trim(s);
				if (!*s)
					continue;

				eq = strchr(s, '=');
				if (!eq) {
					wlr_log(WLR_ERROR, "config: missing '=' in line: %s", s);
					continue;
				}
				*eq = '\0';
				k = trim(s);
				v = trim(eq + 1);
				if (!*k)
					continue;

				if (!strcmp(k, "bind"))
					parse_bind(v);
				else
					apply_kv(k, v);
			}
			fclose(f);
		}
	}

	if (wl_list_empty(&binds)) {
		parse_bind("logo+Return spawn foot");
		parse_bind("logo+q kill");
		parse_bind("logo+e quit");
		parse_bind("logo+left move");
		parse_bind("logo+right resize");
	}
}
