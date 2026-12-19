#include "common.h"

void client_move_resize(struct client *c, int x, int y, int w, int h) {
	c->x = x;
	c->y = y;
	c->w = MAX(w, cfg.min_w);
	c->h = MAX(h, cfg.min_h);
	wlr_scene_node_set_position(&c->scene->node, c->x, c->y);
	wlr_xdg_toplevel_set_size(c->xdg->toplevel, c->w, c->h);
}

struct client *top_client(void) {
	return wl_list_empty(&clients)
		? NULL
		: wl_container_of(clients.next, (struct client *)NULL, link);
}

struct client *client_at(double lx, double ly, struct wlr_surface **psurf,
						 double *sx, double *sy) {
	struct wlr_scene_node *node;
	struct wlr_scene_surface *ss;
	struct wlr_surface *root;
	struct wlr_xdg_surface *xdg;
	double nx = 0, ny = 0;

	*psurf = NULL;
	*sx = *sy = 0;

	node = wlr_scene_node_at(&scene->tree.node, lx, ly, &nx, &ny);
	if (!node || node->type != WLR_SCENE_NODE_BUFFER)
		return NULL;

	ss = wlr_scene_surface_try_from_buffer(wlr_scene_buffer_from_node(node));
	if (!ss)
		return NULL;

	root = wlr_surface_get_root_surface(ss->surface);
	xdg = wlr_xdg_surface_try_from_wlr_surface(root);
	if (!xdg || (xdg->role != WLR_XDG_SURFACE_ROLE_TOPLEVEL &&
			xdg->role != WLR_XDG_SURFACE_ROLE_POPUP))
		return NULL;

	*psurf = ss->surface;
	*sx = nx;
	*sy = ny;
	return xdg->data;
}

void focus(struct client *c, int lift) {
	struct wlr_keyboard *kb;

	if (c == focused) {
		if (!c) {
			wlr_seat_keyboard_notify_clear_focus(seat);
			return;
		}
		if (lift) {
			wlr_scene_node_raise_to_top(&c->scene->node);
			wl_list_remove(&c->link);
			wl_list_insert(&clients, &c->link);
		}
		return;
	}

	if (focused && focused->mapped)
		wlr_xdg_toplevel_set_activated(focused->xdg->toplevel, 0);
	focused = c;

	if (!c) {
		wlr_seat_keyboard_notify_clear_focus(seat);
		return;
	}

	if (lift) {
		wlr_scene_node_raise_to_top(&c->scene->node);
		wl_list_remove(&c->link);
		wl_list_insert(&clients, &c->link);
	}

	kb = wlr_seat_get_keyboard(seat);
	wlr_seat_keyboard_notify_enter(seat, c->xdg->surface,
		kb ? kb->keycodes : NULL,
		kb ? kb->num_keycodes : 0,
		kb ? &kb->modifiers : NULL);
	wlr_xdg_toplevel_set_activated(c->xdg->toplevel, 1);
}

static void xdg_unmap(struct wl_listener *l, void *data) {
	struct client *c = wl_container_of(l, c, unmap);
	bool was_focused = focused == c;
	(void)data;

	if (grab == c)
		cancel_grab();
	if (c->scene) {
		wlr_scene_node_destroy(&c->scene->node);
		c->scene = NULL;
	}
	if (c->mapped) {
		wl_list_remove(&c->link);
		c->mapped = 0;
	}
	if (was_focused)
		focus(top_client(), 1);
}

static void xdg_destroy(struct wl_listener *l, void *data) {
	struct client *c = wl_container_of(l, c, destroy);
	(void)data;

	if (c->mapped || grab == c || focused == c || c->scene)
		xdg_unmap(&c->unmap, NULL);

	wl_list_remove(&c->map.link);
	wl_list_remove(&c->unmap.link);
	wl_list_remove(&c->commit.link);
	wl_list_remove(&c->destroy.link);
	if (c->xdg)
		c->xdg->data = NULL;
	free(c);
}

static void xdg_map(struct wl_listener *l, void *data) {
	struct client *c = wl_container_of(l, c, map);
	(void)data;

	c->scene = wlr_scene_xdg_surface_create(scene_clients, c->xdg);
	c->scene->node.data = c;
	c->w = c->xdg->geometry.width ? c->xdg->geometry.width : cfg.def_w;
	c->h = c->xdg->geometry.height ? c->xdg->geometry.height : cfg.def_h;
	c->x = mon_box.x + (mon_box.width - c->w) / 2;
	c->y = mon_box.y + (mon_box.height - c->h) / 2;
	client_move_resize(c, c->x, c->y, c->w, c->h);

	c->mapped = 1;
	wl_list_insert(&clients, &c->link);
	focus(c, 1);
}

