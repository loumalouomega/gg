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
	float gravity;
	float drag;
	float w;
	float h;
	int damage;
	int poise_damage;
	int ttl;
	char glyph;
	enum gg_color color;
	int ground_hug;
	int splash_on_ground;
	int directional_glyph;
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

struct gg_popup {
	int active;
	float x;
	float y;
	float vy;
	int ttl;
	enum gg_color color;
	char text[16];
};

struct gg_afterimage {
	int active;
	float x;
	float y;
	int facing;
	int ttl;
	enum gg_color color;
	char glyph;
};

struct gg_hazard {
	int active;
	enum gg_proj_owner owner;
	float x;
	float y;
	float w;
	float h;
	int damage;
	int poise_damage;
	int hit_applied;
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
	struct gg_popup popups[GG_MAX_POPUPS];
	struct gg_afterimage afterimages[GG_MAX_AFTERIMAGES];
	struct gg_hazard hazards[GG_MAX_HAZARDS];

	float camera_x;
	int shake_timer;
	int shake_intensity;
	int hitstop_timer;
	int dread_pulse;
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
void gg_world_spawn_ballistic(struct gg_world *w, enum gg_proj_owner owner,
			      float x, float y, float vx, float vy,
			      float gravity, float drag, float width,
			      float height, int damage, int poise_damage,
			      int ttl, char glyph, enum gg_color color,
			      int splash_on_ground, int directional_glyph);
void gg_world_spawn_hazard(struct gg_world *w, float x, float y, float width,
			   float height, int damage, int ttl, char glyph,
			   enum gg_color color);
void gg_world_spawn_player_hazard(struct gg_world *w, float x, float y,
				  float width, float height, int damage,
				  int poise_damage, int ttl, char glyph,
				  enum gg_color color);
void gg_world_spawn_particles(struct gg_world *w, float x, float y, int count,
			      char glyph, enum gg_color color);
void gg_world_spawn_directional_sparks(struct gg_world *w, float x, float y,
				       int dir, int count, char glyph,
				       enum gg_color color);
void gg_world_spawn_popup(struct gg_world *w, float x, float y,
			  const char *text, enum gg_color color);
void gg_world_spawn_afterimage(struct gg_world *w, float x, float y, int facing,
			       char glyph, enum gg_color color);
void gg_world_shake(struct gg_world *w, int ticks, int intensity);
void gg_world_hitstop(struct gg_world *w, int ticks);
void gg_world_announce(struct gg_world *w, const char *msg, int ticks);

#endif /* GG_WORLD_H */
