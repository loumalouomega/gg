#include "gg/player.h"
#include "gg/world.h"

#include <stdio.h>
#include <string.h>

#define GG_GRAVITY 0.18f
#define GG_JUMP_VEL -1.65f
#define GG_PLAYER_WIDTH 3.0f
#define GG_PLAYER_HEIGHT 3.0f
#define GG_PARRY_TOTAL_TICKS 14
#define GG_PARRY_ACTIVE_TICKS 7
#define GG_PARRY_STAMINA 10.0f

static const struct gg_class_spec g_classes[GG_CLASS_COUNT] = {
	{
		GG_CLASS_KNIGHT,
		"Knight",
		"Vanguard of Iron",
		"Guarded Cleave",
		"High HP, shields during heavy windup, strong broadsword.",
		130, 100.0f, 1.45f,
		1.05f, 1.95f, 10, 7,
		2.75f, 6, 15.0f,
		18, 34,
		4.8f, 5.6f,
		3, 4, 5,
		7, 5, 8,
		18.0f, 30.0f, 22.0f,
		3, 0, 1,
		GG_COL_CYAN
	},
	{
		GG_CLASS_ROGUE,
		"Rogue",
		"Shadow Blade",
		"Shadow Lunge",
		"Fast footsteps, extended roll i-frames, swift shadow dash.",
		95, 120.0f, 1.95f,
		1.40f, 2.35f, 10, 8,
		3.35f, 7, 12.0f,
		14, 28,
		3.8f, 5.0f,
		2, 3, 3,
		3, 5, 6,
		12.0f, 24.0f, 18.0f,
		3, 0, 0,
		GG_COL_GREEN
	},
	{
		GG_CLASS_PYROMANCER,
		"Pyromancer",
		"Keeper of Embers",
		"Great Fireball",
		"Hurls blazing fireballs across the arena to control space.",
		100, 110.0f, 1.65f,
		1.15f, 2.05f, 10, 7,
		2.90f, 6, 14.0f,
		12, 26,
		4.0f, 4.0f,
		3, 3, 5,
		5, 3, 7,
		14.0f, 28.0f, 20.0f,
		3, 1, 0,
		GG_COL_ORANGE
	}
};

const struct gg_class_spec *gg_class_get(enum gg_class_id id)
{
	if (id < 0 || id >= GG_CLASS_COUNT)
		id = GG_CLASS_KNIGHT;
	return &g_classes[id];
}

void gg_player_init(struct gg_player *p, enum gg_class_id cls)
{
	const struct gg_class_spec *spec = gg_class_get(cls);

	memset(p, 0, sizeof(*p));
	p->spec = spec;
	p->x = 18.0f;
	p->y = GG_GROUND_Y;
	p->facing = 1;
	p->on_ground = 1;
	p->hp = spec->max_hp;
	p->max_hp = spec->max_hp;
	p->stamina = spec->max_stamina;
	p->max_stamina = spec->max_stamina;
	p->flasks = spec->flasks;
	p->max_flasks = spec->flasks;
	p->state = GG_PSTATE_IDLE;
}

static int spend_stamina(struct gg_player *p, float cost)
{
	if (p->stamina < cost)
		return 0;
	p->stamina -= cost;
	if (p->stamina < 0.0f)
		p->stamina = 0.0f;
	p->stamina_delay = 14;
	return 1;
}

static void restore_stamina(struct gg_player *p, float amount)
{
	p->stamina += amount;
	if (p->stamina > p->max_stamina)
		p->stamina = p->max_stamina;
	p->stamina_delay = 0;
}

static int detect_double_tap(struct gg_player *p,
			     const struct gg_input_state *in)
{
	int tap_dir = 0;

	if (p->last_tap_timer > 0)
		p->last_tap_timer--;
	else
		p->last_tap_dir = 0;

	if (in->move_left && !p->prev_move_left)
		tap_dir = -1;
	else if (in->move_right && !p->prev_move_right)
		tap_dir = 1;

	p->prev_move_left = in->move_left;
	p->prev_move_right = in->move_right;

	if (tap_dir != 0) {
		if (p->last_tap_dir == tap_dir && p->last_tap_timer > 0) {
			p->last_tap_dir = 0;
			p->last_tap_timer = 0;
			return tap_dir;
		}
		p->last_tap_dir = tap_dir;
		p->last_tap_timer = 8;
	}
	return 0;
}

