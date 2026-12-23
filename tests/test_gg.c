#include "gg/boss.h"
#include "gg/player.h"
#include "gg/render.h"
#include "gg/rng.h"
#include "gg/world.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

#define EXPECT(cond, msg)                                                  \
	do {                                                               \
		if (!(cond)) {                                             \
			fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__,    \
				__LINE__, (msg));                          \
			g_failures++;                                      \
		}                                                          \
	} while (0)

static int has_popup(const struct gg_world *w, const char *needle)
{
	int i;

	for (i = 0; i < GG_MAX_POPUPS; i++) {
		if (w->popups[i].active &&
		    strstr(w->popups[i].text, needle) != NULL)
			return 1;
	}
	return 0;
}

static int has_afterimage(const struct gg_world *w)
{
	int i;

	for (i = 0; i < GG_MAX_AFTERIMAGES; i++) {
		if (w->afterimages[i].active)
			return 1;
	}
	return 0;
}

static int count_active_hazards(const struct gg_world *w)
{
	int i;
	int c = 0;

	for (i = 0; i < GG_MAX_HAZARDS; i++) {
		if (w->hazards[i].active)
			c++;
	}
	return c;
}

static void test_rng_determinism(void)
{
	struct gg_rng a;
	struct gg_rng b;
	int i;

	gg_rng_seed(&a, 424242ULL);
	gg_rng_seed(&b, 424242ULL);

	for (i = 0; i < 64; i++) {
		EXPECT(gg_rng_next(&a) == gg_rng_next(&b),
		       "RNG must be deterministic for identical seeds");
	}

	for (i = 0; i < 64; i++) {
		uint32_t v = gg_rng_range(&a, 3, 7);
		EXPECT(v >= 3 && v <= 7, "RNG range must stay within bounds");
	}
}

static void test_procedural_boss_generation(void)
{
	uint64_t seed;
	struct gg_boss b1;
	struct gg_boss b2;
	struct gg_rng r1;
	struct gg_rng r2;
	int seen_templates[GG_BTPL_COUNT];
	int seen_mods[GG_BMOD_COUNT];
	int seen_kinds[10];
	int distinct_quotes = 0;
	char first_quote[96];
	int i;

	memset(seen_templates, 0, sizeof(seen_templates));
	memset(seen_mods, 0, sizeof(seen_mods));
	memset(seen_kinds, 0, sizeof(seen_kinds));

	gg_rng_seed(&r1, 9001ULL);
	gg_rng_seed(&r2, 9001ULL);
	gg_boss_generate(&b1, &r1);
	gg_boss_generate(&b2, &r2);
	EXPECT(strcmp(b1.full_name, b2.full_name) == 0,
	       "Same seed must produce identical boss name");
	EXPECT(strcmp(b1.quote, b2.quote) == 0,
	       "Same seed must produce identical battle-start quote");
	EXPECT(b1.max_hp == b2.max_hp && b1.move_count == b2.move_count,
	       "Same seed must produce identical boss stats");
	snprintf(first_quote, sizeof(first_quote), "%s", b1.quote);

	for (seed = 1; seed <= 128; seed++) {
		struct gg_rng rng;
		struct gg_boss b;

		gg_rng_seed(&rng, seed * 7919ULL);
		gg_boss_generate(&b, &rng);

		EXPECT(b.primary_id != b.secondary_id,
		       "Primary and secondary boss templates must differ");
		EXPECT(b.move_count == 7,
		       "Synthesized boss must have 5 primary + 2 inherited moves");
		EXPECT(b.height >= 7.0f,
		       "Bosses must tower taller than the 3-row player");
		EXPECT(b.quote[0] != '\0' && b.quote_timer > 0,
		       "Boss must start battle with a menacing quote");
		if (strcmp(b.quote, first_quote) != 0)
			distinct_quotes = 1;
		EXPECT(b.max_hp >= 160 && b.max_hp <= 420,
		       "Boss HP must remain within fair bounds");
		EXPECT(b.max_poise >= 55 && b.max_poise <= 145,
		       "Boss poise must remain within fair bounds");
		EXPECT(b.full_name[0] != '\0' && b.lineage[0] != '\0',
		       "Boss name and lineage must be populated");

		for (i = 0; i < b.move_count; i++) {
			int min_t = (b.moves[i].kind == GG_BMOVE_METEOR_RAIN ||
				     b.moves[i].kind == GG_BMOVE_SCREEN_BEAM ||
				     b.moves[i].kind == GG_BMOVE_EARTHSHATTER) ?
				    18 : 11;
			EXPECT(b.moves[i].telegraph_ticks >= min_t,
			       "Telegraph must remain reactable");
			EXPECT(b.moves[i].telegraph_color != GG_COL_DEFAULT,
			       "Every attack must have a color-coded telegraph");
			EXPECT(b.moves[i].telegraph_tag != NULL &&
				       b.moves[i].telegraph_tag[0] != '\0',
			       "Every attack must define a telegraph tag");
			EXPECT(b.moves[i].damage >= 10 &&
				       b.moves[i].damage <= 65,
			       "Move damage must remain bounded");
			if ((int)b.moves[i].kind >= 0 &&
			    (int)b.moves[i].kind < 10)
				seen_kinds[b.moves[i].kind] = 1;
		}

		seen_templates[b.primary_id] = 1;
		seen_mods[b.mod_id] = 1;
	}

	EXPECT(distinct_quotes == 1,
	       "Battle-start quotes should vary across seeds");
	for (i = 0; i < GG_BTPL_COUNT; i++)
		EXPECT(seen_templates[i] == 1,
		       "All predefined boss templates should be reachable");
	for (i = 0; i < GG_BMOD_COUNT; i++)
		EXPECT(seen_mods[i] == 1,
		       "All procedural boss modifiers should be reachable");
	for (i = 0; i < 10; i++)
		EXPECT(seen_kinds[i] == 1,
		       "All 10 attack types should be reachable");
}

