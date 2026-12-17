#include "melonwc/layout/arrange.h"
#include "melonwc/animation/tag.h"
#include "melonwc/common/server.h"
#include "melonwc/dispatch/bind.h"
#include "melonwc/input/pointer.h"
#include "melonwc/ipc/ipc.h"
#include "melonwc/layout/layout.h"
#include "melonwc/layout/tag_ratio.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/misc.h"
#include "melonwc/manage/monitor.h"
#include "melonwc/manage/tab.h"
#include <assert.h>
#include <wlr/types/wlr_cursor.h>

void set_size_per(Monitor *m, Client *c, bool reset_proportion) {
	Client *fc = NULL;
	bool found = false;

	if (!m || !c)
		return;

	uint32_t tag = get_mon_curtag(m);
	bool keep_own = !reset_proportion &&
					(c->master_size_weight > 0.0 || c->stack_size_weight > 0.0);

	c->master_mfact_per = m->pertag->mfacts[tag];
	wl_list_for_each(fc, &server.clients, link) {
		if (fc == c || !VISIBLEON(fc, m) || !ISTILED(fc) ||
			fc->master_mfact_per <= 0.0)
			continue;
		c->master_mfact_per = fc->master_mfact_per;
		break;
	}

	if (keep_own) {
		return;
	}

	 
	wl_list_for_each(fc, &server.clients, link) {
		if (VISIBLEON(fc, m) && ISTILED(fc) && fc != c) {
			c->master_size_weight = fc->master_size_weight;
			c->stack_size_weight = fc->stack_size_weight;
			found = true;
			break;
		}
	}

	if (!found || c->master_size_weight <= 0.0 || c->stack_size_weight <= 0.0) {
		c->master_size_weight = 1.0;
		c->stack_size_weight = 1.0;
	}

	c->master_inner_per = c->master_size_weight;
	c->stack_inner_per = c->stack_size_weight;

}

 
static void persist_tile_size_weights(Monitor *m) {
	Client *c = NULL;

	wl_list_for_each(c, &server.clients, link) {
		if (!VISIBLEON(c, m) || !ISFAKETILED(c))
			continue;
		if (c->ismaster)
			c->master_size_weight = c->master_inner_per;
		else
			c->stack_size_weight = c->stack_inner_per;
	}
}

