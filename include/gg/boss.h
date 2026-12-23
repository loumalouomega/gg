#ifndef GG_BOSS_H
#define GG_BOSS_H

#include "gg/types.h"
#include "gg/rng.h"

struct gg_world;
struct gg_player;

#define GG_MAX_METEORS 6

enum gg_boss_template_id {
	GG_BTPL_WARDEN = 0,
	GG_BTPL_BLADEMASTER = 1,
	GG_BTPL_PONTIFF = 2,
	GG_BTPL_GARGOYLE = 3,
	GG_BTPL_COUNT = 4
};

enum gg_boss_mod_id {
	GG_BMOD_FRENZIED = 0,
	GG_BMOD_ARMORED = 1,
	GG_BMOD_ASHEN = 2,
	GG_BMOD_ABYSSAL = 3,
	GG_BMOD_RELENTLESS = 4,
	GG_BMOD_COUNT = 5
};

enum gg_boss_move_kind {
	GG_BMOVE_MELEE_SLAM = 0,
	GG_BMOVE_MELEE_SWEEP,
	GG_BMOVE_LUNGE,
	GG_BMOVE_LEAP_SLAM,
	GG_BMOVE_FLAME_WAVE,
	GG_BMOVE_EMBER_VOLLEY,
	GG_BMOVE_NOVA,
	GG_BMOVE_METEOR_RAIN,
	GG_BMOVE_SCREEN_BEAM,
	GG_BMOVE_EARTHSHATTER
};

struct gg_boss_move {
	const char *name;
	const char *telegraph_tag;
	enum gg_boss_move_kind kind;
	enum gg_color telegraph_color;
	float min_range;
	float max_range;
	int damage;
	int telegraph_ticks;
	int active_ticks;
	int recovery_ticks;
	float reach;
	float speed;
};

struct gg_boss_template {
	enum gg_boss_template_id id;
	const char *base_name;
	const char *short_tag;
	int base_hp;
	int base_poise;
	int heavy_footsteps;
	float width;
	float height;
	float move_speed;
	enum gg_color primary_color;
	struct gg_boss_move moves[5];
	int move_count;
};

struct gg_boss_modifier {
	enum gg_boss_mod_id id;
	const char *prefix;
	float hp_mult;
	float dmg_mult;
	float speed_mult;
	float telegraph_mult;
	enum gg_color accent_color;
	int spawns_embers;
};

enum gg_boss_state {
	GG_BSTATE_IDLE = 0,
	GG_BSTATE_CHASE,
	GG_BSTATE_RETREAT,
	GG_BSTATE_TELEGRAPH,
	GG_BSTATE_ACTIVE,
	GG_BSTATE_RECOVERY,
	GG_BSTATE_STAGGERED,
	GG_BSTATE_PHASE_SHIFT,
	GG_BSTATE_DEAD
};

struct gg_boss {
	char full_name[96];
	char lineage[64];
	char quote[96];
	int quote_timer;

	enum gg_boss_template_id primary_id;
	enum gg_boss_template_id secondary_id;
	enum gg_boss_mod_id mod_id;
	enum gg_color color;
	enum gg_color accent_color;
	int spawns_embers;
	int heavy_footsteps;

	float x;
	float y;
	float vx;
	float vy;
	float width;
	float height;
	float move_speed;
	int facing; /* -1 left, +1 right */
	int on_ground;

	int hp;
	int max_hp;
	int poise;
	int max_poise;
	int poise_regen_delay;
	int phase; /* 1 or 2 */
	int phase2_triggered;

	struct gg_boss_move moves[GG_MAX_BOSS_MOVES];
	int move_count;
	int active_move_idx;
	int last_move_idx;
	int move_cooldown;

	enum gg_boss_state state;
	int state_timer;
	int hit_flash_timer;
	int footstep_timer;
	int death_timer;
	int atk_hit_applied;
	int action_triggered;

	float danger_x;
	float danger_w;
	float danger_y;
	float danger_h;
	int beam_high;
	int meteor_count;
	float meteor_xs[GG_MAX_METEORS];
};

const struct gg_boss_template *gg_boss_template_get(enum gg_boss_template_id id);
const struct gg_boss_modifier *gg_boss_modifier_get(enum gg_boss_mod_id id);
const char *gg_boss_random_intro_quote(struct gg_rng *rng);
const char *gg_boss_random_phase2_quote(struct gg_rng *rng);

void gg_boss_generate(struct gg_boss *boss, struct gg_rng *rng);
void gg_boss_update(struct gg_boss *boss, struct gg_player *player,
		    struct gg_world *world, struct gg_rng *rng);
struct gg_aabb gg_boss_hurtbox(const struct gg_boss *boss);
int gg_boss_attack_hitbox(const struct gg_boss *boss, struct gg_aabb *out,
			  int *damage);
int gg_boss_take_damage(struct gg_boss *boss, int amount, int poise_dmg,
			int hit_dir, struct gg_world *world);

#endif /* GG_BOSS_H */
