#define RGBA(hex)                                                              \
	{                                                                          \
		(((hex) >> 24) & 0xFF) / 255.0f, (((hex) >> 16) & 0xFF) / 255.0f,       \
			(((hex) >> 8) & 0xFF) / 255.0f, ((hex) & 0xFF) / 255.0f             \
	}

#define CURVE(x1, y1, x2, y2)                                                  \
	{                                                                          \
		.type = ANIMATION_CURVE_BEZIER, .bezier = { (x1), (y1), (x2), (y2) }   \
	}

#define TAGBIT(n) (1U << ((n) - 1))

#define WRDEF                                                                  \
	.isfloating = -1, .stayfocused = -1, .isfullscreen = -1,                  \
	.ismaximizescreen = -1, .isfakefullscreen = -1, .no_border = -1,          \
	.no_shadow = -1, .no_radius = -1, .no_animation = -1,                     \
	.isopensilent = -1, .istagsilent = -1, .isnamedscratchpad = -1,           \
	.isunglobal = -1, .isglobal = -1, .isoverlay = -1,                        \
	.shield_when_capture = -1, .allow_shortcuts_inhibit = -1,                 \
	.ignore_maximize = -1, .ignore_minimize = -1, .no_size_hint = -1,         \
	.idleinhibit_when_focus = -1, .vrr_only_fullscreen = -1,                  \
	.force_render = -1, .activation_bypass = -1, .isterm = -1,                \
	.allow_csd = -1, .force_fakemaximize = -1, .force_tiled_state = -1,       \
	.force_tearing = -1, .no_swallow = -1, .confine_pointer = -1,            \
	.no_blur = -1, .no_focus = -1, .no_fade_in = -1, .no_fade_out = -1,       \
	.no_force_center = -1, .animation_type_open = ANIM_TYPE_UNSET,            \
	.animation_type_close = ANIM_TYPE_UNSET

#define WRULE(...)                                                             \
	{                                                                          \
		WRDEF, __VA_ARGS__                                                     \
	}

#define MRULE(...)                                                             \
	{                                                                          \
		.scale = 1.0f, .x = INT32_MAX, .y = INT32_MAX, .width = -1,            \
		.height = -1, __VA_ARGS__                                              \
	}

#define BIND(mod, key, fn, ...)                                                \
	{                                                                          \
		.mod = (mod),                                                          \
		.keysymcode =                                                          \
			{                                                                  \
				.keysym = (key), .type = KEY_TYPE_SYM, .unresolved = true     \
			},                                                                 \
		.func = (fn), .arg = { __VA_ARGS__ }, .mode = "default",               \
		.isdefaultmode = true                                                 \
	}

#define MBIND(mod, button, fn, ...)                                            \
	{                                                                          \
		.mod = (mod), .button = (button), .func = (fn),                       \
		.arg = { __VA_ARGS__ }, .mode = "default", .isdefaultmode = true      \
	}

#define GBIND(motion, fingers, fn, ...)                                        \
	{                                                                          \
		.motion = (motion), .fingers_count = (fingers), .func = (fn),         \
		.arg = { __VA_ARGS__ }, .mode = "default", .isdefaultmode = true      \
	}

#define CHVT(n)                                                                \
	{                                                                          \
		.mod = WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT,                          \
		.keysymcode =                                                          \
			{                                                                  \
				.keysym = XKB_KEY_XF86Switch_VT_##n, .type = KEY_TYPE_SYM     \
			},                                                                 \
		.func = change_vt, .arg = { .ui = (n) }, .mode = "common",            \
		.iscommonmode = true, .islockapply = true                             \
	}

static ConfigWinRule window_rules[] = {
	WRULE(.id = "firefox", .focused_opacity = 1.0f, .unfocused_opacity = 1.0f),
	WRULE(.id = "Firefox", .focused_opacity = 1.0f, .unfocused_opacity = 1.0f),
	WRULE(.id = "org.mozilla.firefox", .focused_opacity = 1.0f,
		  .unfocused_opacity = 1.0f),
	WRULE(.id = "mpv", .focused_opacity = 1.0f, .unfocused_opacity = 1.0f),
	WRULE(.id = "wachar", .focused_opacity = 1.0f, .unfocused_opacity = 1.0f),
	WRULE(.id = "dev.zed.Zed", .focused_opacity = 1.0f,
		  .unfocused_opacity = 1.0f),
	WRULE(.id = "Clientes", .isfloating = 1, .focused_opacity = 1.0f,
		  .unfocused_opacity = 1.0f),
	WRULE(.id = "Entrada", .isfloating = 1, .focused_opacity = 1.0f,
		  .unfocused_opacity = 1.0f),
	WRULE(.id = "xdg-desktop-portal-gtk", .isfloating = 1, .width = 700,
		  .height = 600, .focused_opacity = 1.0f, .unfocused_opacity = 1.0f),
	WRULE(.id = "ONLYOFFICE", .focused_opacity = 1.0f,
		  .unfocused_opacity = 1.0f),
};