void resize_tile_master_horizontal(Client *gc, bool isdrag, int32_t offsetx,
								   int32_t offsety, int32_t type) {
	Client *tc = NULL;
	float delta_x, delta_y;
	Client *next = NULL;
	Client *prev = NULL;
	Client *nextnext = NULL;
	Client *prevprev = NULL;
	struct wl_list *node;
	bool begin_find_nextnext = false;
	bool begin_find_prevprev = false;

	 
	for (node = gc->link.next; node != &server.clients; node = node->next) {
		tc = wl_container_of(node, tc, link);
		if (begin_find_nextnext && VISIBLEON(tc, gc->mon) && ISTILED(tc)) {
			nextnext = tc;
			break;
		}
		if (!begin_find_nextnext && VISIBLEON(tc, gc->mon) && ISTILED(tc)) {
			next = tc;
			begin_find_nextnext = true;
			continue;
		}
	}

	 
	for (node = gc->link.prev; node != &server.clients; node = node->prev) {
		tc = wl_container_of(node, tc, link);
		if (begin_find_prevprev && VISIBLEON(tc, gc->mon) && ISTILED(tc)) {
			prevprev = tc;
			break;
		}
		if (!begin_find_prevprev && VISIBLEON(tc, gc->mon) && ISTILED(tc)) {
			prev = tc;
			begin_find_prevprev = true;
			continue;
		}
	}

	if (!server.start_drag_window && isdrag) {
		server.drag_begin_cursor_x = server.cursor->x;
		server.drag_begin_cursor_y = server.cursor->y;
		server.start_drag_window = true;
		gc->old_master_mfact_per = gc->master_mfact_per;
		gc->old_master_inner_per = gc->master_inner_per;
		gc->old_stack_inner_per = gc->stack_inner_per;
		gc->cursor_in_upper_half =
			server.cursor->y < gc->geom.y + gc->geom.height / 2;
		gc->cursor_in_left_half =
			server.cursor->x < gc->geom.x + gc->geom.width / 2;
		gc->drag_begin_geom = gc->geom;
	} else {
		if (isdrag) {
			offsetx = server.cursor->x - server.drag_begin_cursor_x;
			offsety = server.cursor->y - server.drag_begin_cursor_y;
		} else {
			gc->old_master_mfact_per = gc->master_mfact_per;
			gc->old_master_inner_per = gc->master_inner_per;
			gc->old_stack_inner_per = gc->stack_inner_per;
			gc->drag_begin_geom = gc->geom;
			gc->cursor_in_upper_half = true;
			gc->cursor_in_left_half = false;
		}

		if (gc->ismaster) {
			delta_x = (float)(offsetx) * (gc->old_master_mfact_per) /
					  gc->drag_begin_geom.width;
			delta_y = (float)(offsety) * (gc->old_master_inner_per) /
					  gc->drag_begin_geom.height;
		} else {
			delta_x = (float)(offsetx) * (1 - gc->old_master_mfact_per) /
					  gc->drag_begin_geom.width;
			delta_y = (float)(offsety) * (gc->old_stack_inner_per) /
					  gc->drag_begin_geom.height;
		}

		bool moving_up, moving_down;
		if (!isdrag) {
			moving_up = offsety < 0;
			moving_down = offsety > 0;
		} else {
			moving_up = server.cursor->y < server.drag_begin_cursor_y;
			moving_down = server.cursor->y > server.drag_begin_cursor_y;
		}

		if (gc->ismaster && !prev) {
			if (moving_up)
				delta_y = -fabsf(delta_y);
			else
				delta_y = fabsf(delta_y);
		} else if (gc->ismaster && next && !next->ismaster) {
			if (moving_up)
				delta_y = fabsf(delta_y);
			else
				delta_y = -fabsf(delta_y);
		} else if (!gc->ismaster && prev && prev->ismaster) {
			if (moving_up)
				delta_y = -fabsf(delta_y);
			else
				delta_y = fabsf(delta_y);
		} else if (!gc->ismaster && !next) {
			if (moving_up)
				delta_y = fabsf(delta_y);
			else
				delta_y = -fabsf(delta_y);
		} else if ((gc->cursor_in_upper_half && moving_up) ||
				   (!gc->cursor_in_upper_half && moving_down)) {
			delta_y = fabsf(delta_y) * 2;
		} else {
			delta_y = -fabsf(delta_y) * 2;
		}


		float new_master_mfact_per = gc->old_master_mfact_per + delta_x;
		float new_master_inner_per = gc->old_master_inner_per + delta_y;
		float new_stack_inner_per = gc->old_stack_inner_per + delta_y;

		new_master_mfact_per = fmaxf(0.1f, fminf(0.9f, new_master_mfact_per));
		new_master_inner_per = fmaxf(0.1f, fminf(0.9f, new_master_inner_per));
		new_stack_inner_per = fmaxf(0.1f, fminf(0.9f, new_stack_inner_per));

		
		
		
		if (isdrag) {
			if (gc->ismaster) {
				 

				float cur_other_sum = 1.0f - gc->master_inner_per;
				float new_other_sum = 1.0f - new_master_inner_per;
				if (cur_other_sum > 0.001f) {
					float scale = new_other_sum / cur_other_sum;
					wl_list_for_each(tc, &server.clients, link) {
						if (VISIBLEON(tc, gc->mon) && ISTILED(tc) &&
							tc->ismaster && tc != gc)
							tc->master_inner_per *= scale;
					}
				}
			} else {
				 
				 

				float cur_other_sum = 1.0f - gc->stack_inner_per;
				float new_other_sum = 1.0f - new_stack_inner_per;
				if (cur_other_sum > 0.001f) {
					float scale = new_other_sum / cur_other_sum;
					wl_list_for_each(tc, &server.clients, link) {
						if (VISIBLEON(tc, gc->mon) && ISTILED(tc) &&
							!tc->ismaster && tc != gc)
							tc->stack_inner_per *= scale;
						}
				}
			}
		} else {
			 
			wl_list_for_each(tc, &server.clients, link) {
				if (!VISIBLEON(tc, gc->mon) || !ISTILED(tc))
					continue;
				if (tc != gc) {
					if (!tc->ismaster && new_stack_inner_per != 1.0f &&
						gc->old_stack_inner_per != 1.0f)
						tc->stack_inner_per = (1 - new_stack_inner_per) /
											  (1 - gc->old_stack_inner_per) *
											  tc->stack_inner_per;
					if (tc->ismaster && new_master_inner_per != 1.0f &&
						gc->old_master_inner_per != 1.0f)
						tc->master_inner_per =
							(1.0f - new_master_inner_per) /
							(1.0f - gc->old_master_inner_per) *
							tc->master_inner_per;
				}
			}
		}

		 
		gc->master_inner_per = new_master_inner_per;
		gc->stack_inner_per = new_stack_inner_per;

		tag_ratio_state_set_master_mfact(gc->mon, get_mon_curtag(gc->mon),
										 new_master_mfact_per);

		persist_tile_size_weights(gc->mon);

		arrange(gc->mon, false, false);
	}
}