int gg_player_is_parrying(const struct gg_player *p)
{
	int elapsed;

	if (p->state != GG_PSTATE_PARRY)
		return 0;
	elapsed = GG_PARRY_TOTAL_TICKS - p->state_timer;
	return elapsed >= 0 && elapsed < GG_PARRY_ACTIVE_TICKS;
}

void gg_player_update(struct gg_player *p, const struct gg_input_state *in,
		      struct gg_world *world)
{
	const struct gg_class_spec *s = p->spec;
	int can_act;
	int dbl_tap_dir;
	int wants_dash;

	if (p->hp <= 0) {
		p->state = GG_PSTATE_DEAD;
		p->vx = 0.0f;
		return;
	}

	if (p->iframe_timer > 0)
		p->iframe_timer--;
	if (p->hit_flash_timer > 0)
		p->hit_flash_timer--;
	if (p->dash_cooldown > 0)
		p->dash_cooldown--;
	if (p->parry_cooldown > 0)
		p->parry_cooldown--;
	if (p->empower_timer > 0)
		p->empower_timer--;

	dbl_tap_dir = detect_double_tap(p, in);
	wants_dash = in->dash || (dbl_tap_dir != 0);

	/* Smooth terminal key-repeat movement grace window */
	if (in->move_left && !in->move_right) {
		p->move_hold_dir = -1;
		p->move_hold_timer = 5;
	} else if (in->move_right && !in->move_left) {
		p->move_hold_dir = 1;
		p->move_hold_timer = 5;
	} else if (p->move_hold_timer > 0) {
		p->move_hold_timer--;
		if (p->move_hold_timer == 0)
			p->move_hold_dir = 0;
	}

	/* Stamina regeneration */
	if (p->stamina_delay > 0) {
		p->stamina_delay--;
	} else if (p->state == GG_PSTATE_IDLE || p->state == GG_PSTATE_RUN ||
		   p->state == GG_PSTATE_JUMP) {
		p->stamina += s->stamina_regen;
		if (p->stamina > p->max_stamina)
			p->stamina = p->max_stamina;
	}

	can_act = (p->state == GG_PSTATE_IDLE ||
		   p->state == GG_PSTATE_RUN ||
		   p->state == GG_PSTATE_JUMP);