static void test_player_combat_dash_dodge_and_parry(void)
{
	struct gg_world w;
	struct gg_input_state in;
	int hp_before;
	float x_before;
	float stam_after_roll;
	int i;

	gg_world_init(&w, GG_CLASS_ROGUE, 1234ULL);
	memset(&in, 0, sizeof(in));

	/* Dedicated dash burst + afterimages + cooldown */
	x_before = w.player.x;
	in.dash = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_DASH, "Dash input enters DASH state");
	EXPECT(w.player.dash_cooldown > 0, "Dash sets cooldown");
	EXPECT(has_afterimage(&w), "Dash spawns afterimage trail");
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 8; i++)
		gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.x > x_before + 10.0f, "Dash covers burst distance");

	/* Wait for cooldown & stamina, then test double-tap dash */
	for (i = 0; i < 20; i++)
		gg_player_update(&w.player, &in, &w);
	in.move_right = 1;
	gg_player_update(&w.player, &in, &w);
	in.move_right = 0;
	gg_player_update(&w.player, &in, &w);
	in.move_right = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_DASH,
	       "Double-tap movement triggers dash");
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 25; i++)
		gg_player_update(&w.player, &in, &w);

	/* Trigger dodge roll */
	in.roll = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_ROLL, "Roll input enters ROLL state");
	EXPECT(w.player.iframe_timer > 0, "Roll grants invulnerability frames");
	stam_after_roll = w.player.stamina;
	EXPECT(stam_after_roll < w.player.max_stamina,
	       "Roll consumes stamina");

	/* Perfect Dodge during i-frames negates hit, refills stamina & empowers */
	hp_before = w.player.hp;
	EXPECT(gg_player_take_damage(&w.player, 30, -1, &w) == 0,
	       "Player must be immune during roll i-frames");
	EXPECT(w.player.hp == hp_before, "HP unchanged during i-frames");
	EXPECT(has_popup(&w, "DODGE!"), "i-frame dodge spawns DODGE! popup");
	EXPECT(w.player.empower_timer > 0,
	       "Perfect Dodge grants Counter Empower");
	EXPECT(w.player.stamina > stam_after_roll,
	       "Perfect Dodge restores stamina");

	/* Wait for roll & i-frames to finish */
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 20; i++)
		gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.iframe_timer == 0, "i-frames expire after roll");

	/* Timed Parry deflects incoming strike cleanly */
	in.parry = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_PARRY &&
		       gg_player_is_parrying(&w.player),
	       "Parry input enters active deflect window");
	EXPECT(gg_player_take_damage(&w.player, 30, -1, &w) == 0,
	       "Active parry deflects incoming damage");
	EXPECT(has_popup(&w, "PARRY!"), "Successful parry spawns PARRY! popup");

	/* Let parry immunity expire, then verify real damage + hit-stop */
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 15; i++)
		gg_player_update(&w.player, &in, &w);
	EXPECT(gg_player_take_damage(&w.player, 30, -1, &w) == 1,
	       "Damage applies once i-frames expire");
	EXPECT(w.player.hp == hp_before - 30, "HP reduced by damage amount");
	EXPECT(w.hitstop_timer > 0, "Taking a hit triggers hit-stop");
	EXPECT(w.shake_timer > 0 && w.shake_intensity >= 2,
	       "Taking a hit triggers screen rumble");

	/* Clear hurt state and test healing flask */
	for (i = 0; i < 15; i++)
		gg_player_update(&w.player, &in, &w);
	in.heal = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_HEAL, "Heal input enters HEAL state");
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 16; i++)
		gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.flasks == w.player.max_flasks - 1,
	       "Healing consumes one flask");
	EXPECT(w.player.hp > hp_before - 30, "Healing restores player HP");
}