void resize_tile_client(Client *gc, bool isdrag, int32_t offsetx,
						int32_t offsety) {
	if (!gc || gc->isfullscreen || gc->ismaximizescreen || !gc->mon)
		return;

	if (gc->mon->last_resize_frame == gc->mon->frame_serial)
		return;
	gc->mon->last_resize_frame = gc->mon->frame_serial;
	gc->mon->resize_ignore_skip_frame = true;

	resize_tile_master_horizontal(gc, isdrag, offsetx, offsety, TILE);
}

 



void check_size_per_valid(Client *c) {
	if (c->ismaster) {
		assert(c->master_inner_per > 0.0f && c->master_inner_per <= 1.0f);
	} else {
		assert(c->stack_inner_per > 0.0f && c->stack_inner_per <= 1.0f);
	}
}

bool special_keep_bg_client(Monitor *m, Client *c) {
	return is_special_active(m) && !c->isminimized &&
		   ((m->pertag->prevtag > 0 &&
			 (c->tags & (1 << (m->pertag->prevtag - 1)))) ||
			(c->tags & (m->tagset[m->seltags ^ 1] & ~TAG0_MASK)));
}
void reset_size_per_mon(Monitor *m, double total_left_stack_weight,
						double total_right_stack_weight,
						double total_stack_weight, double total_master_weight,
						int32_t master_num, int32_t stack_num) {
	Client *c = NULL;
	int32_t i = 0;
	uint32_t tag = get_mon_curtag(m);
	uint32_t nmasters = m->pertag->nmasters[tag];

	wl_list_for_each(c, &server.clients, link) {
		if (!VISIBLEON(c, m) || !ISFAKETILED(c))
			continue;

		if (total_master_weight > 0.0 && i < nmasters) {
			c->ismaster = true;
			c->master_inner_per = c->master_size_weight / total_master_weight;

			c->stack_inner_per =
				total_stack_weight > 0.0
					? c->stack_size_weight /
						  (total_stack_weight + c->stack_size_weight)
					: 1.0f;
		} else {
			c->ismaster = false;
			c->master_inner_per =
				total_master_weight > 0.0
					? c->master_size_weight /
						  (total_master_weight + c->master_size_weight)
					: (master_num > 0 ? 1.0f / master_num : 1.0f);

			c->stack_inner_per =
				total_stack_weight > 0.0
					? c->stack_size_weight / total_stack_weight
					: (stack_num > 0 ? 1.0f / stack_num : 1.0f);
		}
		i++;

		check_size_per_valid(c);
	}
}


