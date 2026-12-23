#include "gg/boss.h"
#include "gg/player.h"
#include "gg/world.h"

#include <math.h>

#define GG_BOSS_GRAVITY 0.17f

static int choose_move(const struct gg_boss *b, float dist, struct gg_rng *rng)
{
	int candidates[GG_MAX_BOSS_MOVES];
	int count = 0;
	int i;

	for (i = 0; i < b->move_count; i++) {
		if (dist >= b->moves[i].min_range &&
		    dist <= b->moves[i].max_range) {
			candidates[count++] = i;
		}
	}

	if (count == 0)
		return -1;
	return candidates[gg_rng_range(rng, 0, (uint32_t)(count - 1))];
}

static void start_telegraph(struct gg_boss *b, int move_idx,
			    const struct gg_player *p)
{
	const struct gg_boss_move *m = &b->moves[move_idx];
	int t_ticks = m->telegraph_ticks;

	if (b->phase >= 2) {
		t_ticks = (t_ticks * 82) / 100;
		if (t_ticks < 10)
			t_ticks = 10;
	}

	b->active_move_idx = move_idx;
	b->state = GG_BSTATE_TELEGRAPH;
	b->state_timer = t_ticks;
	b->atk_hit_applied = 0;
	b->action_triggered = 0;
	b->vx = 0.0f;
	b->facing = (p->x >= b->x) ? 1 : -1;

	/* Compute telegraph danger indicator strip on floor */
	if (m->kind == GG_BMOVE_NOVA) {
		b->danger_x = b->x + b->width * 0.5f - m->reach * 0.5f;
		b->danger_w = m->reach;
	} else if (m->kind == GG_BMOVE_MELEE_SLAM ||
		   m->kind == GG_BMOVE_MELEE_SWEEP) {
		b->danger_w = m->reach;
		b->danger_x = b->facing > 0 ? (b->x + b->width - 1.0f) :
					      (b->x - m->reach + 1.0f);
	} else if (m->kind == GG_BMOVE_LUNGE || m->kind == GG_BMOVE_LEAP_SLAM) {
		b->danger_w = m->speed * (float)m->active_ticks * 0.75f;
		b->danger_x = b->facing > 0 ? (b->x + b->width) :
					      (b->x - b->danger_w);
	} else {
		b->danger_w = 18.0f;
		b->danger_x = b->facing > 0 ? (b->x + b->width) :
					      (b->x - 18.0f);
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
		break;

	case GG_BMOVE_LEAP_SLAM:
		b->vx = (float)b->facing * m->speed;
		b->vy = -1.45f;
		b->on_ground = 0;
		break;

	case GG_BMOVE_FLAME_WAVE:
		if (world) {
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				origin_x, GG_GROUND_Y,
				(float)b->facing * m->speed, 0.0f,
				2.5f, 2.0f, dmg, 65,
				'^', b->accent_color, 1);
			if (b->phase >= 2) {
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					b->x + b->width * 0.5f, GG_GROUND_Y,
					(float)(-b->facing) * m->speed * 0.9f,
					0.0f, 2.5f, 2.0f, dmg, 55,
					'^', b->accent_color, 1);
			}
			gg_world_shake(world, 3);
		}
		break;

	case GG_BMOVE_EMBER_VOLLEY:
		if (world) {
			float speed = m->speed;
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				origin_x, b->y - 2.2f,
				(float)b->facing * speed, 0.0f,
				2.0f, 1.6f, dmg, 70,
				'o', b->accent_color, 0);
			gg_world_spawn_projectile(
				world, GG_PROJ_BOSS,
				origin_x, b->y - 3.6f,
				(float)b->facing * speed * 0.92f, 0.05f,
				2.0f, 1.6f, dmg, 70,
				'o', GG_COL_BRIGHT_RED, 0);
			if (b->phase >= 2) {
				gg_world_spawn_projectile(
					world, GG_PROJ_BOSS,
					origin_x, b->y - 1.2f,
					(float)b->facing * speed * 1.08f,
					-0.02f, 2.0f, 1.6f, dmg, 70,
					'*', GG_COL_BRIGHT_YELLOW, 0);
			}
		}
		break;

	case GG_BMOVE_NOVA:
		if (world) {
			gg_world_shake(world, 6);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 2.0f, 14, '*',
						 b->accent_color);
		}
		break;

	case GG_BMOVE_MELEE_SLAM:
	case GG_BMOVE_MELEE_SWEEP:
		if (world) {
			gg_world_shake(world, 3);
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

	if (b->hp <= 0) {
		b->state = GG_BSTATE_DEAD;
		b->vx = 0.0f;
		return;
	}

	if (b->hit_flash_timer > 0)
		b->hit_flash_timer--;
	if (b->move_cooldown > 0)
		b->move_cooldown--;

	/* Phase 2 trigger at 50% HP */
	if (!b->phase2_triggered && b->hp <= b->max_hp / 2) {
		b->phase2_triggered = 1;
		b->phase = 2;
		b->state = GG_BSTATE_PHASE_SHIFT;
		b->state_timer = 24;
		b->vx = 0.0f;
		if (world) {
			gg_world_shake(world, 9);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - 2.5f, 18, '*',
						 b->accent_color);
			gg_world_announce(world, "PHASE II - ENRAGED", 65);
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
				start_telegraph(b, mv, player);
			} else {
				b->state = GG_BSTATE_CHASE;
				b->state_timer = 20 +
					(int)gg_rng_range(rng, 0, 18);
			}
		}
		break;

	case GG_BSTATE_CHASE:
		b->facing = (dx >= 0.0f) ? 1 : -1;
		if (dist > 6.0f)
			b->vx = (float)b->facing * speed;
		else
			b->vx = 0.0f;
		b->state_timer--;
		if (b->move_cooldown <= 0) {
			int mv = choose_move(b, dist, rng);
			if (mv >= 0 &&
			    (dist < 16.0f || gg_rng_range(rng, 0, 4) == 0)) {
				start_telegraph(b, mv, player);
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

	case GG_BSTATE_TELEGRAPH:
		b->vx *= 0.5f;
		b->state_timer--;
		if (b->state_timer <= 0) {
			const struct gg_boss_move *m =
				&b->moves[b->active_move_idx];
			b->state = GG_BSTATE_ACTIVE;
			b->state_timer = m->active_ticks;
			trigger_move_effects(b, world);
			b->action_triggered = 1;
		}
		break;

	case GG_BSTATE_ACTIVE: {
		const struct gg_boss_move *m = &b->moves[b->active_move_idx];
		b->state_timer--;
		if (m->kind != GG_BMOVE_LUNGE && m->kind != GG_BMOVE_LEAP_SLAM)
			b->vx *= 0.65f;
		if (b->state_timer <= 0) {
			int rec = m->recovery_ticks;
			if (b->phase >= 2)
				rec = (rec * 80) / 100;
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
			if (b->primary_id == GG_BTPL_PONTIFF && dist < 14.0f &&
			    gg_rng_range(rng, 0, 1) == 0) {
				b->state = GG_BSTATE_RETREAT;
				b->state_timer = 14;
			} else {
				b->state = GG_BSTATE_IDLE;
				b->state_timer = b->phase >= 2 ? 5 : 10;
			}
		}
		break;

	case GG_BSTATE_PHASE_SHIFT:
		b->vx = 0.0f;
		b->state_timer--;
		if (b->state_timer <= 0) {
			b->state = GG_BSTATE_CHASE;
			b->state_timer = 14;
			b->move_cooldown = 4;
		}
		break;

	case GG_BSTATE_DEAD:
		break;
	}

	/* Boss physics */
	b->x += b->vx;
	b->y += b->vy;
	if (!b->on_ground || b->y < GG_GROUND_Y) {
		b->vy += GG_BOSS_GRAVITY;
		if (b->y >= GG_GROUND_Y) {
			b->y = GG_GROUND_Y;
			b->vy = 0.0f;
			b->on_ground = 1;
			if (b->state == GG_BSTATE_ACTIVE && world) {
				gg_world_shake(world, 6);
				gg_world_spawn_particles(
					world, b->x + b->width * 0.5f,
					GG_GROUND_Y, 8, '^', b->accent_color);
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
		out->w = b->width + 2.5f;
		out->h = b->height;
		out->y = b->y - b->height;
		out->x = b->facing > 0 ? b->x : (b->x - 2.5f);
		*damage = dmg;
		return 1;

	case GG_BMOVE_LEAP_SLAM:
		/* Active hurt area near landing or body slam */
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
		/* Damage comes from spawned projectiles */
		return 0;
	}

	return 0;
}

int gg_boss_take_damage(struct gg_boss *b, int amount, struct gg_world *world)
{
	if (b->hp <= 0)
		return 0;

	b->hp -= amount;
	if (b->hp < 0)
		b->hp = 0;
	b->hit_flash_timer = 4;

	if (b->hp == 0) {
		b->state = GG_BSTATE_DEAD;
		b->vx = 0.0f;
		if (world) {
			gg_world_shake(world, 10);
			gg_world_spawn_particles(world,
						 b->x + b->width * 0.5f,
						 b->y - b->height * 0.5f,
						 22, '*', GG_COL_BRIGHT_YELLOW);
		}
	}
	return 1;
}
