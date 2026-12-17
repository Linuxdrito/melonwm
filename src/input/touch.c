#include "melonwc/input/touch.h"
#include "melonwc/common/input-event-codes.h"
#include "melonwc/common/log.h"
#include "melonwc/common/server.h"
#include "melonwc/common/util.h"
#include "melonwc/input/pointer.h"
#include "melonwc/input/seat.h"
#include "melonwc/ipc/ipc.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/misc.h"
#include "melonwc/manage/monitor.h"
#include <wayland-client-core.h>
#include <wlr/backend/libinput.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_idle_notify_v1.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_touch.h>

void handle_cursor_touch_up(struct wl_listener *listener, void *data);
void handle_cursor_touch_cancel(struct wl_listener *listener, void *data);
void handle_cursor_touch_frame(struct wl_listener *listener, void *data);
struct wlr_surface *touch_get_coords(struct wlr_touch *touch, double x,
									 double y, double *x_offset,
									 double *y_offset, Client **pc);
void touch_finish_all(void);

struct touch_point {
	int32_t touch_id;
	double x_offset;
	double y_offset;
	struct wlr_surface *surface;
	struct wl_listener surface_destroy;
	bool touch_protocol; 
	struct wl_list link;
};



static bool simulating_pointer_from_touch = false;
static int32_t pointer_touch_id = -1;


void touch_apply_monitor_mapping(struct wlr_touch *touch) {
	if (!touch)
		return;

	Monitor *target = device_target_monitor(&touch->base);
	if (!target)
		return;

	wlr_cursor_map_input_to_output(server.cursor, &touch->base,
								   target->wlr_output);
	melonwc_error(true, WLR_DEBUG, "Mapping touch %s to output %s",
				touch->base.name, target->wlr_output->name);
}

void touch_create(struct wlr_touch *touch) {
	struct libinput_device *device = NULL;

	if (wlr_input_device_is_libinput(&touch->base) &&
		(device = wlr_libinput_get_device_handle(&touch->base))) {
		if (libinput_device_config_send_events_get_modes(device))
			libinput_device_config_send_events_set_mode(
				device, config.send_events_mode);
	}
	wlr_cursor_attach_input_device(server.cursor, &touch->base);
	touch_apply_monitor_mapping(touch);
}

void handle_touch_point_surface_destroy(struct wl_listener *listener,
										void *data) {
	struct touch_point *point =
		wl_container_of(listener, point, surface_destroy);
	point->surface = NULL;
	wl_list_remove(&listener->link);
	wl_list_init(&listener->link);
}




struct wlr_surface *touch_get_coords(struct wlr_touch *touch, double x,
									 double y, double *x_offset,
									 double *y_offset, Client **pc) {
	double lx, ly, sx, sy;
	struct wlr_surface *surface = NULL;
	Client *c = NULL;

	wlr_cursor_absolute_to_layout_coords(server.cursor, &touch->base, x, y, &lx,
										 &ly);

	node_at_point(lx, ly, &surface, &c, NULL, NULL, &sx, &sy);

	*x_offset = lx - sx;
	*y_offset = ly - sy;

	if (pc)
		*pc = c;

	return surface;
}



void touch_emulate_move_absolute(struct wlr_touch *touch, double x, double y,
								 uint32_t time) {
	double lx, ly;
	wlr_cursor_absolute_to_layout_coords(server.cursor, &touch->base, x, y, &lx,
										 &ly);
	double dx = lx - server.cursor->x;
	double dy = ly - server.cursor->y;
	pointer_process_motion(time, &touch->base, dx, dy, dx, dy);
	melonwc_seat_pointer_notify_frame(server.seat);
}


void touch_emulate_button(uint32_t button, enum wl_pointer_button_state state,
						  uint32_t time) {
	struct wlr_pointer_button_event ev = {
		.button = button,
		.state = state,
		.time_msec = time,
	};
	if (!pointer_process_button_press(&ev))
		melonwc_seat_pointer_notify_button(server.seat, ev.time_msec, ev.button,
										 ev.state);
	melonwc_seat_pointer_notify_frame(server.seat);
}

void handle_cursor_touch_down(struct wl_listener *listener, void *data) {
	struct wlr_touch_down_event *event = data;
	struct touch_point *point = ecalloc(1, sizeof(*point));
	double x_offset = 0.0, y_offset = 0.0;
	Client *c = NULL;

	ipc_notify_device_event(&event->touch->base);

	
	
	if (!config.touch_enable) {
		touch_finish_all();
		return;
	}

	touch_apply_monitor_mapping(event->touch);

	wlr_idle_notifier_v1_notify_activity(server.idle_notifier, server.seat);

	point->surface = touch_get_coords(event->touch, event->x, event->y,
									  &x_offset, &y_offset, &c);
	point->touch_id = event->touch_id;
	point->x_offset = x_offset;
	point->y_offset = y_offset;
	
	
	point->touch_protocol = point->surface && wlr_surface_accepts_touch(
												  point->surface, server.seat);

	wl_list_insert(&server.touch_points, &point->link);
	int touch_point_count = wl_list_length(&server.touch_points);

	
	pointer_hide_cursor(NULL);

	if (point->touch_protocol) {
		
		
		simulating_pointer_from_touch = false;
		melonwc_seat_pointer_notify_clear_focus(server.seat);

		double lx, ly, sx, sy;
		wlr_cursor_absolute_to_layout_coords(server.cursor, &event->touch->base,
											 event->x, event->y, &lx, &ly);
		sx = lx - x_offset;
		sy = ly - y_offset;

		if (touch_point_count == 1)
			wlr_cursor_warp_absolute(server.cursor, &event->touch->base,
									 event->x, event->y);

		wl_signal_add(&point->surface->events.destroy, &point->surface_destroy);
		point->surface_destroy.notify = handle_touch_point_surface_destroy;

		melonwc_seat_touch_notify_down(server.seat, point->surface,
									 event->time_msec, event->touch_id, sx, sy);
	} else if (config.touch_enable_mouse_emulation &&
			   !simulating_pointer_from_touch) {
		
		
		simulating_pointer_from_touch = true;
		pointer_touch_id = event->touch_id;
		touch_emulate_move_absolute(event->touch, event->x, event->y,
									event->time_msec);
		touch_emulate_button(BTN_LEFT, WL_POINTER_BUTTON_STATE_PRESSED,
							 event->time_msec);
	}
	
	
}

