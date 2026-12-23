#include "gg/boss.h"
#include "gg/player.h"
#include "gg/world.h"

#include <math.h>
#include <stdio.h>

#define GG_BOSS_GRAVITY 0.17f

static int choose_move(const struct gg_boss *b, float dist, struct gg_rng *rng)
{
	int candidates[GG_MAX_BOSS_MOVES];
	int non_repeat[GG_MAX_BOSS_MOVES];
	int count = 0;
	int nr_count = 0;
	int i;

	for (i = 0; i < b->move_count; i++) {
		if (dist >= b->moves[i].min_range &&
		    dist <= b->moves[i].max_range) {
			candidates[count++] = i;
			if (i != b->last_move_idx)
				non_repeat[nr_count++] = i;
		}
	}

	if (nr_count > 0)
		return non_repeat[gg_rng_range(rng, 0,
					       (uint32_t)(nr_count - 1))];
	if (count == 0)
		return -1;
	return candidates[gg_rng_range(rng, 0, (uint32_t)(count - 1))];
}

static void start_telegraph(struct gg_boss *b, int move_idx,
			    const struct gg_player *p, struct gg_rng *rng)
{
	const struct gg_boss_move *m = &b->moves[move_idx];
	int t_ticks = m->telegraph_ticks;
	int min_t = 10;

	if (m->kind == GG_BMOVE_METEOR_RAIN ||
	    m->kind == GG_BMOVE_SCREEN_BEAM ||
	    m->kind == GG_BMOVE_EARTHSHATTER) {
		min_t = 16;
	}

	if (b->phase >= 2) {
		t_ticks = (t_ticks * 84) / 100;
		if (t_ticks < min_t)
			t_ticks = min_t;
	}

	b->active_move_idx = move_idx;
	b->last_move_idx = move_idx;
	b->state = GG_BSTATE_TELEGRAPH;
	b->state_timer = t_ticks;
	b->atk_hit_applied = 0;
	b->action_triggered = 0;
	b->vx = 0.0f;
	b->facing = (p->x >= b->x) ? 1 : -1;
	b->meteor_count = 0;
	b->beam_high = 0;
	b->danger_y = GG_GROUND_Y;
	b->danger_h = 2.0f;

	/* Compute telegraph danger indicator geometry per attack class */
	switch (m->kind) {
	case GG_BMOVE_NOVA:
		b->danger_x = b->x + b->width * 0.5f - m->reach * 0.5f;
		b->danger_w = m->reach;
		break;

	case GG_BMOVE_MELEE_SLAM:
	case GG_BMOVE_MELEE_SWEEP:
		b->danger_w = m->reach;
		b->danger_x = b->facing > 0 ? (b->x + b->width - 1.0f) :
					      (b->x - m->reach + 1.0f);
		break;

	case GG_BMOVE_LUNGE:
		b->danger_w = m->speed * (float)m->active_ticks * 0.78f;
		b->danger_x = b->facing > 0 ? (b->x + b->width) :
					      (b->x - b->danger_w);
		break;

	case GG_BMOVE_LEAP_SLAM:
		b->danger_w = b->width + 4.0f;
		b->danger_x = p->x - b->danger_w * 0.45f;
		if (b->danger_x < 5.0f)
			b->danger_x = 5.0f;
		break;

	case GG_BMOVE_METEOR_RAIN: {
		/* Staggered skyfall columns with guaranteed safe pockets */
		int count = (b->phase >= 2) ? 5 : 4;
		float start_x = p->x - 24.0f +
				(float)gg_rng_range(rng, 0, 4);
		float spacing = 12.0f;
		int k;

		if (start_x < 8.0f)
			start_x = 8.0f;
		b->meteor_count = count;
		for (k = 0; k < count && k < GG_MAX_METEORS; k++) {
			float mx = start_x + (float)k * spacing;
			if (mx > (float)(GG_WORLD_WIDTH - 10))
				mx = (float)(GG_WORLD_WIDTH - 10);
			b->meteor_xs[k] = mx;
		}
		b->danger_x = b->meteor_xs[0];
		b->danger_w = (float)(count - 1) * spacing + 4.0f;
		break;
	}

	case GG_BMOVE_SCREEN_BEAM:
		/* Alternate low (jump over) vs high (roll under) beams */
		b->beam_high = (int)gg_rng_range(rng, 0, 1);
		b->danger_w = m->reach;
		b->danger_x = b->facing > 0 ? (b->x + b->width) :
					      (b->x - m->reach);
		if (b->danger_x < 4.0f)
			b->danger_x = 4.0f;
		b->danger_y = b->beam_high ? (GG_GROUND_Y - 1.9f) : GG_GROUND_Y;
		b->danger_h = 2.0f;
		break;

	case GG_BMOVE_EARTHSHATTER:
		b->danger_w = 56.0f;
		b->danger_x = b->x + b->width * 0.5f - 28.0f;
		if (b->danger_x < 4.0f)
			b->danger_x = 4.0f;
		break;

	case GG_BMOVE_FLAME_WAVE:
	case GG_BMOVE_EMBER_VOLLEY:
		b->danger_w = 24.0f;
		b->danger_x = b->facing > 0 ? (b->x + b->width) :
					      (b->x - 24.0f);
		break;
	}
}

