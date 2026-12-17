#ifndef __MANAGE_DRAG_DROP_H__
#define __MANAGE_DRAG_DROP_H__ 1

#include "melonwc/common/types.h"
#include <stdbool.h>

bool client_drag_begin(Client *c, double x, double y);
void client_drag_motion(Client *c, double x, double y);
bool client_drag_finish_on_group(Client *c, double x, double y);

Client *client_drag_find_closest_tiled(Client *c);
void client_drag_place_tile(Client *c);
void client_drag_place_tile_on(Client *c, Client *target);

#endif
