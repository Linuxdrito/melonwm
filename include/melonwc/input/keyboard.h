#ifndef __KEYBOARD_H__
#define __KEYBOARD_H__

#include "melonwc/common/types.h"
#include "melonwc/config/parse.h"
#include <stdbool.h>
#include <stdint.h>
#include <wayland-server-core.h>
#include <wlr/types/wlr_keyboard.h>
#include <xkbcommon/xkbcommon.h>

#define CLEANMASK(mask) (mask & ~WLR_MODIFIER_CAPS)

#define ISMODEKEYCODE(KEY)                                                     \
	((KEY) == 133 || (KEY) == 37 || (KEY) == 64 || (KEY) == 50 ||              \
	 (KEY) == 134 || (KEY) == 105 || (KEY) == 108 || (KEY) == 62)

#define KEYBOARD_MAX_KEYSYMS 8

typedef struct KeyboardGroup {
	struct wlr_keyboard_group *wlr_group;
	struct wlr_keyboard *keyboard;  

	struct wlr_keyboard *virtual_keyboard;
	struct wlr_keyboard
		*prev_seat_keyboard;  


	int32_t nsyms;
	xkb_keysym_t keysyms[KEYBOARD_MAX_KEYSYMS];  
	uint32_t mods;								 
	uint32_t keycode;
	struct wl_event_source *key_repeat_source;

	struct wl_listener modifiers;
	struct wl_listener key;
	struct wl_listener destroy;

	uint32_t layout_index;
	struct wl_list link;  
} KeyboardGroup;

typedef struct KeyboardShortcutsInhibitor {
	struct wlr_keyboard_shortcuts_inhibitor_v1 *inhibitor;
	struct wl_listener destroy;
	struct wl_list link;
} KeyboardShortcutsInhibitor;

void create_standalone_keyboard(InputDevice *input_dev,
								struct wlr_keyboard *keyboard,
								ConfigDeviceRule *rule);

bool device_rule_has_keyboard_settings(ConfigDeviceRule *rule);

void keyboard_create(struct wlr_keyboard *keyboard);

void handle_standalone_keyboard_destroy(struct wl_listener *listener,
										void *data);

KeyboardGroup *keyboard_group_create(void);

void keyboard_group_destroy(struct wl_listener *listener, void *data);

int32_t keyboard_repeat(void *data);

bool is_keyboard_shortcut_inhibitor(struct wlr_surface *surface);

int32_t keyboard_check_keybinding(uint32_t state, bool locked, uint32_t mods,
								  xkb_keysym_t sym, uint32_t keycode,
								  bool is_repeat);

void keyboard_cancel_pending_release_bind(void);

void keyboard_mark_bound_key(uint32_t keycode);
void keyboard_unmark_bound_key(uint32_t keycode);
bool keyboard_is_bound_key(uint32_t keycode);

bool keyboard_process_global_keypress(struct wlr_surface *last_surface,
									  struct wlr_keyboard *keyboard,
									  struct wlr_keyboard_key_event *event,
									  uint32_t mods, xkb_keysym_t keysym,
									  uint32_t keycode);

void handle_keyboard_key(struct wl_listener *listener, void *data);

void handle_keyboard_modifiers(struct wl_listener *listener, void *data);

void reset_keyboard_layout(void);

void handle_keyboard_shortcuts_inhibit_new_inhibitor(
	struct wl_listener *listener, void *data);

void handle_new_virtual_keyboard(struct wl_listener *listener, void *data);






uint32_t keyboard_hard_modifiers(void);

#endif
