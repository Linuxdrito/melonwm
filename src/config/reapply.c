#include "mango/config/parse.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "mango/common/server.h"
#include "mango/common/util.h"
#include "mango/dispatch/bind.h"
#include "mango/layout/layout.h"
#include "mango/layout/tag_ratio.h"
#include "mango/manage/monitor.h"

void set_env(void) {
	for (int32_t i = 0; i < config.env_count; i++) {
		setenv(config.env[i].type, config.env[i].value, 1);
	}
}

void run_exec(void) {
	Arg arg;

	for (int32_t i = 0; i < config.exec_count; i++) {
		arg.v = config.exec[i];
		spawn_shell(&arg);
	}
}

void run_exec_once(void) {
	Arg arg;

	for (int32_t i = 0; i < config.exec_once_count; i++) {
		arg.v = config.exec_once[i];
		spawn_shell(&arg);
	}
}

static void apply_explicit_xcursor_env(void) {
	for (int32_t i = 0; i < config.env_count; i++) {
		if (config.env[i].type &&
			(strcmp(config.env[i].type, "XCURSOR_SIZE") == 0 ||
			 strcmp(config.env[i].type, "XCURSOR_THEME") == 0)) {
			setenv(config.env[i].type, config.env[i].value, 1);
		}
	}
}

void set_xcursor_env(void) {
	if (config.cursor_size > 0) {
		char size_str[16];
		snprintf(size_str, sizeof(size_str), "%d", config.cursor_size);
		setenv("XCURSOR_SIZE", size_str, 1);
	} else {
		setenv("XCURSOR_SIZE", "24", 1);
	}

	if (config.cursor_theme) {
		setenv("XCURSOR_THEME", config.cursor_theme, 1);
	}

	 

	apply_explicit_xcursor_env();
}

void tag_slot_set_defaults(Monitor *m, uint32_t tag) {
	m->pertag->nmasters[tag] = config.default_nmaster;
	m->pertag->mfacts[tag] = config.default_mfact;
	m->pertag->config_ltidxs[tag] = &layouts[0];
	m->pertag->scroller_default_proportion[tag] =
		config.scroller_default_proportion;
	m->pertag->scroller_default_proportion_single[tag] =
		config.scroller_default_proportion_single;
	m->pertag->scroller_ignore_proportion_single[tag] =
		config.scroller_ignore_proportion_single;
}

bool tag_rule_matches_monitor(const ConfigTagRule *tr, Monitor *m) {
	if (tr->monitor_name != NULL &&
		!regex_match(tr->monitor_name, m->wlr_output->name))
		return false;
	if (tr->monitor_make != NULL &&
		(m->wlr_output->make == NULL ||
		 strcmp(tr->monitor_make, m->wlr_output->make) != 0))
		return false;
	if (tr->monitor_model != NULL &&
		(m->wlr_output->model == NULL ||
		 strcmp(tr->monitor_model, m->wlr_output->model) != 0))
		return false;
	if (tr->monitor_serial != NULL &&
		(m->wlr_output->serial == NULL ||
		 strcmp(tr->monitor_serial, m->wlr_output->serial) != 0))
		return false;
	return true;
}

void tag_rule_apply_to_slot(Monitor *m, const ConfigTagRule *tr, uint32_t tag) {
	int32_t jk;

	for (jk = 0; jk < LENGTH(layouts); jk++) {
		if (tr->layout_name && strcmp(layouts[jk].name, tr->layout_name) == 0)
			m->pertag->config_ltidxs[tag] = &layouts[jk];
	}

	if (tr->no_hide >= 0)
		m->pertag->no_hide[tag] = tr->no_hide;
	if (tr->nmaster >= 1)
		m->pertag->nmasters[tag] = tr->nmaster;
	if (tr->mfact > 0.0f)
		m->pertag->mfacts[tag] = tr->mfact;
	if (tr->no_render_border >= 0)
		m->pertag->no_render_border[tag] = tr->no_render_border;
	if (tr->open_as_floating >= 0)
		m->pertag->open_as_floating[tag] = tr->open_as_floating;
	if (tr->scroller_default_proportion > 0.0f)
		m->pertag->scroller_default_proportion[tag] =
			tr->scroller_default_proportion;
	if (tr->scroller_default_proportion_single > 0.0f)
		m->pertag->scroller_default_proportion_single[tag] =
			tr->scroller_default_proportion_single;
	if (tr->scroller_ignore_proportion_single >= 0)
		m->pertag->scroller_ignore_proportion_single[tag] =
			tr->scroller_ignore_proportion_single;
}

void parse_tagrule(Monitor *m) {
	int32_t i;
	const Layout *prev_config_ltidxs[PERTAG_SLOTS];

	for (i = 0; i < PERTAG_SLOTS; i++)
		prev_config_ltidxs[i] = m->pertag->config_ltidxs[i];

	
	for (i = 0; i <= config.tag_num; i++)
		tag_slot_set_defaults(m, i);

	for (i = 0; i < config.tag_rules_count; i++) {
		const ConfigTagRule *tr = &config.tag_rules[i];

		if (tag_rule_matches_monitor(tr, m) &&
			(tr->id_wildcard || tr->id <= config.tag_num)) {
			int32_t tag_id_start = tr->id_wildcard ? 0 : tr->id;
			int32_t tag_id_end = tr->id_wildcard ? config.tag_num : tr->id;
			int32_t ti;

			for (ti = tag_id_start; ti <= tag_id_end; ti++)
				tag_rule_apply_to_slot(m, tr, ti);
		}
	}

	for (i = 0; i <= config.tag_num; i++) {
		if (prev_config_ltidxs[i] != m->pertag->config_ltidxs[i])
			m->pertag->ltidxs[i] = m->pertag->config_ltidxs[i];
	}

	for (i = 1; i <= config.tag_num; i++) {
		if (m->pertag->mfacts[i] > 0.0f)
			tag_ratio_state_set_master_mfact(m, i, m->pertag->mfacts[i]);
	}
}