static ConfigMonitorRule monitor_rules[] = {
	MRULE(.name = "^eDP-1$", .width = 1920, .height = 1080, .refresh = 60.0f,
		  .x = 0, .y = 0),
};

static ConfigEnv envs[] = {
	{ "QS_WM", "mango" },
	{ "XCURSOR_SIZE", "24" },
	{ "QT_QPA_PLATFORM", "wayland" },
	{ "QT_QPA_PLATFORMTHEME", "qt5ct:qt6ct" },
	{ "QT_NO_XDG_DESKTOP_PORTAL", "1" },
	{ "_JAVA_AWT_NONREPARENTING", "1" },
	{ "WEBKIT_FORCE_SANDBOX", "0" },
	{ "GDK_BACKEND", "wayland" },
	{ "MOZ_ENABLE_WAYLAND", "1" },
	{ "ELECTRON_OZONE_PLATFORM_HINT", "wayland" },
	{ "XDG_SESSION_TYPE", "wayland" },
	{ "DESKTOP_SESSION", "wayland" },
};

static char *exec_once_cmds[] = {
	"wbg /home/void-prime/.config/mango/lain.jpg &",
	"pipewire > /dev/null 2>&1 &",
	"pipewire-pulse > /dev/null 2>&1 &",
	"wireplumber > /dev/null 2>&1 &",
	"quickshell -nd",
};