void handle_cursor_touch_motion(struct wl_listener *listener, void *data) {
	struct wlr_touch_motion_event *event = data;
	struct touch_point *point;

	ipc_notify_device_event(&event->touch->base);

	if (!config.touch_enable) {
		touch_finish_all();
		return;
	}

	wlr_idle_notifier_v1_notify_activity(server.idle_notifier, server.seat);

	wl_list_for_each(point, &server.touch_points, link) {
		if (point->touch_id != event->touch_id)
			continue;

		if (point->touch_protocol && point->surface) {
			double lx, ly;
			wlr_cursor_absolute_to_layout_coords(server.cursor,
												 &event->touch->base, event->x,
												 event->y, &lx, &ly);
			double sx = lx - point->x_offset;
			double sy = ly - point->y_offset;

			melonwc_seat_touch_notify_motion(server.seat, event->time_msec,
										   event->touch_id, sx, sy);
		} else if (config.touch_enable_mouse_emulation &&
				   simulating_pointer_from_touch &&
				   point->touch_id == pointer_touch_id) {
			touch_emulate_move_absolute(event->touch, event->x, event->y,
										event->time_msec);
		}
		return;
	}
}

void handle_cursor_touch_up(struct wl_listener *listener, void *data) {
	struct wlr_touch_up_event *event = data;
	struct touch_point *point, *tmp;

	ipc_notify_device_event(&event->touch->base);

	if (!config.touch_enable) {
		touch_finish_all();
		return;
	}

	wlr_idle_notifier_v1_notify_activity(server.idle_notifier, server.seat);

	wl_list_for_each_safe(point, tmp, &server.touch_points, link) {
		if (point->touch_id != event->touch_id)
			continue;

		if (point->touch_protocol && point->surface) {
			melonwc_seat_touch_notify_up(server.seat, event->time_msec,
									   event->touch_id);
			wl_list_remove(&point->surface_destroy.link);
		} else if (config.touch_enable_mouse_emulation &&
				   simulating_pointer_from_touch &&
				   point->touch_id == pointer_touch_id) {
			touch_emulate_button(BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED,
								 event->time_msec);
			simulating_pointer_from_touch = false;
			pointer_touch_id = -1;
		}

		wl_list_remove(&point->link);
		free(point);
		break;
	}
}




void handle_cursor_touch_cancel(struct wl_listener *listener, void *data) {
	struct wlr_touch_cancel_event *event = data;
	struct touch_point *point, *tmp;

	ipc_notify_device_event(&event->touch->base);

	if (!config.touch_enable) {
		touch_finish_all();
		return;
	}

	wlr_idle_notifier_v1_notify_activity(server.idle_notifier, server.seat);

	wl_list_for_each_safe(point, tmp, &server.touch_points, link) {
		if (point->touch_id != event->touch_id)
			continue;

		if (point->touch_protocol && point->surface) {
			
			
			
			
			
			struct wlr_touch_point *seat_point =
				wlr_seat_touch_get_point(server.seat, event->touch_id);
			if (seat_point && seat_point->client)
				melonwc_seat_touch_notify_cancel(server.seat, seat_point->client);
			wl_list_remove(&point->surface_destroy.link);
		} else if (config.touch_enable_mouse_emulation &&
				   simulating_pointer_from_touch &&
				   point->touch_id == pointer_touch_id) {
			touch_emulate_button(BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED,
								 event->time_msec);
			simulating_pointer_from_touch = false;
			pointer_touch_id = -1;
		}

		wl_list_remove(&point->link);
		free(point);
		break;
	}
}

void handle_cursor_touch_frame(struct wl_listener *listener, void *data) {
	
	
	if (simulating_pointer_from_touch)
		melonwc_seat_pointer_notify_frame(server.seat);
	else
		melonwc_seat_touch_notify_frame(server.seat);
}



void touch_finish_all(void) {
	struct touch_point *point, *tmp;

	if (simulating_pointer_from_touch && config.touch_enable_mouse_emulation)
		touch_emulate_button(BTN_LEFT, WL_POINTER_BUTTON_STATE_RELEASED, 0);
	simulating_pointer_from_touch = false;
	pointer_touch_id = -1;

	wl_list_for_each_safe(point, tmp, &server.touch_points, link) {
		if (point->touch_protocol && point->surface)
			wl_list_remove(&point->surface_destroy.link);
		wl_list_remove(&point->link);
		free(point);
	}
}
