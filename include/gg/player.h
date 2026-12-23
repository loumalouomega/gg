#ifndef GG_PLAYER_H
#define GG_PLAYER_H

#include "gg/types.h"
#include "gg/term.h"

struct gg_world;

enum gg_player_state {
	GG_PSTATE_IDLE = 0,
	GG_PSTATE_RUN,
	GG_PSTATE_CROUCH,
	GG_PSTATE_JUMP,
	GG_PSTATE_ROLL,
	GG_PSTATE_DASH,
	GG_PSTATE_PARRY,
	GG_PSTATE_LIGHT_ATK,
	GG_PSTATE_HEAVY_ATK,
	GG_PSTATE_PLUNGE,
	GG_PSTATE_RANGED_ATK,
	GG_PSTATE_POWER_ATK,
	GG_PSTATE_BLOCK,
	GG_PSTATE_HEAL,
	GG_PSTATE_HURT,
	GG_PSTATE_DEAD
};

struct gg_class_spec {
	enum gg_class_id id;
	const char *name;
	const char *title;
	const char *special_name;
	const char *ranged_name;
	const char *power_name;
	const char *description;
	int max_hp;
	float max_stamina;
	float stamina_regen;
	float move_speed;
	float roll_speed;
	int roll_ticks;
	int roll_iframes;
	float dash_speed;
	int dash_ticks;
	float dash_stamina;
	int light_damage;
	int heavy_damage;
	int ranged_damage;
	int power_damage;
	float light_reach;
	float heavy_reach;
	int light_windup;
	int light_active;
	int light_recovery;
	int heavy_windup;
	int heavy_active;
	int heavy_recovery;
	float light_stamina;
	float heavy_stamina;
	float ranged_stamina;
	float power_stamina;
	int power_cooldown_ticks;
	float roll_stamina;
	int flasks;
	int is_ranged_heavy;
	int is_block_heavy;
	enum gg_color color;
};

struct gg_player {
	const struct gg_class_spec *spec;
	float x;
	float y;
	float vx;
	float vy;
	int facing; /* -1 left, +1 right */
	int on_ground;
	int jumps_used;
	int prev_jump;
	int jump_lock_timer;

	int hp;
	int max_hp;
	float stamina;
	float max_stamina;
	int stamina_delay;
	int flasks;
	int max_flasks;

	enum gg_player_state state;
	int state_timer;
	int iframe_timer;
	int hit_flash_timer;
	int move_hold_timer;
	int move_hold_dir;
	int crouch_hold_timer;
	int dash_cooldown;
	int air_dash_used;
	int last_tap_dir;
	int last_tap_timer;
	int prev_move_left;
	int prev_move_right;
	int dodge_notified;
	int empower_timer;
	int parry_cooldown;
	int power_cooldown;
	int combo_step;
	int combo_timer;
	int plunge_landed;
	int atk_hit_applied;
	int projectile_spawned;
	int second_proj_spawned;

	int hits_taken;
	int damage_dealt;
};

const struct gg_class_spec *gg_class_get(enum gg_class_id id);
void gg_player_init(struct gg_player *p, enum gg_class_id cls);
void gg_player_update(struct gg_player *p, const struct gg_input_state *in,
		      struct gg_world *world);
struct gg_aabb gg_player_hurtbox(const struct gg_player *p);
int gg_player_attack_hitbox(const struct gg_player *p, struct gg_aabb *out,
			    int *damage, int *poise_damage);
int gg_player_is_parrying(const struct gg_player *p);
int gg_player_take_damage(struct gg_player *p, int amount, int source_dir,
			  struct gg_world *world);

#endif /* GG_PLAYER_H */
