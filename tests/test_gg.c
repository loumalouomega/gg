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
	int i;

	memset(seen_templates, 0, sizeof(seen_templates));
	memset(seen_mods, 0, sizeof(seen_mods));

	/* Identical seeds produce identical bosses */
	gg_rng_seed(&r1, 9001ULL);
	gg_rng_seed(&r2, 9001ULL);
	gg_boss_generate(&b1, &r1);
	gg_boss_generate(&b2, &r2);
	EXPECT(strcmp(b1.full_name, b2.full_name) == 0,
	       "Same seed must produce identical boss name");
	EXPECT(b1.max_hp == b2.max_hp && b1.move_count == b2.move_count,
	       "Same seed must produce identical boss stats");

	/* Across 128 seeds, verify invariants and coverage */
	for (seed = 1; seed <= 128; seed++) {
		struct gg_rng rng;
		struct gg_boss b;

		gg_rng_seed(&rng, seed * 7919ULL);
		gg_boss_generate(&b, &rng);

		EXPECT(b.primary_id != b.secondary_id,
		       "Primary and secondary boss templates must differ");
		EXPECT(b.move_count == 4,
		       "Synthesized boss must have 3 primary + 1 inherited move");
		EXPECT(b.max_hp >= 160 && b.max_hp <= 420,
		       "Boss HP must remain within fair bounds");
		EXPECT(b.full_name[0] != '\0' && b.lineage[0] != '\0',
		       "Boss name and lineage must be populated");

		for (i = 0; i < b.move_count; i++) {
			EXPECT(b.moves[i].telegraph_ticks >= 11,
			       "Telegraph must remain reactable");
			EXPECT(b.moves[i].damage >= 10 &&
				       b.moves[i].damage <= 65,
			       "Move damage must remain bounded");
		}

		seen_templates[b.primary_id] = 1;
		seen_mods[b.mod_id] = 1;
	}

	for (i = 0; i < GG_BTPL_COUNT; i++)
		EXPECT(seen_templates[i] == 1,
		       "All predefined boss templates should be reachable");
	for (i = 0; i < GG_BMOD_COUNT; i++)
		EXPECT(seen_mods[i] == 1,
		       "All procedural boss modifiers should be reachable");
}

static void test_player_combat_and_iframes(void)
{
	struct gg_world w;
	struct gg_input_state in;
	int hp_before;
	int i;

	gg_world_init(&w, GG_CLASS_ROGUE, 1234ULL);
	memset(&in, 0, sizeof(in));

	/* Trigger dodge roll */
	in.roll = 1;
	gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.state == GG_PSTATE_ROLL, "Roll input enters ROLL state");
	EXPECT(w.player.iframe_timer > 0, "Roll grants invulnerability frames");
	EXPECT(w.player.stamina < w.player.max_stamina,
	       "Roll consumes stamina");

	/* Damage during i-frames must be ignored */
	hp_before = w.player.hp;
	EXPECT(gg_player_take_damage(&w.player, 30, -1, &w) == 0,
	       "Player must be immune during roll i-frames");
	EXPECT(w.player.hp == hp_before, "HP unchanged during i-frames");

	/* Wait for roll & i-frames to finish */
	memset(&in, 0, sizeof(in));
	for (i = 0; i < 20; i++)
		gg_player_update(&w.player, &in, &w);
	EXPECT(w.player.iframe_timer == 0, "i-frames expire after roll");

	/* Now damage applies */
	EXPECT(gg_player_take_damage(&w.player, 30, -1, &w) == 1,
	       "Damage applies once i-frames expire");
	EXPECT(w.player.hp == hp_before - 30, "HP reduced by damage amount");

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
	for (i = 0; i < 45; i++)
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

static void test_boss_ai_and_phase_two(void)
{
	struct gg_world w;
	struct gg_input_state in;
	int saw_telegraph = 0;
	int saw_active = 0;
	int i;

	gg_world_init(&w, GG_CLASS_KNIGHT, 2026ULL);
	w.player.x = w.boss.x - 9.0f;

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

	/* Trigger Phase 2 by reducing boss below 50% HP */
	gg_boss_take_damage(&w.boss, w.boss.max_hp / 2 + 10, &w);
	gg_world_step(&w, &in, 80);
	EXPECT(w.boss.phase == 2 && w.boss.phase2_triggered == 1,
	       "Boss must enter Phase II at <= 50% HP");

	/* Defeat boss */
	gg_boss_take_damage(&w.boss, w.boss.hp, &w);
	EXPECT(w.boss.hp == 0 && w.boss.state == GG_BSTATE_DEAD,
	       "Boss dies cleanly at 0 HP");
}

static void test_renderer_offscreen(void)
{
	struct gg_renderer r;
	struct gg_world w;

	EXPECT(gg_renderer_init(&r) == 0, "Renderer initializes cleanly");
	gg_renderer_resize(&r, 80, 24);
	gg_world_init(&w, GG_CLASS_KNIGHT, 555ULL);

	gg_render_menu(&r, GG_CLASS_KNIGHT, 555ULL);
	gg_render_world(&r, &w);
	gg_render_outcome(&r, &w, GG_OUTCOME_DEFEAT);
	gg_render_outcome(&r, &w, GG_OUTCOME_VICTORY);

	gg_renderer_free(&r);
}

int main(void)
{
	test_rng_determinism();
	test_procedural_boss_generation();
	test_player_combat_and_iframes();
	test_pyromancer_fireball_and_scrolling();
	test_boss_ai_and_phase_two();
	test_renderer_offscreen();

	if (g_failures > 0) {
		fprintf(stderr, "%d test(s) FAILED.\n", g_failures);
		return 1;
	}
	printf("All gg unit tests PASSED.\n");
	return 0;
}
