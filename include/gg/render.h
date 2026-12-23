#ifndef GG_RENDER_H
#define GG_RENDER_H

#include <stddef.h>
#include "gg/types.h"
#include "gg/world.h"

#define GG_MAX_VIEW_COLS 200
#define GG_MAX_VIEW_ROWS 60

struct gg_cell {
	char ch;
	uint8_t color;
	uint8_t bold;
};

struct gg_renderer {
	int cols;
	int rows;
	struct gg_cell cells[GG_MAX_VIEW_ROWS][GG_MAX_VIEW_COLS];
	char *out_buf;
	size_t out_cap;
};

int gg_renderer_init(struct gg_renderer *r);
void gg_renderer_free(struct gg_renderer *r);
void gg_renderer_resize(struct gg_renderer *r, int cols, int rows);

void gg_render_menu(struct gg_renderer *r, enum gg_class_id selected_class,
		    uint64_t seed);
void gg_render_world(struct gg_renderer *r, const struct gg_world *w);
void gg_render_outcome(struct gg_renderer *r, const struct gg_world *w,
		       enum gg_outcome outcome);
size_t gg_renderer_flush(struct gg_renderer *r);

#endif /* GG_RENDER_H */
