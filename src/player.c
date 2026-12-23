#include "gg/player.h"
#include "gg/world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define GG_GRAVITY_RISE 0.16f
#define GG_GRAVITY_FALL 0.24f
#define GG_MAX_FALL_VEL 2.65f
#define GG_JUMP_VEL -1.65f
#define GG_DOUBLE_JUMP_VEL -1.52f
#define GG_GROUND_ACCEL 0.42f
#define GG_GROUND_FRICTION 0.30f
#define GG_AIR_ACCEL 0.20f
#define GG_AIR_DRAG 0.04f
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
		"Iron Javelin",
		"Shockwave Crescent",
		"High HP, shielded heavy cleave, javelin throw, ground wave art.",
		130, 100.0f, 1.45f,
		1.08f, 1.95f, 10, 7,
		2.75f, 6, 15.0f,
		18, 34, 18, 34,
		4.8f, 5.8f,
		2, 4, 4,
		7, 5, 8,
		16.0f, 28.0f, 16.0f, 26.0f, 75,
		22.0f,
		3, 0, 1,
		GG_COL_CYAN
	},
	{
		GG_CLASS_ROGUE,
		"Rogue",
		"Shadow Blade",
		"Shadow Lunge",
		"Twin Daggers",
		"Phantom Flurry",
		"Fast 3-hit combos, twin daggers, extended roll, phantom flurry.",
		95, 120.0f, 1.95f,
		1.42f, 2.35f, 10, 8,
		3.35f, 7, 12.0f,
		14, 28, 11, 32,
		4.0f, 5.2f,
		1, 3, 3,
		3, 5, 6,
		11.0f, 22.0f, 14.0f, 24.0f, 70,
		18.0f,
		3, 0, 0,
		GG_COL_GREEN
	},
	{
		GG_CLASS_PYROMANCER,
		"Pyromancer",
		"Keeper of Embers",
		"Blazing Slam",
		"Great Fireball",
		"Cinder Pillar",
		"Lobbed explosive fireballs, heavy flame slam, erupting pillar.",
		100, 110.0f, 1.65f,
		1.16f, 2.05f, 10, 7,
		2.90f, 6, 14.0f,
		13, 26, 28, 38,
		4.2f, 5.0f,
		2, 3, 4,
		5, 4, 7,
		13.0f, 25.0f, 22.0f, 28.0f, 80,
		20.0f,
		3, 0, 0,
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
	p->jumps_used = 0;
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

static float approach_float(float cur, float target, float delta)
{
	if (cur < target) {
		cur += delta;
		return cur > target ? target : cur;
	}
	if (cur > target) {
		cur -= delta;
		return cur < target ? target : cur;
	}
	return cur;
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

static void trigger_jump(struct gg_player *p, struct gg_world *world,
			 int is_double)
{
	p->vy = is_double ? GG_DOUBLE_JUMP_VEL : GG_JUMP_VEL;
	p->on_ground = 0;
	p->jumps_used = is_double ? 2 : 1;
	p->jump_lock_timer = 3;
	p->state = GG_PSTATE_JUMP;

	if (world) {
		if (is_double) {
			gg_world_spawn_particles(world, p->x + 1.0f, p->y, 6,
						 '^', GG_COL_CYAN);
			gg_world_spawn_afterimage(world, p->x, p->y, p->facing,
						  'o', GG_COL_WHITE);
		} else {
			gg_world_spawn_particles(world, p->x + 1.0f, p->y, 4,
						 '.', GG_COL_GRAY);
		}
	}
}

static void fire_ranged_projectile(struct gg_player *p, struct gg_world *world,
				   int second_shot)
{
	const struct gg_class_spec *s = p->spec;
	float px;
	float py;
	int dmg = s->ranged_damage;
	int poise = 16;
	enum gg_color col = s->color;

	if (!world)
		return;

	if (!second_shot && p->empower_timer > 0) {
		dmg = (dmg * 140) / 100;
		poise = (poise * 150) / 100;
		col = GG_COL_BRIGHT_YELLOW;
		p->empower_timer = 0;
		gg_world_spawn_popup(world, p->x, p->y - 4.0f, "COUNTER!",
				     GG_COL_BRIGHT_YELLOW);
	}

	px = p->facing > 0 ? (p->x + 3.0f) : (p->x - 1.5f);
	py = p->y - 1.8f;

	if (s->id == GG_CLASS_KNIGHT) {
		/* Iron Javelin: fast lofted ballistic spear arc */
		gg_world_spawn_ballistic(world, GG_PROJ_PLAYER,
					 px, py,
					 (float)p->facing * 2.45f, -0.34f,
					 0.045f, 0.004f,
					 2.2f, 1.5f, dmg, poise, 70,
					 '-', col, 0, 1);
		gg_world_spawn_directional_sparks(world, px, py, p->facing, 4,
						  '-', GG_COL_WHITE);
	} else if (s->id == GG_CLASS_ROGUE) {
		/* Twin Shadow Daggers: rapid dual ballistic knives */
		float vx = (float)p->facing * (second_shot ? 2.50f : 2.68f);
		float vy = second_shot ? -0.28f : -0.14f;
		float grav = second_shot ? 0.028f : 0.024f;
		gg_world_spawn_ballistic(world, GG_PROJ_PLAYER,
					 px, py - (second_shot ? 0.5f : 0.0f),
					 vx, vy, grav, 0.003f,
					 1.8f, 1.4f, dmg, 10, 60,
					 '-', col, 0, 1);
		gg_world_spawn_directional_sparks(world, px, py, p->facing, 3,
						  '.', GG_COL_GREEN);
	} else {
		/* Pyromancer Great Fireball: classic lobbed explosive arc */
		gg_world_spawn_ballistic(world, GG_PROJ_PLAYER,
					 px, py - 0.3f,
					 (float)p->facing * 2.05f, -0.62f,
					 0.065f, 0.005f,
					 2.2f, 2.0f, dmg, 24, 75,
					 '*', col, 1, 0);
		gg_world_spawn_directional_sparks(world, px, py, p->facing, 6,
						  '+', GG_COL_BRIGHT_YELLOW);
		p->vx -= (float)p->facing * 0.65f;
		gg_world_shake(world, 2, 1);
	}
}

static void fire_power_art(struct gg_player *p, struct gg_world *world)
{
	const struct gg_class_spec *s = p->spec;
	int dmg = s->power_damage;
	int poise = 36;

	if (!world)
		return;

	if (p->empower_timer > 0) {
		dmg = (dmg * 140) / 100;
		poise = (poise * 150) / 100;
		p->empower_timer = 0;
		gg_world_spawn_popup(world, p->x, p->y - 4.0f, "COUNTER!",
				     GG_COL_BRIGHT_YELLOW);
	}

	if (s->id == GG_CLASS_KNIGHT) {
		/* Shockwave Crescent: piercing ground wave */
		float px = p->facing > 0 ? (p->x + 3.0f) : (p->x - 3.0f);
		gg_world_spawn_projectile(world, GG_PROJ_PLAYER,
					  px, GG_GROUND_Y,
					  (float)p->facing * 2.15f, 0.0f,
					  3.2f, 3.2f, dmg, 55,
					  p->facing > 0 ? ')' : '(',
					  GG_COL_CYAN, 1);
		gg_world_spawn_directional_sparks(world, px, GG_GROUND_Y - 1.5f,
						  p->facing, 8, '*',
						  GG_COL_BRIGHT_YELLOW);
		gg_world_shake(world, 5, 2);
	} else if (s->id == GG_CLASS_PYROMANCER) {
		/* Cinder Pillar: erupting flame column ahead or under boss */
		float tx = p->x + (float)p->facing * 14.0f;
		float boss_cx = world->boss.x + world->boss.width * 0.5f;
		float dx = boss_cx - p->x;
		if (world->boss.hp > 0 &&
		    ((p->facing > 0 && dx > 3.0f && dx < 32.0f) ||
		     (p->facing < 0 && dx < -3.0f && dx > -32.0f))) {
			tx = boss_cx - 2.5f;
		}
		if (tx < 5.0f)
			tx = 5.0f;
		if (tx > (float)(GG_WORLD_WIDTH - 10))
			tx = (float)(GG_WORLD_WIDTH - 10);

		gg_world_spawn_player_hazard(world, tx, GG_GROUND_Y, 5.0f,
					     11.0f, dmg, poise, 14, '|',
					     GG_COL_ORANGE);
		gg_world_spawn_particles(world, tx + 2.5f, GG_GROUND_Y, 14,
					 '*', GG_COL_BRIGHT_YELLOW);
		gg_world_shake(world, 7, 2);
	}
}

void gg_player_update(struct gg_player *p, const struct gg_input_state *in,
		      struct gg_world *world)
{
	const struct gg_class_spec *s = p->spec;
	int can_act;
	int dbl_tap_dir;
	int wants_dash;
	int jump_pressed;

	if (p->hp <= 0) {
		p->state = GG_PSTATE_DEAD;
		p->vx = approach_float(p->vx, 0.0f, GG_GROUND_FRICTION);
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
	if (p->power_cooldown > 0)
		p->power_cooldown--;
	if (p->empower_timer > 0)
		p->empower_timer--;
	if (p->jump_lock_timer > 0)
		p->jump_lock_timer--;
	if (p->combo_timer > 0) {
		p->combo_timer--;
		if (p->combo_timer == 0)
			p->combo_step = 0;
	}

	jump_pressed = in->jump && !p->prev_jump && p->jump_lock_timer <= 0;
	p->prev_jump = in->jump;

	dbl_tap_dir = detect_double_tap(p, in);
	wants_dash = in->dash || (dbl_tap_dir != 0) ||
		     (in->roll && !p->on_ground);

	/* Smooth terminal key-repeat movement & crouch grace windows */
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

	if (in->crouch) {
		p->crouch_hold_timer = 7;
	} else if (p->crouch_hold_timer > 0) {
		p->crouch_hold_timer--;
	}

	/* Stamina regeneration */
	if (p->stamina_delay > 0) {
		p->stamina_delay--;
	} else if (p->state == GG_PSTATE_IDLE || p->state == GG_PSTATE_RUN ||
		   p->state == GG_PSTATE_CROUCH || p->state == GG_PSTATE_JUMP) {
		float regen = (p->state == GG_PSTATE_CROUCH) ?
			      (s->stamina_regen * 1.15f) : s->stamina_regen;
		p->stamina += regen;
		if (p->stamina > p->max_stamina)
			p->stamina = p->max_stamina;
	}

	can_act = (p->state == GG_PSTATE_IDLE ||
		   p->state == GG_PSTATE_RUN ||
		   p->state == GG_PSTATE_CROUCH ||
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
			p->vx *= 0.25f;
		} else if (wants_dash && p->dash_cooldown <= 0 &&
			   (p->on_ground || !p->air_dash_used) &&
			   spend_stamina(p, s->dash_stamina)) {
			int is_air = !p->on_ground;
			if (dbl_tap_dir != 0)
				p->facing = dbl_tap_dir;
			else if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			if (is_air) {
				p->air_dash_used = 1;
				if (p->iframe_timer < 3)
					p->iframe_timer = 3;
			}
			p->state = GG_PSTATE_DASH;
			p->state_timer = s->dash_ticks;
			p->dash_cooldown = 13;
			p->vx = (float)p->facing * s->dash_speed;
			p->vy = 0.0f;
			if (world) {
				gg_world_spawn_afterimage(world, p->x, p->y,
							  p->facing, '>',
							  s->color);
				gg_world_spawn_directional_sparks(
					world, p->x + 1.0f, p->y - 1.2f,
					-p->facing, 5, '=',
					is_air ? GG_COL_CYAN : GG_COL_WHITE);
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
			p->vx *= 0.2f;
		} else if (in->power_atk && p->power_cooldown <= 0 &&
			   spend_stamina(p, s->power_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_POWER_ATK;
			p->state_timer = 14;
			p->power_cooldown = s->power_cooldown_ticks;
			p->atk_hit_applied = 0;
			p->projectile_spawned = 0;
			if (s->id == GG_CLASS_ROGUE) {
				p->iframe_timer = 4;
				p->vx = (float)p->facing * 2.55f;
			} else {
				p->vx *= 0.2f;
			}
		} else if (in->ranged_atk &&
			   spend_stamina(p, s->ranged_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_RANGED_ATK;
			p->state_timer = 11;
			p->projectile_spawned = 0;
			p->second_proj_spawned = 0;
			if (p->on_ground)
				p->vx *= 0.35f;
		} else if (in->heavy_atk &&
			   spend_stamina(p, s->heavy_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			if (!p->on_ground) {
				/* Mid-air Strong input triggers Plunge Slam! */
				p->state = GG_PSTATE_PLUNGE;
				p->state_timer = 40;
				p->plunge_landed = 0;
				p->atk_hit_applied = 0;
				p->vx *= 0.35f;
				p->vy = 1.45f;
			} else {
				p->state = GG_PSTATE_HEAVY_ATK;
				p->state_timer = s->heavy_windup +
						 s->heavy_active +
						 s->heavy_recovery;
				p->atk_hit_applied = 0;
				p->projectile_spawned = 0;
				p->vx *= 0.25f;
			}
		} else if (in->light_atk &&
			   spend_stamina(p, s->light_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			if (p->combo_timer > 0)
				p->combo_step = (p->combo_step + 1) % 3;
			else
				p->combo_step = 0;
			p->combo_timer = 20;
			p->state = GG_PSTATE_LIGHT_ATK;
			p->state_timer = s->light_windup + s->light_active +
					 s->light_recovery;
			if (p->combo_step == 2)
				p->state_timer += 2;
			p->atk_hit_applied = 0;
			if (p->on_ground)
				p->vx = (float)p->facing * 0.45f;
		}
	}

	/* State-specific updates */
	switch (p->state) {
	case GG_PSTATE_IDLE:
	case GG_PSTATE_RUN:
	case GG_PSTATE_CROUCH:
	case GG_PSTATE_JUMP:
		if (p->on_ground) {
			if (p->crouch_hold_timer > 0 && !jump_pressed) {
				if (p->move_hold_dir != 0)
					p->facing = p->move_hold_dir;
				p->vx = approach_float(p->vx, 0.0f,
						       GG_GROUND_FRICTION);
				p->state = GG_PSTATE_CROUCH;
			} else if (p->move_hold_dir != 0) {
				float target_vx = (float)p->move_hold_dir *
						  s->move_speed;
				p->facing = p->move_hold_dir;
				p->vx = approach_float(p->vx, target_vx,
						       GG_GROUND_ACCEL);
				p->state = GG_PSTATE_RUN;
				if (world && (world->tick % 7 == 0)) {
					gg_world_spawn_particles(
						world, p->x + 1.0f, p->y, 1,
						'.', GG_COL_GRAY);
				}
			} else {
				p->vx = approach_float(p->vx, 0.0f,
						       GG_GROUND_FRICTION);
				p->state = (fabsf(p->vx) > 0.08f) ?
					   GG_PSTATE_RUN : GG_PSTATE_IDLE;
			}
			if (jump_pressed) {
				p->crouch_hold_timer = 0;
				trigger_jump(p, world, 0);
			}
		} else {
			/* Airborne kinematic steering + momentum preservation */
			if (p->move_hold_dir != 0) {
				float target_vx = (float)p->move_hold_dir *
						  s->move_speed;
				p->facing = p->move_hold_dir;
				p->vx = approach_float(p->vx, target_vx,
						       GG_AIR_ACCEL);
			} else {
				p->vx *= (1.0f - GG_AIR_DRAG);
				if (fabsf(p->vx) < 0.03f)
					p->vx = 0.0f;
			}
			/* Fast-fall when pressing crouch/down in mid-air */
			if (in->crouch && p->vy < 1.85f)
				p->vy += 0.35f;
			/* Double jump in mid-air! */
			if (jump_pressed && p->jumps_used < 2)
				trigger_jump(p, world, 1);
		}
		break;

	case GG_PSTATE_PARRY:
		p->state_timer--;
		p->vx = approach_float(p->vx, 0.0f, GG_GROUND_FRICTION);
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
			p->vx *= 0.55f;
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
		if (p->on_ground)
			p->vx = approach_float(p->vx, 0.0f, 0.20f);
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;

	case GG_PSTATE_HEAVY_ATK: {
		int total = s->heavy_windup + s->heavy_active +
			    s->heavy_recovery;
		int elapsed = total - p->state_timer;

		p->state_timer--;
		if (s->id == GG_CLASS_ROGUE) {
			if (elapsed >= s->heavy_windup &&
			    elapsed < s->heavy_windup + s->heavy_active) {
				p->vx = (float)p->facing * 2.35f;
				if (world && (elapsed % 2 == 0)) {
					gg_world_spawn_afterimage(
						world, p->x, p->y, p->facing,
						'>', GG_COL_GREEN);
				}
			} else {
				p->vx = approach_float(p->vx, 0.0f, 0.25f);
			}
		} else {
			p->vx = approach_float(p->vx, 0.0f, 0.22f);
			if (s->id == GG_CLASS_PYROMANCER &&
			    elapsed == s->heavy_windup && world) {
				gg_world_spawn_directional_sparks(
					world, p->x + (float)p->facing * 3.5f,
					p->y - 1.2f, p->facing, 7, '*',
					GG_COL_ORANGE);
				gg_world_shake(world, 3, 1);
			}
		}

		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;
	}

	case GG_PSTATE_PLUNGE:
		p->state_timer--;
		if (!p->plunge_landed) {
			p->vy += 0.30f;
			if (p->vy > 2.85f)
				p->vy = 2.85f;
			if (world && (p->state_timer % 2 == 0)) {
				gg_world_spawn_afterimage(
					world, p->x, p->y, p->facing, 'v',
					GG_COL_BRIGHT_YELLOW);
			}
		} else {
			p->vx = approach_float(p->vx, 0.0f, GG_GROUND_FRICTION);
			if (p->state_timer <= 0)
				p->state = GG_PSTATE_IDLE;
		}
		break;

	case GG_PSTATE_RANGED_ATK: {
		int elapsed = 11 - p->state_timer;
		p->state_timer--;
		if (p->on_ground)
			p->vx = approach_float(p->vx, 0.0f, 0.20f);
		if (!p->projectile_spawned && elapsed >= 3) {
			fire_ranged_projectile(p, world, 0);
			p->projectile_spawned = 1;
		}
		if (s->id == GG_CLASS_ROGUE && !p->second_proj_spawned &&
		    elapsed >= 6) {
			fire_ranged_projectile(p, world, 1);
			p->second_proj_spawned = 1;
		}
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;
	}

	case GG_PSTATE_POWER_ATK: {
		int elapsed = 14 - p->state_timer;
		p->state_timer--;
		if (s->id == GG_CLASS_ROGUE) {
			if (elapsed < 7) {
				p->vx = (float)p->facing * 2.55f;
				if (world && (elapsed % 2 == 0)) {
					gg_world_spawn_afterimage(
						world, p->x, p->y, p->facing,
						'>', GG_COL_BRIGHT_YELLOW);
				}
			} else {
				p->vx = approach_float(p->vx, 0.0f, 0.35f);
			}
		} else {
			if (p->on_ground)
				p->vx = approach_float(p->vx, 0.0f, 0.25f);
			if (!p->projectile_spawned && elapsed >= 4) {
				fire_power_art(p, world);
				p->projectile_spawned = 1;
			}
		}
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;
	}

	case GG_PSTATE_HEAL:
		p->state_timer--;
		p->vx = approach_float(p->vx, 0.0f, GG_GROUND_FRICTION);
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
		if (p->on_ground)
			p->vx = approach_float(p->vx, 0.0f, 0.22f);
		else
			p->vx *= (1.0f - GG_AIR_DRAG);
		if (p->state_timer <= 0)
			p->state = p->on_ground ? GG_PSTATE_IDLE :
						  GG_PSTATE_JUMP;
		break;

	case GG_PSTATE_BLOCK:
	case GG_PSTATE_DEAD:
		break;
	}

	/* Kinematic position & accelerating gravity integration */
	p->x += p->vx;

	if (p->state != GG_PSTATE_DASH &&
	    (!p->on_ground || p->y < GG_GROUND_Y)) {
		float g = (p->vy >= 0.0f) ? GG_GRAVITY_FALL : GG_GRAVITY_RISE;
		p->y += p->vy + 0.5f * g;
		p->vy += g;
		if (p->vy > GG_MAX_FALL_VEL)
			p->vy = GG_MAX_FALL_VEL;

		if (p->y >= GG_GROUND_Y) {
			float impact_vy = p->vy;
			int was_air = !p->on_ground;
			p->y = GG_GROUND_Y;
			p->vy = 0.0f;
			p->on_ground = 1;
			p->jumps_used = 0;
			p->air_dash_used = 0;

			if (p->state == GG_PSTATE_PLUNGE && !p->plunge_landed) {
				p->plunge_landed = 1;
				p->state_timer = 7;
				p->vx = 0.0f;
				if (world) {
					gg_world_shake(world, 7, 2);
					gg_world_spawn_particles(
						world, p->x + 1.5f, GG_GROUND_Y,
						12, '^', GG_COL_BRIGHT_YELLOW);
				}
			} else if (p->state == GG_PSTATE_JUMP) {
				p->state = GG_PSTATE_IDLE;
			}

			if (was_air && world) {
				int dust = (impact_vy >= 1.6f) ? 7 : 4;
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y, dust, '.',
							 GG_COL_GRAY);
			}
		}
	}

	/* Keep inside arena boundaries (fog gates) */
	if (p->x < 4.0f) {
		p->x = 4.0f;
		if (p->vx < 0.0f)
			p->vx = 0.0f;
	}
	if (p->x > (float)(GG_WORLD_WIDTH - 8)) {
		p->x = (float)(GG_WORLD_WIDTH - 8);
		if (p->vx > 0.0f)
			p->vx = 0.0f;
	}
}

struct gg_aabb gg_player_hurtbox(const struct gg_player *p)
{
	struct gg_aabb box;
	float h = (p->state == GG_PSTATE_CROUCH ||
		   p->state == GG_PSTATE_ROLL) ?
		  1.6f : GG_PLAYER_HEIGHT;

	box.x = p->x;
	box.y = p->y - h;
	box.w = GG_PLAYER_WIDTH;
	box.h = h;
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
		if (p->combo_step == 2)
			total += 2;
		elapsed = total - p->state_timer;
		if (elapsed < s->light_windup ||
		    elapsed >= s->light_windup + s->light_active)
			return 0;
		reach = s->light_reach + (p->combo_step == 2 ? 1.2f : 0.0f);
		dmg = s->light_damage;
		poise = (s->id == GG_CLASS_KNIGHT) ? 18 : 13;
		if (p->combo_step == 1) {
			dmg = (dmg * 110) / 100;
		} else if (p->combo_step == 2) {
			dmg = (dmg * 130) / 100;
			poise = (poise * 140) / 100;
		}
	} else if (p->state == GG_PSTATE_HEAVY_ATK) {
		total = s->heavy_windup + s->heavy_active + s->heavy_recovery;
		elapsed = total - p->state_timer;
		if (elapsed < s->heavy_windup ||
		    elapsed >= s->heavy_windup + s->heavy_active)
			return 0;
		reach = s->heavy_reach;
		dmg = s->heavy_damage;
		poise = (s->id == GG_CLASS_KNIGHT) ? 44 : 34;
	} else if (p->state == GG_PSTATE_PLUNGE) {
		/* Active during dive and first 3 ticks of floor impact */
		if (p->plunge_landed && p->state_timer < 4)
			return 0;
		dmg = s->heavy_damage + 6;
		poise = 46;
		if (p->empower_timer > 0) {
			dmg = (dmg * 140) / 100;
			poise = (poise * 150) / 100;
		}
		*damage = dmg;
		if (poise_damage)
			*poise_damage = poise;
		out->x = p->x - 2.0f;
		out->y = p->y - 3.5f;
		out->w = GG_PLAYER_WIDTH + 4.0f;
		out->h = 4.0f;
		return 1;
	} else if (p->state == GG_PSTATE_POWER_ATK &&
		   s->id == GG_CLASS_ROGUE) {
		elapsed = 14 - p->state_timer;
		if (elapsed < 1 || elapsed >= 8)
			return 0;
		reach = 6.2f;
		dmg = s->power_damage;
		poise = 28;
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
		p->vx = (float)source_dir * 1.4f;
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
		p->vx = (float)source_dir * 1.95f;
		if (p->on_ground) {
			p->vy = -0.55f;
			p->on_ground = 0;
		}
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
