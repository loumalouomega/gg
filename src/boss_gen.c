#include "gg/boss.h"

#include <stdio.h>
#include <string.h>

static const char *g_boss_titles[] = {
	"of the Fallen Gate",
	"of Sunken Ash",
	"of the Iron Crypt",
	"of the Hollow Spire",
	"the Undying",
	"the Oathbreaker",
	"of Endless Cinder",
	"of the Fog Keep"
};

static int clamp_int(int v, int lo, int hi)
{
	if (v < lo)
		return lo;
	if (v > hi)
		return hi;
	return v;
}

static void apply_mod_to_move(struct gg_boss_move *m,
			      const struct gg_boss_modifier *mod)
{
	int min_tele = 11;

	if (m->kind == GG_BMOVE_METEOR_RAIN ||
	    m->kind == GG_BMOVE_SCREEN_BEAM ||
	    m->kind == GG_BMOVE_EARTHSHATTER) {
		min_tele = 18;
	}

	m->damage = clamp_int((int)((float)m->damage * mod->dmg_mult + 0.5f),
			      10, 65);
	m->telegraph_ticks = clamp_int(
		(int)((float)m->telegraph_ticks * mod->telegraph_mult + 0.5f),
		min_tele, 30);
	if (m->speed > 0.0f)
		m->speed *= (0.5f + 0.5f * mod->speed_mult);
}

void gg_boss_generate(struct gg_boss *boss, struct gg_rng *rng)
{
	enum gg_boss_template_id primary_id;
	enum gg_boss_template_id secondary_id;
	enum gg_boss_mod_id mod_id;
	const struct gg_boss_template *primary;
	const struct gg_boss_template *secondary;
	const struct gg_boss_modifier *mod;
	uint32_t title_idx;
	uint32_t inherit_a;
	uint32_t inherit_b;
	float hp_variance;
	int i;

	memset(boss, 0, sizeof(*boss));

	primary_id = (enum gg_boss_template_id)gg_rng_range(
		rng, 0, (uint32_t)(GG_BTPL_COUNT - 1));
	secondary_id = (enum gg_boss_template_id)(
		((int)primary_id + 1 +
		 (int)gg_rng_range(rng, 0, (uint32_t)(GG_BTPL_COUNT - 2))) %
		GG_BTPL_COUNT);
	mod_id = (enum gg_boss_mod_id)gg_rng_range(
		rng, 0, (uint32_t)(GG_BMOD_COUNT - 1));

	primary = gg_boss_template_get(primary_id);
	secondary = gg_boss_template_get(secondary_id);
	mod = gg_boss_modifier_get(mod_id);

	boss->primary_id = primary_id;
	boss->secondary_id = secondary_id;
	boss->mod_id = mod_id;
	boss->color = primary->primary_color;
	boss->accent_color = mod->accent_color;
	boss->spawns_embers = mod->spawns_embers;
	boss->heavy_footsteps = primary->heavy_footsteps ||
				(mod_id == GG_BMOD_ARMORED);

	title_idx = gg_rng_range(
		rng, 0,
		(uint32_t)(sizeof(g_boss_titles) / sizeof(g_boss_titles[0]) - 1));

	snprintf(boss->full_name, sizeof(boss->full_name), "%s %s %s",
		 mod->prefix, primary->base_name, g_boss_titles[title_idx]);
	snprintf(boss->lineage, sizeof(boss->lineage), "%s x %s | %s",
		 primary->short_tag, secondary->short_tag, mod->prefix);
	snprintf(boss->quote, sizeof(boss->quote), "%s",
		 gg_boss_random_intro_quote(rng));
	boss->quote_timer = 105;

	hp_variance = 0.92f + gg_rng_float(rng) * 0.16f;
	boss->max_hp = clamp_int(
		(int)((float)primary->base_hp * mod->hp_mult * hp_variance),
		160, 420);
	boss->hp = boss->max_hp;
	boss->max_poise = clamp_int(
		(int)((float)primary->base_poise * mod->hp_mult),
		55, 145);
	boss->poise = boss->max_poise;

	boss->width = primary->width;
	boss->height = primary->height;
	boss->move_speed = primary->move_speed * mod->speed_mult;
	boss->x = 100.0f;
	boss->y = GG_GROUND_Y;
	boss->facing = -1;
	boss->on_ground = 1;
	boss->phase = 1;
	boss->state = GG_BSTATE_IDLE;
	boss->state_timer = 20;
	boss->last_move_idx = -1;
	boss->move_cooldown = 16;

	/* Copy all 5 native moves from primary predefined boss */
	boss->move_count = 0;
	for (i = 0; i < primary->move_count && boss->move_count < 5; i++) {
		boss->moves[boss->move_count] = primary->moves[i];
		apply_mod_to_move(&boss->moves[boss->move_count], mod);
		boss->move_count++;
	}

	/* Procedurally inherit 2 distinct moves from secondary predefined boss */
	inherit_a = gg_rng_range(rng, 0, (uint32_t)(secondary->move_count - 1));
	inherit_b = (inherit_a + 1U +
		     gg_rng_range(rng, 0,
				  (uint32_t)(secondary->move_count - 2))) %
		    (uint32_t)secondary->move_count;

	if (boss->move_count < GG_MAX_BOSS_MOVES) {
		boss->moves[boss->move_count] = secondary->moves[inherit_a];
		apply_mod_to_move(&boss->moves[boss->move_count], mod);
		boss->move_count++;
	}
	if (boss->move_count < GG_MAX_BOSS_MOVES) {
		boss->moves[boss->move_count] = secondary->moves[inherit_b];
		apply_mod_to_move(&boss->moves[boss->move_count], mod);
		boss->move_count++;
	}
}
