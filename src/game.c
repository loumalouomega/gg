#include "gg/gg.h"
#include "gg/render.h"
#include "gg/rng.h"
#include "gg/term.h"
#include "gg/world.h"

#include <string.h>

enum gg_screen {
	GG_SCREEN_MENU = 0,
	GG_SCREEN_PLAYING,
	GG_SCREEN_OUTCOME
};

void gg_config_default(struct gg_config *cfg)
{
	memset(cfg, 0, sizeof(*cfg));
	cfg->seed = 0;
	cfg->has_seed = 0;
	cfg->initial_class = GG_CLASS_KNIGHT;
	cfg->skip_menu = 0;
	cfg->single_fight = 0;
}

enum gg_outcome gg_run(const struct gg_config *cfg)
{
	struct gg_config local_cfg;
	struct gg_renderer renderer;
	struct gg_world world;
	enum gg_screen screen;
	enum gg_class_id selected_class;
	enum gg_outcome last_outcome = GG_OUTCOME_QUIT;
	uint64_t current_seed;
	int outcome_ticks = 0;
	int running = 1;
	const uint64_t frame_ms = 1000ULL / (uint64_t)GG_TICK_HZ;

	if (cfg)
		local_cfg = *cfg;
	else
		gg_config_default(&local_cfg);

	if (gg_term_init() != 0)
		return GG_OUTCOME_ERROR;

	if (gg_renderer_init(&renderer) != 0) {
		gg_term_shutdown();
		return GG_OUTCOME_ERROR;
	}

	current_seed = local_cfg.has_seed ? local_cfg.seed : gg_rng_time_seed();
	selected_class = local_cfg.initial_class;
	if (selected_class < 0 || selected_class >= GG_CLASS_COUNT)
		selected_class = GG_CLASS_KNIGHT;

	if (local_cfg.skip_menu) {
		gg_world_init(&world, selected_class, current_seed);
		screen = GG_SCREEN_PLAYING;
	} else {
		screen = GG_SCREEN_MENU;
	}

	while (running && !gg_term_interrupted()) {
		struct gg_input_state in;
		uint64_t t_start = gg_term_now_ms();
		uint64_t elapsed;
		int cols;
		int rows;

		gg_term_get_size(&cols, &rows);
		gg_renderer_resize(&renderer, cols, rows);
		gg_term_poll_input(&in);

		if (in.quit) {
			if (screen != GG_SCREEN_OUTCOME)
				last_outcome = GG_OUTCOME_QUIT;
			running = 0;
			break;
		}

		switch (screen) {
		case GG_SCREEN_MENU:
			if (in.move_left) {
				selected_class = (enum gg_class_id)(
					((int)selected_class + GG_CLASS_COUNT - 1) %
					GG_CLASS_COUNT);
			} else if (in.move_right) {
				selected_class = (enum gg_class_id)(
					((int)selected_class + 1) %
					GG_CLASS_COUNT);
			} else if (in.raw_num >= 1 &&
				   in.raw_num <= GG_CLASS_COUNT) {
				selected_class =
					(enum gg_class_id)(in.raw_num - 1);
			}

			if (in.confirm || in.roll) {
				gg_world_init(&world, selected_class,
					      current_seed);
				screen = GG_SCREEN_PLAYING;
			} else {
				gg_render_menu(&renderer, selected_class,
					       current_seed);
			}
			break;

		case GG_SCREEN_PLAYING:
			gg_world_step(&world, &in, renderer.cols);
			gg_render_world(&renderer, &world);

			if (world.boss.hp <= 0) {
				if (outcome_ticks == 0)
					last_outcome = GG_OUTCOME_VICTORY;
				outcome_ticks++;
				if (outcome_ticks >= 22) {
					outcome_ticks = 0;
					screen = GG_SCREEN_OUTCOME;
				}
			} else if (world.player.hp <= 0) {
				if (outcome_ticks == 0)
					last_outcome = GG_OUTCOME_DEFEAT;
				outcome_ticks++;
				if (outcome_ticks >= 16) {
					outcome_ticks = 0;
					screen = GG_SCREEN_OUTCOME;
				}
			}
			break;

		case GG_SCREEN_OUTCOME:
			outcome_ticks++;
			gg_render_outcome(&renderer, &world, last_outcome);

			if (local_cfg.single_fight) {
				if (outcome_ticks >= 54 ||
				    (outcome_ticks >= 12 &&
				     (in.confirm || in.roll || in.retry))) {
					running = 0;
				}
			} else {
				if (in.retry || in.confirm) {
					if (last_outcome == GG_OUTCOME_VICTORY)
						current_seed =
							gg_rng_next(&world.rng);
					gg_world_init(&world, selected_class,
						      current_seed);
					screen = GG_SCREEN_PLAYING;
				} else if (in.class_menu) {
					if (last_outcome == GG_OUTCOME_VICTORY)
						current_seed =
							gg_rng_next(&world.rng);
					screen = GG_SCREEN_MENU;
				}
			}
			break;
		}

		gg_renderer_flush(&renderer);

		elapsed = gg_term_now_ms() - t_start;
		if (elapsed < frame_ms)
			gg_term_sleep_ms((long)(frame_ms - elapsed));
	}

	gg_renderer_free(&renderer);
	gg_term_shutdown();
	return last_outcome;
}