static void trigger_move_effects(struct gg_boss *b, struct gg_world *world)
{
	const struct gg_boss_move *m = &b->moves[b->active_move_idx];
	float origin_x = b->facing > 0 ? (b->x + b->width) : (b->x - 1.5f);
	int dmg = m->damage;

	if (b->phase >= 2)
		dmg = (dmg * 115) / 100;

	switch (m->kind) {
	case GG_BMOVE_LUNGE:
		b->vx = (float)b->facing * m->speed;
		if (world) {
			gg_world_shake(world, 4, 2);
			gg_world_spawn_directional_sparks(
				world, b->x + b->width * 0.5f, b->y - 2.0f,
				-b->facing, 7, '=', m->telegraph_color);
		}
		break;

	case GG_BMOVE_LEAP_SLAM: {
		float target_cx = b->danger_x + b->danger_w * 0.5f;
		float boss_cx = b->x + b->width * 0.5f;
		float flight_ticks = 18.0f;
		float vx = (target_cx - boss_cx) / flight_ticks;

		if (vx > 2.5f)
			vx = 2.5f;
		if (vx < -2.5f)
			vx = -2.5f;
		b->vx = vx;
		/* Exact vertical launch velocity for T=18 under gravity */
		b->vy = -0.5f * GG_BOSS_GRAVITY * flight_ticks;
		b->on_ground = 0;
		if (world) {
			gg_world_shake(world, 4, 2);
			gg_world_spawn_particles(world, boss_cx, GG_GROUND_Y,
						 8, '.', GG_COL_GRAY);
		}
		break;
	}

	case GG_BMOVE_FLAME_WAVE:
		if (world) {
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				origin_x, GG_GROUND_Y,
				(float)b->facing * m->speed, 0.0f,
				2.8f, 2.0f, dmg, 70,
				'^', m->telegraph_color, 1);
			if (b->phase >= 2) {
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					b->x + b->width * 0.5f, GG_GROUND_Y,
					(float)(-b->facing) * m->speed * 0.9f,
					0.0f, 2.8f, 2.0f, dmg, 60,
					'^', m->telegraph_color, 1);
			}
			gg_world_shake(world, 6, 2);
		}
		break;

	case GG_BMOVE_EMBER_VOLLEY:
		if (world) {
			float speed = m->speed;
			/* High mortar lob */
			gg_world_spawn_ballistic(
				world, GG_PROJ_BOSS,
				origin_x, b->y - 4.5f,
				(float)b->facing * speed * 0.85f, -0.72f,
				0.055f, 0.004f,
				2.0f, 1.8f, dmg, 0, 80,
				'o', m->telegraph_color, 1, 0);
			/* Mid parabolic arc */
			gg_world_spawn_ballistic(
				world, GG_PROJ_BOSS,
				origin_x, b->y - 3.0f,
				(float)b->facing * speed * 1.02f, -0.34f,
				0.042f, 0.004f,
				2.0f, 1.6f, dmg, 0, 75,
				'o', GG_COL_BRIGHT_RED, 1, 0);
			if (b->phase >= 2) {
				/* Phase II fast low dart */
				gg_world_spawn_ballistic(
					world, GG_PROJ_BOSS,
					origin_x, b->y - 1.6f,
					(float)b->facing * speed * 1.18f,
					-0.12f, 0.025f, 0.003f,
					2.0f, 1.6f, dmg, 0, 72,
					'*', GG_COL_BRIGHT_YELLOW, 0, 1);
			}
			gg_world_shake(world, 3, 1);
		}
		break;

	case GG_BMOVE_NOVA:
		if (world) {
			gg_world_shake(world, 10, 3);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 3.0f, 20, '*',
						 m->telegraph_color);
		}
		break;

	case GG_BMOVE_METEOR_RAIN:
		if (world) {
			int k;
			for (k = 0; k < b->meteor_count && k < GG_MAX_METEORS;
			     k++) {
				gg_world_spawn_hazard(
					world, b->meteor_xs[k], GG_GROUND_Y,
					3.2f, 13.0f, dmg, 10, '|',
					m->telegraph_color);
				gg_world_spawn_particles(
					world, b->meteor_xs[k] + 1.5f,
					GG_GROUND_Y, 6, '*',
					GG_COL_BRIGHT_YELLOW);
			}
			gg_world_shake(world, 12, 3);
		}
		break;

	case GG_BMOVE_SCREEN_BEAM:
		if (world) {
			gg_world_spawn_hazard(
				world, b->danger_x, b->danger_y,
				b->danger_w, b->danger_h, dmg, 10, '=',
				m->telegraph_color);
			gg_world_spawn_directional_sparks(
				world, origin_x, b->danger_y - 1.0f, b->facing,
				12, '*', GG_COL_WHITE);
			gg_world_shake(world, 12, 3);
		}
		break;

	case GG_BMOVE_EARTHSHATTER:
		if (world) {
			float cx = b->x + b->width * 0.5f;
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				cx + 2.0f, GG_GROUND_Y,
				m->speed, 0.0f,
				3.5f, 2.5f, dmg, 78,
				'^', GG_COL_ORANGE, 1);
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				cx - 4.0f, GG_GROUND_Y,
				-m->speed, 0.0f,
				3.5f, 2.5f, dmg, 78,
				'^', GG_COL_ORANGE, 1);
			if (b->phase >= 2) {
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					cx + 1.0f, GG_GROUND_Y,
					m->speed * 0.65f, 0.0f,
					3.0f, 2.2f, dmg, 70,
					'~', GG_COL_BRIGHT_RED, 1);
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					cx - 3.0f, GG_GROUND_Y,
					-m->speed * 0.65f, 0.0f,
					3.0f, 2.2f, dmg, 70,
					'~', GG_COL_BRIGHT_RED, 1);
			}
			gg_world_spawn_particles(world, cx, GG_GROUND_Y, 16,
						 '^', GG_COL_ORANGE);
			gg_world_shake(world, 14, 3);
		}
		break;

	case GG_BMOVE_MELEE_SLAM:
	case GG_BMOVE_MELEE_SWEEP:
		if (world) {
			gg_world_shake(
				world,
				m->kind == GG_BMOVE_MELEE_SLAM ? 8 : 5,
				m->kind == GG_BMOVE_MELEE_SLAM ? 3 : 2);
			gg_world_spawn_particles(world, origin_x, GG_GROUND_Y,
						 6, '^', GG_COL_GRAY);
			if (b->spawns_embers) {
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					origin_x, GG_GROUND_Y,
					(float)b->facing * 1.15f, 0.0f,
					2.0f, 1.6f, dmg / 2, 30,
					'~', b->accent_color, 1);
			}
		}
		break;
	}
}

