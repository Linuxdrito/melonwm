#include "melonwc/ext-protocol/xdg-output.h"
#include "melonwc/common/server.h"
#include "melonwc/config/parse.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/monitor.h"

static struct wl_global *xdg_output_global;
static struct wl_list xdg_outputs;
static const struct zxdg_output_v1_interface xdg_output_impl;
static const struct zxdg_output_manager_v1_interface xdg_output_manager_impl;

 
void xdg_output_get_values(struct MelonwcXDGOutput *output, int32_t *lx,
						   int32_t *ly, int32_t *lw, int32_t *lh) {
	int32_t x = 0, y = 0;
	Monitor *m = output->wlr_output->data;
	if (m) {
		x = m->m.x;
		y = m->m.y;
	}

	float scale =
		output->wlr_output->scale > 0.f ? output->wlr_output->scale : 1.f;

	 








	int32_t tw, th;

	wlr_output_transformed_resolution(output->wlr_output, &tw, &th);

	*lx = x;
	*ly = y;
	*lw = (int32_t)roundf(tw / scale);
	*lh = (int32_t)roundf(th / scale);
}
void xdg_output_send_details(struct MelonwcXDGOutput *output,
							 struct wl_resource *resource) {
	int32_t lx, ly, lw, lh;
	xdg_output_get_values(output, &lx, &ly, &lw, &lh);

	zxdg_output_v1_send_logical_position(resource, lx, ly);
	zxdg_output_v1_send_logical_size(resource, lw, lh);

	if (wl_resource_get_version(resource) <
		MELONWC_XDG_OUTPUT_DONE_DEPRECATED_SINCE_VERSION)
		zxdg_output_v1_send_done(resource);

	output->last_lx = lx;
	output->last_ly = ly;
	output->last_lw = lw;
	output->last_lh = lh;
	output->sent = true;
}
 
bool xdg_output_logical_changed(struct MelonwcXDGOutput *output) {
	int32_t lx, ly, lw, lh;
	xdg_output_get_values(output, &lx, &ly, &lw, &lh);

	 



	if (!output->sent)
		return false;

	return output->last_lx != lx || output->last_ly != ly ||
		   output->last_lw != lw || output->last_lh != lh;
}

 



void xdg_output_update(struct MelonwcXDGOutput *output) {
	if (!xdg_output_logical_changed(output))
		return;
	struct MelonwcXDGOutputResource *res;
	wl_list_for_each(res, &output->resources, link) {
		xdg_output_send_details(output, res->resource);
	}
}

void handle_xdg_output_resource_destroy(struct wl_resource *resource) {
	struct MelonwcXDGOutputResource *res = wl_resource_get_user_data(resource);
	if (!res)
		return;
	wl_list_remove(&res->link);
	free(res);
}
void handle_xdg_output_destroy(struct wl_client *client,
							   struct wl_resource *resource) {
	wl_resource_destroy(resource);
}

void handle_xdg_output_manager_destroy(struct wl_client *client,
									   struct wl_resource *resource) {
	wl_resource_destroy(resource);
}

 
void handle_xdg_output_description(struct wl_listener *listener, void *data) {
	struct MelonwcXDGOutput *output =
		wl_container_of(listener, output, description);
	struct wlr_output *wlr_output = output->wlr_output;
	if (!wlr_output->description)
		return;

	struct MelonwcXDGOutputResource *res;
	wl_list_for_each(res, &output->resources, link) {
		if (wl_resource_get_version(res->resource) >=
			MELONWC_XDG_OUTPUT_DESCRIPTION_MUTABLE_SINCE_VERSION)
			zxdg_output_v1_send_description(res->resource,
											wlr_output->description);
	}
}
struct MelonwcXDGOutput *xdg_output_find(struct wlr_output *wlr_output) {
	struct MelonwcXDGOutput *output;
	wl_list_for_each(output, &xdg_outputs, link) {
		if (output->wlr_output == wlr_output)
			return output;
	}
	return NULL;
}

 







static void
handle_xdg_output_layout_output_destroy(struct wl_listener *listener,
										void *data) {
	struct MelonwcXDGOutput *output =
		wl_container_of(listener, output, layout_output_destroy);
	 
	wl_list_remove(&output->layout_output_destroy.link);
	output->layout_output = NULL;
	xdg_output_destroy(output);
}

struct MelonwcXDGOutput *xdg_output_create(struct wlr_output *wlr_output) {
	struct MelonwcXDGOutput *output = calloc(1, sizeof(*output));
	if (!output)
		return NULL;
	output->wlr_output = wlr_output;
	wl_list_init(&output->resources);
	output->description.notify = handle_xdg_output_description;
	wl_signal_add(&wlr_output->events.description, &output->description);
	wl_list_insert(&xdg_outputs, &output->link);

