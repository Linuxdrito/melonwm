#include "mango/config/parse.h"
#include "mango/config/preset.h"

#include <libinput.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wlr/types/wlr_keyboard.h>
#include <wlr/util/log.h>
#include <xkbcommon/xkbcommon.h>

#include "mango/common/input-event-codes.h"
#include "mango/common/log.h"
#include "mango/common/server.h"
#include "mango/common/util.h"
#include "mango/dispatch/bind.h"
#include "mango/input/pointer.h"
#include "mango/manage/client.h"

const char default_jump_labels[] = "HJKLASDFGQWERTYUIOPZXCVBNM";


#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
#include "../../config.def.h"
#pragma GCC diagnostic pop


static void resolve_keybinding_layout(struct xkb_keymap *keymap,
									  KeyBinding *binding) {
	if (binding->keysymcode.keysym == XKB_KEY_NoSymbol)
		return;

	if (binding->keysymcode.type != KEY_TYPE_CODE &&
		!binding->keysymcode.unresolved)
		return;

	MultiKeycode keycode = {0};

	if (find_keycodes_for_keysym(keymap, binding->keysymcode.keysym, &keycode) >
		0) {
		binding->keysymcode.keycode = keycode;
		binding->keysymcode.type = KEY_TYPE_CODE;
		binding->keysymcode.unresolved = false;
		return;
	}

	if (!binding->keysymcode.unresolved)
		return;

	char name[64] = {0};

	xkb_keysym_get_name(binding->keysymcode.keysym, name, sizeof(name));
	mango_error(false, WLR_ERROR,
				"Key '\033[1m\033[31m%s\033[0m' has no keycode in the "
				"configured layouts; it is matched by keysym, which depends "
				"on the active layout\n",
				name);
}

static void normalize_binding_mode(char mode[28], bool *iscommonmode,
								   bool *isdefaultmode) {
	if (mode[0] == '\0') {
		strcpy(mode, "default");
	}
	if (strcmp(mode, "common") == 0) {
		*iscommonmode = true;
		*isdefaultmode = false;
	} else if (strcmp(mode, "default") == 0) {
		*isdefaultmode = true;
		*iscommonmode = false;
	} else {
		*isdefaultmode = false;
		*iscommonmode = false;
	}
}

void config_init(void) {
	config.xkb_rules.layout = config.xkb_rules_layout;
	config.xkb_rules.variant = config.xkb_rules_variant;
	config.xkb_rules.options = config.xkb_rules_options;
	config.xkb_rules.rules = config.xkb_rules_rules;
	config.xkb_rules.model = config.xkb_rules_model;
	strcpy(config.keymode, "default");

	create_config_keymap();

	if (config.keymap != NULL) {
		xkb_keymap_unref(config.keymap);
		config.keymap = NULL;
	}

	if (config.ctx != NULL) {
		config.keymap = xkb_keymap_new_from_names(
			config.ctx, &config.xkb_rules, XKB_KEYMAP_COMPILE_NO_FLAGS);
	}

	if (config.keymap == NULL) {
		mango_error(false, WLR_ERROR,
					"Invalid xkb_rules_* layout; key names are resolved with "
					"the us layout\n");

		if (config.ctx != NULL) {
			config.keymap = xkb_keymap_new_from_names(
				config.ctx, &xkb_fallback_rules, XKB_KEYMAP_COMPILE_NO_FLAGS);
		}
	}

	for (int32_t i = 0; i < config.key_bindings_count; i++) {
		KeyBinding *b = &config.key_bindings[i];
		normalize_binding_mode(b->mode, &b->iscommonmode, &b->isdefaultmode);
		resolve_keybinding_layout(config.keymap, b);
	}

	for (int32_t i = 0; i < config.mouse_bindings_count; i++) {
		MouseBinding *b = &config.mouse_bindings[i];
		normalize_binding_mode(b->mode, &b->iscommonmode, &b->isdefaultmode);
	}

	for (int32_t i = 0; i < config.axis_bindings_count; i++) {
		AxisBinding *b = &config.axis_bindings[i];
		normalize_binding_mode(b->mode, &b->iscommonmode, &b->isdefaultmode);
	}

	for (int32_t i = 0; i < config.switch_bindings_count; i++) {
		SwitchBinding *b = &config.switch_bindings[i];
		normalize_binding_mode(b->mode, &b->iscommonmode, &b->isdefaultmode);
	}

	for (int32_t i = 0; i < config.gesture_bindings_count; i++) {
		GestureBinding *b = &config.gesture_bindings[i];
		normalize_binding_mode(b->mode, &b->iscommonmode, &b->isdefaultmode);
	}

	for (int32_t i = 0; i < config.window_rules_count; i++) {
		ConfigWinRule *rule = &config.window_rules[i];

		if (rule->globalkeybinding.mod != 0) {
			resolve_keybinding_layout(config.keymap,
									  &rule->globalkeybinding);
		}
	}

	override_config();
}

