#include "melonwc/layout/horizontal.h"
#include "melonwc/common/server.h"
#include "melonwc/common/util.h"
#include "melonwc/manage/client.h"
#include "melonwc/manage/monitor.h"
#include "melonwc/manage/tab.h"

void tile(Monitor *m) {
	int32_t i, n = 0, h, r, ie = server.enable_gaps, mw, my, ty;
	Client *c = NULL;
	Client *fc = NULL;
	double mfact = 0;
	int32_t master_num = 0;
	int32_t stack_num = 0;

	n = m->visible_fake_tiling_clients;
	master_num = m->pertag->nmasters[get_mon_curtag(m)];
	master_num = n > master_num ? master_num : n;
	stack_num = n - master_num;

	if (n == 0)
		return;

	int32_t cur_gappiv = server.enable_gaps ? m->gappiv : 0;
	int32_t cur_gappih = server.enable_gaps ? m->gappih : 0;
	int32_t cur_gappov = server.enable_gaps ? m->gappov : 0;
	int32_t cur_gappoh = server.enable_gaps ? m->gappoh : 0;

	cur_gappiv = config.smartgaps && m->visible_fake_tiling_clients == 1
					 ? 0
					 : cur_gappiv;
	cur_gappih = config.smartgaps && m->visible_fake_tiling_clients == 1
					 ? 0
					 : cur_gappih;
	cur_gappov = config.smartgaps && m->visible_fake_tiling_clients == 1
					 ? 0
					 : cur_gappov;
	cur_gappoh = config.smartgaps && m->visible_fake_tiling_clients == 1
					 ? 0
					 : cur_gappoh;

	wl_list_for_each(fc, &server.clients, link) {
		if (VISIBLEON(fc, m) && ISFAKETILED(fc))
			break;
	}

	mfact = fc->master_mfact_per > 0.0f ? fc->master_mfact_per
										: m->pertag->mfacts[get_mon_curtag(m)];

	if (n > m->pertag->nmasters[get_mon_curtag(m)])
		mw = m->pertag->nmasters[get_mon_curtag(m)]
				 ? (m->w.width + cur_gappih * ie) * mfact
				 : 0;
	else
		mw = m->w.width - 2 * cur_gappoh + cur_gappih * ie;

	i = 0;
	my = ty = cur_gappov;

	int32_t master_surplus_height =
		(m->w.height - 2 * cur_gappov - cur_gappiv * ie * (master_num - 1));
	float master_surplus_ratio = 1.0;

	int32_t slave_surplus_height =
		(m->w.height - 2 * cur_gappov - cur_gappiv * ie * (stack_num - 1));
	float slave_surplus_ratio = 1.0;

	wl_list_for_each(c, &server.clients, link) {
		if (!VISIBLEON(c, m) || !ISFAKETILED(c))
			continue;
		if (i < m->pertag->nmasters[get_mon_curtag(m)]) {
			r = MELONWC_MIN(n, m->pertag->nmasters[get_mon_curtag(m)]) - i;
			if (c->master_inner_per > 0.0f) {
				h = master_surplus_height * c->master_inner_per /
					master_surplus_ratio;
				master_surplus_height = master_surplus_height - h;
				master_surplus_ratio =
					master_surplus_ratio - c->master_inner_per;
				c->master_mfact_per = mfact;
			} else {
				h = (m->w.height - my - cur_gappov -
					 cur_gappiv * ie * (r - 1)) /
					r;
				c->master_inner_per = h / (m->w.height - my - cur_gappov -
										   cur_gappiv * ie * (r - 1));
				c->master_mfact_per = mfact;
			}
			client_tile_resize(c,
							   (struct wlr_box){.x = m->w.x + cur_gappoh,
												.y = m->w.y + my,
												.width = mw - cur_gappih * ie,
												.height = h},
							   0);
			my += h +
				  cur_gappiv * ie; 
		} else {
			r = n - i;
			if (c->stack_inner_per > 0.0f) {
				h = slave_surplus_height * c->stack_inner_per /
					slave_surplus_ratio;
				slave_surplus_height = slave_surplus_height - h;
				slave_surplus_ratio = slave_surplus_ratio - c->stack_inner_per;
				c->master_mfact_per = mfact;
			} else {
				h = (m->w.height - ty - cur_gappov -
					 cur_gappiv * ie * (r - 1)) /
					r;
				c->stack_inner_per = h / (m->w.height - ty - cur_gappov -
										  cur_gappiv * ie * (r - 1));
				c->master_mfact_per = mfact;
			}

			client_tile_resize(
				c,
				(struct wlr_box){.x = m->w.x + mw + cur_gappoh,
								 .y = m->w.y + ty,
								 .width = m->w.width - mw - 2 * cur_gappoh,
								 .height = h},
				0);
			ty += h +
				  cur_gappiv * ie; 
		}
		i++;
	}
}
