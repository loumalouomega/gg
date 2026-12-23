#include "gg/world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

void gg_world_init(struct gg_world *w, enum gg_class_id cls, uint64_t seed)
{
	memset(w, 0, sizeof(*w));
	w->seed = seed;
	gg_rng_seed(&w->rng, seed);

	gg_player_init(&w->player, cls);
	gg_boss_generate(&w->boss, &w->rng);

	w->player.x = 22.0f;
	w->player.y = GG_GROUND_Y;
	w->player.facing = 1;

	w->boss.x = 112.0f;
	w->boss.y = GG_GROUND_Y;
	w->boss.facing = -1;

	w->camera_x = 0.0f;
	gg_world_announce(w, "TRAVERSE THE FOG", 55);
}

void gg_world_spawn_projectile(struct gg_world *w, enum gg_proj_owner owner,
			       float x, float y, float vx, float vy,
			       float width, float height, int damage, int ttl,
			       char glyph, enum gg_color color, int ground_hug)
{
	int i;

	for (i = 0; i < GG_MAX_PROJECTILES; i++) {
		struct gg_projectile *pr = &w->projectiles[i];
		if (!pr->active) {
			pr->active = 1;
			pr->owner = owner;
			pr->x = x;
			pr->y = y;
			pr->vx = vx;
			pr->vy = vy;
			pr->w = width;
			pr->h = height;
			pr->damage = damage;
			pr->ttl = ttl;
			pr->glyph = glyph;
			pr->color = color;
			pr->ground_hug = ground_hug;
			return;
		}
	}
}

void gg_world_spawn_particles(struct gg_world *w, float x, float y, int count,
			      char glyph, enum gg_color color)
{
	int i;
	int spawned = 0;

	for (i = 0; i < GG_MAX_PARTICLES && spawned < count; i++) {
		struct gg_particle *pt = &w->particles[i];
		if (!pt->active) {
			pt->active = 1;
			pt->x = x + (gg_rng_float(&w->rng) - 0.5f) * 2.0f;
			pt->y = y - gg_rng_float(&w->rng) * 2.0f;
			pt->vx = (gg_rng_float(&w->rng) - 0.5f) * 1.4f;
			pt->vy = -0.3f - gg_rng_float(&w->rng) * 0.8f;
			pt->ttl = 8 + (int)gg_rng_range(&w->rng, 0, 10);
			pt->glyph = glyph;
			pt->color = color;
			spawned++;
		}
	}
}

void gg_world_shake(struct gg_world *w, int ticks)
{
	if (ticks > w->shake_timer)
		w->shake_timer = ticks;
}

void gg_world_announce(struct gg_world *w, const char *msg, int ticks)
{
	snprintf(w->status_banner, sizeof(w->status_banner), "%s", msg);
	w->status_banner_timer = ticks;
}

static void update_projectiles(struct gg_world *w)
{
	struct gg_aabb p_box = gg_player_hurtbox(&w->player);
	struct gg_aabb b_box = gg_boss_hurtbox(&w->boss);
	int i;

	for (i = 0; i < GG_MAX_PROJECTILES; i++) {
		struct gg_projectile *pr = &w->projectiles[i];
		struct gg_aabb box;

		if (!pr->active)
			continue;

		pr->x += pr->vx;
		pr->y += pr->vy;
		if (pr->ground_hug)
			pr->y = GG_GROUND_Y;
		pr->ttl--;

		if (pr->ttl <= 0 || pr->x < 1.0f ||
		    pr->x > (float)(GG_WORLD_WIDTH - 2) ||
		    pr->y > GG_GROUND_Y + 2.0f) {
			pr->active = 0;
			continue;
		}

		box.x = pr->x;
		box.y = pr->y - pr->h;
		box.w = pr->w;
		box.h = pr->h;

		if (pr->owner == GG_PROJ_PLAYER) {
			if (w->boss.hp > 0 && gg_aabb_overlap(&box, &b_box)) {
				if (gg_boss_take_damage(&w->boss, pr->damage,
							w)) {
					w->player.damage_dealt += pr->damage;
				}
				gg_world_spawn_particles(w, pr->x, pr->y, 6,
							 '*', GG_COL_ORANGE);
				pr->active = 0;
			}
		} else {
			if (w->player.hp > 0 && gg_aabb_overlap(&box, &p_box)) {
				int dir = (pr->vx >= 0.0f) ? 1 : -1;
				if (gg_player_take_damage(&w->player,
							  pr->damage, dir, w)) {
					gg_world_spawn_particles(
						w, pr->x, pr->y, 5, '*',
						GG_COL_BRIGHT_RED);
				}
				pr->active = 0;
			}
		}
	}
}