static void xdg_commit(struct wl_listener *l, void *data) {
	struct client *c = wl_container_of(l, c, commit);
	struct wlr_xdg_toplevel *tl = c->xdg->toplevel;
	(void)data;

	if (!c->xdg->initial_commit) {
		if (c->mapped && grab != c && c->xdg->geometry.width > 0 && c->xdg->geometry.height > 0) {
			c->w = c->xdg->geometry.width;
			c->h = c->xdg->geometry.height;
		}
		return;
	}

	if (c->initial_configured)
		return;

	c->initial_configured = true;
	if (tl->current.min_width > 0 || tl->current.max_width > 0 ||
		tl->current.min_height > 0 || tl->current.max_height > 0) {
		wlr_xdg_toplevel_set_size(tl, 0, 0);
	} else {
		wlr_xdg_toplevel_set_size(tl, cfg.def_w, cfg.def_h);
	}
}

void xdg_new_toplevel(struct wl_listener *l, void *data) {
	struct wlr_xdg_toplevel *tl = data;
	struct client *c = ecalloc(1, sizeof(*c));
	(void)l;

	c->xdg = tl->base;
	tl->base->data = c;
	c->map.notify = xdg_map;
	wl_signal_add(&tl->base->surface->events.map, &c->map);
	c->unmap.notify = xdg_unmap;
	wl_signal_add(&tl->base->surface->events.unmap, &c->unmap);
	c->commit.notify = xdg_commit;
	wl_signal_add(&tl->base->surface->events.commit, &c->commit);
	c->destroy.notify = xdg_destroy;
	wl_signal_add(&tl->base->events.destroy, &c->destroy);
}

static void popup_unconstrain(struct popup *p) {
	if (!p->popup->base->initialized)
		return;
	wlr_xdg_popup_unconstrain_from_box(p->popup, &mon_box);
}

static void popup_reposition(struct wl_listener *l, void *data) {
	struct popup *p = wl_container_of(l, p, reposition);
	(void)data;
	popup_unconstrain(p);
}

static void popup_commit(struct wl_listener *l, void *data) {
	struct popup *p = wl_container_of(l, p, commit);
	(void)data;
	popup_unconstrain(p);
}

static void popup_destroy(struct wl_listener *l, void *data) {
	struct popup *p = wl_container_of(l, p, destroy);
	(void)data;
	wl_list_remove(&p->reposition.link);
	wl_list_remove(&p->destroy.link);
	wl_list_remove(&p->commit.link);
	free(p);
}

void xdg_new_popup(struct wl_listener *l, void *data) {
	struct wlr_xdg_popup *popup = data;
	struct wlr_xdg_surface *parent;
	struct wlr_scene_tree *parent_tree = NULL;
	struct wlr_scene_tree *popup_tree;
	struct client *c = NULL;
	struct popup *p;
	(void)l;

	parent = wlr_xdg_surface_try_from_wlr_surface(popup->parent);
	if (!parent)
		return;

	if (parent->role == WLR_XDG_SURFACE_ROLE_TOPLEVEL) {
		c = parent->data;
		if (!c || !c->scene)
			return;
		parent_tree = c->scene;
	} else if (parent->role == WLR_XDG_SURFACE_ROLE_POPUP) {
		c = parent->data;
		parent_tree = parent->surface->data;
		if (!parent_tree)
			return;
	} else {
		return;
	}

	popup_tree = wlr_scene_xdg_surface_create(parent_tree, popup->base);
	if (!popup_tree)
		return;

	popup->base->surface->data = popup_tree;
	popup->base->data = c;

	p = ecalloc(1, sizeof(*p));
	p->popup = popup;

	p->reposition.notify = popup_reposition;
	wl_signal_add(&popup->events.reposition, &p->reposition);

	p->destroy.notify = popup_destroy;
	wl_signal_add(&popup->events.destroy, &p->destroy);

	p->commit.notify = popup_commit;
	wl_signal_add(&popup->base->surface->events.commit, &p->commit);

	popup_unconstrain(p);
}
