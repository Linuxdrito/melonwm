#ifndef __MANGO_COMMON_SCENE_NODE_H__
#define __MANGO_COMMON_SCENE_NODE_H__ 1

#include <stdbool.h>
#include <stdint.h>
#include <wayland-server-core.h>

struct wlr_scene_node;

 
typedef struct MangoSceneNode {
	uint32_t type;  
	void *owner;    
	bool ignore_hit;
	struct wl_listener destroy;
} MangoSceneNode;

 
MangoSceneNode *mango_scene_node_set(struct wlr_scene_node *node, uint32_t type,
									 void *owner);

 

MangoSceneNode *mango_scene_node_find(struct wlr_scene_node *node);

 

void mango_scene_node_set_ignore_hit(struct wlr_scene_node *node,
									 bool ignore_hit);

 
bool mango_scene_node_get_ignore_hit(struct wlr_scene_node *node);

 




struct wlr_scene_node *mango_scene_node_at(struct wlr_scene_node *node,
										   double lx, double ly, double *nx,
										   double *ny);

#endif