static void update_particles(struct gg_world *w)
{
	int i;

	for (i = 0; i < GG_MAX_PARTICLES; i++) {
		struct gg_particle *pt = &w->particles[i];
		if (!pt->active)
			continue;
		pt->x += pt->vx;
		pt->y += pt->vy;
		pt->vy += 0.06f;
		if (pt->y > GG_GROUND_Y) {
			pt->y = GG_GROUND_Y;
			pt->vy = 0.0f;
			pt->vx *= 0.5f;
		}
		pt->ttl--;
		if (pt->ttl <= 0)
			pt->active = 0;
	}
}

static void resolve_melee_combat(struct gg_world *w)
{
	struct gg_aabb atk_box;
	int dmg = 0;

	/* Player melee vs boss */
	if (!w->player.atk_hit_applied && w->boss.hp > 0 &&
	    gg_player_attack_hitbox(&w->player, &atk_box, &dmg)) {
		struct gg_aabb b_box = gg_boss_hurtbox(&w->boss);
		if (gg_aabb_overlap(&atk_box, &b_box)) {
			if (gg_boss_take_damage(&w->boss, dmg, w)) {
				w->player.damage_dealt += dmg;
				w->player.atk_hit_applied = 1;
				gg_world_spawn_particles(
					w,
					w->boss.x + w->boss.width * 0.5f,
					w->boss.y - w->boss.height * 0.5f,
					6, '*', GG_COL_BRIGHT_YELLOW);
				gg_world_shake(w, 3);
			}
		}
	}

	/* Boss melee vs player */
	if (!w->boss.atk_hit_applied && w->player.hp > 0 &&
	    gg_boss_attack_hitbox(&w->boss, &atk_box, &dmg)) {
		struct gg_aabb p_box = gg_player_hurtbox(&w->player);
		if (gg_aabb_overlap(&atk_box, &p_box)) {
			int dir = (w->player.x >= w->boss.x) ? 1 : -1;
			if (gg_player_take_damage(&w->player, dmg, dir, w)) {
				w->boss.atk_hit_applied = 1;
			}
		}
	}
}

static void update_camera(struct gg_world *w, int view_cols)
{
	float target;
	float max_cam;
	float focus_x;

	if (view_cols < 20)
		view_cols = 20;

	/* Bias camera slightly toward boss when both are close */
	focus_x = w->player.x * 0.78f + w->boss.x * 0.22f;
	if (fabsf(w->boss.x - w->player.x) > (float)view_cols * 0.55f)
		focus_x = w->player.x;

	target = focus_x - (float)view_cols * 0.45f;
	max_cam = (float)GG_WORLD_WIDTH - (float)view_cols;
	if (max_cam < 0.0f)
		max_cam = 0.0f;
	if (target < 0.0f)
		target = 0.0f;
	if (target > max_cam)
		target = max_cam;

	w->camera_x += (target - w->camera_x) * 0.22f;
	if (w->camera_x < 0.0f)
		w->camera_x = 0.0f;
	if (w->camera_x > max_cam)
		w->camera_x = max_cam;
}

void gg_world_step(struct gg_world *w, const struct gg_input_state *in,
		   int view_cols)
{
	w->tick++;
	if (w->player.hp > 0 && w->boss.hp > 0)
		w->elapsed_ticks++;

	if (w->shake_timer > 0)
		w->shake_timer--;
	if (w->status_banner_timer > 0)
		w->status_banner_timer--;

	gg_player_update(&w->player, in, w);
	gg_boss_update(&w->boss, &w->player, w, &w->rng);

	resolve_melee_combat(w);
	update_projectiles(w);
	update_particles(w);
	update_camera(w, view_cols);
}