static KeyBinding key_bindings[] = {
	BIND(WLR_MODIFIER_ALT, XKB_KEY_q, kill_client, .i = UNFORCE),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Return, spawn, .v = "st-wl"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_t, spawn, .v = "firefox"),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_e, spawn,
		 .v = "qs ipc call powermenu toggle"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_d, spawn,
		 .v = "qs ipc call controlCenter changeVisible"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_w, spawn,
		 .v = "qs ipc call networkPanel changeVisible wifi"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_c, spawn,
		 .v = "qs ipc call calendarWindow toggle"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_m, spawn,
		 .v = "qs ipc call mediaPanel toggle"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_n, spawn, .v = "bst 1"),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_s, spawn, .v = "steam"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_b, spawn, .v = "blender"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_z, spawn, .v = "zed"),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_o, spawn,
		 .v = "/home/void-prime/Applications/onlyoffice/AppRun"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_l, switch_layout),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_o, toggle_overview),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_f, toggle_fullscreen),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_v, toggle_floating),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_i, minimize_window),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_i, restore_minimized),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Tab, focus_stack, .i = NEXT),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Left, focus_direction, .i = LEFT),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Right, focus_direction, .i = RIGHT),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Up, focus_direction, .i = UP),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_Down, focus_direction, .i = DOWN),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_Tab, exchange_stack_client,
		 .i = NEXT),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_Left, exchange_client,
		 .i = LEFT),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_Right, exchange_client,
		 .i = RIGHT),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_Up, exchange_client,
		 .i = UP),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_Down, exchange_client,
		 .i = DOWN),
	BIND(WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT, XKB_KEY_Up, resize_window,
		 .ui = NUM_TYPE_PLUS, .ui2 = NUM_TYPE_MINUS, .i = 0, .i2 = 50),
	BIND(WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT, XKB_KEY_Down, resize_window,
		 .ui = NUM_TYPE_PLUS, .ui2 = NUM_TYPE_PLUS, .i = 0, .i2 = 50),
	BIND(WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT, XKB_KEY_Left, resize_window,
		 .ui = NUM_TYPE_MINUS, .ui2 = NUM_TYPE_PLUS, .i = 50, .i2 = 0),
	BIND(WLR_MODIFIER_CTRL | WLR_MODIFIER_ALT, XKB_KEY_Right, resize_window,
		 .ui = NUM_TYPE_PLUS, .ui2 = NUM_TYPE_PLUS, .i = 50, .i2 = 0),
	BIND(0, XKB_KEY_Print, spawn, .v = "shot"),
	BIND(0, XKB_KEY_XF86MonBrightnessUp, spawn, .v = "bst +5%"),
	BIND(WLR_MODIFIER_SHIFT, XKB_KEY_XF86MonBrightnessUp, spawn,
		 .v = "bst 100%"),
	BIND(0, XKB_KEY_XF86MonBrightnessDown, spawn, .v = "bst 5%-"),
	BIND(0, XKB_KEY_XF86AudioRaiseVolume, spawn,
		 .v = "wpctl set-volume @DEFAULT_SINK@ 5%+"),
	BIND(0, XKB_KEY_XF86AudioLowerVolume, spawn,
		 .v = "wpctl set-volume @DEFAULT_SINK@ 5%-"),
	BIND(0, XKB_KEY_XF86AudioMute, spawn,
		 .v = "wpctl set-mute @DEFAULT_SINK@ toggle"),
	BIND(WLR_MODIFIER_SHIFT, XKB_KEY_XF86AudioMute, spawn,
		 .v = "wpctl set-mute @DEFAULT_SOURCE@ toggle"),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_1, bind_to_view, .ui = TAGBIT(1)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_2, bind_to_view, .ui = TAGBIT(2)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_3, bind_to_view, .ui = TAGBIT(3)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_4, bind_to_view, .ui = TAGBIT(4)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_5, bind_to_view, .ui = TAGBIT(5)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_6, bind_to_view, .ui = TAGBIT(6)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_7, bind_to_view, .ui = TAGBIT(7)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_8, bind_to_view, .ui = TAGBIT(8)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_9, bind_to_view, .ui = TAGBIT(9)),
	BIND(WLR_MODIFIER_ALT, XKB_KEY_0, bind_to_view, .ui = TAG0_MASK),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_1, tag, .ui = TAGBIT(1)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_2, tag, .ui = TAGBIT(2)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_3, tag, .ui = TAGBIT(3)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_4, tag, .ui = TAGBIT(4)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_5, tag, .ui = TAGBIT(5)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_6, tag, .ui = TAGBIT(6)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_7, tag, .ui = TAGBIT(7)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_8, tag, .ui = TAGBIT(8)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_9, tag, .ui = TAGBIT(9)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_SHIFT, XKB_KEY_0, tag, .ui = TAG0_MASK),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_0, toggle_tag,
		 .ui = TAG0_MASK),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_1, toggle_tag,
		 .ui = TAGBIT(1)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_2, toggle_tag,
		 .ui = TAGBIT(2)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_3, toggle_tag,
		 .ui = TAGBIT(3)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_4, toggle_tag,
		 .ui = TAGBIT(4)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_5, toggle_tag,
		 .ui = TAGBIT(5)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_6, toggle_tag,
		 .ui = TAGBIT(6)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_7, toggle_tag,
		 .ui = TAGBIT(7)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_8, toggle_tag,
		 .ui = TAGBIT(8)),
	BIND(WLR_MODIFIER_ALT | WLR_MODIFIER_CTRL, XKB_KEY_9, toggle_tag,
		 .ui = TAGBIT(9)),
	CHVT(1), CHVT(2), CHVT(3), CHVT(4), CHVT(5), CHVT(6), CHVT(7), CHVT(8),
	CHVT(9), CHVT(10), CHVT(11), CHVT(12),
};

static MouseBinding mouse_bindings[] = {
	MBIND(WLR_MODIFIER_ALT, BTN_LEFT, move_resize, .ui = CurMove),
	MBIND(WLR_MODIFIER_ALT, BTN_RIGHT, move_resize, .ui = CurResize),
};

static GestureBinding gesture_bindings[] = {
	GBIND(SWIPE_LEFT, 3, view_to_left),
	GBIND(SWIPE_RIGHT, 3, view_to_right),
};