	/* Action initiation */
	if (can_act) {
		if (in->parry && p->on_ground && p->parry_cooldown <= 0 &&
		    spend_stamina(p, GG_PARRY_STAMINA)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_PARRY;
			p->state_timer = GG_PARRY_TOTAL_TICKS;
			p->parry_cooldown = 18;
			p->vx *= 0.2f;
		} else if (wants_dash && p->dash_cooldown <= 0 &&
			   (p->on_ground || !p->air_dash_used) &&
			   spend_stamina(p, s->dash_stamina)) {
			if (dbl_tap_dir != 0)
				p->facing = dbl_tap_dir;
			else if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			if (!p->on_ground)
				p->air_dash_used = 1;
			p->state = GG_PSTATE_DASH;
			p->state_timer = s->dash_ticks;
			p->dash_cooldown = 14;
			p->vx = (float)p->facing * s->dash_speed;
			p->vy = 0.0f;
			if (world) {
				gg_world_spawn_afterimage(world, p->x, p->y,
							  p->facing, '>',
							  s->color);
				gg_world_spawn_directional_sparks(
					world, p->x + 1.0f, p->y - 1.2f,
					-p->facing, 5, '=', GG_COL_WHITE);
				gg_world_shake(world, 2, 1);
			}
		} else if (in->roll && p->on_ground &&
			   spend_stamina(p, s->roll_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_ROLL;
			p->state_timer = s->roll_ticks;
			p->iframe_timer = s->roll_iframes;
			p->dodge_notified = 0;
			p->vx = (float)p->facing * s->roll_speed;
			if (world) {
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y, 4, '.',
							 GG_COL_GRAY);
			}
		} else if (in->heal && p->on_ground && p->flasks > 0 &&
			   p->hp < p->max_hp) {
			p->state = GG_PSTATE_HEAL;
			p->state_timer = 14;
			p->vx = 0.0f;
		} else if (in->light_atk &&
			   spend_stamina(p, s->light_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_LIGHT_ATK;
			p->state_timer = s->light_windup + s->light_active +
					 s->light_recovery;
			p->atk_hit_applied = 0;
			p->vx *= 0.25f;
		} else if (in->heavy_atk &&
			   spend_stamina(p, s->heavy_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_HEAVY_ATK;
			p->state_timer = s->heavy_windup + s->heavy_active +
					 s->heavy_recovery;
			p->atk_hit_applied = 0;
			p->projectile_spawned = 0;
			p->vx *= 0.2f;
		}
	}

	/* State-specific updates */
	switch (p->state) {
	case GG_PSTATE_IDLE:
	case GG_PSTATE_RUN:
	case GG_PSTATE_JUMP:
		if (p->move_hold_dir != 0) {
			p->facing = p->move_hold_dir;
			p->vx = (float)p->move_hold_dir * s->move_speed;
			if (p->on_ground) {
				p->state = GG_PSTATE_RUN;
				if (world && (world->tick % 7 == 0)) {
					gg_world_spawn_particles(
						world, p->x + 1.0f, p->y, 1,
						'.', GG_COL_GRAY);
				}
			}
		} else {
			p->vx *= 0.55f;
			if (p->vx > -0.05f && p->vx < 0.05f)
				p->vx = 0.0f;
			if (p->on_ground)
				p->state = GG_PSTATE_IDLE;
		}

		if (in->jump && p->on_ground) {
			p->vy = GG_JUMP_VEL;
			p->on_ground = 0;
			p->state = GG_PSTATE_JUMP;
			if (world) {
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y, 4, '.',
							 GG_COL_GRAY);
			}
		}
		break;

	case GG_PSTATE_PARRY:
		p->state_timer--;
		p->vx *= 0.6f;
		if (p->state_timer <= 0)
			p->state = GG_PSTATE_IDLE;
		break;

	case GG_PSTATE_DASH:
		p->state_timer--;
		p->vx = (float)p->facing * s->dash_speed;
		p->vy = 0.0f;
		if (world && (p->state_timer % 2 == 0)) {
			gg_world_spawn_afterimage(world, p->x, p->y,
						  p->facing, '>', s->color);
		}
		if (p->state_timer <= 1)
			p->vx *= 0.4f;
		if (p->state_timer <= 0) {
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		}
		break;

	case GG_PSTATE_ROLL:
		p->state_timer--;
		p->vx = (float)p->facing * s->roll_speed;
		if (world && (p->state_timer % 3 == 0)) {
			gg_world_spawn_afterimage(world, p->x, p->y,
						  p->facing, 'o', GG_COL_GRAY);
		}
		if (p->state_timer <= 2)
			p->vx *= 0.45f;
		if (p->state_timer <= 0) {
			p->state = GG_PSTATE_IDLE;
			p->vx = 0.0f;
		}
		break;

	case GG_PSTATE_LIGHT_ATK:
		p->state_timer--;
		p->vx *= 0.6f;
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;

	case GG_PSTATE_HEAVY_ATK: {
		int total = s->heavy_windup + s->heavy_active +
			    s->heavy_recovery;
		int elapsed = total - p->state_timer;

		p->state_timer--;
		if (s->is_ranged_heavy) {
			p->vx *= 0.5f;
			if (!p->projectile_spawned &&
			    elapsed >= s->heavy_windup && world) {
				float px = p->facing > 0 ? p->x + 3.0f :
							   p->x - 1.5f;
				int dmg = s->heavy_damage;
				enum gg_color pcol = GG_COL_ORANGE;

				if (p->empower_timer > 0) {
					dmg = (dmg * 140) / 100;
					pcol = GG_COL_BRIGHT_YELLOW;
					p->empower_timer = 0;
					gg_world_spawn_popup(
						world, p->x, p->y - 4.0f,
						"COUNTER!",
						GG_COL_BRIGHT_YELLOW);
				}

				gg_world_spawn_projectile(
					world, GG_PROJ_PLAYER,
					px, p->y - 1.5f,
					(float)p->facing * 2.25f, 0.0f,
					2.0f, 2.0f, dmg, 55,
					'*', pcol, 0);
				gg_world_spawn_directional_sparks(
					world, px, p->y - 1.5f, p->facing, 5,
					'+', GG_COL_BRIGHT_YELLOW);
				p->vx = (float)(-p->facing) * 0.65f;
				gg_world_shake(world, 2, 1);
				p->projectile_spawned = 1;
			}
		} else if (s->id == GG_CLASS_ROGUE) {
			if (elapsed >= s->heavy_windup &&
			    elapsed < s->heavy_windup + s->heavy_active) {
				p->vx = (float)p->facing * 2.35f;
				if (world && (elapsed % 2 == 0)) {
					gg_world_spawn_afterimage(
						world, p->x, p->y, p->facing,
						'>', GG_COL_GREEN);
				}
			} else {
				p->vx *= 0.5f;
			}
		} else {
			p->vx *= 0.5f;
		}

		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;
	}

	case GG_PSTATE_HEAL:
		p->state_timer--;
		p->vx = 0.0f;
		if (p->state_timer == 4) {
			int heal_amt = (p->max_hp * 45) / 100;
			char pop[16];
			p->flasks--;
			p->hp += heal_amt;
			if (p->hp > p->max_hp)
				p->hp = p->max_hp;
			if (world) {
				snprintf(pop, sizeof(pop), "+%d", heal_amt);
				gg_world_spawn_popup(world, p->x, p->y - 4.0f,
						     pop, GG_COL_GREEN);
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y - 1.5f, 8, '+',
							 GG_COL_BRIGHT_YELLOW);
			}
		}
		if (p->state_timer <= 0)
			p->state = GG_PSTATE_IDLE;
		break;

	case GG_PSTATE_HURT:
		p->state_timer--;
		p->vx *= 0.72f;
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;

	case GG_PSTATE_BLOCK:
	case GG_PSTATE_DEAD:
		break;
	}