void gg_boss_update(struct gg_boss *b, struct gg_player *player,
		    struct gg_world *world, struct gg_rng *rng)
{
	float dx;
	float dist;
	float speed;

	if (b->quote_timer > 0)
		b->quote_timer--;

	if (b->hp <= 0) {
		b->state = GG_BSTATE_DEAD;
		b->vx *= 0.6f;
		b->death_timer++;
		if (world && b->death_timer < 24 && (b->death_timer % 3 == 0)) {
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 2.5f, 5, '.',
						 GG_COL_BRIGHT_YELLOW);
		}
		return;
	}

	if (b->hit_flash_timer > 0)
		b->hit_flash_timer--;
	if (b->move_cooldown > 0)
		b->move_cooldown--;

	/* Poise regeneration when not recently struck */
	if (b->poise_regen_delay > 0) {
		b->poise_regen_delay--;
	} else if (b->state != GG_BSTATE_STAGGERED && b->poise < b->max_poise &&
		   world && (world->tick % 2 == 0)) {
		b->poise++;
	}

	/* Phase 2 trigger at 50% HP */
	if (!b->phase2_triggered && b->hp <= b->max_hp / 2) {
		b->phase2_triggered = 1;
		b->phase = 2;
		b->state = GG_BSTATE_PHASE_SHIFT;
		b->state_timer = 26;
		b->vx = 0.0f;
		b->poise = b->max_poise;
		snprintf(b->quote, sizeof(b->quote), "%s",
			 gg_boss_random_phase2_quote(rng));
		b->quote_timer = 90;
		if (world) {
			gg_world_shake(world, 16, 3);
			gg_world_hitstop(world, 3);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 3.5f, 24, '*',
						 b->accent_color);
			gg_world_announce(world, "PHASE II - ENRAGED", 70);
		}
		return;
	}

	dx = (player->x + 1.5f) - (b->x + b->width * 0.5f);
	dist = fabsf(dx);
	speed = b->move_speed * (b->phase >= 2 ? 1.22f : 1.0f);

	switch (b->state) {
	case GG_BSTATE_IDLE:
		b->vx *= 0.6f;
		b->facing = (dx >= 0.0f) ? 1 : -1;
		b->state_timer--;
		if (b->state_timer <= 0) {
			int mv = (b->move_cooldown <= 0) ?
				 choose_move(b, dist, rng) : -1;
			if (mv >= 0) {
				start_telegraph(b, mv, player, rng);
			} else {
				b->state = GG_BSTATE_CHASE;
				b->state_timer = 20 +
					(int)gg_rng_range(rng, 0, 18);
			}
		}
		break;

	case GG_BSTATE_CHASE:
		b->facing = (dx >= 0.0f) ? 1 : -1;
		if (dist > 7.5f) {
			b->vx = (float)b->facing * speed;
			/* Heavy boss footsteps rumble the arena floor */
			if (b->on_ground && world &&
			    (b->heavy_footsteps || b->phase >= 2)) {
				int cadence = b->phase >= 2 ? 10 : 12;
				b->footstep_timer++;
				if (b->footstep_timer >= cadence) {
					b->footstep_timer = 0;
					if (dist < 56.0f) {
						gg_world_shake(world, 2, 1);
						gg_world_spawn_particles(
							world,
							b->x + b->width * 0.5f,
							GG_GROUND_Y, 2, '.',
							GG_COL_GRAY);
					}
				}
			}
		} else {
			b->vx = 0.0f;
		}
		b->state_timer--;
		if (b->move_cooldown <= 0) {
			int mv = choose_move(b, dist, rng);
			if (mv >= 0 &&
			    (dist < 18.0f || gg_rng_range(rng, 0, 3) == 0)) {
				start_telegraph(b, mv, player, rng);
				break;
			}
		}
		if (b->state_timer <= 0) {
			b->state = GG_BSTATE_IDLE;
			b->state_timer = 8;
		}
		break;

	case GG_BSTATE_RETREAT:
		b->facing = (dx >= 0.0f) ? 1 : -1;
		b->vx = (float)(-b->facing) * speed * 0.9f;
		b->state_timer--;
		if (b->state_timer <= 0) {
			b->state = GG_BSTATE_IDLE;
			b->state_timer = 6;
		}
		break;

	case GG_BSTATE_TELEGRAPH: {
		const struct gg_boss_move *m = &b->moves[b->active_move_idx];
		b->vx *= 0.5f;
		b->state_timer--;
		/* Building dread tremor and colored embers before strike */
		if (world && b->state_timer <= 8 && b->state_timer > 0) {
			if (m->kind == GG_BMOVE_MELEE_SLAM ||
			    m->kind == GG_BMOVE_LEAP_SLAM ||
			    m->kind == GG_BMOVE_NOVA ||
			    m->kind == GG_BMOVE_METEOR_RAIN ||
			    m->kind == GG_BMOVE_SCREEN_BEAM ||
			    m->kind == GG_BMOVE_EARTHSHATTER ||
			    b->phase >= 2) {
				if (b->state_timer % 2 == 0)
					gg_world_shake(world, 2, 1);
				if (b->state_timer == 6) {
					gg_world_spawn_particles(
						world,
						b->x + b->width * 0.5f,
						b->y - b->height, 4, '*',
						m->telegraph_color);
				}
			}
		}
		if (b->state_timer <= 0) {
			b->state = GG_BSTATE_ACTIVE;
			b->state_timer = m->active_ticks;
			trigger_move_effects(b, world);
			b->action_triggered = 1;
		}
		break;
	}

	case GG_BSTATE_ACTIVE: {
		const struct gg_boss_move *m = &b->moves[b->active_move_idx];
		b->state_timer--;
		if (m->kind == GG_BMOVE_LUNGE && world &&
		    (b->state_timer % 2 == 0)) {
			gg_world_spawn_afterimage(world, b->x, b->y, b->facing,
						  '#', m->telegraph_color);
		}
		if (m->kind != GG_BMOVE_LUNGE && m->kind != GG_BMOVE_LEAP_SLAM)
			b->vx *= 0.65f;
		if (b->state_timer <= 0) {
			int rec = m->recovery_ticks;
			if (b->phase >= 2)
				rec = (rec * 82) / 100;
			b->state = GG_BSTATE_RECOVERY;
			b->state_timer = rec > 6 ? rec : 6;
			b->move_cooldown = b->phase >= 2 ? 12 : 20;
			b->vx *= 0.3f;
		}
		break;
	}

	case GG_BSTATE_RECOVERY:
		b->vx *= 0.65f;
		b->state_timer--;
		if (b->state_timer <= 0) {
			if (b->primary_id == GG_BTPL_PONTIFF && dist < 15.0f &&
			    gg_rng_range(rng, 0, 1) == 0) {
				b->state = GG_BSTATE_RETREAT;
				b->state_timer = 14;
			} else {
				b->state = GG_BSTATE_IDLE;
				b->state_timer = b->phase >= 2 ? 5 : 10;
			}
		}
		break;

	case GG_BSTATE_STAGGERED:
		b->vx *= 0.72f;
		b->state_timer--;
		if (b->state_timer <= 0) {
			b->poise = b->max_poise;
			b->state = GG_BSTATE_IDLE;
			b->state_timer = 6;
		}
		break;

	case GG_BSTATE_PHASE_SHIFT:
		b->vx = 0.0f;
		b->state_timer--;
		if (world && (b->state_timer % 4 == 0)) {
			gg_world_shake(world, 3, 2);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 3.0f, 5, '*',
						 b->accent_color);
		}
		if (b->state_timer <= 0) {
			b->state = GG_BSTATE_CHASE;
			b->state_timer = 14;
			b->move_cooldown = 4;
		}
		break;

	case GG_BSTATE_DEAD:
		break;
	}

	/* Boss kinematic physics */
	b->x += b->vx;
	if (!b->on_ground || b->y < GG_GROUND_Y) {
		b->y += b->vy + 0.5f * GG_BOSS_GRAVITY;
		b->vy += GG_BOSS_GRAVITY;
		if (b->vy > 2.65f)
			b->vy = 2.65f;
		if (b->y >= GG_GROUND_Y) {
			b->y = GG_GROUND_Y;
			b->vy = 0.0f;
			b->on_ground = 1;
			if (b->state == GG_BSTATE_ACTIVE && world) {
				gg_world_shake(world, 10, 3);
				gg_world_spawn_particles(
					world, b->x + b->width * 0.5f,
					GG_GROUND_Y, 12, '^', b->accent_color);
			}
		}
	}

	if (b->x < 6.0f)
		b->x = 6.0f;
	if (b->x > (float)GG_WORLD_WIDTH - b->width - 6.0f)
		b->x = (float)GG_WORLD_WIDTH - b->width - 6.0f;
}

