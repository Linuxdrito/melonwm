#ifndef __DRAW_TEXT_NODE_H__
#define __DRAW_TEXT_NODE_H__ 1

#include <cairo.h>
#include <pango/pango.h>
#include <pango/pangocairo.h>
#include <stdbool.h>
#include <stdint.h>

#if defined(__has_include) && __has_include(<scenefx/types/wlr_scene.h>)
#include <scenefx/types/wlr_scene.h>
#else
#include <wlr/types/wlr_scene.h>
#endif

typedef struct {
	float fg_color[4];
	float bg_color[4];
	float focus_fg_color[4];
	float focus_bg_color[4];
	float border_color[4];
	int32_t border_width;
	int32_t corner_radius;
	int32_t padding_x;
	int32_t padding_y;
	const char *font_desc;
} DecorateDrawData;

struct melonwc_text_buffer {
	struct wlr_buffer base;
	cairo_surface_t *surface;
};

struct melonwc_text_measure {
	cairo_surface_t *surface;
	cairo_t *cr;
	PangoContext *context;
	PangoLayout *layout;
	float scale;
};

typedef struct MelonwcBarDecoration {
	uint32_t type;
	bool is_tab;
	struct wlr_scene_tree *scene;
	struct wlr_scene_rect *border;
	struct wlr_scene_rect *bg;
	struct wlr_scene_buffer *scene_buffer;
	struct melonwc_text_buffer *buffer;
	void *node_data;
	struct melonwc_text_measure measure;

	float fg_color[4];
	float bg_color[4];
	float focus_fg_color[4];
	float focus_bg_color[4];
	float border_color[4];
	int32_t border_width;
	int32_t corner_radius;
	int32_t padding_x;
	int32_t padding_y;
	char *font_desc;

	int32_t target_width;
	int32_t target_height;

	char *cached_text;
	char *cached_font_desc;
	float cached_scale;
	float cached_fg_color[4];
	bool cached_focused;
	bool cached_center_secondary_line;
	int32_t cached_clip_pixel_w;
	int32_t surface_pixel_w;
	int32_t surface_pixel_h;

	bool focused;
	bool center_secondary_line;

	char *last_text;
	float last_scale;

	int32_t text_logical_w;
	int32_t text_logical_h;
	int32_t logical_width;
	int32_t logical_height;

	struct wlr_scene_buffer *close_buffer;
	struct melonwc_text_buffer *close_texture;
	bool close_enabled;
	bool close_hover;
	int32_t close_size;
	int32_t close_margin;
	float close_color[4];
	float close_hover_color[4];
	float close_x_color[4];
	int32_t close_cached_size;
	float close_cached_scale;
	bool close_cached_hover;
	bool close_cached_valid;
} MelonwcBarDecoration;

void melonwc_text_global_finish(void);

MelonwcBarDecoration *melonwc_bar_decoration_create(void *cdata, uint32_t type,
												bool is_tab,
												struct wlr_scene_tree *parent,
												DecorateDrawData data,
												int32_t width, int32_t height);
void melonwc_bar_decoration_destroy(MelonwcBarDecoration *node);
void melonwc_bar_decoration_set_size(MelonwcBarDecoration *node, int32_t width,
								   int32_t height);
void melonwc_bar_decoration_update(MelonwcBarDecoration *node, const char *text,
								 float scale);

void melonwc_bar_decoration_set_focus(MelonwcBarDecoration *node, bool focused);
void melonwc_bar_decoration_set_center_secondary_line(MelonwcBarDecoration *node,
													bool centered);

void melonwc_bar_decoration_set_colors(MelonwcBarDecoration *node,
									 const float fg[4], const float bg[4]);

void melonwc_bar_decoration_set_close(MelonwcBarDecoration *node, bool enabled,
									int32_t size, int32_t margin);
void melonwc_bar_decoration_set_close_color(MelonwcBarDecoration *node,
										  const float circle[4]);
void melonwc_bar_decoration_set_close_hover(MelonwcBarDecoration *node, bool hover);
bool melonwc_bar_decoration_close_contains(MelonwcBarDecoration *node, double lx,
										 double ly);

void melonwc_bar_decoration_apply_config(MelonwcBarDecoration *node,
									   const DecorateDrawData *data);
#endif
