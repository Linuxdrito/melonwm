#include "melonwc/animation/tag.h"
#include "melonwc/animation/client.h"
#include "melonwc/common/server.h"
#include "melonwc/common/util.h"
#include "melonwc/layout/layout.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/monitor.h"
#include "melonwc/manage/tab.h"

void set_tagin_animation(Monitor *m, Client *c) {
	if (c->animation.running) {
		c->animainit_geom.x = c->animation.current.x;
		c->animainit_geom.y = c->animation.current.y;
		return;
	}

	if ((c->isglobal || c->isunglobal) ||
		(c->tags & (1 << (m->pertag->prevtag - 1)) &&
		 c->tags & (1 << (m->pertag->curtag - 1)))) {
		c->animation.tagouting = false;
		c->animation.tagouted = false;
		c->animation.tagining = false;
		c->animation.action = MOVE;
		return;
	}

	bool going_forward = m->carousel_anim_dir
							 ? m->carousel_anim_dir > 0
							 : m->pertag->curtag > m->pertag->prevtag;

	if (going_forward) {

		c->animainit_geom.x = config.tag_animation_direction == VERTICAL
								  ? c->animation.current.x
								  : MELONWC_MAX(c->mon->m.x + c->mon->m.width,
											  c->geom.x + c->mon->m.width);
		c->animainit_geom.y = config.tag_animation_direction == VERTICAL
								  ? MELONWC_MAX(c->mon->m.y + c->mon->m.height,
											  c->geom.y + c->mon->m.height)
								  : c->animation.current.y;

	} else {

		c->animainit_geom.x = config.tag_animation_direction == VERTICAL
								  ? c->animation.current.x
								  : MELONWC_MIN(m->m.x - c->geom.width,
											  c->geom.x - c->mon->m.width);
		c->animainit_geom.y = config.tag_animation_direction == VERTICAL
								  ? MELONWC_MIN(m->m.y - c->geom.height,
											  c->geom.y - c->mon->m.height)
								  : c->animation.current.y;
	}
}

void set_arrange_visible(Monitor *m, Client *c, bool want_animation) {
	c->tag_visible = true;

	bool was_enabled = c->scene->node.enabled;
	bool in_place = was_enabled && !c->animation.running &&
					wlr_box_equal(&c->animation.current, &c->geom);
	bool tag_switch = !in_place && !c->animation.tag_from_rule &&
					  want_animation &&
					  m->pertag->prevtag != 0 && m->pertag->curtag != 0 &&
					  client_animations_enabled(c);

	c->is_clip_to_hide = false;
	client_update_visibility(c);

	 
	if (SCRATCHPAD_SHOWN(c) && c->scratchpad_tagin) {
		c->scratchpad_tagin = false;
		c->animation.tag_from_rule = false;
		c->animation.tagouted = false;
		 
		bool reversing =
			c->animation.tagouting && c->animation.running &&
			!wlr_box_equal(&c->animation.current, &c->animation.initial);
		c->animation.tagouting = false;
		if (client_animations_enabled(c)) {
			c->animation.tagining = true;
			c->animainit_geom = c->geom;
			if (reversing) {
				c->animainit_geom.x = c->animation.current.x;
				c->animainit_geom.y = c->animation.current.y;
			} else {
				c->animainit_geom.y = c->mon->m.y - c->geom.height;
			}
		} else {
			c->animation.tagining = false;
			c->animainit_geom.x = c->animation.current.x;
			c->animainit_geom.y = c->animation.current.y;
		}
		resize(c, c->geom, (ResizeOpts){0});
		return;
	}

	 
	if (c->tags & TAG0_MASK) {
		c->animation.tag_from_rule = false;
		c->animation.tagouting = false;
		c->animation.tagouted = false;
		if (want_animation && client_animations_enabled(c)) {
			c->animation.tagining = true;
			c->animainit_geom = c->geom;
			c->animainit_geom.y = c->mon->m.y - c->geom.height;
		} else {
			c->animainit_geom.x = c->animation.current.x;
			c->animainit_geom.y = c->animation.current.y;
		}
		resize(c, c->geom, (ResizeOpts){0});
		return;
	}

	if (tag_switch) {
		c->animation.tagining = true;
		set_tagin_animation(m, c);
	} else {
		c->animainit_geom.x = c->animation.current.x;
		c->animainit_geom.y = c->animation.current.y;
	}

	c->animation.tag_from_rule = false;
	c->animation.tagouting = false;
	c->animation.tagouted = false;
	resize(c, c->geom, (ResizeOpts){0});
}

