#include "melonwc/config/parse.h"
#include "melonwc/config/preset.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "melonwc/common/input-event-codes.h"
#include "melonwc/common/log.h"
#include "melonwc/common/server.h"
#include "melonwc/dispatch/bind.h"
#include "melonwc/input/pointer.h"
#include "melonwc/manage/client.h"
#include "melonwc/switcher/switcher.h"
#include <wlr/types/wlr_keyboard.h>

void trim_whitespace(char *str) {
	if (str == NULL || *str == '\0')
		return;

	
	char *start = str;
	while (isspace((unsigned char)*start)) {
		start++;
	}

	
	char *end = str + strlen(str) - 1;
	while (end > start && isspace((unsigned char)*end)) {
		end--;
	}

	
	*(end + 1) = '\0';

	
	if (start != str) {
		memmove(str, start, end - start + 2); 
	}
}

uint32_t parse_num_type(char *str) {
	switch (str[0]) {
	case '-':
		return NUM_TYPE_MINUS;
	case '+':
		return NUM_TYPE_PLUS;
	default:
		return NUM_TYPE_DEFAULT;
	}
}

int32_t parse_circle_direction(const char *str) {
	

	char lowerStr[10];
	int32_t i = 0;
	while (str[i] && i < 9) {
		lowerStr[i] = tolower(str[i]);
		i++;
	}
	lowerStr[i] = '\0';

	
	if (strcmp(lowerStr, "next") == 0) {
		return NEXT;
	} else {
		return PREV;
	}
}

int32_t parse_direction(const char *str) {
	
	char lowerStr[10];
	int32_t i = 0;
	while (str[i] && i < 9) {
		lowerStr[i] = tolower(str[i]);
		i++;
	}
	lowerStr[i] = '\0';

	
	if (strcmp(lowerStr, "up") == 0) {
		return UP;
	} else if (strcmp(lowerStr, "down") == 0) {
		return DOWN;
	} else if (strcmp(lowerStr, "left") == 0) {
		return LEFT;
	} else if (strcmp(lowerStr, "right") == 0) {
		return RIGHT;
	} else if (strcmp(lowerStr, "alldir") == 0) {
		return ALLDIR;
	} else {
		return UNDIR;
	}
}

int32_t parse_monitor_arg(const char *str) {
	int32_t dir = parse_direction(str);

	char lowerStr[10];
	int32_t i = 0;
	while (str[i] && i < 9) {
		lowerStr[i] = tolower(str[i]);
		i++;
	}
	lowerStr[i] = '\0';

	if (strcmp(lowerStr, "next") == 0) {
		return MON_NEXT;
	} else if (strcmp(lowerStr, "prev") == 0) {
		return MON_PREV;
	}
	return dir;
}

int32_t parse_force(const char *str) {
	
	char lowerStr[10];
	int32_t i = 0;
	while (str[i] && i < 9) {
		lowerStr[i] = tolower(str[i]);
		i++;
	}
	lowerStr[i] = '\0';

	
	if (strcmp(lowerStr, "unforce") == 0) {
		return UNFORCE;
	} else if (strcmp(lowerStr, "force") == 0) {
		return FORCE;
	} else {
		return UNFORCE;
	}
}

uint32_t parse_tag_mask(char *str) {
	uint32_t mask = 0;
	char *token;
	char *arg_copy = strdup(str);

	if (arg_copy != NULL) {
		char *saveptr = NULL;
		token = strtok_r(arg_copy, "|", &saveptr);

		while (token != NULL) {
			trim_whitespace(token);
			int32_t num = atoi(token);
			if (num == 0 && strcmp(token, "0") == 0) {
				mask |= TAG0_MASK;
			} else if (num > 0 && num <= tag_num_MAX) {
				mask |= (1 << (num - 1));
			}
			token = strtok_r(NULL, "|", &saveptr);
		}

		free(arg_copy);
	}

	
	if ((mask & TAG0_MASK) && (mask & TAGMASK))
		mask = TAG0_MASK;

	uint32_t result = 0;

	if (mask) {
		result = mask;
	} else {
		result = atoi(str);
	}

	return result;
}