Config config = {
	.animations = 1,
	.layer_animations = 1,
	.animation_type_open = ANIM_TYPE_ZOOM,
	.animation_type_close = ANIM_TYPE_ZOOM,
	.layer_animation_type_open = ANIM_TYPE_SLIDE,
	.layer_animation_type_close = ANIM_TYPE_SLIDE,
	.animation_fade_in = 1,
	.animation_fade_out = 1,
	.tag_animation_direction = HORIZONTAL,
	.zoom_initial_ratio = 0.9f,
	.zoom_end_ratio = 0.9f,
	.fadein_begin_opacity = 0.8f,
	.fadeout_begin_opacity = 0.8f,
	.animation_duration_move = 400,
	.animation_duration_open = 350,
	.animation_duration_tag = 350,
	.animation_duration_close = 300,
	.animation_duration_focus = 0,
	.animation_duration_wsov_open = 260,
	.animation_duration_wsov_close = 260,
	.animation_duration_wsov_move = 382,
	.animation_curve_move = CURVE(0.46, 1.0, 0.29, 0.99),
	.animation_curve_open = CURVE(0.46, 1.0, 0.29, 0.99),
	.animation_curve_tag = CURVE(0.46, 1.0, 0.29, 0.99),
	.animation_curve_close = CURVE(0.46, 1.0, 0.29, 0.99),
	.animation_curve_focus = CURVE(0.46, 1.0, 0.29, 0.99),
	.animation_curve_opafadein = CURVE(0.5, 1.0, 0.75, 1.0),
	.animation_curve_opafadeout = CURVE(0.5, 1.0, 0.75, 1.0),
	.animation_curve_wsov_open = CURVE(1.0 / 3.0, 1.0, 2.0 / 3.0, 1.0),
	.animation_curve_wsov_close = CURVE(1.0 / 3.0, 1.0, 2.0 / 3.0, 1.0),
	.animation_curve_wsov_move = CURVE(0.26, 0.99, 0.26, 1.0),

	.scroller_structs = 20,
	.scroller_default_proportion = 0.9f,
	.scroller_default_proportion_single = 1.0f,
	.scroller_ignore_proportion_single = 1,
	.scroller_focus_center = 0,
	.scroller_prefer_center = 0,
	.scroller_prefer_overspread = 1,
	.edge_scroller_pointer_focus = 1,
	.edge_scroller_focus_allow_speed = 0.0,
	.focus_cross_monitor = 0,
	.focusdir_only_zone_overlap = 1,
	.exchange_cross_monitor = 0,
	.scratchpad_cross_monitor = 0,
	.special_tag_cross_monitor = 0,
	.focus_cross_tag = 0,
	.view_current_to_back = 0,
	.no_border_when_single = 0,
	.no_radius_when_single = 0,
	.monocle_no_border = 0,
	.monocle_no_gap = 0,
	.monocle_no_radius = 0,
	.snap_distance = 30,
	.enable_floating_snap = 0,
	.float_full_to_top = 0,
	.drag_tile_to_tile = 1,
	.swipe_min_threshold = 1,
	.gesture_live = 1,
	.gesture_swipe_distance = 300,
	.gesture_swipe_cancel_ratio = 0.5,
	.gesture_swipe_min_speed_to_force = 10,
	.focused_opacity = 0.8f,
	.unfocused_opacity = 0.8f,
	.scroller_proportion_preset = NULL,
	.scroller_proportion_preset_count = 0,
	.circle_layout = NULL,
	.circle_layout_count = 0,

	.new_is_master = 1,
	.default_mfact = 0.55f,
	.default_nmaster = 1,
	.tag_num = 9,
	.tag_gather = 0,
	.center_master_overspread = 0,
	.center_when_single_stack = 1,

	.dwindle_vsplit = 1,
	.dwindle_hsplit = 1,
	.dwindle_preserve_split = 0,
	.dwindle_smart_split = 0,
	.dwindle_drop_simple_split = 1,
	.dwindle_manual_split = 0,
	.dwindle_split_ratio = 0.5f,

	.hotarea_size = 5,
	.hotarea_corner = BOTTOM_LEFT,
	.enable_hotarea = 0,
	.hotarea_disable_on_fullscreen = 1,

	.overviewgappi = 1,
	.overviewgappo = 3,
	.workspace_overview_focused_dim_opacity = 0.0f,
	.workspace_overview_unfocused_dim_opacity = 0.2f,
	.workspace_overview_border_width = 2,
	.workspace_overview_gap = 5,
	.workspace_overview_drag_threshold = 5,
	.workspace_overview_occupied_keep_seen_tags = 1,
	.workspace_overview_scroll_ratio = 0.8f,
	.workspace_overview_scroll_direction = WORKSPACE_OVERVIEW_SCROLL_VERTICAL,
	.workspace_overview_drag_scroll_speed = 1.5f,
	.workspace_overview_scroll_decel_start_interval = 50,
	.workspace_overview_scroll_decel_gain = 0.5f,
	.overcircle_center_ratio = 0.5f,
	.jump_labels = NULL,
	.cursor_hide_timeout = 1,
	.cursor_hide_on_keypress = 0,

	.axis_bind_apply_timeout = 100,
	.focus_on_activate = 1,
	.idleinhibit_ignore_visible = 0,
	.idleinhibit_when_fullscreen = 0,
	.sloppyfocus = 1,
	.warpcursor = 1,
	.drag_corner = 3,
	.drag_warp_cursor = 1,
	.enable_border_resize = 1,
	.border_resize_size = 10,

	.repeat_rate = 25,
	.repeat_delay = 600,
	.numlockon = 0,

	.send_events_mode = LIBINPUT_CONFIG_SEND_EVENTS_ENABLED,

	.mouse_natural_scrolling = 0,
	.mouse_accel_profile = LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE,
	.mouse_accel_speed = 0.0,
	.axis_scroll_factor = 1.0,
	.mouse_left_handed = 0,
	.mouse_middle_button_emulation = 0,
	.mouse_scroll_method = LIBINPUT_CONFIG_SCROLL_2FG,
	.mouse_scroll_button = 274,
	.mouse_click_method = LIBINPUT_CONFIG_CLICK_METHOD_BUTTON_AREAS,
	.mouse_send_events_mode = LIBINPUT_CONFIG_SEND_EVENTS_ENABLED,

	.trackpad_natural_scrolling = 0,
	.trackpad_accel_profile = LIBINPUT_CONFIG_ACCEL_PROFILE_ADAPTIVE,
	.trackpad_accel_speed = 0.0,
	.trackpad_scroll_factor = 1.0,
	.disable_trackpad = 0,
	.tap_to_click = 1,
	.tap_and_drag = 1,
	.drag_lock = 1,
	.button_map = LIBINPUT_CONFIG_TAP_MAP_LRM,
	.trackpad_left_handed = 0,
	.trackpad_middle_button_emulation = 0,
	.trackpad_disable_while_typing = 1,
	.trackpad_scroll_method = LIBINPUT_CONFIG_SCROLL_2FG,
	.trackpad_scroll_button = 274,
	.trackpad_click_method = LIBINPUT_CONFIG_CLICK_METHOD_BUTTON_AREAS,
	.trackpad_send_events_mode = LIBINPUT_CONFIG_SEND_EVENTS_ENABLED,

	.touch_enable = 1,
	.touch_enable_mouse_emulation = 0,

	.blur = 0,
	.blur_layer = 0,
	.blur_optimized = 1,
	.border_radius = 8,
	.blur_params =
		{
			.num_passes = 1,
			.radius = 5,
			.noise = 0.02f,
			.brightness = 0.9f,
			.contrast = 0.9f,
			.saturation = 1.2f,
		},
	.shadows = 0,
	.shadow_only_floating = 1,
	.layer_shadows = 0,
	.shadows_size = 10,
	.shadows_blur = 15.0f,
	.shadows_position_x = 0,
	.shadows_position_y = 0,
	.shadowscolor = RGBA(0x000000ff),
	.dim_enable = 0,
	.dim_focused_color = RGBA(0x00000000),
	.dim_unfocused_color = RGBA(0x00000055),

	.smartgaps = 0,
	.monocle_tab_mode = 1,
	.monocle_right_button_close = 0,
	.deck_tab_mode = 1,
	.gappih = 8,
	.gappiv = 1,
	.gappoh = 4,
	.gappov = 4,
	.special_gappih = 10,
	.special_gappiv = 10,
	.special_gappoh = 20,
	.special_gappov = 20,
	.borderpx = 1,
	.group_bar_height = 33,
	.tab_bar_height = 33,
	.title_message_bar_height = 52,
	.title_message_bar_gap = 20,
	.always_show_group_bar = 0,
	.group_bar_close_button_enable = 0,
	.group_bar_button_size = 16,
	.group_bar_button_margin = 4,
	.group_bar_button_color = RGBA(0xad401fff),
	.scratchpad_width_ratio = 0.8f,
	.scratchpad_height_ratio = 0.9f,
	.special_dim = 0.5f,
	.rootcolor = RGBA(0x000000ff),
	.bordercolor = RGBA(0x444444ff),
	.dropcolor = RGBA(0x8fba7c55),
	.splitcolor = RGBA(0xeb441eff),
	.focuscolor = RGBA(0xffffffff),
	.maximizescreencolor = RGBA(0x89aa61ff),
	.urgentcolor = RGBA(0xad401fff),
	.scratchpadcolor = RGBA(0x516c93ff),
	.globalcolor = RGBA(0xb153a7ff),
	.overlaycolor = RGBA(0x14a57cff),

	.log_level = WLR_ERROR,
	.capslock = 0,

	.tag_rules = NULL,
	.tag_rules_count = 0,
	.layer_rules = NULL,
	.layer_rules_count = 0,
	.window_rules = window_rules,
	.window_rules_count = LENGTH(window_rules),
	.monitor_rules = monitor_rules,
	.monitor_rules_count = LENGTH(monitor_rules),
	.device_rules = NULL,
	.device_rules_count = 0,
	.key_bindings = key_bindings,
	.key_bindings_count = LENGTH(key_bindings),
	.mouse_bindings = mouse_bindings,
	.mouse_bindings_count = LENGTH(mouse_bindings),
	.axis_bindings = NULL,
	.axis_bindings_count = 0,
	.switch_bindings = NULL,
	.switch_bindings_count = 0,
	.gesture_bindings = gesture_bindings,
	.gesture_bindings_count = LENGTH(gesture_bindings),
	.env = envs,
	.env_count = LENGTH(envs),
	.exec = NULL,
	.exec_count = 0,
	.exec_once = exec_once_cmds,
	.exec_once_count = LENGTH(exec_once_cmds),
	.cursor_theme = "Adwaita",
	.cursor_size = 24,

	.single_scratchpad = 1,
	.syncobj_enable = 1,
	.tag_carousel = 0,
	.allow_tearing = TEARING_DISABLED,
	.allow_shortcuts_inhibit = SHORTCUTS_INHIBIT_ENABLE,
	.disable_middle_paste = 0,
	.allow_lock_transparent = 0,

	.xkb_rules_rules = "",
	.xkb_rules_model = "",
	.xkb_rules_layout = "us",
	.xkb_rules_variant = "",
	.xkb_rules_options = "",
	.keymode = "default",

	.jumplabeldata =
		{
			.fg_color = RGBA(0xc4939dff),
			.bg_color = RGBA(0x323232ff),
			.focus_fg_color = RGBA(0xeda6b4ff),
			.focus_bg_color = RGBA(0x4e453cff),
			.border_color = RGBA(0x8baa9bff),
			.border_width = 4,
			.corner_radius = 5,
			.padding_x = 10,
			.padding_y = 10,
			.font_desc = NULL,
		},
	.groupbardata =
		{
			.fg_color = RGBA(0xc0caf5ff),
			.bg_color = RGBA(0x1d2021ff),
			.focus_fg_color = RGBA(0x9ece6aff),
			.focus_bg_color = RGBA(0x3c3836ff),
			.border_color = RGBA(0x3b4261ff),
			.border_width = 4,
			.corner_radius = 5,
			.padding_x = 0,
			.padding_y = 0,
			.font_desc = NULL,
		},
	.tabbardata =
		{
			.fg_color = RGBA(0xc0caf5ff),
			.bg_color = RGBA(0x1d2021ff),
			.focus_fg_color = RGBA(0x7aa2f7ff),
			.focus_bg_color = RGBA(0x3c3836ff),
			.border_color = RGBA(0x3b4261ff),
			.border_width = 4,
			.corner_radius = 5,
			.padding_x = 0,
			.padding_y = 0,
			.font_desc = NULL,
		},
	.title_message_bardata =
		{
			.fg_color = RGBA(0xc0caf5ff),
			.bg_color = RGBA(0x1d2021ff),
			.focus_fg_color = RGBA(0x9ece6aff),
			.focus_bg_color = RGBA(0x3c3836ff),
			.border_color = RGBA(0x3b4261ff),
			.border_width = 0,
			.corner_radius = 15,
			.padding_x = 0,
			.padding_y = 0,
			.font_desc = NULL,
		},

	.hdr_depth = MANGO_RENDER_BIT_DEPTH_10,
};
