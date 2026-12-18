#include "melonwc/manage/wallpaper.h"
#include "melonwc/animation/common.h"
#include "melonwc/common/log.h"
#include "melonwc/common/server.h"
#include "melonwc/config/parse.h"

#include <drm_fourcc.h>
#include <fcntl.h>
#include <png.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <turbojpeg.h>
#include <unistd.h>
#include <wlr/render/allocator.h>
#include <wlr/render/drm_format_set.h>
#include <wlr/render/pass.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/render/wlr_texture.h>
#include <wlr/types/wlr_buffer.h>
#include <wlr/types/wlr_scene.h>

static struct wlr_scene_buffer *wallpaper_node;
static struct wlr_buffer *wallpaper_buffer;

static struct wlr_buffer *create_gpu_buffer(int width, int height,
											 void *pixels) {
	struct wlr_texture *texture = wlr_texture_from_pixels(
		server.renderer, DRM_FORMAT_XRGB8888, (uint32_t)width * 4, width,
		height, pixels);
	if (!texture) {
		melonwc_error(true, WLR_ERROR, "wallpaper: failed to create texture");
		return NULL;
	}
	uint64_t modifiers[] = {DRM_FORMAT_MOD_LINEAR, DRM_FORMAT_MOD_INVALID};
	struct wlr_drm_format format = {
		.format = DRM_FORMAT_XRGB8888,
		.len = 2,
		.capacity = 2,
		.modifiers = modifiers,
	};
	struct wlr_buffer *buffer = wlr_allocator_create_buffer(
		server.allocator, width, height, &format);
	if (!buffer) {
		melonwc_error(true, WLR_ERROR,
					  "wallpaper: failed to allocate GPU buffer");
		wlr_texture_destroy(texture);
		return NULL;
	}
	struct wlr_render_pass *pass = wlr_renderer_begin_buffer_pass(
		server.renderer, buffer, NULL);
	if (!pass) {
		wlr_buffer_drop(buffer);
		wlr_texture_destroy(texture);
		return NULL;
	}
	struct wlr_render_texture_options options = {
		.texture = texture,
		.src_box = {0, 0, width, height},
		.dst_box = {0, 0, width, height},
		.blend_mode = WLR_RENDER_BLEND_MODE_NONE,
	};
	wlr_render_pass_add_texture(pass, &options);
	if (!wlr_render_pass_submit(pass)) {
		wlr_buffer_drop(buffer);
		wlr_texture_destroy(texture);
		return NULL;
	}
	wlr_texture_destroy(texture);
	return buffer;
}

static tjscalingfactor pick_jpeg_scaling(int width, int height,
										  int max_width, int max_height) {
	tjscalingfactor best = TJUNSCALED;
	bool found = false;

	if (max_width <= 0 || max_height <= 0)
		return best;

	int count = 0;
	tjscalingfactor *factors = tj3GetScalingFactors(&count);
	if (!factors)
		return best;

	for (int i = 0; i < count; i++) {
		tjscalingfactor f = factors[i];
		if ((int64_t)f.num > (int64_t)f.denom)
			continue;
		if (TJSCALED(width, f) < max_width ||
			TJSCALED(height, f) < max_height)
			continue;
		if (!found ||
			(int64_t)f.num * best.denom < (int64_t)best.num * f.denom) {
			best = f;
			found = true;
		}
	}

	return found ? best : TJUNSCALED;
}

static bool load_jpeg(const char *path, int max_width, int max_height,
					  int *width, int *height, void **pixels) {
	int fd = open(path, O_RDONLY);
	if (fd < 0)
		return false;
	struct stat st;
	if (fstat(fd, &st) < 0 || st.st_size <= 0) {
		close(fd);
		return false;
	}
	void *map = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
	close(fd);
	if (map == MAP_FAILED)
		return false;

	tjhandle tj = tj3Init(TJINIT_DECOMPRESS);
	bool ok = false;
	if (!tj) {
		melonwc_error(true, WLR_ERROR, "wallpaper: tj3Init failed");
		goto out;
	}
	tj3Set(tj, TJPARAM_FASTDCT, 1);
	if (tj3DecompressHeader(tj, map, st.st_size) < 0) {
		melonwc_error(true, WLR_ERROR, "wallpaper: %s: %s", path,
					  tj3GetErrorStr(tj));
		goto out;
	}
	int w = tj3Get(tj, TJPARAM_JPEGWIDTH);
	int h = tj3Get(tj, TJPARAM_JPEGHEIGHT);
	if (w <= 0 || h <= 0 || (uint64_t)w * (uint64_t)h > UINT32_MAX / 4) {
		melonwc_error(true, WLR_ERROR, "wallpaper: invalid image size");
		goto out;
	}
	tjscalingfactor scaling = pick_jpeg_scaling(w, h, max_width, max_height);
	if (scaling.num != scaling.denom &&
		tj3SetScalingFactor(tj, scaling) < 0) {
		melonwc_error(true, WLR_ERROR, "wallpaper: %s: %s", path,
					  tj3GetErrorStr(tj));
		goto out;
	}
	int out_w = TJSCALED(w, scaling);
	int out_h = TJSCALED(h, scaling);
	if (out_w <= 0 || out_h <= 0 ||
		(uint64_t)out_w * (uint64_t)out_h > UINT32_MAX / 4) {
		melonwc_error(true, WLR_ERROR, "wallpaper: invalid image size");
		goto out;
	}
	void *data = malloc((size_t)out_w * (size_t)out_h * 4);
	if (!data) {
		melonwc_error(true, WLR_ERROR, "wallpaper: out of memory");
		goto out;
	}
	if (tj3Decompress8(tj, map, st.st_size, data, out_w * 4, TJPF_BGRX) < 0) {
		melonwc_error(true, WLR_ERROR, "wallpaper: %s: %s", path,
					  tj3GetErrorStr(tj));
		free(data);
		goto out;
	}
	*width = out_w;
	*height = out_h;
	*pixels = data;
	ok = true;
out:
	if (tj)
		tj3Destroy(tj);
	munmap(map, st.st_size);
	return ok;
}

