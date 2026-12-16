#ifndef __LAYOUT_SCROLL_H__
#define __LAYOUT_SCROLL_H__ 1

#include "mango/common/types.h"
#include <stdbool.h>
#include <stdint.h>
#include <wlr/util/box.h>

struct ScrollerStackNode {
	Client *client;
	float scroller_proportion;
	float scroller_stack_proportion;
	float scroller_stack_weight;
	float scroller_proportion_single;

	struct ScrollerStackNode *next_in_stack;
	struct ScrollerStackNode *prev_in_stack;
	struct ScrollerStackNode *all_next;
};

struct TagScrollerState {
	struct ScrollerStackNode
		*all_first;  
	int count;
};

 

struct TagScrollerState *ensure_scroller_state(Monitor *m, uint32_t tag);
 
struct ScrollerStackNode *find_scroller_node(struct TagScrollerState *st,
											 Client *c);
void scroller_node_remove(struct TagScrollerState *st,
						  struct ScrollerStackNode *target);
 
void clear_scroller_state(struct TagScrollerState *st);
 
void cleanup_monitor_scroller(Monitor *m);
 
void sync_scroller_state_to_clients(Monitor *m, uint32_t tag);
void scroller_sync_current(Monitor *m);
void vertical_scroll_adjust_fullandmax(Client *c, struct wlr_box *target_geom);
void vertical_check_scroller_root_inside_mon(Client *c,
											 struct wlr_box *geometry);
void horizontal_scroll_adjust_fullandmax(Client *c,
										 struct wlr_box *target_geom);
void scroller_arrange_stack_node(struct ScrollerStackNode *head,
								 struct wlr_box geometry, int32_t gappiv);
void scroller_arrange_stack_vertical_node(struct ScrollerStackNode *head,
										  struct wlr_box geometry,
										  int32_t gappih);
void scroller(Monitor *m);
void vertical_scroller(Monitor *m);
bool scroller_remove_client_in_tag(Monitor *m, uint32_t tag, Client *c);
bool scroller_replace_client_in_tag(Monitor *m, uint32_t tag, Client *old,
									Client *new);
void scroller_insert_stack(Client *c, Client *target_client,
						   bool insert_before);
void scroller_drop_tile(Client *c, Client *closest, int vertical);
Client *scroll_get_stack_head_client(Client *c);
Client *scroll_get_stack_tail_client(Client *c);
void update_scroller_state(Monitor *m);
void scroller_swap_nodes_in_same_stack(struct ScrollerStackNode *n1,
									   struct ScrollerStackNode *n2);
void scroller_swap_different_stacks(struct ScrollerStackNode *head1,
									struct ScrollerStackNode *head2);
void exchange_two_scroller_clients(Client *c1, Client *c2);

 
struct ScrollerStackNode *scroller_node_create(struct TagScrollerState *st,
											   Client *c);

#endif
