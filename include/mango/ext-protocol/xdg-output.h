#ifndef __EXT_PROTOCOL_XDG_OUTPUT_H__
#define __EXT_PROTOCOL_XDG_OUTPUT_H__ 1

 
#include <stdbool.h>
#include <wayland-server-core.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/util/log.h>

#include "xdg-output-unstable-v1-protocol.h"

#define MANGO_XDG_OUTPUT_MANAGER_VERSION 3
#define MANGO_XDG_OUTPUT_DONE_DEPRECATED_SINCE_VERSION 3
#define MANGO_XDG_OUTPUT_DESCRIPTION_MUTABLE_SINCE_VERSION 3

 
struct MangoXDGOutputResource {
	struct wl_resource *resource;
	struct wl_list link;  
};

 
struct MangoXDGOutput {
	struct wl_list link;  
	struct wlr_output *wlr_output;
	 





	struct wlr_output_layout_output *layout_output;
	struct wl_listener layout_output_destroy;
	struct wl_list resources;  
	struct {
		struct wl_listener description;
	};
	 




	int32_t last_lx, last_ly, last_lw, last_lh;
	bool sent;
};

 
 
void xdg_output_get_values(struct MangoXDGOutput *output, int32_t *lx,
						   int32_t *ly, int32_t *lw, int32_t *lh);
void xdg_output_send_details(struct MangoXDGOutput *output,
							 struct wl_resource *resource);
 
bool xdg_output_logical_changed(struct MangoXDGOutput *output);
 



void xdg_output_update(struct MangoXDGOutput *output);
void handle_xdg_output_resource_destroy(struct wl_resource *resource);
void handle_xdg_output_destroy(struct wl_client *client,
							   struct wl_resource *resource);
void handle_xdg_output_manager_destroy(struct wl_client *client,
									   struct wl_resource *resource);
void handle_xdg_output_description(struct wl_listener *listener, void *data);
struct MangoXDGOutput *xdg_output_find(struct wlr_output *wlr_output);
struct MangoXDGOutput *xdg_output_create(struct wlr_output *wlr_output);
void xdg_output_destroy(struct MangoXDGOutput *output);
void handle_xdg_output_manager_get_output(struct wl_client *client,
										  struct wl_resource *manager_resource,
										  uint32_t id,
										  struct wl_resource *output_resource);
void xdg_output_manager_bind(struct wl_client *client, void *data,
							 uint32_t version, uint32_t id);
 







void xdg_output_update_all(void);
void xdg_output_init(void);

#endif