	output->layout_output =
		wlr_output_layout_get(server.output_layout, wlr_output);
	if (output->layout_output) {
		output->layout_output_destroy.notify =
			handle_xdg_output_layout_output_destroy;
		wl_signal_add(&output->layout_output->events.destroy,
					  &output->layout_output_destroy);
	}
	return output;
}

void xdg_output_destroy(struct MelonwcXDGOutput *output) {
	 





	struct MelonwcXDGOutputResource *res, *tmp;
	wl_list_for_each_safe(res, tmp, &output->resources, link) {
		wl_resource_set_user_data(res->resource, NULL);
		wl_list_remove(&res->link);
		free(res);
	}
	if (output->layout_output)
		wl_list_remove(&output->layout_output_destroy.link);
	wl_list_remove(&output->description.link);
	wl_list_remove(&output->link);
	free(output);
}
void handle_xdg_output_manager_get_output(struct wl_client *client,
										  struct wl_resource *manager_resource,
										  uint32_t id,
										  struct wl_resource *output_resource) {
	struct wlr_output *wlr_output = wlr_output_from_resource(output_resource);

	struct wl_resource *resource =
		wl_resource_create(client, &zxdg_output_v1_interface,
						   wl_resource_get_version(manager_resource), id);
	if (!resource) {
		wl_client_post_no_memory(client);
		return;
	}

	 
	if (!wlr_output) {
		wl_resource_set_implementation(resource, &xdg_output_impl, NULL,
									   handle_xdg_output_resource_destroy);
		return;
	}

	struct MelonwcXDGOutput *output = xdg_output_find(wlr_output);
	if (!output)
		output = xdg_output_create(wlr_output);
	if (!output) {
		wl_client_post_no_memory(client);
		wl_resource_destroy(resource);
		return;
	}

	struct MelonwcXDGOutputResource *res = calloc(1, sizeof(*res));
	if (!res) {
		wl_client_post_no_memory(client);
		wl_resource_destroy(resource);
		return;
	}
	res->resource = resource;
	wl_list_insert(&output->resources, &res->link);
	wl_resource_set_implementation(resource, &xdg_output_impl, res,
								   handle_xdg_output_resource_destroy);

	uint32_t version = wl_resource_get_version(resource);
	if (version >= ZXDG_OUTPUT_V1_NAME_SINCE_VERSION && wlr_output->name)
		zxdg_output_v1_send_name(resource, wlr_output->name);
	if (version >= ZXDG_OUTPUT_V1_DESCRIPTION_SINCE_VERSION &&
		wlr_output->description)
		zxdg_output_v1_send_description(resource, wlr_output->description);

	xdg_output_send_details(output, resource);

	if (wl_resource_get_version(output_resource) >=
			WL_OUTPUT_DONE_SINCE_VERSION &&
		version >= MELONWC_XDG_OUTPUT_DONE_DEPRECATED_SINCE_VERSION)
		wl_output_send_done(output_resource);
}
void xdg_output_manager_bind(struct wl_client *client, void *data,
							 uint32_t version, uint32_t id) {
	struct wl_resource *resource = wl_resource_create(
		client, &zxdg_output_manager_v1_interface, version, id);
	if (!resource) {
		wl_client_post_no_memory(client);
		return;
	}
	wl_resource_set_implementation(resource, &xdg_output_manager_impl, NULL,
								   NULL);
}
 





void xdg_output_update_all(void) {
	struct MelonwcXDGOutput *output, *tmp;
	wl_list_for_each_safe(output, tmp, &xdg_outputs, link) {
		bool logical_changed = xdg_output_logical_changed(output);

		xdg_output_update(output);

		if (logical_changed) {
			wlr_output_schedule_done(output->wlr_output);
		}
	}
}
void xdg_output_init(void) {
	wl_list_init(&xdg_outputs);
	xdg_output_global = wl_global_create(
		server.display, &zxdg_output_manager_v1_interface,
		MELONWC_XDG_OUTPUT_MANAGER_VERSION, NULL, xdg_output_manager_bind);
	if (!xdg_output_global)
		wlr_log(WLR_ERROR, "failed to create zxdg_output_manager_v1 global");
}

static struct wl_global *xdg_output_global;
static struct wl_list xdg_outputs;

static const struct zxdg_output_v1_interface xdg_output_impl = {
	.destroy = handle_xdg_output_destroy,
};

static const struct zxdg_output_manager_v1_interface xdg_output_manager_impl = {
	.destroy = handle_xdg_output_manager_destroy,
	.get_xdg_output = handle_xdg_output_manager_get_output,
};
