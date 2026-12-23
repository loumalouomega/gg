#ifndef GG_WORLD_H
#define GG_WORLD_H

#include "gg/types.h"
#include "gg/player.h"
#include "gg/boss.h"
#include "gg/rng.h"

enum gg_proj_owner {
	GG_PROJ_PLAYER = 0,
	GG_PROJ_BOSS = 1
};

struct gg_projectile {
	int active;
	enum gg_proj_owner owner;
	float x;
	float y;
	float vx;
	float vy;
	float w;
	float h;
	int damage;
	int ttl;
	char glyph;
	enum gg_color color;
	int ground_hug;
};

struct gg_particle {
	int active;
	float x;
	float y;
	float vx;
	float vy;
	int ttl;
	char glyph;
	enum gg_color color;
};

struct gg_world {
	struct gg_rng rng;
	uint64_t seed;
	struct gg_player player;
	struct gg_boss boss;

	struct gg_projectile projectiles[GG_MAX_PROJECTILES];
	struct gg_particle particles[GG_MAX_PARTICLES];

	float camera_x;
	int shake_timer;
	int tick;
	int elapsed_ticks;
	char status_banner[64];
	int status_banner_timer;
};

void gg_world_init(struct gg_world *w, enum gg_class_id cls, uint64_t seed);
void gg_world_step(struct gg_world *w, const struct gg_input_state *in,
		   int view_cols);
void gg_world_spawn_projectile(struct gg_world *w, enum gg_proj_owner owner,
			       float x, float y, float vx, float vy,
			       float width, float height, int damage, int ttl,
			       char glyph, enum gg_color color, int ground_hug);
void gg_world_spawn_particles(struct gg_world *w, float x, float y, int count,
			      char glyph, enum gg_color color);
void gg_world_shake(struct gg_world *w, int ticks);
void gg_world_announce(struct gg_world *w, const char *msg, int ticks);

#endif /* GG_WORLD_H */