void pre_calculate_before_arrange(Monitor *m, bool want_animation,
								  bool from_view, bool only_calculate) {
	Client *c = NULL;
	double total_stack_weight = 0;
	double total_master_weight = 0;
	double total_right_stack_weight = 0;
	double total_left_stack_weight = 0;
	int32_t i = 0;
	int32_t nmasters = 0;
	int32_t stack_index = 0;
	int32_t master_num = 0;
	int32_t stack_num = 0;

	m->visible_clients = 0;
	m->visible_tiling_clients = 0;
	m->visible_fake_tiling_clients = 0;
	m->hide_clients = 0;

	uint32_t tag = get_mon_curtag(m);
	const Layout *cur_layout = m->pertag->ltidxs[tag];
	if (layout_uses_tag_ratios(cur_layout))
		tag_ratio_state_begin(m, tag, from_view);

	wl_list_for_each(c, &server.clients, link) {
		if (c->group_bar && c->group_bar->scene->node.enabled) {
			client_check_tab_node_visible(c);
		}

		if (c->mon == m && (c->isglobal || c->isunglobal)) {
			c->tags = m->tagset[m->seltags];
		}

		if (from_view && m->sel == NULL && c->isglobal && VISIBLEON(c, m)) {
			client_focus(c, 1);
		}

		if (c->isminimized) {
			m->hide_clients++;
		}

		if (VISIBLEON(c, m)) {
			if (!c->isunglobal)
				m->visible_clients++;

			if (ISTILED(c)) {
				m->visible_tiling_clients++;

				 
			}

			if (ISFAKETILED(c)) {
				m->visible_fake_tiling_clients++;
			}
		}
	}

	nmasters = m->pertag->nmasters[get_mon_curtag(m)];

	wl_list_for_each(c, &server.clients, link) {
		if (c->iskilling)
			continue;

		if (c->mon == m) {
			if (VISIBLEON(c, m)) {
				if (ISFAKETILED(c)) {
					if (c->master_size_weight <= 0.0)
						c->master_size_weight = 1.0;
					if (c->stack_size_weight <= 0.0)
						c->stack_size_weight = 1.0;

					if (i < nmasters) {
						master_num++;
						total_master_weight += c->master_size_weight;
					} else {
						stack_num++;
						total_stack_weight += c->stack_size_weight;
						stack_index = i - nmasters;
						if ((stack_index % 2) ^
							(m->visible_tiling_clients % 2 == 0)) {
							c->isleftstack = false;
							total_right_stack_weight += c->stack_size_weight;
						} else {
							c->isleftstack = true;
							total_left_stack_weight += c->stack_size_weight;
						}
					}
					i++;
				}

				if (!only_calculate)
					set_arrange_visible(m, c, want_animation);
			} else if (special_keep_bg_client(m, c)) {
				c->tag_visible = true;
				client_update_visibility(c);
				c->animation.running = false;
				c->animation.tagining = false;
				c->animation.tagouting = false;
			} else if (!only_calculate && c != server.grab_client) {
				set_arrange_hidden(m, c, want_animation);
			}

			if (!only_calculate)
				client_sync_layer(c);
		}

		if (!only_calculate && c->mon == m && c->ismaximizescreen &&
			!c->animation.tagouted && !c->animation.tagouting &&
			VISIBLEON(c, m)) {
			reset_maximizescreen_size(c);
		}
	}

	reset_size_per_mon(m, total_left_stack_weight, total_right_stack_weight,
					   total_stack_weight, total_master_weight, master_num,
					   stack_num);

	special_update_dim(m);
}


uint32_t tag_remap_mask(uint32_t tags, const uint32_t *map) {
	uint32_t out = tags & ~server.tagmask;
	uint32_t i;

	for (i = 1; i <= (uint32_t)config.tag_num; i++) {
		if (tags & (1u << (i - 1)))
			out |= map[i] ? (1u << (map[i] - 1)) : (1u << (i - 1));
	}
	return out;
}


void tag_gather_reset_slot(Monitor *m, uint32_t tag) {
	int32_t i;

	tag_slot_set_defaults(m, tag);
	m->pertag->no_hide[tag] = 0;
	m->pertag->no_render_border[tag] = 0;
	m->pertag->open_as_floating[tag] = 0;
	m->pertag->tab_state[tag] = NULL;
	tag_ratio_state_reset(m, tag);

	for (i = 0; i < config.tag_rules_count; i++) {
		const ConfigTagRule *tr = &config.tag_rules[i];

		if (tag_rule_matches_monitor(tr, m) &&
			(tr->id_wildcard || tr->id == (int32_t)tag))
			tag_rule_apply_to_slot(m, tr, tag);
	}
	m->pertag->ltidxs[tag] = m->pertag->config_ltidxs[tag];
}


void tag_gather_move_pertag(Monitor *m, uint32_t dst, uint32_t src) {
	m->pertag->nmasters[dst] = m->pertag->nmasters[src];
	m->pertag->mfacts[dst] = m->pertag->mfacts[src];
	m->pertag->no_hide[dst] = m->pertag->no_hide[src];
	m->pertag->no_render_border[dst] = m->pertag->no_render_border[src];
	m->pertag->open_as_floating[dst] = m->pertag->open_as_floating[src];
	m->pertag->config_ltidxs[dst] = m->pertag->config_ltidxs[src];
	m->pertag->ltidxs[dst] = m->pertag->ltidxs[src];
	m->pertag->tab_state[dst] = m->pertag->tab_state[src];
	tag_ratio_state_move(m, dst, src);
	tag_gather_reset_slot(m, src);
}