	/* Integrate physics */
	p->x += p->vx;
	p->y += p->vy;

	if (p->state != GG_PSTATE_DASH &&
	    (!p->on_ground || p->y < GG_GROUND_Y)) {
		p->vy += GG_GRAVITY;
		if (p->y >= GG_GROUND_Y) {
			int was_air = !p->on_ground;
			p->y = GG_GROUND_Y;
			p->vy = 0.0f;
			p->on_ground = 1;
			p->air_dash_used = 0;
			if (p->state == GG_PSTATE_JUMP)
				p->state = GG_PSTATE_IDLE;
			if (was_air && world) {
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y, 4, '.',
							 GG_COL_GRAY);
			}
		}
	}

	/* Keep inside arena boundaries (fog gates) */
	if (p->x < 4.0f)
		p->x = 4.0f;
	if (p->x > (float)(GG_WORLD_WIDTH - 8))
		p->x = (float)(GG_WORLD_WIDTH - 8);
}

struct gg_aabb gg_player_hurtbox(const struct gg_player *p)
{
	struct gg_aabb box;

	box.x = p->x;
	box.y = p->y - GG_PLAYER_HEIGHT;
	box.w = GG_PLAYER_WIDTH;
	box.h = GG_PLAYER_HEIGHT;
	return box;
}

int gg_player_attack_hitbox(const struct gg_player *p, struct gg_aabb *out,
			    int *damage, int *poise_damage)
{
	const struct gg_class_spec *s = p->spec;
	int total;
	int elapsed;
	float reach;
	int dmg;
	int poise;

	if (p->state == GG_PSTATE_LIGHT_ATK) {
		total = s->light_windup + s->light_active + s->light_recovery;
		elapsed = total - p->state_timer;
		if (elapsed < s->light_windup ||
		    elapsed >= s->light_windup + s->light_active)
			return 0;
		reach = s->light_reach;
		dmg = s->light_damage;
		poise = (s->id == GG_CLASS_KNIGHT) ? 18 : 13;
	} else if (p->state == GG_PSTATE_HEAVY_ATK && !s->is_ranged_heavy) {
		total = s->heavy_windup + s->heavy_active + s->heavy_recovery;
		elapsed = total - p->state_timer;
		if (elapsed < s->heavy_windup ||
		    elapsed >= s->heavy_windup + s->heavy_active)
			return 0;
		reach = s->heavy_reach;
		dmg = s->heavy_damage;
		poise = (s->id == GG_CLASS_KNIGHT) ? 42 : 30;
	} else {
		return 0;
	}

	if (p->empower_timer > 0) {
		dmg = (dmg * 140) / 100;
		poise = (poise * 150) / 100;
	}

	*damage = dmg;
	if (poise_damage)
		*poise_damage = poise;

	out->w = reach;
	out->h = 3.2f;
	out->y = p->y - 3.2f;
	if (p->facing > 0)
		out->x = p->x + GG_PLAYER_WIDTH - 0.5f;
	else
		out->x = p->x - reach + 0.5f;
	return 1;
}

