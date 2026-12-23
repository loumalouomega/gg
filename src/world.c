#include "gg/world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define GG_PROJ_MAX_FALL 2.40f

void gg_world_init(struct gg_world *w, enum gg_class_id cls, uint64_t seed)
{
	memset(w, 0, sizeof(*w));
	w->seed = seed;
	gg_rng_seed(&w->rng, seed);

	gg_player_init(&w->player, cls);
	gg_boss_generate(&w->boss, &w->rng);

	/* Frame towering boss and player together in opening viewport */
	w->player.x = 18.0f;
	w->player.y = GG_GROUND_Y;
	w->player.facing = 1;

	w->boss.x = 64.0f;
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
			memset(pr, 0, sizeof(*pr));
			pr->active = 1;
			pr->owner = owner;
			pr->x = x;
			pr->y = y;
			pr->vx = vx;
			pr->vy = vy;
			pr->gravity = 0.0f;
			pr->drag = ground_hug ? 0.008f : 0.0f;
			pr->w = width;
			pr->h = height;
			pr->damage = damage;
			pr->poise_damage = 18;
			pr->ttl = ttl;
			pr->glyph = glyph;
			pr->color = color;
			pr->ground_hug = ground_hug;
			return;
		}
	}
}

void gg_world_spawn_ballistic(struct gg_world *w, enum gg_proj_owner owner,
			      float x, float y, float vx, float vy,
			      float gravity, float drag, float width,
			      float height, int damage, int poise_damage,
			      int ttl, char glyph, enum gg_color color,
			      int splash_on_ground, int directional_glyph)
{
	int i;

	for (i = 0; i < GG_MAX_PROJECTILES; i++) {
		struct gg_projectile *pr = &w->projectiles[i];
		if (!pr->active) {
			memset(pr, 0, sizeof(*pr));
			pr->active = 1;
			pr->owner = owner;
			pr->x = x;
			pr->y = y;
			pr->vx = vx;
			pr->vy = vy;
			pr->gravity = gravity;
			pr->drag = drag;
			pr->w = width;
			pr->h = height;
			pr->damage = damage;
			pr->poise_damage = poise_damage;
			pr->ttl = ttl;
			pr->glyph = glyph;
			pr->color = color;
			pr->ground_hug = 0;
			pr->splash_on_ground = splash_on_ground;
			pr->directional_glyph = directional_glyph;
			return;
		}
	}
}

static void spawn_hazard_internal(struct gg_world *w, enum gg_proj_owner owner,
				  float x, float y, float width, float height,
				  int damage, int poise_damage, int ttl,
				  char glyph, enum gg_color color)
{
	int i;

	for (i = 0; i < GG_MAX_HAZARDS; i++) {
		struct gg_hazard *hz = &w->hazards[i];
		if (!hz->active) {
			hz->active = 1;
			hz->owner = owner;
			hz->x = x;
			hz->y = y;
			hz->w = width;
			hz->h = height;
			hz->damage = damage;
			hz->poise_damage = poise_damage;
			hz->hit_applied = 0;
			hz->ttl = ttl;
			hz->glyph = glyph;
			hz->color = color;
			return;
		}
	}
}

void gg_world_spawn_hazard(struct gg_world *w, float x, float y, float width,
			   float height, int damage, int ttl, char glyph,
			   enum gg_color color)
{
	spawn_hazard_internal(w, GG_PROJ_BOSS, x, y, width, height, damage, 0,
			      ttl, glyph, color);
}

void gg_world_spawn_player_hazard(struct gg_world *w, float x, float y,
				  float width, float height, int damage,
				  int poise_damage, int ttl, char glyph,
				  enum gg_color color)
{
	spawn_hazard_internal(w, GG_PROJ_PLAYER, x, y, width, height, damage,
			      poise_damage, ttl, glyph, color);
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

void gg_world_spawn_directional_sparks(struct gg_world *w, float x, float y,
				       int dir, int count, char glyph,
				       enum gg_color color)
{
	int i;
	int spawned = 0;
	float fdir = (dir >= 0) ? 1.0f : -1.0f;