void tag_gather_apply(Monitor *m) {
	Client *c;
	uint32_t occupied = 0;
	uint32_t map[tag_num_MAX + 1] = {0};
	uint32_t i, next = 1, k;
	bool changed = false;

	if (!m || m->iscleanuping)
		return;

	
	wl_list_for_each(c, &server.clients, link) {
		if (c->mon == m && !c->iskilling && !(c->tags & TAG0_MASK))
			occupied |= c->tags & server.tagmask;
	}
	
	occupied |= m->tagset[m->seltags] & server.tagmask;

	
	for (i = 1; i <= (uint32_t)config.tag_num; i++) {
		if (occupied & (1u << (i - 1))) {
			map[i] = next++;
			if (map[i] != i)
				changed = true;
		} else {
			map[i] = 0;
		}
	}

	if (!changed)
		return;

	
	wl_list_for_each(c, &server.clients, link) {
		if (c->mon != m || c->iskilling || (c->tags & TAG0_MASK))
			continue;
		c->tags = tag_remap_mask(c->tags, map);
	}

	
	m->tagset[m->seltags] = tag_remap_mask(m->tagset[m->seltags], map);
	m->tagset[m->seltags ^ 1] = tag_remap_mask(m->tagset[m->seltags ^ 1], map);

	
	if (m->pertag->curtag <= (uint32_t)config.tag_num && map[m->pertag->curtag])
		m->pertag->curtag = map[m->pertag->curtag];
	if (m->pertag->prevtag <= (uint32_t)config.tag_num &&
		map[m->pertag->prevtag])
		m->pertag->prevtag = map[m->pertag->prevtag];

	
	
	for (i = 1; i <= (uint32_t)config.tag_num; i++) {
		if (map[i] && map[i] != i)
			tag_gather_move_pertag(m, map[i], i);
	}

	
	k = next - 1;
	for (i = k + 1; i <= (uint32_t)config.tag_num; i++)
		tag_gather_reset_slot(m, i);
}

Layout layouts[] = {
	{"T", tile, "tile", TILE},
};



bool special_handle_empty_view(Monitor *m, bool from_view) {
	if (!is_special_active(m)) {
		m->special_empty_view = false;
		return false;
	}
	if (special_has_clients(m)) {
		m->special_empty_view = false;
		return false;
	}
	if (from_view) {
		m->special_empty_view = true;
		return false;
	}
	if (!m->special_empty_view) {
		toggle_special_tag_mon(m);
		return true;
	}
	return false;
}
void arrange(Monitor *m, bool want_animation, bool from_view) {

	if (!m || m->iscleanuping)
		return;

	if (!m->wlr_output->enabled)
		return;

	if (!m->sel) {
		m->sel = client_focus_top(m);
	}

	if (special_handle_empty_view(m, from_view))
		return;

	pre_calculate_before_arrange(m, want_animation, from_view, false);
	 

	tab_sync_monitor(m);

	bool is_tag0 = is_special_active(m);
	special_sync_top_layer(is_tag0);
	int32_t saved_oh = m->gappoh, saved_ov = m->gappov;
	int32_t saved_ih = m->gappih, saved_iv = m->gappiv;

	if (is_tag0) {
		m->gappoh = m->special_gappoh;
		m->gappov = m->special_gappov;
		m->gappih = m->special_gappih;
		m->gappiv = m->special_gappiv;
	}

	{
		uint32_t tag = get_mon_curtag(m);
		const Layout *layout = m->pertag->ltidxs[tag];
		layout->arrange(m);
		if (layout_uses_tag_ratios(layout))
			sync_tag_ratio_state_from_clients(m, tag);
	}

	if (is_tag0) {
		m->gappoh = saved_oh;
		m->gappov = saved_ov;
		m->gappih = saved_ih;
		m->gappiv = saved_iv;
	}

	
	if (config.tag_gather) {
		tag_gather_apply(m);
	}

	if (!server.start_drag_window) {
		pointer_process_motion(0, NULL, 0, 0, 0, 0);
		check_idle_inhibitor(NULL);
	}

	printstatus(IPC_WATCH_ARRANGGE);
}