static void test_pyromancer_fireball_and_scrolling(void)
{
	struct gg_world w;
	struct gg_input_state in;
	int i;
	int spawned = 0;
	float start_x;
	float start_cam;

	gg_world_init(&w, GG_CLASS_PYROMANCER, 777ULL);
	start_x = w.player.x;
	start_cam = w.camera_x;

	/* Run right to verify 2D side-scrolling camera */
	memset(&in, 0, sizeof(in));
	in.move_right = 1;
	for (i = 0; i < 50; i++)
		gg_world_step(&w, &in, 80);
	EXPECT(w.player.x > start_x + 25.0f, "Player moves across 2D arena");
	EXPECT(w.camera_x > start_cam + 5.0f,
	       "Camera scrolls horizontally with player");

	/* Cast Great Fireball */
	memset(&in, 0, sizeof(in));
	in.heavy_atk = 1;
	gg_world_step(&w, &in, 80);
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 12; i++) {
		int p;
		gg_world_step(&w, &in, 80);
		for (p = 0; p < GG_MAX_PROJECTILES; p++) {
			if (w.projectiles[p].active &&
			    w.projectiles[p].owner == GG_PROJ_PLAYER) {
				spawned = 1;
			}
		}
	}
	EXPECT(spawned == 1, "Pyromancer heavy skill spawns fireball projectile");
}