static bool load_png(const char *path, int max_width, int max_height,
					 int *width, int *height, void **pixels) {
	(void)max_width;
	(void)max_height;
	png_image image;
	memset(&image, 0, sizeof(image));
	image.version = PNG_IMAGE_VERSION;
	if (!png_image_begin_read_from_file(&image, path)) {
		melonwc_error(true, WLR_ERROR, "wallpaper: %s: %s", path,
					  image.message);
		return false;
	}
	image.format = PNG_FORMAT_BGRA;
	size_t size = PNG_IMAGE_SIZE(image);
	if (image.width == 0 || image.height == 0 || size == 0) {
		png_image_free(&image);
		return false;
	}
	void *data = malloc(size);
	if (!data || !png_image_finish_read(&image, NULL, data, 0, NULL)) {
		melonwc_error(true, WLR_ERROR, "wallpaper: %s: %s", path,
					  image.message);
		png_image_free(&image);
		free(data);
		return false;
	}
	*width = (int)image.width;
	*height = (int)image.height;
	png_image_free(&image);
	*pixels = data;
	return true;
}

static bool load_image(const char *path, int max_width, int max_height,
					   int *width, int *height, void **pixels) {
	const char *ext = strrchr(path, '.');
	if (ext && strcasecmp(ext, ".png") == 0)
		return load_png(path, max_width, max_height, width, height, pixels);
	return load_jpeg(path, max_width, max_height, width, height, pixels);
}

void wallpaper_update_geometry(void) {
	if (!wallpaper_node || !wallpaper_buffer)
		return;
	int gw = server.scene_geometry.width;
	int gh = server.scene_geometry.height;
	if (gw <= 0 || gh <= 0) {
		wlr_scene_node_set_enabled(&wallpaper_node->node, false);
		return;
	}
	int iw = wallpaper_buffer->width;
	int ih = wallpaper_buffer->height;
	double src_ar = (double)iw / (double)ih;
	double dst_ar = (double)gw / (double)gh;
	struct wlr_fbox box = {0, 0, iw, ih};
	if (dst_ar > src_ar) {
		box.height = (double)iw / dst_ar;
		box.y = ((double)ih - box.height) / 2.0;
	} else if (dst_ar < src_ar) {
		box.width = (double)ih * dst_ar;
		box.x = ((double)iw - box.width) / 2.0;
	}
	if (box.x == 0.0 && box.y == 0.0 && box.width == iw && box.height == ih)
		wlr_scene_buffer_set_source_box(wallpaper_node, NULL);
	else
		wlr_scene_buffer_set_source_box(wallpaper_node, &box);

	wlr_scene_node_set_position(&wallpaper_node->node,
								server.scene_geometry.x,
								server.scene_geometry.y);
	wlr_scene_buffer_set_dest_size(wallpaper_node, gw, gh);
	wlr_scene_buffer_set_filter_mode(
		wallpaper_node,
		box.width == gw && box.height == gh ? WLR_SCALE_FILTER_NEAREST
											: WLR_SCALE_FILTER_BILINEAR);
	wlr_scene_node_set_enabled(&wallpaper_node->node, true);
}

void wallpaper_init(void) {
	if (!config.wallpaper || config.wallpaper[0] == '\0')
		return;
	int w, h;
	void *pixels;
	int max_w = server.scene_geometry.width;
	int max_h = server.scene_geometry.height;
	if (!load_image(config.wallpaper, max_w, max_h, &w, &h, &pixels))
		return;

	struct wlr_buffer *buffer = create_gpu_buffer(w, h, pixels);
	free(pixels);
	if (!buffer)
		return;
	wallpaper_buffer = buffer;

	wallpaper_node = wlr_scene_buffer_create(&server.scene->tree, buffer);
	if (!wallpaper_node) {
		wlr_buffer_drop(buffer);
		wallpaper_buffer = NULL;
		return;
	}
	wlr_scene_node_place_below(&wallpaper_node->node,
							   &server.layers_wrap[LyrBg]->node);

	pixman_region32_t opaque;
	pixman_region32_init_rect(&opaque, 0, 0, w, h);
	wlr_scene_buffer_set_opaque_region(wallpaper_node, &opaque);
	pixman_region32_fini(&opaque);

	wlr_scene_node_set_enabled(&wallpaper_node->node, false);
	wallpaper_update_geometry();
	request_fresh_all_monitors();
}

void wallpaper_fini(void) {
	if (wallpaper_node) {
		wlr_scene_node_destroy(&wallpaper_node->node);
		wallpaper_node = NULL;
	}
	if (wallpaper_buffer) {
		wlr_buffer_drop(wallpaper_buffer);
		wallpaper_buffer = NULL;
	}
}