struct gg_aabb gg_boss_hurtbox(const struct gg_boss *b)
{
	struct gg_aabb box;

	box.x = b->x;
	box.y = b->y - b->height;
	box.w = b->width;
	box.h = b->height;
	return box;
}

int gg_boss_attack_hitbox(const struct gg_boss *b, struct gg_aabb *out,
			  int *damage)
{
	const struct gg_boss_move *m;
	int dmg;

	if (b->state != GG_BSTATE_ACTIVE)
		return 0;

	m = &b->moves[b->active_move_idx];
	dmg = m->damage;
	if (b->phase >= 2)
		dmg = (dmg * 115) / 100;

	switch (m->kind) {
	case GG_BMOVE_MELEE_SLAM:
	case GG_BMOVE_MELEE_SWEEP:
		out->w = m->reach;
		out->h = b->height;
		out->y = b->y - b->height;
		out->x = b->facing > 0 ? (b->x + b->width - 1.0f) :
					 (b->x - m->reach + 1.0f);
		*damage = dmg;
		return 1;

	case GG_BMOVE_LUNGE:
		out->w = b->width + 3.0f;
		out->h = b->height;
		out->y = b->y - b->height;
		out->x = b->facing > 0 ? b->x : (b->x - 3.0f);
		*damage = dmg;
		return 1;

	case GG_BMOVE_LEAP_SLAM:
		if (b->y >= GG_GROUND_Y - 2.5f) {
			out->w = b->width + 4.0f;
			out->h = b->height;
			out->y = b->y - b->height;
			out->x = b->x - 2.0f;
			*damage = dmg;
			return 1;
		}
		return 0;

	case GG_BMOVE_NOVA:
		out->w = m->reach;
		out->h = b->height + 1.5f;
		out->y = b->y - b->height - 1.0f;
		out->x = b->x + b->width * 0.5f - m->reach * 0.5f;
		*damage = dmg;
		return 1;

	case GG_BMOVE_FLAME_WAVE:
	case GG_BMOVE_EMBER_VOLLEY:
	case GG_BMOVE_METEOR_RAIN:
	case GG_BMOVE_SCREEN_BEAM:
	case GG_BMOVE_EARTHSHATTER:
		return 0;
	}

	return 0;
}

