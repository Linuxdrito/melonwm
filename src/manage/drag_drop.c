#include "melonwc/manage/drag_drop.h"
#include "melonwc/animation/client.h"
#include "melonwc/common/scene_node.h"
#include "melonwc/common/server.h"
#include "melonwc/common/util.h"
#include "melonwc/input/pointer.h"
#include "melonwc/input/seat.h"
#include "melonwc/layout/arrange.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/misc.h"
#include "melonwc/manage/monitor.h"
#include <limits.h>
#include <math.h>
#include <scenefx/types/wlr_scene.h>
#include <stdint.h>
#include <stdlib.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_subcompositor.h>
#include <wlr/util/box.h>

static void client_drag_begin_floating(Client *c) {
	c->drag_to_tile = true;
	client_set_floating(c, 1, false);
	c->drag_tile_float_backup_geom = c->float_geom;
	c->old_stack_inner_per = 0.0f;
	c->old_master_inner_per = 0.0f;
	set_size_per(c->mon, c, false);
}

bool client_drag_begin(Client *c, double x, double y) {
	if (!c || !c->mon)
		return false;

	if (!c->isfloating)
		client_drag_begin_floating(c);

	server.grab_offset_x = (int32_t)(x - c->geom.x);
	server.grab_offset_y = (int32_t)(y - c->geom.y);
	return true;
}

static Client *client_drag_group_bar_target_at(double x, double y,
											   Client *ignore) {
	bool scene_hit = false, bar_hit = false;

	if (ignore) {
		scene_hit = melonwc_scene_node_get_ignore_hit(&ignore->scene->node);
		melonwc_scene_node_set_ignore_hit(&ignore->scene->node, true);
		if (ignore->group_bar) {
			bar_hit = melonwc_scene_node_get_ignore_hit(
				&ignore->group_bar->scene->node);
			melonwc_scene_node_set_ignore_hit(&ignore->group_bar->scene->node,
											  true);
		}
	}

	MelonwcBarDecoration *bar = NULL;
	node_at_point(x, y, NULL, NULL, NULL, &bar, NULL, NULL);

	if (ignore) {
		melonwc_scene_node_set_ignore_hit(&ignore->scene->node, scene_hit);
		if (ignore->group_bar)
			melonwc_scene_node_set_ignore_hit(&ignore->group_bar->scene->node,
											  bar_hit);
	}

	Client *owner = (bar && bar->node_data) ? (Client *)bar->node_data : NULL;
	Client *target = client_group_active(owner);
	return target != ignore ? target : NULL;
}

void client_drag_motion(Client *c, double x, double y) {
	if (!c || server.cursor_mode != CurMove)
		return;

	c->iscustomsize = 1;
	Client *target = NULL;
	if (c->drag_to_tile)
		target = client_drag_group_bar_target_at(x, y, c);
	server.drop_to_group = target != NULL;

	Client *closest = NULL;
	if (config.drag_tile_to_tile && c->drag_to_tile)
		closest = target ? target : client_drag_find_closest_tiled(c);
	else
		closest = target;

	if (closest && server.drop_client && closest != server.drop_client) {
		server.drop_client->enable_drop_area_draw = false;
		client_set_drop_area(server.drop_client);
		server.drop_client = closest;
		server.drop_client->enable_drop_area_draw = true;
		client_set_drop_area(server.drop_client);
	} else if (closest) {
		server.drop_client = closest;
		server.drop_client->enable_drop_area_draw = true;
		client_set_drop_area(server.drop_client);
	} else if (server.drop_client) {
		server.drop_client->enable_drop_area_draw = false;
		client_set_drop_area(server.drop_client);
		server.drop_client = NULL;
	}

	c->float_geom = (struct wlr_box){
		.x = (int32_t)round(x) - server.grab_offset_x,
		.y = (int32_t)round(y) - server.grab_offset_y,
		.width = c->geom.width,
		.height = c->geom.height,
	};
	resize(c, c->float_geom, (ResizeOpts){.interact = 1});
}

bool client_drag_finish_on_group(Client *c, double x, double y) {
	if (!c || server.cursor_mode != CurMove || !c->drag_to_tile)
		return false;

	Client *target = client_drag_group_bar_target_at(x, y, c);
	if (!target)
		return false;

	server.grab_client = NULL;
	server.grab_button = 0;
	server.cursor_mode = CurNormal;
	server.start_drag_window = false;
	c->drag_to_tile = false;
	if (server.drop_client) {
		server.drop_client->enable_drop_area_draw = false;
		client_set_drop_area(server.drop_client);
		server.drop_client = NULL;
	}
	client_group_join(c, target);
	melonwc_seat_pointer_clear_focus(server.seat);
	return true;
}

Client *client_drag_find_closest_tiled(Client *c) {
	Client *tc, *closest = NULL;
	long min_dist = LONG_MAX;
	Monitor *cursor_mon = monitor_at_point(server.cursor->x, server.cursor->y);

	wl_list_for_each(tc, &server.clients, link) {
		if (tc == c || !ISTILED(tc) || !VISIBLEON(tc, cursor_mon))
			continue;

		if (server.cursor->x >= tc->geom.x &&
			server.cursor->x < tc->geom.x + tc->geom.width &&
			server.cursor->y >= tc->geom.y &&
			server.cursor->y < tc->geom.y + tc->geom.height)
			return tc;

		int32_t dx =
			tc->geom.x + (int32_t)(tc->geom.width / 2) - server.cursor->x;
		int32_t dy =
			tc->geom.y + (int32_t)(tc->geom.height / 2) - server.cursor->y;
		long dist = (long)dx * dx + (long)dy * dy;
		if (dist < min_dist) {
			min_dist = dist;
			closest = tc;
		}
	}
	return closest;
}

void client_drag_place_tile_on(Client *c, Client *closest) {
	if (closest && closest->mon) {
		if (closest->drop_direction == LEFT ||
			closest->drop_direction == UP || closest->drop_direction == UNDIR)
			wl_list_safe_reinsert_prev(&closest->link, &c->link);
		else
			wl_list_safe_reinsert_next(&closest->link, &c->link);
	}
	client_set_floating(c, 0, false);
}

void client_drag_place_tile(Client *c) {
	client_drag_place_tile_on(c, client_drag_find_closest_tiled(c));
}
