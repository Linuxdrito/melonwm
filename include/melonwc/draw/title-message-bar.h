#ifndef __DRAW_TITLE_MESSAGE_BAR_H__
#define __DRAW_TITLE_MESSAGE_BAR_H__ 1

#include "melonwc/common/types.h"

 

void title_message_bar_finish(Monitor *m);
void title_message_bar_apply_config(Monitor *m);
void title_message_bar_hide(Monitor *m);
void title_message_bar_update(Monitor *m);
void title_message_bar_update_geometry(Monitor *m);
void title_message_bar_update_title(Client *c);

#endif
