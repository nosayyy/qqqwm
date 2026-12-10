#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <errno.h>

#include <libinput.h>
#include <wayland-server-core.h>
#include <xkbcommon/xkbcommon.h>
#include <linux/input-event-codes.h>

#include <wlr/backend.h>
#include <wlr/backend/libinput.h>
#include <wlr/interfaces/wlr_buffer.h>
#include <wlr/types/wlr_buffer.h>
#include <wlr/types/wlr_drm.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/types/wlr_keyboard_group.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/types/wlr_data_device.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/types/wlr_linux_dmabuf_v1.h>
#include <wlr/types/wlr_primary_selection.h>
#include <wlr/util/log.h>

#include "xdg-shell-protocol.h"

enum cursor_mode { CUR_NORMAL, CUR_MOVE, CUR_RESIZE };
enum bind_action { ACT_SPAWN, ACT_KILL, ACT_QUIT, ACT_MOVE, ACT_RESIZE };

typedef union {
	int i;
	uint32_t ui;
	float f;
	const void *v;
} Arg;

struct client {
	struct wlr_xdg_surface *xdg;
	struct wlr_scene_tree *scene;
	struct wl_list link;
	int mapped;
	int x, y, w, h;
	bool initial_configured;
	struct wl_listener map, unmap, commit, destroy;
};

struct bind {
	uint32_t mods;
	int is_button;
	uint32_t button;
	xkb_keysym_t sym;
	enum bind_action action;
	char *arg;
	struct wl_list link;
};

struct config {
	int def_w;
	int def_h;
	int min_w;
	int min_h;
	int repeat_rate;
	int repeat_delay;
	int cursor_size;
	const char *cursor_theme;
	const char *wallpaper;
	const char *xkb_rules;
	const char *xkb_model;
	const char *xkb_layout;
	const char *xkb_variant;
	const char *xkb_options;
};

struct pointer_dev {
	struct wlr_input_device *dev;
	struct wl_listener destroy;
};

struct wall_buffer {
	struct wlr_buffer base;
	uint32_t *px;
};

struct popup {
	struct wlr_xdg_popup *popup;
	struct wl_listener reposition;
	struct wl_listener destroy;
	struct wl_listener commit;
};

extern struct wl_display *dpy;
extern struct wlr_renderer *drw;
extern struct wlr_allocator *alloc;
extern struct wlr_scene *scene;
extern struct wlr_scene_tree *scene_clients;
extern struct wlr_scene_output_layout *scene_layout;
extern struct wlr_output_layout *layout;
extern struct wlr_box mon_box;
extern struct wlr_seat *seat;
extern struct wlr_cursor *cursor;
extern struct wlr_xcursor_manager *cursor_mgr;
extern struct wlr_keyboard_group *kb_group;
extern struct wl_list clients;
extern struct wl_list binds;
extern struct client *focused;
extern struct client *grab;
extern struct config cfg;

void config_load(void);

void die(const char *fmt, ...);
void *ecalloc(size_t n, size_t s);
void spawn(const Arg *arg);

struct client *top_client(void);
void client_move_resize(struct client *c, int x, int y, int w, int h);
struct client *client_at(double lx, double ly, struct wlr_surface **psurf, double *sx, double *sy);
void focus(struct client *c, int lift);
void xdg_new_toplevel(struct wl_listener *l, void *data);
void xdg_new_popup(struct wl_listener *l, void *data);

void output_new(struct wl_listener *l, void *data);

void input_new(struct wl_listener *l, void *data);
void keyboard_key(struct wl_listener *l, void *data);
void keyboard_modifiers(struct wl_listener *l, void *data);
void pointer_motion_relative(struct wl_listener *l, void *data);
void pointer_motion_absolute(struct wl_listener *l, void *data);
void pointer_button(struct wl_listener *l, void *data);
void pointer_axis(struct wl_listener *l, void *data);
void pointer_frame(struct wl_listener *l, void *data);
void pointer_request_cursor(struct wl_listener *l, void *data);
void seat_request_set_selection(struct wl_listener *l, void *data);
void seat_request_set_primary_selection(struct wl_listener *l, void *data);
void cancel_grab(void);
void killclient(const Arg *arg);
void quit(const Arg *arg);
void move_mouse(const Arg *arg);
void resize_mouse(const Arg *arg);

#define CLEANMASK(m) ((m) & ~(WLR_MODIFIER_CAPS | WLR_MODIFIER_MOD2))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define UNUSED __attribute__((unused))

#endif
