#include "gg/player.h"
#include "gg/world.h"

#include <string.h>

#define GG_GRAVITY 0.18f
#define GG_JUMP_VEL -1.65f
#define GG_PLAYER_WIDTH 3.0f
#define GG_PLAYER_HEIGHT 3.0f

static const struct gg_class_spec g_classes[GG_CLASS_COUNT] = {
	{
		GG_CLASS_KNIGHT,
		"Knight",
		"Vanguard of Iron",
		"Guarded Cleave",
		"High HP, shields during heavy windup, strong broadsword.",
		130, 100.0f, 1.45f,
		1.05f, 1.95f, 10, 7,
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
		"Fast footsteps, extended roll i-frames, lunging strike.",
		95, 120.0f, 1.95f,
		1.40f, 2.35f, 10, 8,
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
	p->x = 20.0f;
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

void gg_player_update(struct gg_player *p, const struct gg_input_state *in,
		      struct gg_world *world)
{
	const struct gg_class_spec *s = p->spec;
	int can_act;

	if (p->hp <= 0) {
		p->state = GG_PSTATE_DEAD;
		p->vx = 0.0f;
		return;
	}

	if (p->iframe_timer > 0)
		p->iframe_timer--;
	if (p->hit_flash_timer > 0)
		p->hit_flash_timer--;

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
		if (in->roll && p->on_ground &&
		    spend_stamina(p, s->roll_stamina)) {
			if (p->move_hold_dir != 0)
				p->facing = p->move_hold_dir;
			p->state = GG_PSTATE_ROLL;
			p->state_timer = s->roll_ticks;
			p->iframe_timer = s->roll_iframes;
			p->vx = (float)p->facing * s->roll_speed;
			if (world) {
				gg_world_spawn_particles(world, p->x + 1.0f,
							 p->y, 3, '.',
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
			if (p->on_ground)
				p->state = GG_PSTATE_RUN;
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
							 p->y, 3, '.',
							 GG_COL_GRAY);
			}
		}
		break;

	case GG_PSTATE_ROLL:
		p->state_timer--;
		p->vx = (float)p->facing * s->roll_speed;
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
				gg_world_spawn_projectile(
					world, GG_PROJ_PLAYER,
					px, p->y - 1.5f,
					(float)p->facing * 2.25f, 0.0f,
					2.0f, 2.0f, s->heavy_damage, 55,
					'*', GG_COL_ORANGE, 0);
				gg_world_spawn_particles(world, px,
							 p->y - 1.5f, 4, '+',
							 GG_COL_BRIGHT_YELLOW);
				p->projectile_spawned = 1;
			}
		} else if (s->id == GG_CLASS_ROGUE) {
			/* Rogue Shadow Lunge surges forward in active phase */
			if (elapsed >= s->heavy_windup &&
			    elapsed < s->heavy_windup + s->heavy_active) {
				p->vx = (float)p->facing * 2.1f;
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
			p->flasks--;
			p->hp += heal_amt;
			if (p->hp > p->max_hp)
				p->hp = p->max_hp;
			if (world) {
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

	if (!p->on_ground || p->y < GG_GROUND_Y) {
		p->vy += GG_GRAVITY;
		if (p->y >= GG_GROUND_Y) {
			p->y = GG_GROUND_Y;
			p->vy = 0.0f;
			p->on_ground = 1;
			if (p->state == GG_PSTATE_JUMP)
				p->state = GG_PSTATE_IDLE;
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
			    int *damage)
{
	const struct gg_class_spec *s = p->spec;
	int total;
	int elapsed;
	float reach;

	if (p->state == GG_PSTATE_LIGHT_ATK) {
		total = s->light_windup + s->light_active + s->light_recovery;
		elapsed = total - p->state_timer;
		if (elapsed < s->light_windup ||
		    elapsed >= s->light_windup + s->light_active)
			return 0;
		reach = s->light_reach;
		*damage = s->light_damage;
	} else if (p->state == GG_PSTATE_HEAVY_ATK && !s->is_ranged_heavy) {
		total = s->heavy_windup + s->heavy_active + s->heavy_recovery;
		elapsed = total - p->state_timer;
		if (elapsed < s->heavy_windup ||
		    elapsed >= s->heavy_windup + s->heavy_active)
			return 0;
		reach = s->heavy_reach;
		*damage = s->heavy_damage;
	} else {
		return 0;
	}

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

	if (p->hp <= 0 || p->iframe_timer > 0)
		return 0;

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
		p->vx = 0.0f;
		if (world) {
			gg_world_shake(world, 8);
			gg_world_spawn_particles(world, p->x + 1.0f,
						 p->y - 1.5f, 12, 'x',
						 GG_COL_BRIGHT_RED);
		}
	} else if (!guarded) {
		p->state = GG_PSTATE_HURT;
		p->state_timer = 8;
		p->vx = (float)source_dir * 1.4f;
		if (world) {
			gg_world_shake(world, 5);
			gg_world_spawn_particles(world, p->x + 1.0f,
						 p->y - 1.5f, 6, '!',
						 GG_COL_BRIGHT_RED);
		}
	} else if (world) {
		gg_world_spawn_particles(world, p->x + 1.0f, p->y - 1.5f, 5,
					 '#', GG_COL_CYAN);
	}

	return 1;
}