	for (i = 0; i < GG_MAX_PARTICLES && spawned < count; i++) {
		struct gg_particle *pt = &w->particles[i];
		if (!pt->active) {
			pt->active = 1;
			pt->x = x;
			pt->y = y + (gg_rng_float(&w->rng) - 0.5f) * 1.2f;
			pt->vx = fdir * (0.6f + gg_rng_float(&w->rng) * 1.5f);
			pt->vy = -0.25f - gg_rng_float(&w->rng) * 0.9f;
			pt->ttl = 7 + (int)gg_rng_range(&w->rng, 0, 9);
			pt->glyph = glyph;
			pt->color = color;
			spawned++;
		}
	}
}

void gg_world_spawn_popup(struct gg_world *w, float x, float y,
			  const char *text, enum gg_color color)
{
	int i;
	int slot = 0;
	int lowest_ttl = 9999;

	for (i = 0; i < GG_MAX_POPUPS; i++) {
		if (!w->popups[i].active) {
			slot = i;
			break;
		}
		if (w->popups[i].ttl < lowest_ttl) {
			lowest_ttl = w->popups[i].ttl;
			slot = i;
		}
	}

	w->popups[slot].active = 1;
	w->popups[slot].x = x;
	w->popups[slot].y = y;
	w->popups[slot].vy = -0.22f;
	w->popups[slot].ttl = 22;
	w->popups[slot].color = color;
	snprintf(w->popups[slot].text, sizeof(w->popups[slot].text), "%s",
		 text);
}

void gg_world_spawn_afterimage(struct gg_world *w, float x, float y, int facing,
			       char glyph, enum gg_color color)
{
	int i;
	int slot = 0;
	int lowest_ttl = 9999;

	for (i = 0; i < GG_MAX_AFTERIMAGES; i++) {
		if (!w->afterimages[i].active) {
			slot = i;
			break;
		}
		if (w->afterimages[i].ttl < lowest_ttl) {
			lowest_ttl = w->afterimages[i].ttl;
			slot = i;
		}
	}

	w->afterimages[slot].active = 1;
	w->afterimages[slot].x = x;
	w->afterimages[slot].y = y;
	w->afterimages[slot].facing = facing;
	w->afterimages[slot].ttl = 8;
	w->afterimages[slot].glyph = glyph;
	w->afterimages[slot].color = color;
}

void gg_world_shake(struct gg_world *w, int ticks, int intensity)
{
	if (intensity < 1)
		intensity = 1;
	if (intensity > 3)
		intensity = 3;
	if (ticks > w->shake_timer)
		w->shake_timer = ticks;
	if (intensity > w->shake_intensity)
		w->shake_intensity = intensity;
}

void gg_world_hitstop(struct gg_world *w, int ticks)
{
	if (ticks > w->hitstop_timer)
		w->hitstop_timer = ticks;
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

		/* Kinematic ballistic integration */
		pr->x += pr->vx;
		if (pr->drag > 0.0f)
			pr->vx *= (1.0f - pr->drag);

		if (pr->ground_hug) {
			pr->y = GG_GROUND_Y;
			pr->vy = 0.0f;
		} else {
			pr->y += pr->vy + 0.5f * pr->gravity;
			pr->vy += pr->gravity;
			if (pr->vy > GG_PROJ_MAX_FALL)
				pr->vy = GG_PROJ_MAX_FALL;
		}
		pr->ttl--;

		if (pr->ttl <= 0 || pr->x < 1.0f ||
		    pr->x > (float)(GG_WORLD_WIDTH - 2)) {
			pr->active = 0;
			continue;
		}

		/* Ground impact for airborne ballistic projectiles */
		if (!pr->ground_hug && pr->y >= GG_GROUND_Y) {
			pr->y = GG_GROUND_Y;
			if (pr->splash_on_ground) {
				struct gg_aabb splash;
				splash.x = pr->x - 2.5f;
				splash.y = GG_GROUND_Y - 3.0f;
				splash.w = pr->w + 5.0f;
				splash.h = 3.0f;
				gg_world_spawn_particles(w, pr->x, GG_GROUND_Y,
							 8, '*', pr->color);
				gg_world_shake(w, 3, 1);
				if (pr->owner == GG_PROJ_PLAYER &&
				    w->boss.hp > 0 &&
				    gg_aabb_overlap(&splash, &b_box)) {
					int dir = (pr->vx >= 0.0f) ? 1 : -1;
					int dealt = gg_boss_take_damage(
						&w->boss,
						(pr->damage * 75) / 100,
						pr->poise_damage / 2, dir, w);
					if (dealt > 0)
						w->player.damage_dealt += dealt;
				} else if (pr->owner == GG_PROJ_BOSS &&
					   w->player.hp > 0 &&
					   gg_aabb_overlap(&splash, &p_box)) {
					int dir = (w->player.x >= pr->x) ?
						  1 : -1;
					gg_player_take_damage(
						&w->player,
						(pr->damage * 70) / 100,
						dir, w);
				}
			} else {
				gg_world_spawn_particles(w, pr->x, GG_GROUND_Y,
							 3, '.', GG_COL_GRAY);
			}
			pr->active = 0;
			continue;
		}

		box.x = pr->x;
		box.y = pr->y - pr->h;
		box.w = pr->w;
		box.h = pr->h;

		if (pr->owner == GG_PROJ_PLAYER) {
			if (w->boss.hp > 0 && gg_aabb_overlap(&box, &b_box)) {
				int dir = (pr->vx >= 0.0f) ? 1 : -1;
				int dealt = gg_boss_take_damage(
					&w->boss, pr->damage, pr->poise_damage,
					dir, w);
				if (dealt > 0)
					w->player.damage_dealt += dealt;
				if (pr->splash_on_ground) {
					gg_world_spawn_particles(
						w, pr->x, pr->y, 7, '*',
						pr->color);
				}
				pr->active = 0;
			}
		} else {
			if (w->player.hp > 0 && gg_aabb_overlap(&box, &p_box)) {
				int dir = (pr->vx >= 0.0f) ? 1 : -1;
				int was_parry = gg_player_is_parrying(
					&w->player);
				if (was_parry) {
					gg_player_take_damage(&w->player,
							      pr->damage, dir,
							      w);
					pr->owner = GG_PROJ_PLAYER;
					pr->vx = -pr->vx * 1.35f;
					pr->vy = -0.25f;
					pr->ttl = 50;
					pr->color = GG_COL_BRIGHT_YELLOW;
				} else if (gg_player_take_damage(&w->player,
								 pr->damage,
								 dir, w)) {
					pr->active = 0;
				}
			}
		}
	}
}