void override_config(void) {
	config.animations = CLAMP_INT(config.animations, 0, 1);
	config.layer_animations = CLAMP_INT(config.layer_animations, 0, 1);
	config.tag_animation_direction =
		CLAMP_INT(config.tag_animation_direction, 0, 1);
	config.animation_fade_in = CLAMP_INT(config.animation_fade_in, 0, 1);
	config.animation_fade_out = CLAMP_INT(config.animation_fade_out, 0, 1);
	config.zoom_initial_ratio =
		CLAMP_FLOAT(config.zoom_initial_ratio, 0.1f, 1.0f);
	config.zoom_end_ratio = CLAMP_FLOAT(config.zoom_end_ratio, 0.1f, 1.0f);
	config.fadein_begin_opacity =
		CLAMP_FLOAT(config.fadein_begin_opacity, 0.0f, 1.0f);
	config.fadeout_begin_opacity =
		CLAMP_FLOAT(config.fadeout_begin_opacity, 0.0f, 1.0f);
	config.animation_duration_move =
		CLAMP_INT(config.animation_duration_move, 0, 50000);
	config.animation_duration_open =
		CLAMP_INT(config.animation_duration_open, 0, 50000);
	config.animation_duration_tag =
		CLAMP_INT(config.animation_duration_tag, 0, 50000);
	config.animation_duration_close =
		CLAMP_INT(config.animation_duration_close, 0, 50000);
	config.animation_duration_focus =
		CLAMP_INT(config.animation_duration_focus, 0, 50000);
	config.animation_duration_wsov_open =
		CLAMP_INT(config.animation_duration_wsov_open, 1, 50000);
	config.animation_duration_wsov_close =
		CLAMP_INT(config.animation_duration_wsov_close, 1, 50000);
	config.animation_duration_wsov_move =
		CLAMP_INT(config.animation_duration_wsov_move, 1, 50000);
	config.scroller_default_proportion =
		CLAMP_FLOAT(config.scroller_default_proportion, 0.1f, 1.0f);
	config.scroller_default_proportion_single =
		CLAMP_FLOAT(config.scroller_default_proportion_single, 0.1f, 1.0f);
	config.scroller_ignore_proportion_single =
		CLAMP_INT(config.scroller_ignore_proportion_single, 0, 1);
	config.scroller_focus_center =
		CLAMP_INT(config.scroller_focus_center, 0, 1);
	config.scroller_prefer_center =
		CLAMP_INT(config.scroller_prefer_center, 0, 1);
	config.scroller_prefer_overspread =
		CLAMP_INT(config.scroller_prefer_overspread, 0, 1);
	config.edge_scroller_pointer_focus =
		CLAMP_INT(config.edge_scroller_pointer_focus, 0, 1);
	config.edge_scroller_focus_allow_speed =
		CLAMP_FLOAT(config.edge_scroller_focus_allow_speed, 0.0f, 1000.0f);
	config.scroller_structs = CLAMP_INT(config.scroller_structs, 0, 1000);
	config.default_mfact = CLAMP_FLOAT(config.default_mfact, 0.1f, 0.9f);
	config.default_nmaster = CLAMP_INT(config.default_nmaster, 1, 1000);
	config.tag_num = CLAMP_INT(config.tag_num, 1, tag_num_MAX);
	config.tag_gather = CLAMP_INT(config.tag_gather, 0, 1);
	config.center_master_overspread =
		CLAMP_INT(config.center_master_overspread, 0, 1);
	config.center_when_single_stack =
		CLAMP_INT(config.center_when_single_stack, 0, 1);
	config.new_is_master = CLAMP_INT(config.new_is_master, 0, 1);
	config.dwindle_vsplit = CLAMP_INT(config.dwindle_vsplit, 0, 2);
	config.dwindle_hsplit = CLAMP_INT(config.dwindle_hsplit, 0, 2);
	config.dwindle_preserve_split =
		CLAMP_INT(config.dwindle_preserve_split, 0, 1);
	config.dwindle_smart_split = CLAMP_INT(config.dwindle_smart_split, 0, 1);
	config.dwindle_drop_simple_split =
		CLAMP_INT(config.dwindle_drop_simple_split, 0, 1);
	config.dwindle_manual_split = CLAMP_INT(config.dwindle_manual_split, 0, 1);
	config.dwindle_split_ratio =
		CLAMP_FLOAT(config.dwindle_split_ratio, 0.05f, 0.95f);
	config.hotarea_size = CLAMP_INT(config.hotarea_size, 1, 1000);
	config.hotarea_corner = CLAMP_INT(config.hotarea_corner, 0, 3);
	config.enable_hotarea = CLAMP_INT(config.enable_hotarea, 0, 1);
	config.hotarea_disable_on_fullscreen =
		CLAMP_INT(config.hotarea_disable_on_fullscreen, 0, 1);
	config.overviewgappi = CLAMP_INT(config.overviewgappi, 0, 1000);
	config.overviewgappo = CLAMP_INT(config.overviewgappo, 0, 1000);
	config.workspace_overview_focused_dim_opacity =
		CLAMP_FLOAT(config.workspace_overview_focused_dim_opacity, 0.0f, 1.0f);
	config.workspace_overview_unfocused_dim_opacity = CLAMP_FLOAT(
		config.workspace_overview_unfocused_dim_opacity, 0.0f, 1.0f);
	config.workspace_overview_border_width =
		CLAMP_INT(config.workspace_overview_border_width, 0, 100);
	config.workspace_overview_gap =
		CLAMP_INT(config.workspace_overview_gap, 0, 1000);
	config.workspace_overview_drag_threshold =
		CLAMP_INT(config.workspace_overview_drag_threshold, 0, 1000);
	config.workspace_overview_occupied_keep_seen_tags =
		CLAMP_INT(config.workspace_overview_occupied_keep_seen_tags, 0, 1);
	config.workspace_overview_scroll_ratio =
		CLAMP_FLOAT(config.workspace_overview_scroll_ratio, 0.1f, 1.0f);
	config.workspace_overview_drag_scroll_speed =
		CLAMP_FLOAT(config.workspace_overview_drag_scroll_speed, 0.1f, 10.0f);
	config.workspace_overview_scroll_decel_start_interval = CLAMP_INT(
		config.workspace_overview_scroll_decel_start_interval, 1, 1000);
	config.workspace_overview_scroll_decel_gain =
		CLAMP_FLOAT(config.workspace_overview_scroll_decel_gain, 0.0f, 1.0f);
	config.overcircle_center_ratio =
		CLAMP_FLOAT(config.overcircle_center_ratio, 0.1f, 0.9f);
	config.syncobj_enable = CLAMP_INT(config.syncobj_enable, 0, 1);
	config.drag_tile_to_tile = CLAMP_INT(config.drag_tile_to_tile, 0, 1);
	config.allow_tearing = CLAMP_INT(config.allow_tearing, 0, 2);
	config.hdr_depth = CLAMP_INT(config.hdr_depth, 0, 2);
	config.allow_shortcuts_inhibit =
		CLAMP_INT(config.allow_shortcuts_inhibit, 0, 1);
	config.disable_middle_paste = CLAMP_INT(config.disable_middle_paste, 0, 1);
	config.allow_lock_transparent =
		CLAMP_INT(config.allow_lock_transparent, 0, 1);
	config.focus_on_activate = CLAMP_INT(config.focus_on_activate, 0, 1);
	config.idleinhibit_ignore_visible =
		CLAMP_INT(config.idleinhibit_ignore_visible, 0, 1);
	config.idleinhibit_when_fullscreen =
		CLAMP_INT(config.idleinhibit_when_fullscreen, 0, 1);
	config.sloppyfocus = CLAMP_INT(config.sloppyfocus, 0, 1);
	config.warpcursor = CLAMP_INT(config.warpcursor, 0, 1);
	config.drag_corner = CLAMP_INT(config.drag_corner, 0, 4);
	config.drag_warp_cursor = CLAMP_INT(config.drag_warp_cursor, 0, 1);
	config.enable_border_resize = CLAMP_INT(config.enable_border_resize, 0, 1);
	config.border_resize_size = CLAMP_INT(config.border_resize_size, 0, 50);
	config.focus_cross_monitor = CLAMP_INT(config.focus_cross_monitor, 0, 1);
	config.focusdir_only_zone_overlap =
		CLAMP_INT(config.focusdir_only_zone_overlap, 0, 1);
	config.exchange_cross_monitor =
		CLAMP_INT(config.exchange_cross_monitor, 0, 1);
	config.scratchpad_cross_monitor =
		CLAMP_INT(config.scratchpad_cross_monitor, 0, 1);
	config.special_tag_cross_monitor =
		CLAMP_INT(config.special_tag_cross_monitor, 0, 1);
	config.focus_cross_tag = CLAMP_INT(config.focus_cross_tag, 0, 1);
	config.view_current_to_back = CLAMP_INT(config.view_current_to_back, 0, 1);
	config.enable_floating_snap = CLAMP_INT(config.enable_floating_snap, 0, 1);
	config.float_full_to_top = CLAMP_INT(config.float_full_to_top, 0, 1);
	config.snap_distance = CLAMP_INT(config.snap_distance, 0, 99999);
	config.cursor_size = CLAMP_INT(config.cursor_size, 4, 512);
	config.no_border_when_single =
		CLAMP_INT(config.no_border_when_single, 0, 1);
	config.no_radius_when_single =
		CLAMP_INT(config.no_radius_when_single, 0, 1);
	config.monocle_no_border = CLAMP_INT(config.monocle_no_border, 0, 1);
	config.monocle_no_gap = CLAMP_INT(config.monocle_no_gap, 0, 1);
	config.monocle_no_radius = CLAMP_INT(config.monocle_no_radius, 0, 1);
	config.monocle_right_button_close =
		CLAMP_INT(config.monocle_right_button_close, 0, 1);
	config.cursor_hide_timeout =
		CLAMP_INT(config.cursor_hide_timeout, 0, 36000);
	config.cursor_hide_on_keypress =
		CLAMP_INT(config.cursor_hide_on_keypress, 0, 1);
	config.axis_bind_apply_timeout =
		CLAMP_INT(config.axis_bind_apply_timeout, 0, 1000);
	config.single_scratchpad = CLAMP_INT(config.single_scratchpad, 0, 1);
	config.repeat_rate = CLAMP_INT(config.repeat_rate, 1, 1000);
	config.repeat_delay = CLAMP_INT(config.repeat_delay, 1, 20000);
	config.numlockon = CLAMP_INT(config.numlockon, 0, 1);
	config.disable_trackpad = CLAMP_INT(config.disable_trackpad, 0, 1);
	config.touch_enable = CLAMP_INT(config.touch_enable, 0, 1);
	config.touch_enable_mouse_emulation =
		CLAMP_INT(config.touch_enable_mouse_emulation, 0, 1);
	config.tap_to_click = CLAMP_INT(config.tap_to_click, 0, 1);
	config.tap_and_drag = CLAMP_INT(config.tap_and_drag, 0, 1);
	config.drag_lock = CLAMP_INT(config.drag_lock, 0, 1);
	config.trackpad_natural_scrolling =
		CLAMP_INT(config.trackpad_natural_scrolling, 0, 1);
	config.swipe_min_threshold = CLAMP_INT(config.swipe_min_threshold, 1, 1000);
	config.gesture_live = CLAMP_INT(config.gesture_live, 0, 1);
	config.gesture_swipe_distance =
		CLAMP_INT(config.gesture_swipe_distance, 32, 4096);
	if (config.gesture_swipe_cancel_ratio < 0.05)
		config.gesture_swipe_cancel_ratio = 0.05;
	if (config.gesture_swipe_cancel_ratio > 0.95)
		config.gesture_swipe_cancel_ratio = 0.95;
	if (config.gesture_swipe_min_speed_to_force < 0)
		config.gesture_swipe_min_speed_to_force = 0;
	config.mouse_natural_scrolling =
		CLAMP_INT(config.mouse_natural_scrolling, 0, 1);
	config.mouse_accel_profile = CLAMP_INT(config.mouse_accel_profile, 0, 2);
	config.mouse_accel_speed =
		CLAMP_FLOAT(config.mouse_accel_speed, -1.0f, 1.0f);
	config.trackpad_accel_profile =
		CLAMP_INT(config.trackpad_accel_profile, 0, 2);
	config.trackpad_accel_speed =
		CLAMP_FLOAT(config.trackpad_accel_speed, -1.0f, 1.0f);
	config.send_events_mode = CLAMP_INT(config.send_events_mode, 0, 2);
	config.button_map = CLAMP_INT(config.button_map, 0, 1);
	config.mouse_left_handed = CLAMP_INT(config.mouse_left_handed, 0, 1);
	config.mouse_middle_button_emulation =
		CLAMP_INT(config.mouse_middle_button_emulation, 0, 1);
	config.mouse_scroll_method = CLAMP_INT(config.mouse_scroll_method, 0, 4);
	config.mouse_scroll_button =
		CLAMP_INT(config.mouse_scroll_button, 272, 279);
	config.mouse_click_method = CLAMP_INT(config.mouse_click_method, 0, 2);
	config.mouse_send_events_mode =
		CLAMP_INT(config.mouse_send_events_mode, 0, 2);
	config.trackpad_left_handed = CLAMP_INT(config.trackpad_left_handed, 0, 1);
	config.trackpad_middle_button_emulation =
		CLAMP_INT(config.trackpad_middle_button_emulation, 0, 1);
	config.trackpad_disable_while_typing =
		CLAMP_INT(config.trackpad_disable_while_typing, 0, 1);
	config.trackpad_scroll_method =
		CLAMP_INT(config.trackpad_scroll_method, 0, 4);
	config.trackpad_scroll_button =
		CLAMP_INT(config.trackpad_scroll_button, 272, 279);
	config.trackpad_click_method =
		CLAMP_INT(config.trackpad_click_method, 0, 2);
	config.trackpad_send_events_mode =
		CLAMP_INT(config.trackpad_send_events_mode, 0, 2);
	config.axis_scroll_factor =
		CLAMP_FLOAT(config.axis_scroll_factor, 0.1f, 10.0f);
	config.trackpad_scroll_factor =
		CLAMP_FLOAT(config.trackpad_scroll_factor, 0.1f, 10.0f);
	config.gappih = CLAMP_INT(config.gappih, 0, 1000);
	config.gappiv = CLAMP_INT(config.gappiv, 0, 1000);
	config.gappoh = CLAMP_INT(config.gappoh, 0, 1000);
	config.gappov = CLAMP_INT(config.gappov, 0, 1000);
	config.scratchpad_width_ratio =
		CLAMP_FLOAT(config.scratchpad_width_ratio, 0.0f, 1.0f);
	config.scratchpad_height_ratio =
		CLAMP_FLOAT(config.scratchpad_height_ratio, 0.0f, 1.0f);
	config.special_dim = CLAMP_FLOAT(config.special_dim, 0.0f, 1.0f);
	config.special_gappih = CLAMP_INT(config.special_gappih, 0, 1000);
	config.special_gappiv = CLAMP_INT(config.special_gappiv, 0, 1000);
	config.special_gappoh = CLAMP_INT(config.special_gappoh, 0, 1000);
	config.special_gappov = CLAMP_INT(config.special_gappov, 0, 1000);
	config.borderpx = CLAMP_INT(config.borderpx, 0, 200);
	config.group_bar_height = CLAMP_INT(config.group_bar_height, 0, 500);
	config.tab_bar_height = CLAMP_INT(config.tab_bar_height, 0, 500);
	config.title_message_bar_height =
		CLAMP_INT(config.title_message_bar_height, 0, 500);
	config.title_message_bar_gap =
		CLAMP_INT(config.title_message_bar_gap, 0, 500);
	config.always_show_group_bar =
		CLAMP_INT(config.always_show_group_bar, 0, 1);
	config.group_bar_close_button_enable =
		CLAMP_INT(config.group_bar_close_button_enable, 0, 1);
	config.group_bar_button_size =
		CLAMP_INT(config.group_bar_button_size, 4, 64);
	config.group_bar_button_margin =
		CLAMP_INT(config.group_bar_button_margin, 0, 50);
	config.smartgaps = CLAMP_INT(config.smartgaps, 0, 1);
	config.blur = CLAMP_INT(config.blur, 0, 1);
	config.blur_layer = CLAMP_INT(config.blur_layer, 0, 1);
	config.blur_optimized = CLAMP_INT(config.blur_optimized, 0, 1);
	config.border_radius = CLAMP_INT(config.border_radius, 0, 100);
	config.blur_params.num_passes =
		CLAMP_INT(config.blur_params.num_passes, 0, 10);
	config.blur_params.radius = CLAMP_INT(config.blur_params.radius, 0, 100);
	config.blur_params.noise = CLAMP_FLOAT(config.blur_params.noise, 0, 1);
	config.blur_params.brightness =
		CLAMP_FLOAT(config.blur_params.brightness, 0, 2);
	config.blur_params.contrast =
		CLAMP_FLOAT(config.blur_params.contrast, 0, 2);
	config.blur_params.saturation =
		CLAMP_FLOAT(config.blur_params.saturation, 0, 2);
	config.shadows = CLAMP_INT(config.shadows, 0, 1);
	config.shadow_only_floating = CLAMP_INT(config.shadow_only_floating, 0, 1);
	config.layer_shadows = CLAMP_INT(config.layer_shadows, 0, 1);
	config.shadows_size = CLAMP_INT(config.shadows_size, 0, 100);
	config.shadows_blur = CLAMP_INT(config.shadows_blur, 0, 100);
	config.shadows_position_x =
		CLAMP_INT(config.shadows_position_x, -1000, 1000);
	config.shadows_position_y =
		CLAMP_INT(config.shadows_position_y, -1000, 1000);
	config.focused_opacity = CLAMP_FLOAT(config.focused_opacity, 0.0f, 1.0f);
	config.unfocused_opacity =
		CLAMP_FLOAT(config.unfocused_opacity, 0.0f, 1.0f);
	config.dim_enable = CLAMP_INT(config.dim_enable, 0, 1);

	config.groupbardata.border_width =
		CLAMP_INT(config.groupbardata.border_width, 0, 100);
	config.groupbardata.corner_radius =
		CLAMP_INT(config.groupbardata.corner_radius, 0, 100);
	config.groupbardata.padding_x =
		CLAMP_INT(config.groupbardata.padding_x, 0, 100);
	config.groupbardata.padding_y =
		CLAMP_INT(config.groupbardata.padding_y, 0, 100);

	config.title_message_bardata.border_width =
		CLAMP_INT(config.title_message_bardata.border_width, 0, 100);
	config.title_message_bardata.corner_radius =
		CLAMP_INT(config.title_message_bardata.corner_radius, 0, 100);
	config.title_message_bardata.padding_x =
		CLAMP_INT(config.title_message_bardata.padding_x, 0, 100);
	config.title_message_bardata.padding_y =
		CLAMP_INT(config.title_message_bardata.padding_y, 0, 100);

	config.tabbardata.border_width =
		CLAMP_INT(config.tabbardata.border_width, 0, 100);
	config.tabbardata.corner_radius =
		CLAMP_INT(config.tabbardata.corner_radius, 0, 100);
	config.tabbardata.padding_x =
		CLAMP_INT(config.tabbardata.padding_x, 0, 100);
	config.tabbardata.padding_y =
		CLAMP_INT(config.tabbardata.padding_y, 0, 100);

	config.jumplabeldata.border_width =
		CLAMP_INT(config.jumplabeldata.border_width, 0, 100);
	config.jumplabeldata.corner_radius =
		CLAMP_INT(config.jumplabeldata.corner_radius, 0, 100);
	config.jumplabeldata.padding_x =
		CLAMP_INT(config.jumplabeldata.padding_x, 0, 100);
	config.jumplabeldata.padding_y =
		CLAMP_INT(config.jumplabeldata.padding_y, 0, 100);

	update_global_var();
}

void update_global_var(void) {
	server.tagmask = ((uint32_t)1 << config.tag_num) - 1;
}
