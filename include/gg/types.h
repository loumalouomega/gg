#ifndef GG_TYPES_H
#define GG_TYPES_H

#include <stddef.h>
#include <stdint.h>

#define GG_TICK_HZ 30
#define GG_WORLD_WIDTH 160
#define GG_GROUND_Y 16.0f
#define GG_MAX_PROJECTILES 32
#define GG_MAX_PARTICLES 80
#define GG_MAX_POPUPS 16
#define GG_MAX_AFTERIMAGES 16
#define GG_MAX_HAZARDS 16
#define GG_MAX_BOSS_MOVES 7

enum gg_class_id {
	GG_CLASS_KNIGHT = 0,
	GG_CLASS_ROGUE = 1,
	GG_CLASS_PYROMANCER = 2,
	GG_CLASS_COUNT = 3
};

enum gg_outcome {
	GG_OUTCOME_VICTORY = 0,
	GG_OUTCOME_DEFEAT = 1,
	GG_OUTCOME_QUIT = 2,
	GG_OUTCOME_ERROR = 3
};

enum gg_color {
	GG_COL_DEFAULT = 0,
	GG_COL_WHITE,
	GG_COL_GRAY,
	GG_COL_RED,
	GG_COL_BRIGHT_RED,
	GG_COL_GREEN,
	GG_COL_YELLOW,
	GG_COL_BRIGHT_YELLOW,
	GG_COL_BLUE,
	GG_COL_CYAN,
	GG_COL_MAGENTA,
	GG_COL_ORANGE
};

struct gg_aabb {
	float x;
	float y;
	float w;
	float h;
};

static inline int gg_aabb_overlap(const struct gg_aabb *a,
				  const struct gg_aabb *b)
{
	return a->x < b->x + b->w &&
	       a->x + a->w > b->x &&
	       a->y < b->y + b->h &&
	       a->y + a->h > b->y;
}

#endif /* GG_TYPES_H */