static void update_hazards(struct gg_world *w)
{
	struct gg_aabb p_box = gg_player_hurtbox(&w->player);
	struct gg_aabb b_box = gg_boss_hurtbox(&w->boss);
	int i;

	for (i = 0; i < GG_MAX_HAZARDS; i++) {
		struct gg_hazard *hz = &w->hazards[i];
		struct gg_aabb box;

		if (!hz->active)
			continue;

		hz->ttl--;
		if (hz->ttl <= 0) {
			hz->active = 0;
			continue;
		}

		box.x = hz->x;
		box.y = hz->y - hz->h;
		box.w = hz->w;
		box.h = hz->h;

		if (hz->owner == GG_PROJ_PLAYER) {
			if (!hz->hit_applied && w->boss.hp > 0 &&
			    gg_aabb_overlap(&box, &b_box)) {
				int dir = (w->boss.x >= hz->x) ? 1 : -1;
				int dealt = gg_boss_take_damage(
					&w->boss, hz->damage, hz->poise_damage,
					dir, w);
				if (dealt > 0)
					w->player.damage_dealt += dealt;
				hz->hit_applied = 1;
			}
		} else {
			if (w->player.hp > 0 && gg_aabb_overlap(&box, &p_box)) {
				int dir = (w->player.x >= hz->x + hz->w * 0.5f) ?
					  1 : -1;
				gg_player_take_damage(&w->player, hz->damage,
						      dir, w);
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
		pt->y += pt->vy + 0.03f;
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

static void update_popups_and_afterimages(struct gg_world *w)
{
	int i;

	for (i = 0; i < GG_MAX_POPUPS; i++) {
		struct gg_popup *pp = &w->popups[i];
		if (!pp->active)
			continue;
		pp->y += pp->vy;
		pp->vy *= 0.92f;
		pp->ttl--;
		if (pp->ttl <= 0)
			pp->active = 0;
	}

	for (i = 0; i < GG_MAX_AFTERIMAGES; i++) {
		struct gg_afterimage *ai = &w->afterimages[i];
		if (!ai->active)
			continue;
		ai->ttl--;
		if (ai->ttl <= 0)
			ai->active = 0;
	}
}

static void resolve_melee_combat(struct gg_world *w)
{
	struct gg_aabb atk_box;
	int dmg = 0;
	int poise_dmg = 0;

	/* Player melee vs boss */
	if (!w->player.atk_hit_applied && w->boss.hp > 0 &&
	    gg_player_attack_hitbox(&w->player, &atk_box, &dmg, &poise_dmg)) {
		struct gg_aabb b_box = gg_boss_hurtbox(&w->boss);
		if (gg_aabb_overlap(&atk_box, &b_box)) {
			int empowered = (w->player.empower_timer > 0);
			int dealt = gg_boss_take_damage(
				&w->boss, dmg, poise_dmg, w->player.facing, w);
			if (dealt > 0) {
				w->player.damage_dealt += dealt;
				w->player.atk_hit_applied = 1;
				if (empowered) {
					w->player.empower_timer = 0;
					gg_world_spawn_popup(
						w, w->player.x,
						w->player.y - 4.0f, "COUNTER!",
						GG_COL_BRIGHT_YELLOW);
				}
			}
		}
	}

	/* Boss melee vs player */
	if (!w->boss.atk_hit_applied && w->player.hp > 0 &&
	    gg_boss_attack_hitbox(&w->boss, &atk_box, &dmg)) {
		struct gg_aabb p_box = gg_player_hurtbox(&w->player);
		if (gg_aabb_overlap(&atk_box, &p_box)) {
			int dir = (w->player.x >= w->boss.x) ? 1 : -1;
			int was_parry = gg_player_is_parrying(&w->player);

			if (was_parry) {
				gg_player_take_damage(&w->player, dmg, dir, w);
				w->boss.atk_hit_applied = 1;
				gg_boss_take_damage(&w->boss, 10, 48, -dir, w);
			} else if (gg_player_take_damage(&w->player, dmg,
							 dir, w)) {
				w->boss.atk_hit_applied = 1;
			}
		}
	}
}

static void update_dread_pulse(struct gg_world *w)
{
	int target = 0;
	float dist = fabsf((w->boss.x + w->boss.width * 0.5f) - w->player.x);

	if (w->boss.hp > 0) {
		if (w->boss.state == GG_BSTATE_PHASE_SHIFT) {
			target = 10;
		} else if (w->boss.state == GG_BSTATE_TELEGRAPH) {
			const struct gg_boss_move *m =
				&w->boss.moves[w->boss.active_move_idx];
			if (m->kind == GG_BMOVE_METEOR_RAIN ||
			    m->kind == GG_BMOVE_SCREEN_BEAM ||
			    m->kind == GG_BMOVE_EARTHSHATTER)
				target = 9;
			else if (dist < 46.0f)
				target = 7;
		} else if (w->boss.phase >= 2 && dist < 40.0f) {
			target = 4;
		}
	}
	if (w->player.hp > 0 && w->player.hp * 100 <= w->player.max_hp * 30) {
		if (target < 6)
			target = 6;
	}

	if (w->dread_pulse < target)
		w->dread_pulse++;
	else if (w->dread_pulse > target)
		w->dread_pulse--;
}

static void update_camera(struct gg_world *w, int view_cols)
{
	float target;
	float max_cam;
	float focus_x;

	if (view_cols < 20)
		view_cols = 20;

	focus_x = w->player.x * 0.72f +
		  (w->boss.x + w->boss.width * 0.5f) * 0.28f;
	if (fabsf(w->boss.x - w->player.x) > (float)view_cols * 0.58f)
		focus_x = w->player.x;

	target = focus_x - (float)view_cols * 0.42f;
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

	if (w->shake_timer > 0) {
		w->shake_timer--;
		if (w->shake_timer == 0)
			w->shake_intensity = 0;
	}
	if (w->status_banner_timer > 0)
		w->status_banner_timer--;

	/* Hit-stop freezes simulation briefly for heavy impact feel */
	if (w->hitstop_timer > 0) {
		w->hitstop_timer--;
		update_popups_and_afterimages(w);
		return;
	}

	gg_player_update(&w->player, in, w);
	gg_boss_update(&w->boss, &w->player, w, &w->rng);

	resolve_melee_combat(w);
	update_projectiles(w);
	update_hazards(w);
	update_particles(w);
	update_popups_and_afterimages(w);
	update_dread_pulse(w);
	update_camera(w, view_cols);
}