static void test_boss_ai_screen_attacks_and_phase_two(void)
{
	struct gg_world w;
	struct gg_input_state in;
	int saw_telegraph = 0;
	int saw_active = 0;
	int crit_dmg;
	int i;
	char intro_quote[96];

	gg_world_init(&w, GG_CLASS_KNIGHT, 2026ULL);
	snprintf(intro_quote, sizeof(intro_quote), "%s", w.boss.quote);
	w.player.x = w.boss.x - 10.0f;

	memset(&in, 0, sizeof(in));
	for (i = 0; i < 140; i++) {
		gg_world_step(&w, &in, 80);
		if (w.boss.state == GG_BSTATE_TELEGRAPH)
			saw_telegraph = 1;
		if (w.boss.state == GG_BSTATE_ACTIVE)
			saw_active = 1;
	}

	EXPECT(saw_telegraph == 1,
	       "Boss AI must enter TELEGRAPH before attacking");
	EXPECT(saw_active == 1,
	       "Boss AI must transition from TELEGRAPH to ACTIVE");

	/* Verify skyfall meteor rain spawns multiple arena hazards */
	w.boss.moves[0].kind = GG_BMOVE_METEOR_RAIN;
	w.boss.moves[0].telegraph_color = GG_COL_MAGENTA;
	w.boss.moves[0].telegraph_tag = "SKYFALL";
	w.boss.moves[0].active_ticks = 8;
	w.boss.active_move_idx = 0;
	w.boss.state = GG_BSTATE_TELEGRAPH;
	w.boss.state_timer = 1;
	w.boss.meteor_count = 4;
	w.boss.meteor_xs[0] = 20.0f;
	w.boss.meteor_xs[1] = 32.0f;
	w.boss.meteor_xs[2] = 44.0f;
	w.boss.meteor_xs[3] = 56.0f;
	w.hitstop_timer = 0;
	gg_world_step(&w, &in, 80);
	EXPECT(count_active_hazards(&w) >= 4,
	       "Skyfall meteor rain spawns multiple vertical screen hazards");

	/* Poise break staggers boss with popup and heavy screen rumble */
	gg_boss_take_damage(&w.boss, 20, w.boss.max_poise + 10, 1, &w);
	EXPECT(w.boss.state == GG_BSTATE_STAGGERED,
	       "Depleting boss poise enters GG_BSTATE_STAGGERED");
	EXPECT(has_popup(&w, "STAGGER!"),
	       "Poise break spawns STAGGER! popup");
	EXPECT(w.shake_intensity == 3 && w.hitstop_timer > 0,
	       "Stagger triggers heavy rumble and hit-stop");

	/* Staggered boss takes bonus critical damage */
	crit_dmg = gg_boss_take_damage(&w.boss, 20, 0, 1, &w);
	EXPECT(crit_dmg > 20,
	       "Staggered boss takes bonus critical damage");

	/* Trigger Phase 2 by reducing boss below 50% HP */
	w.hitstop_timer = 0;
	gg_boss_take_damage(&w.boss, w.boss.max_hp / 2, 0, 1, &w);
	w.hitstop_timer = 0;
	gg_world_step(&w, &in, 80);
	EXPECT(w.boss.phase == 2 && w.boss.phase2_triggered == 1,
	       "Boss must enter Phase II at <= 50% HP");
	EXPECT(w.shake_intensity == 3,
	       "Phase II roar triggers intense screen rumble");
	EXPECT(strcmp(w.boss.quote, intro_quote) != 0 &&
		       w.boss.quote_timer > 0,
	       "Phase II sets a fresh enrage battle quote");

	/* Defeat boss */
	gg_boss_take_damage(&w.boss, w.boss.hp, 0, 1, &w);
	EXPECT(w.boss.hp == 0 && w.boss.state == GG_BSTATE_DEAD,
	       "Boss dies cleanly at 0 HP");
}

static void test_renderer_offscreen(void)
{
	struct gg_renderer r;
	struct gg_world w;
	int kind;

	EXPECT(gg_renderer_init(&r) == 0, "Renderer initializes cleanly");
	gg_renderer_resize(&r, 80, 24);
	gg_world_init(&w, GG_CLASS_KNIGHT, 555ULL);
	gg_world_spawn_popup(&w, 30.0f, 12.0f, "-34", GG_COL_BRIGHT_YELLOW);
	gg_world_spawn_afterimage(&w, 25.0f, GG_GROUND_Y, 1, '>', GG_COL_CYAN);
	gg_world_spawn_hazard(&w, 15.0f, GG_GROUND_Y, 50.0f, 2.0f, 25, 8, '=',
			      GG_COL_CYAN);
	gg_world_shake(&w, 5, 3);
	w.dread_pulse = 8;

	gg_render_menu(&r, GG_CLASS_KNIGHT, 555ULL);
	gg_render_world(&r, &w);

	/* Render all 10 telegraph visual variants cleanly */
	w.boss.state = GG_BSTATE_TELEGRAPH;
	w.boss.meteor_count = 4;
	w.boss.meteor_xs[0] = 16.0f;
	w.boss.meteor_xs[1] = 28.0f;
	w.boss.meteor_xs[2] = 40.0f;
	w.boss.meteor_xs[3] = 52.0f;
	for (kind = 0; kind < 10; kind++) {
		w.boss.moves[0].kind = (enum gg_boss_move_kind)kind;
		w.boss.active_move_idx = 0;
		gg_render_world(&r, &w);
	}

	gg_render_outcome(&r, &w, GG_OUTCOME_DEFEAT);
	gg_render_outcome(&r, &w, GG_OUTCOME_VICTORY);

	gg_renderer_free(&r);
}

int main(void)
{
	test_rng_determinism();
	test_procedural_boss_generation();
	test_player_combat_dash_dodge_and_parry();
	test_pyromancer_fireball_and_scrolling();
	test_boss_ai_screen_attacks_and_phase_two();
	test_renderer_offscreen();

	if (g_failures > 0) {
		fprintf(stderr, "%d test(s) FAILED.\n", g_failures);
		return 1;
	}
	printf("All gg unit tests PASSED.\n");
	return 0;
}
