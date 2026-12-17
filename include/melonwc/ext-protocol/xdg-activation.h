#ifndef __EXT_PROTOCOL_XDG_ACTIVATION_H__
#define __EXT_PROTOCOL_XDG_ACTIVATION_H__ 1

 


#include <stdbool.h>
#include <wlr/types/wlr_xdg_activation_v1.h>

 
struct melonwc_xdg_activation_token {
	struct wl_listener destroy;
	struct wlr_xdg_activation_token_v1 *wlr_token;
	bool had_focused_surface;  
	bool internal;			   
};

 
void handle_xdg_activation_token_destroy(struct wl_listener *listener,
										 void *data);
void handle_xdg_activation_new_token(struct wl_listener *listener, void *data);
 
bool xdg_activation_token_can_activate(
	struct wlr_xdg_activation_token_v1 *wlr_token);
void handle_xdg_activation_request_activate(struct wl_listener *listener,
											void *data);
void handle_xdg_activation_destroy(struct wl_listener *listener, void *data);
void xdg_activation_init();
 
const char *xdg_activation_v1_export_token(void);

#endif