void set_tagout_animation(Monitor *m, Client *c) {
	if ((c->isglobal || c->isunglobal) ||
		(c->tags & (1 << (m->pertag->prevtag - 1)) &&
		 c->tags & (1 << (m->pertag->curtag - 1)))) {
		c->animation.tagouting = false;
		c->animation.tagouted = false;
		c->animation.tagining = false;
		c->animation.action = MOVE;
		return;
	}

	bool going_forward = m->carousel_anim_dir
							 ? m->carousel_anim_dir > 0
							 : m->pertag->curtag > m->pertag->prevtag;
	if (going_forward) {
		c->pending = c->geom;
		c->pending.x = config.tag_animation_direction == VERTICAL
						   ? c->animation.current.x
						   : MELONWC_MIN(c->mon->m.x - c->geom.width,
									   c->geom.x - c->mon->m.width);
		c->pending.y = config.tag_animation_direction == VERTICAL
						   ? MELONWC_MIN(c->mon->m.y - c->geom.height,
									   c->geom.y - c->mon->m.height)
						   : c->animation.current.y;

		resize(c, c->geom, (ResizeOpts){.interact = 0});
	} else {
		c->pending = c->geom;
		c->pending.x = config.tag_animation_direction == VERTICAL
						   ? c->animation.current.x
						   : MELONWC_MAX(c->mon->m.x + c->mon->m.width,
									   c->geom.x + c->mon->m.width);
		c->pending.y = config.tag_animation_direction == VERTICAL
						   ? MELONWC_MAX(c->mon->m.y + c->mon->m.height,
									   c->geom.y + c->mon->m.height)
						   : c->animation.current.y;
		resize(c, c->geom, (ResizeOpts){.interact = 0});
	}
}
void set_arrange_hidden(Monitor *m, Client *c, bool want_animation) {
	c->tag_visible = false;


	if (!(c->tags & TAG0_MASK) && c->is_in_scratchpad && c->isminimized) {
		if (client_animations_enabled(c) && !c->animation.tagouted) {
			c->animation.tagouting = true;
			c->animation.tagining = false;
			c->pending = c->geom;
			c->pending.y = c->mon->m.y - c->geom.height;
			resize(c, c->geom, (ResizeOpts){.interact = 0});
		} else {
			c->animation.running = false;
			c->animation.tagouting = false;
			c->animation.tagining = false;
			client_update_visibility(c);
			c->animainit_geom = c->current = c->pending = c->animation.current =
				c->geom;
		}
		return;
	}

	 

	if (c->tags & TAG0_MASK) {
		if (want_animation && client_animations_enabled(c) &&
			!c->animation.tagouted) {
			c->animation.tagouting = true;
			c->animation.tagining = false;
			c->pending = c->geom;
			c->pending.y = c->mon->m.y - c->geom.height;
			resize(c, c->geom, (ResizeOpts){.interact = 0});
		} else {
			c->animation.running = false;
			c->animation.tagouting = false;
			c->animation.tagining = false;
			client_update_visibility(c);
			c->animainit_geom = c->current = c->pending = c->animation.current =
				c->geom;
		}
		return;
	}

	if (!c->is_tab_hidden &&
		!c->animation.tagouted && (c->tags & (1 << (m->pertag->prevtag - 1))) &&
		m->pertag->prevtag != 0 && m->pertag->curtag != 0 &&
		client_animations_enabled(c)) {
		c->animation.tagouting = true;
		c->animation.tagining = false;
		set_tagout_animation(m, c);
	} else {
		c->animation.running = false;
		c->animation.tagining = false;
		c->animation.tagouting = false;
		c->animation.tagouted = true;
		client_update_visibility(c);
		c->animainit_geom = c->current = c->pending = c->animation.current =
			c->geom;
	}
}