static int32_t find_keycodes_in_layout(struct xkb_keymap *keymap,
									   xkb_layout_index_t layout,
									   xkb_keysym_t sym,
									   MultiKeycode *multi_kc) {
	xkb_keycode_t min_keycode = xkb_keymap_min_keycode(keymap);
	xkb_keycode_t max_keycode = xkb_keymap_max_keycode(keymap);
	int32_t found_count = 0;

	for (xkb_keycode_t keycode = min_keycode;
		 keycode <= max_keycode && found_count < 3; keycode++) {
		xkb_level_index_t levels =
			xkb_keymap_num_levels_for_key(keymap, keycode, layout);
		bool matched = false;

		for (xkb_level_index_t level = 0; level < levels && !matched; level++) {
			const xkb_keysym_t *syms;
			int32_t num_syms = xkb_keymap_key_get_syms_by_level(
				keymap, keycode, layout, level, &syms);

			for (int32_t i = 0; i < num_syms; i++) {
				if (syms[i] == sym) {
					matched = true;
					break;
				}
			}
		}

		if (!matched)
			continue;

		switch (found_count) {
		case 0:
			multi_kc->keycode1 = keycode;
			break;
		case 1:
			multi_kc->keycode2 = keycode;
			break;
		case 2:
			multi_kc->keycode3 = keycode;
			break;
		}
		found_count++;
	}

	return found_count;
}

int32_t find_keycodes_for_keysym(struct xkb_keymap *keymap, xkb_keysym_t sym,
								 MultiKeycode *multi_kc) {
	multi_kc->keycode1 = 0;
	multi_kc->keycode2 = 0;
	multi_kc->keycode3 = 0;

	int32_t found_count = 0;

	if (keymap != NULL) {
		xkb_layout_index_t layouts = xkb_keymap_num_layouts(keymap);

		for (xkb_layout_index_t layout = 0;
			 layout < layouts && found_count == 0; layout++) {
			found_count =
				find_keycodes_in_layout(keymap, layout, sym, multi_kc);
		}
	}

	return found_count;
}

int32_t find_keycodes_for_char(char c_char, MultiKeycode *multi_kc) {
	multi_kc->keycode1 = 0;
	multi_kc->keycode2 = 0;
	multi_kc->keycode3 = 0;

	if (c_char == '\0')
		return 0;

	return find_keycodes_for_keysym(
		config.keymap, xkb_utf32_to_keysym((uint32_t)(unsigned char)c_char),
		multi_kc);
}

int32_t parse_mouse_action(const char *str) {
	
	char lowerStr[20];
	int32_t i = 0;
	while (str[i] && i < 19) {
		lowerStr[i] = tolower(str[i]);
		i++;
	}
	lowerStr[i] = '\0'; 

	
	if (strcmp(lowerStr, "curmove") == 0) {
		return CurMove;
	} else if (strcmp(lowerStr, "curresize") == 0) {
		return CurResize;
	} else if (strcmp(lowerStr, "curnormal") == 0) {
		return CurNormal;
	} else if (strcmp(lowerStr, "curpressed") == 0) {
		return CurPressed;
	} else {
		return 0;
	}
}

char *combine_args_until_empty(char *values[], int count) {
	if (count <= 0)
		return strdup("");

	
	int first_empty = count;
	for (int i = 0; i < count; i++) {
		
		if (values[i][0] == '\0' ||
			(strlen(values[i]) == 1 && values[i][0] == '0')) {
			first_empty = i;
			break;
		}
	}

	
	if (first_empty == 0) {
		return strdup("");
	}

	
	size_t total_len = 1;  
	for (int i = 0; i < first_empty; i++) {
		total_len += strlen(values[i]);
	}
	
	total_len += (size_t)(first_empty - 1);

	
	char *combined = malloc(total_len);
	if (combined == NULL) {
		return strdup("");
	}

	combined[0] = '\0';
	for (int i = 0; i < first_empty; i++) {
		if (i > 0) {
			strcat(combined, ",");
		}
		strcat(combined, values[i]);
	}

	return combined;
}


