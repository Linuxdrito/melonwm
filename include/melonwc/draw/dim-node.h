#ifndef MELONWC_DRAW_DIM_NODE_H
#define MELONWC_DRAW_DIM_NODE_H

#include <cairo.h>
#include <stdbool.h>
#include <stdint.h>
#include <wlr/types/wlr_buffer.h>

#if defined(__has_include) && __has_include(<scenefx/types/wlr_scene.h>)
#include <scenefx/types/wlr_scene.h>
#else
#include <wlr/types/wlr_scene.h>
#endif

struct melonwc_dim_buffer {
	struct wlr_buffer base;
	cairo_surface_t *surface;
};

typedef struct MelonwcDimNode {
	struct wlr_scene_buffer *scene_buffer;
	struct melonwc_dim_buffer *buffer;
	float color[4];
} MelonwcDimNode;

MelonwcDimNode *melonwc_dim_node_create(struct wlr_scene_tree *parent,
									const float color[4]);
void melonwc_dim_node_destroy(MelonwcDimNode *node);

void melonwc_dim_node_set_color(MelonwcDimNode *node, const float color[4]);
void melonwc_dim_node_set_radius(MelonwcDimNode *node, int32_t radius);
void melonwc_dim_node_set_box(MelonwcDimNode *node, int32_t x, int32_t y,
							int32_t width, int32_t height);
void melonwc_dim_node_set_enabled(MelonwcDimNode *node, bool enabled);

#endif