int gg_boss_take_damage(struct gg_boss *b, int amount, int poise_dmg,
			int hit_dir, struct gg_world *world)
{
	int final_dmg = amount;
	int crit = 0;
	int staggered_now = 0;
	char pop[16];

	if (b->hp <= 0)
		return 0;

	/* Staggered bosses take bonus critical damage */
	if (b->state == GG_BSTATE_STAGGERED) {
		final_dmg = (amount * 135) / 100;
		crit = 1;
	}

	b->hp -= final_dmg;
	if (b->hp < 0)
		b->hp = 0;
	b->hit_flash_timer = 4;

	/* Knockback impulse */
	if (b->state != GG_BSTATE_PHASE_SHIFT) {
		float kb = (poise_dmg >= 28) ? 0.95f : 0.40f;
		b->vx += (float)hit_dir * kb;
	}

	/* Poise break check */
	if (b->hp > 0 && b->state != GG_BSTATE_PHASE_SHIFT &&
	    b->state != GG_BSTATE_STAGGERED && poise_dmg > 0) {
		b->poise -= poise_dmg;
		b->poise_regen_delay = 55;
		if (b->poise <= 0) {
			b->poise = 0;
			b->state = GG_BSTATE_STAGGERED;
			b->state_timer = 28;
			b->vx = (float)hit_dir * 1.45f;
			staggered_now = 1;
		}
	}

	if (world) {
		float cx = b->x + b->width * 0.5f;
		float cy = b->y - b->height * 0.5f;

		if (crit)
			snprintf(pop, sizeof(pop), "-%d!", final_dmg);
		else
			snprintf(pop, sizeof(pop), "-%d", final_dmg);
		gg_world_spawn_popup(world, cx - 1.0f, b->y - b->height - 1.0f,
				     pop,
				     crit ? GG_COL_BRIGHT_YELLOW :
					    GG_COL_WHITE);

		gg_world_spawn_directional_sparks(
			world, cx, cy, hit_dir,
			(poise_dmg >= 28 || crit) ? 9 : 6, '*',
			crit ? GG_COL_BRIGHT_YELLOW : GG_COL_ORANGE);

		if (b->hp == 0) {
			b->state = GG_BSTATE_DEAD;
			b->death_timer = 0;
			b->vx = (float)hit_dir * 1.2f;
			gg_world_shake(world, 14, 3);
			gg_world_hitstop(world, 5);
			gg_world_spawn_particles(world, cx, cy, 26, '*',
						 GG_COL_BRIGHT_YELLOW);
		} else if (staggered_now) {
			gg_world_spawn_popup(world, cx - 3.0f,
					     b->y - b->height - 2.5f,
					     "STAGGER!",
					     GG_COL_BRIGHT_YELLOW);
			gg_world_shake(world, 9, 3);
			gg_world_hitstop(world, 4);
		} else if (poise_dmg >= 28 || crit) {
			gg_world_shake(world, 5, 2);
			gg_world_hitstop(world, 3);
		} else {
			gg_world_shake(world, 3, 1);
			gg_world_hitstop(world, 2);
		}
	} else if (b->hp == 0) {
		b->state = GG_BSTATE_DEAD;
		b->death_timer = 0;
	}

	return final_dmg;
}