int gg_player_take_damage(struct gg_player *p, int amount, int source_dir,
			  struct gg_world *world)
{
	const struct gg_class_spec *s = p->spec;
	int guarded = 0;
	char pop[16];

	if (p->hp <= 0)
		return 0;

	/* Timed Parry deflects incoming strike, refills stamina & empowers */
	if (gg_player_is_parrying(p)) {
		p->state = GG_PSTATE_IDLE;
		p->state_timer = 0;
		p->iframe_timer = 10;
		p->empower_timer = 55;
		restore_stamina(p, 30.0f);
		if (world) {
			gg_world_spawn_popup(world, p->x - 1.0f, p->y - 4.0f,
					     "PARRY!", GG_COL_BRIGHT_YELLOW);
			gg_world_shake(world, 6, 2);
			gg_world_hitstop(world, 4);
			gg_world_spawn_directional_sparks(
				world, p->x + 1.5f, p->y - 2.0f, -source_dir,
				12, '*', GG_COL_BRIGHT_YELLOW);
		}
		return 0;
	}

	/* Perfect Dodge rewards player with stamina & Counter Empower */
	if (p->iframe_timer > 0) {
		if (p->state == GG_PSTATE_ROLL && !p->dodge_notified) {
			p->dodge_notified = 1;
			p->empower_timer = 48;
			restore_stamina(p, 28.0f);
			if (world) {
				gg_world_spawn_popup(world, p->x, p->y - 3.8f,
						     "DODGE!", GG_COL_CYAN);
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y - 1.5f, 5, '*',
							 GG_COL_CYAN);
			}
		}
		return 0;
	}

	/* Knight's Guarded Cleave windup blocks 75% incoming damage */
	if (s->is_block_heavy && p->state == GG_PSTATE_HEAVY_ATK) {
		int total = s->heavy_windup + s->heavy_active +
			    s->heavy_recovery;
		int elapsed = total - p->state_timer;
		if (elapsed < s->heavy_windup) {
			guarded = 1;
			amount = (amount + 3) / 4;
		}
	}

	p->hp -= amount;
	if (p->hp < 0)
		p->hp = 0;

	p->hits_taken++;
	p->hit_flash_timer = 6;
	p->iframe_timer = 14;

	if (p->hp == 0) {
		p->state = GG_PSTATE_DEAD;
		p->vx = (float)source_dir * 1.2f;
		if (world) {
			snprintf(pop, sizeof(pop), "-%d", amount);
			gg_world_spawn_popup(world, p->x, p->y - 4.0f, pop,
					     GG_COL_BRIGHT_RED);
			gg_world_shake(world, 12, 3);
			gg_world_hitstop(world, 5);
			gg_world_spawn_directional_sparks(
				world, p->x + 1.0f, p->y - 1.5f, source_dir,
				14, 'x', GG_COL_BRIGHT_RED);
		}
	} else if (!guarded) {
		p->state = GG_PSTATE_HURT;
		p->state_timer = 9;
		p->vx = (float)source_dir * 1.85f;
		if (world) {
			snprintf(pop, sizeof(pop), "-%d", amount);
			gg_world_spawn_popup(world, p->x, p->y - 4.0f, pop,
					     GG_COL_BRIGHT_RED);
			gg_world_shake(world, 7, 2);
			gg_world_hitstop(world, 3);
			gg_world_spawn_directional_sparks(
				world, p->x + 1.0f, p->y - 1.5f, source_dir,
				8, '!', GG_COL_BRIGHT_RED);
		}
	} else {
		p->vx = (float)source_dir * 0.9f;
		if (world) {
			gg_world_spawn_popup(world, p->x, p->y - 4.0f,
					     "GUARD!", GG_COL_CYAN);
			gg_world_shake(world, 4, 2);
			gg_world_hitstop(world, 2);
			gg_world_spawn_directional_sparks(
				world, p->x + 1.0f, p->y - 1.5f, source_dir,
				7, '#', GG_COL_CYAN);
		}
	}

	return 1;
}
