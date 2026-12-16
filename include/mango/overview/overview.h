#ifndef __OVERVIEW_OVERVIEW_H__
#define __OVERVIEW_OVERVIEW_H__ 1

#include "mango/common/types.h"
#include "mango/dispatch/bind.h"
#include <scenefx/types/fx/clipped_region.h>
#include <stdbool.h>
#include <stdint.h>

bool mango_overview_blocks_client_input_on(const Monitor *m);
void mango_overview_input_barrier_begin(Monitor *m);
void mango_overview_input_barrier_end(Monitor *m);







uint32_t want_restore_fullscreen(Client *target_client);


void handle_overview_card_surface_commit(struct wl_listener *listener,
										 void *data);

void handle_overview_card_surface_destroy(struct wl_listener *listener,
										  void *data);

void overview_card_surface_add(struct wlr_surface *surface, int sx, int sy,
							   void *data);


void overview_layout_card(Client *c);

void overview_update_jump_label(Client *c);


void overview_destroy_card(Client *c);


void overview_card_set_corner_radii(Client *c, struct fx_corner_radii corners);


void overview_backup_surface(Client *c);


void overview_backup(Client *c);


void overview_restore(Client *c, const Arg *arg);

#endif
