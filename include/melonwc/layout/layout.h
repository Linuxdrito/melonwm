#ifndef __LAYOUT_LAYOUT_H__
#define __LAYOUT_LAYOUT_H__ 1

#include "melonwc/common/types.h"
#include "melonwc/layout/horizontal.h"
#include "melonwc/layout/tag_ratio.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct Layout {
	const char *symbol;
	void (*arrange)(Monitor *);
	const char *name;
	uint32_t id;
} Layout;

enum {
	TILE,
};

extern Layout layouts[1];

#endif
