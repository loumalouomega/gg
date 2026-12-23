#include "gg/render.h"
#include "gg/term.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *ansi_color_code(uint8_t col, uint8_t bold)
{
	switch ((enum gg_color)col) {
	case GG_COL_WHITE:
		return bold ? "\x1b[1;97m" : "\x1b[37m";
	case GG_COL_GRAY:
		return bold ? "\x1b[1;90m" : "\x1b[90m";
	case GG_COL_RED:
		return bold ? "\x1b[1;31m" : "\x1b[31m";
	case GG_COL_BRIGHT_RED:
		return bold ? "\x1b[1;91m" : "\x1b[91m";
	case GG_COL_GREEN:
		return bold ? "\x1b[1;92m" : "\x1b[32m";
	case GG_COL_YELLOW:
		return bold ? "\x1b[1;33m" : "\x1b[33m";
	case GG_COL_BRIGHT_YELLOW:
		return bold ? "\x1b[1;93m" : "\x1b[93m";
	case GG_COL_BLUE:
		return bold ? "\x1b[1;94m" : "\x1b[34m";
	case GG_COL_CYAN:
		return bold ? "\x1b[1;96m" : "\x1b[36m";
	case GG_COL_MAGENTA:
		return bold ? "\x1b[1;95m" : "\x1b[35m";
	case GG_COL_ORANGE:
		return bold ? "\x1b[1;33m" : "\x1b[33m";
	case GG_COL_DEFAULT:
	default:
		return bold ? "\x1b[1m" : "\x1b[0m";
	}
}

int gg_renderer_init(struct gg_renderer *r)
{
	memset(r, 0, sizeof(*r));
	r->cols = 80;
	r->rows = 24;
	r->out_cap = (size_t)GG_MAX_VIEW_COLS * (size_t)GG_MAX_VIEW_ROWS * 16U +
		     4096U;
	r->out_buf = (char *)malloc(r->out_cap);
	if (!r->out_buf)
		return -1;
	return 0;
}

void gg_renderer_free(struct gg_renderer *r)
{
	free(r->out_buf);
	r->out_buf = NULL;
	r->out_cap = 0;
}

void gg_renderer_resize(struct gg_renderer *r, int cols, int rows)
{
	if (cols < 60)
		cols = 60;
	if (cols > GG_MAX_VIEW_COLS)
		cols = GG_MAX_VIEW_COLS;
	if (rows < 22)
		rows = 22;
	if (rows > GG_MAX_VIEW_ROWS)
		rows = GG_MAX_VIEW_ROWS;
	r->cols = cols;
	r->rows = rows;
}

static void clear_canvas(struct gg_renderer *r)
{
	int y;
	int x;

	for (y = 0; y < r->rows; y++) {
		for (x = 0; x < r->cols; x++) {
			r->cells[y][x].ch = ' ';
			r->cells[y][x].color = (uint8_t)GG_COL_DEFAULT;
			r->cells[y][x].bold = 0;
		}
	}
}

static void put_ch(struct gg_renderer *r, int x, int y, char ch,
		   enum gg_color col, int bold)
{
	if (x < 0 || x >= r->cols || y < 0 || y >= r->rows)
		return;
	r->cells[y][x].ch = ch;
	r->cells[y][x].color = (uint8_t)col;
	r->cells[y][x].bold = (uint8_t)(bold ? 1 : 0);
}

static void put_str(struct gg_renderer *r, int x, int y, const char *s,
		    enum gg_color col, int bold)
{
	int i;

	if (!s || y < 0 || y >= r->rows)
		return;
	for (i = 0; s[i] != '\0'; i++) {
		put_ch(r, x + i, y, s[i], col, bold);
	}
}

static void put_centered(struct gg_renderer *r, int y, const char *s,
			 enum gg_color col, int bold)
{
	int len = (int)strlen(s);
	int x = (r->cols - len) / 2;

	put_str(r, x, y, s, col, bold);
}

static void draw_bar(struct gg_renderer *r, int x, int y, int width,
		     float ratio, enum gg_color fill_col,
		     enum gg_color empty_col)
{
	int i;
	int filled;

	if (ratio < 0.0f)
		ratio = 0.0f;
	if (ratio > 1.0f)
		ratio = 1.0f;
	filled = (int)(ratio * (float)width + 0.5f);

	put_ch(r, x, y, '[', GG_COL_GRAY, 0);
	for (i = 0; i < width; i++) {
		if (i < filled)
			put_ch(r, x + 1 + i, y, '#', fill_col, 1);
		else
			put_ch(r, x + 1 + i, y, '-', empty_col, 0);
	}
	put_ch(r, x + 1 + width, y, ']', GG_COL_GRAY, 0);
}

static void draw_box(struct gg_renderer *r, int x, int y, int w, int h,
		     enum gg_color col, int bold)
{
	int i;

	if (w < 2 || h < 2)
		return;
	put_ch(r, x, y, '+', col, bold);
	put_ch(r, x + w - 1, y, '+', col, bold);
	put_ch(r, x, y + h - 1, '+', col, bold);
	put_ch(r, x + w - 1, y + h - 1, '+', col, bold);
	for (i = 1; i < w - 1; i++) {
		put_ch(r, x + i, y, '-', col, bold);
		put_ch(r, x + i, y + h - 1, '-', col, bold);
	}
	for (i = 1; i < h - 1; i++) {
		put_ch(r, x, y + i, '|', col, bold);
		put_ch(r, x + w - 1, y + i, '|', col, bold);
	}
}

void gg_render_menu(struct gg_renderer *r, enum gg_class_id selected_class,
		    uint64_t seed)
{
	static const char *logo[] = {
		"  ____  ___   ___  ____     ____    _    __  __ _____ ",
		" / ___|/ _ \\ / _ \\|  _ \\   / ___|  / \\  |  \\/  | ____|",
		"| |  _| | | | | | | | | | | |  _  / _ \\ | |\\/| |  _|  ",
		"| |_| | |_| | |_| | |_| | | |_| |/ ___ \\| |  | | |___ ",
		" \\____|\\___/ \\___/|____/   \\____/_/   \\_\\_|  |_|_____|"
	};
	int i;
	int card_w = 24;
	int gap = 2;
	int total_w = card_w * GG_CLASS_COUNT + gap * (GG_CLASS_COUNT - 1);
	int start_x = (r->cols - total_w) / 2;
	int card_y = 9;
	char buf[96];

	clear_canvas(r);

	for (i = 0; i < 5; i++) {
		put_centered(r, 1 + i, logo[i], GG_COL_BRIGHT_YELLOW, 1);
	}
	put_centered(r, 7, "CHOOSE YOUR VESSEL BEFORE THE FOG",
		     GG_COL_WHITE, 1);

	for (i = 0; i < GG_CLASS_COUNT; i++) {
		const struct gg_class_spec *s =
			gg_class_get((enum gg_class_id)i);
		int cx = start_x + i * (card_w + gap);
		int sel = ((enum gg_class_id)i == selected_class);
		enum gg_color border = sel ? GG_COL_BRIGHT_YELLOW : GG_COL_GRAY;

		draw_box(r, cx, card_y, card_w, 9, border, sel);
		snprintf(buf, sizeof(buf), "[%d] %s", i + 1, s->name);
		put_str(r, cx + 2, card_y + 1, buf,
			sel ? GG_COL_BRIGHT_YELLOW : s->color, sel);
		put_str(r, cx + 2, card_y + 2, s->title, GG_COL_GRAY, 0);

		snprintf(buf, sizeof(buf), "HP : %d", s->max_hp);
		put_str(r, cx + 2, card_y + 4, buf, GG_COL_RED, 1);
		snprintf(buf, sizeof(buf), "ST : %.0f", s->max_stamina);
		put_str(r, cx + 2, card_y + 5, buf, GG_COL_GREEN, 1);
		snprintf(buf, sizeof(buf), "DMG: %d / %d",
			 s->light_damage, s->heavy_damage);
		put_str(r, cx + 2, card_y + 6, buf, GG_COL_WHITE, 0);
		snprintf(buf, sizeof(buf), "SKL: %.14s", s->special_name);
		put_str(r, cx + 2, card_y + 7, buf, s->color, sel);
	}

	put_centered(r, card_y + 10,
		     gg_class_get(selected_class)->description,
		     GG_COL_CYAN, 0);

	snprintf(buf, sizeof(buf), "ARENA SEED: %" PRIu64, seed);
	put_centered(r, r->rows - 3, buf, GG_COL_GRAY, 0);
	put_centered(r, r->rows - 2,
		     "[A/D or 1-3] Select Class   [ENTER] Enter the Fog   [Q] Quit",
		     GG_COL_WHITE, 1);
}

static void draw_arena_bg(struct gg_renderer *r, const struct gg_world *w,
			  int cam_x, int floor_row)
{
	int sx;
	int y;
	int moon_x = (r->cols * 3) / 4 - (cam_x / 5);

	/* Distant moon */
	if (moon_x > 4 && moon_x < r->cols - 6 && floor_row > 10) {
		put_str(r, moon_x, 4, " _ ", GG_COL_YELLOW, 0);
		put_str(r, moon_x, 5, "(_)", GG_COL_BRIGHT_YELLOW, 1);
	}

	/* Parallax ruined skyline */
	for (sx = 0; sx < r->cols; sx++) {
		int px = sx + (cam_x * 3) / 8;
		int spire = (px % 29);
		if (spire == 5 || spire == 6) {
			for (y = floor_row - 8; y < floor_row; y++)
				put_ch(r, sx, y, '|', GG_COL_GRAY, 0);
			put_ch(r, sx, floor_row - 9, '^', GG_COL_GRAY, 0);
		} else if (spire > 10 && spire < 18) {
			put_ch(r, sx, floor_row - 4, '_', GG_COL_GRAY, 0);
		}
	}

	/* Foreground sanctum pillars, torches & fog gates */
	for (sx = 0; sx < r->cols; sx++) {
		int wx = sx + cam_x;

		/* Fog gates at world bounds */
		if (wx == 2 || wx == 3 || wx == GG_WORLD_WIDTH - 4 ||
		    wx == GG_WORLD_WIDTH - 3) {
			char fg = ((w->tick / 4 + sx) % 2 == 0) ? '~' : ':';
			for (y = 3; y < floor_row; y++)
				put_ch(r, sx, y, fg, GG_COL_WHITE, 1);
			continue;
		}

		/* Pillars every 28 columns */
		if (wx > 8 && wx < GG_WORLD_WIDTH - 10) {
			int mod = wx % 28;
			if (mod == 0 || mod == 2) {
				for (y = 4; y < floor_row; y++)
					put_ch(r, sx, y, '|', GG_COL_GRAY, 0);
				put_ch(r, sx, 3, '=', GG_COL_GRAY, 1);
			} else if (mod == 1) {
				put_ch(r, sx, 3, '=', GG_COL_GRAY, 1);
				put_ch(r, sx, floor_row - 1, '_',
				       GG_COL_GRAY, 0);
			} else if (mod == 14) {
				char flame = ((w->tick / 3 + wx) % 2 == 0) ?
					     '^' : '*';
				enum gg_color fc = ((w->tick / 5) % 2 == 0) ?
						   GG_COL_ORANGE :
						   GG_COL_BRIGHT_YELLOW;
				put_ch(r, sx, floor_row - 1, 'T',
				       GG_COL_GRAY, 0);
				put_ch(r, sx, floor_row - 2, flame, fc, 1);
			}
		}

		/* Scrolling cobblestone floor */
		if (wx >= 0 && wx < GG_WORLD_WIDTH) {
			char tile = (wx % 5 == 0) ? '#' : '=';
			char sub = (wx % 7 == 0) ? '.' : '_';
			put_ch(r, sx, floor_row, tile, GG_COL_GRAY, 1);
			put_ch(r, sx, floor_row + 1, sub, GG_COL_GRAY, 0);
		}
	}
}

static void draw_hazards(struct gg_renderer *r, const struct gg_world *w,
			 int cam_x, int floor_row)
{
	int i;

	for (i = 0; i < GG_MAX_HAZARDS; i++) {
		const struct gg_hazard *hz = &w->hazards[i];
		int sx0;
		int sy_bot;
		int sw;
		int sh;
		int x;
		int y;

		if (!hz->active)
			continue;
		sx0 = (int)(hz->x + 0.5f) - cam_x;
		sy_bot = floor_row - (int)(GG_GROUND_Y - hz->y + 0.5f);
		sw = (int)(hz->w + 0.5f);
		sh = (int)(hz->h + 0.5f);
		if (sw < 1)
			sw = 1;
		if (sh < 1)
			sh = 1;

		for (y = sy_bot - sh; y < sy_bot; y++) {
			if (y < 2 || y >= floor_row)
				continue;
			for (x = sx0; x < sx0 + sw; x++) {
				char ch = hz->glyph;
				enum gg_color col = hz->color;
				if (hz->glyph == '|') {
					/* Skyfall pillar */
					if (x == sx0 || x == sx0 + sw - 1)
						ch = ((y + w->tick) % 2 == 0) ?
						     '*' : '|';
					else
						ch = '#';
					if ((y + w->tick) % 3 == 0)
						col = GG_COL_BRIGHT_YELLOW;
				} else if (hz->glyph == '=') {
					/* Cataclysm screen beam */
					if (y == sy_bot - sh)
						ch = ((x + w->tick) % 2 == 0) ?
						     '=' : '*';
					else
						ch = '#';
					if ((x + w->tick) % 4 == 0)
						col = GG_COL_WHITE;
				}
				put_ch(r, x, y, ch, col, 1);
			}
		}
	}
}

static void draw_afterimages(struct gg_renderer *r, const struct gg_world *w,
			     int cam_x, int floor_row)
{
	int i;

	for (i = 0; i < GG_MAX_AFTERIMAGES; i++) {
		const struct gg_afterimage *ai = &w->afterimages[i];
		int sx;
		int sy;
		enum gg_color col;

		if (!ai->active)
			continue;
		sx = (int)(ai->x + 0.5f) - cam_x;
		sy = floor_row - (int)(GG_GROUND_Y - ai->y + 0.5f);
		col = (ai->ttl > 4) ? ai->color : GG_COL_GRAY;

		if (ai->glyph == 'o') {
			put_str(r, sx, sy - 1, "(.)", col, 0);
		} else if (ai->glyph == 'v') {
			put_str(r, sx, sy - 2, " v ", col, 1);
			put_str(r, sx, sy - 1, " | ", col, 0);
		} else if (ai->glyph == '#') {
			put_str(r, sx, sy - 5, " :###: ", col, 0);
			put_str(r, sx, sy - 4, " :###: ", col, 0);
			put_str(r, sx, sy - 3, " :###: ", col, 0);
		} else {
			put_str(r, sx, sy - 2, "==", col, 0);
			put_ch(r, sx + (ai->facing > 0 ? 2 : -1), sy - 2,
			       ai->facing > 0 ? '>' : '<', col, ai->ttl > 4);
		}
	}
}

static void draw_player_sprite(struct gg_renderer *r, const struct gg_player *p,
			       int cam_x, int floor_row, int tick)
{
	int sx = (int)(p->x + 0.5f) - cam_x;
	int sy = floor_row - (int)(GG_GROUND_Y - p->y + 0.5f);
	enum gg_color col = p->spec->color;
	int bold = 1;
	int idle_bob = (p->state == GG_PSTATE_IDLE && ((tick / 12) % 2 == 1));

	if (p->hit_flash_timer > 0)
		col = GG_COL_BRIGHT_RED;
	else if (p->iframe_timer > 0 && (tick % 2 == 0))
		col = GG_COL_WHITE;

	/* Empowered counter glint above player */
	if (p->empower_timer > 0 && p->hp > 0 && (tick % 2 == 0)) {
		put_ch(r, sx + 1, sy - 4, '*', GG_COL_BRIGHT_YELLOW, 1);
	}

	if (p->state == GG_PSTATE_DEAD) {
		put_str(r, sx, sy - 1, "_x_", GG_COL_RED, 1);
		return;
	}

	/* Low bent-down / crouched stance (ducks under high beams!) */
	if (p->state == GG_PSTATE_CROUCH) {
		if (p->spec->id == GG_CLASS_KNIGHT) {
			put_str(r, sx, sy - 2, "[O]", col, bold);
			put_str(r, sx, sy - 1, "/#\\", col, bold);
		} else if (p->spec->id == GG_CLASS_ROGUE) {
			put_str(r, sx, sy - 2, "<o>", col, bold);
			put_str(r, sx, sy - 1, "/_\\", col, bold);
		} else {
			put_str(r, sx, sy - 2, "/^\\", col, bold);
			put_str(r, sx, sy - 1, "\\_/", col, bold);
		}
		return;
	}

	/* 3-frame tumble dodge roll */
	if (p->state == GG_PSTATE_ROLL) {
		int phase = p->state_timer % 3;
		const char *pose = (phase == 0) ? "(o)" :
				   (phase == 1) ? "(@)" : "(_)";
		put_str(r, sx, sy - 1, pose, GG_COL_WHITE, 1);
		return;
	}

	/* Forward-leaning dash / air-dash burst pose */
	if (p->state == GG_PSTATE_DASH) {
		if (p->facing > 0) {
			put_str(r, sx - 2, sy - 2, "===",
				p->on_ground ? GG_COL_WHITE : GG_COL_CYAN, 1);
			put_str(r, sx + 1, sy - 3, "[o>", col, 1);
			put_str(r, sx + 1, sy - 2, "/_>", col, 1);
		} else {
			put_str(r, sx + 2, sy - 2, "===",
				p->on_ground ? GG_COL_WHITE : GG_COL_CYAN, 1);
			put_str(r, sx - 1, sy - 3, "<o]", col, 1);
			put_str(r, sx - 1, sy - 2, "<_\\", col, 1);
		}
		return;
	}

	/* Aerial Plunge Slam diving pose */
	if (p->state == GG_PSTATE_PLUNGE) {
		if (!p->plunge_landed) {
			put_str(r, sx, sy - 4, " | ", GG_COL_BRIGHT_YELLOW, 1);
			put_str(r, sx, sy - 3, "\\o/", col, 1);
			put_str(r, sx, sy - 2, " | ", GG_COL_WHITE, 1);
			put_str(r, sx, sy - 1, " V ", GG_COL_BRIGHT_YELLOW, 1);
		} else {
			put_str(r, sx - 2, sy - 1, "*=\\o/=*",
				GG_COL_BRIGHT_YELLOW, 1);
		}
		return;
	}

	/* Timed Parry / Deflect stance */
	if (p->state == GG_PSTATE_PARRY) {
		int active = gg_player_is_parrying(p);
		enum gg_color pcol = active ? GG_COL_BRIGHT_YELLOW :
					      GG_COL_GRAY;
		put_str(r, sx, sy - 3, "[O]", col, 1);
		put_str(r, sx, sy - 2, p->facing > 0 ? "/|)" : "(|\\", pcol, 1);
		put_str(r, sx, sy - 1, "/ \\", col, 1);
		if (active) {
			put_ch(r, p->facing > 0 ? sx + 3 : sx - 1, sy - 2,
			       '*', GG_COL_BRIGHT_YELLOW, 1);
		}
		return;
	}

	/* Flask heal animation */
	if (p->state == GG_PSTATE_HEAL) {
		put_ch(r, sx + 1, sy - 4, (tick % 2 == 0) ? '+' : '*',
		       GG_COL_BRIGHT_YELLOW, 1);
		put_str(r, sx, sy - 3, " o ", col, bold);
		put_str(r, sx, sy - 2, "/U\\", GG_COL_BRIGHT_YELLOW, 1);
		put_str(r, sx, sy - 1, "/ \\", col, bold);
		return;
	}

	/* Hurt recoil pose */
	if (p->state == GG_PSTATE_HURT) {
		put_str(r, sx, sy - 3, "\\o/", GG_COL_BRIGHT_RED, 1);
		put_str(r, sx, sy - 2, " | ", GG_COL_BRIGHT_RED, 1);
		put_str(r, sx, sy - 1, "/ \\", GG_COL_BRIGHT_RED, 1);
		return;
	}

	/* Class head */
	if (p->spec->id == GG_CLASS_KNIGHT)
		put_str(r, sx, sy - 3, "[O]", col, bold);
	else if (p->spec->id == GG_CLASS_ROGUE)
		put_str(r, sx, sy - 3, "<o>", col, bold);
	else
		put_str(r, sx, sy - 3, "/^\\", col, bold);

	/* Torso & weapon pose */
	if (p->state == GG_PSTATE_RANGED_ATK) {
		put_str(r, sx, sy - 2, p->facing > 0 ? "/|-" : "-|\\",
			col, bold);
		if (!p->projectile_spawned) {
			put_ch(r, p->facing > 0 ? sx + 3 : sx - 1, sy - 2,
			       '*', GG_COL_BRIGHT_YELLOW, 1);
		}
	} else if (p->state == GG_PSTATE_POWER_ATK) {
		put_str(r, sx, sy - 2, p->facing > 0 ? "/|*" : "*|\\",
			GG_COL_BRIGHT_YELLOW, 1);
	} else if (p->state == GG_PSTATE_LIGHT_ATK ||
		   p->state == GG_PSTATE_HEAVY_ATK) {
		int heavy = (p->state == GG_PSTATE_HEAVY_ATK);
		const struct gg_class_spec *s = p->spec;
		int total = heavy ? (s->heavy_windup + s->heavy_active +
				     s->heavy_recovery) :
				    (s->light_windup + s->light_active +
				     s->light_recovery);
		int windup = heavy ? s->heavy_windup : s->light_windup;
		int elapsed = total - p->state_timer;

		if (elapsed < windup) {
			if (s->is_block_heavy && heavy) {
				put_str(r, sx, sy - 2,
					p->facing > 0 ? "\\|#" : "#|/",
					GG_COL_CYAN, 1);
			} else {
				put_str(r, sx, sy - 2,
					p->facing > 0 ? "\\| " : " |/",
					col, bold);
			}
		} else {
			put_str(r, sx, sy - 2,
				p->facing > 0 ? "/|=" : "=|\\", col, bold);
		}
	} else {
		if (p->facing > 0)
			put_str(r, sx, sy - 2, idle_bob ? "/|/" : "/|\\",
				col, bold);
		else
			put_str(r, sx, sy - 2, idle_bob ? "\\|\\" : "/|\\",
				col, bold);
	}

	/* Multi-frame legs (4-frame run cycle & jump rise/fall) */
	if (!p->on_ground) {
		if (p->vy < -0.35f)
			put_str(r, sx, sy - 1, "/ >", col, bold);
		else if (p->vy > 0.35f)
			put_str(r, sx, sy - 1, "\\ /", col, bold);
		else
			put_str(r, sx, sy - 1, "< >", col, bold);
	} else if (p->state == GG_PSTATE_RUN) {
		static const char *run_legs[4] = {
			"| \\", "/ \\", "/ |", "_ \\"
		};
		put_str(r, sx, sy - 1, run_legs[(tick / 2) % 4], col, bold);
	} else {
		put_str(r, sx, sy - 1, "/ \\", col, bold);
	}

	/* Multi-row sweeping melee slash arc (including 3-hit combo finisher) */
	{
		struct gg_aabb hbox;
		int dmg = 0;
		int poise_dmg = 0;
		if (gg_player_attack_hitbox(p, &hbox, &dmg, &poise_dmg)) {
			int ax = (int)(hbox.x + 0.5f) - cam_x;
			int aw = (int)(hbox.w + 0.5f);
			int i;
			int heavy = (p->state == GG_PSTATE_HEAVY_ATK ||
				     p->state == GG_PSTATE_POWER_ATK ||
				     (p->state == GG_PSTATE_LIGHT_ATK &&
				      p->combo_step == 2));
			enum gg_color scol = (heavy || p->empower_timer > 0) ?
					     GG_COL_BRIGHT_YELLOW :
					     GG_COL_WHITE;
			char sch = heavy ? '=' :
				   (p->combo_step == 1 ? '~' : '-');

			for (i = 0; i < aw; i++) {
				put_ch(r, ax + i, sy - 2, sch, scol, 1);
				if (heavy && i > 0) {
					put_ch(r, ax + i, sy - 3,
					       p->facing > 0 ? '\\' : '/',
					       GG_COL_ORANGE, 1);
					put_ch(r, ax + i, sy - 1,
					       p->facing > 0 ? '/' : '\\',
					       GG_COL_ORANGE, 1);
				}
			}
			put_ch(r, p->facing > 0 ? (ax + aw - 1) : ax, sy - 2,
			       p->facing > 0 ? '>' : '<', scol, 1);
		}
	}
}

static void draw_boss_telegraph(struct gg_renderer *r, const struct gg_boss *b,
				int sx, int sy, int cam_x, int floor_row,
				int tick)
{
	const struct gg_boss_move *m = &b->moves[b->active_move_idx];
	enum gg_color tc = m->telegraph_color;
	int bw = (int)b->width;
	int bh = (int)b->height;
	int dx0 = (int)(b->danger_x + 0.5f) - cam_x;
	int dw = (int)(b->danger_w + 0.5f);
	int blink = ((tick / 2) % 2 == 0);
	char tag[64];
	int i;
	int k;

	/* Distinct color-coded asterisk aura signature per attack kind */
	switch (m->kind) {
	case GG_BMOVE_MELEE_SLAM:
		/* Overhead red asterisk crush cluster */
		put_str(r, sx + bw / 2 - 2, sy - bh - 1,
			blink ? "* ! *" : "! * !", tc, 1);
		for (i = 0; i < dw; i++)
			put_ch(r, dx0 + i, floor_row, blink ? '^' : '*', tc, 1);
		snprintf(tag, sizeof(tag), "* %s: %s *", m->telegraph_tag,
			 m->name);
		break;

	case GG_BMOVE_MELEE_SWEEP:
		/* Horizontal yellow asterisk sweep line */
		put_str(r, sx - 2, sy - 3, "* *", tc, 1);
		put_str(r, sx + bw, sy - 3, "* *", tc, 1);
		for (i = 0; i < dw; i++) {
			put_ch(r, dx0 + i, floor_row, blink ? '-' : '*', tc, 1);
			if (i % 3 == 0)
				put_ch(r, dx0 + i, sy - 2, '*', tc, 1);
		}
		snprintf(tag, sizeof(tag), "* %s: %s *", m->telegraph_tag,
			 m->name);
		break;

	case GG_BMOVE_LUNGE:
		/* Cyan directional rush lane asterisks */
		for (i = 0; i < dw; i++) {
			char arrow = b->facing > 0 ? '>' : '<';
			put_ch(r, dx0 + i, floor_row,
			       (i % 2 == 0) ? arrow : '*', tc, 1);
		}
		put_str(r, b->facing > 0 ? sx + bw : sx - 4, sy - 3,
			b->facing > 0 ? "*>>*" : "*<<*", tc, 1);
		snprintf(tag, sizeof(tag), "* %s: %s *", m->telegraph_tag,
			 m->name);
		break;

	case GG_BMOVE_LEAP_SLAM:
		/* Red/yellow target reticle on floor */
		for (i = 0; i < dw; i++) {
			put_ch(r, dx0 + i, floor_row,
			       (i == 0 || i == dw - 1) ? '*' :
			       (blink ? 'v' : '^'),
			       (i % 2 == 0) ? tc : GG_COL_BRIGHT_YELLOW, 1);
		}
		put_str(r, dx0 + dw / 2 - 2, floor_row - 1, "* V *",
			GG_COL_BRIGHT_YELLOW, 1);
		snprintf(tag, sizeof(tag), "* %s: %s *", m->telegraph_tag,
			 m->name);
		break;

	case GG_BMOVE_FLAME_WAVE:
		/* Orange low floor-wave asterisks (Jump over!) */
		for (i = 0; i < dw; i++) {
			put_ch(r, dx0 + i, floor_row,
			       ((i + tick) % 3 == 0) ? '*' : '~', tc, 1);
		}
		put_str(r, sx + bw / 2 - 2, sy - 2, "* ~ *", tc, 1);
		snprintf(tag, sizeof(tag), "* %s (JUMP!): %s *",
			 m->telegraph_tag, m->name);
		break;

	case GG_BMOVE_EMBER_VOLLEY:
		/* Magenta orbiting caster asterisks */
		put_ch(r, sx - 2, sy - bh + 1, '*', tc, 1);
		put_ch(r, sx + bw + 1, sy - bh + 1, '*', tc, 1);
		put_ch(r, sx - 1, sy - 3, blink ? '*' : 'o',
		       GG_COL_BRIGHT_RED, 1);
		put_ch(r, sx + bw, sy - 3, blink ? '*' : 'o',
		       GG_COL_BRIGHT_RED, 1);
		snprintf(tag, sizeof(tag), "* %s: %s *", m->telegraph_tag,
			 m->name);
		break;

	case GG_BMOVE_NOVA:
		/* Yellow radial asterisk blast ring */
		put_ch(r, sx - 2, sy - bh / 2, '*', tc, 1);
		put_ch(r, sx + bw + 1, sy - bh / 2, '*', tc, 1);
		put_ch(r, sx + bw / 2, sy - bh - 1, '*', tc, 1);
		put_ch(r, sx - 1, sy - bh, '*', GG_COL_ORANGE, 1);
		put_ch(r, sx + bw, sy - bh, '*', GG_COL_ORANGE, 1);
		for (i = 0; i < dw; i++) {
			put_ch(r, dx0 + i, floor_row,
			       (i % 2 == 0) ? '*' : '^', tc, 1);
		}
		snprintf(tag, sizeof(tag), "* %s (DASH OUT!): %s *",
			 m->telegraph_tag, m->name);
		break;

	case GG_BMOVE_METEOR_RAIN:
		/* Magenta/Cyan ceiling skyfall columns showing safe pockets */
		for (k = 0; k < b->meteor_count && k < GG_MAX_METEORS; k++) {
			int mx = (int)(b->meteor_xs[k] + 0.5f) - cam_x;
			int y;
			put_str(r, mx, 3, blink ? "***" : "*!*", tc, 1);
			for (y = 4; y < floor_row; y++) {
				if ((y + tick) % 2 == 0)
					put_ch(r, mx + 1, y, ':',
					       GG_COL_CYAN, 0);
			}
			put_str(r, mx, floor_row, "***", tc, 1);
		}
		snprintf(tag, sizeof(tag), "* %s (FIND GAP!): %s *",
			 m->telegraph_tag, m->name);
		break;

	case GG_BMOVE_SCREEN_BEAM: {
		/* Cyan/White full-screen horizontal laser sightline */
		int by = floor_row - (int)(GG_GROUND_Y - b->danger_y + 0.5f) - 1;
		if (by < 3)
			by = 3;
		for (i = 0; i < dw; i++) {
			char ch = ((i + tick) % 3 == 0) ? '*' : '-';
			put_ch(r, dx0 + i, by, ch,
			       (i % 2 == 0) ? tc : GG_COL_WHITE, 1);
		}
		put_str(r, b->facing > 0 ? sx + bw : sx - 4, by, "****",
			GG_COL_WHITE, 1);
		snprintf(tag, sizeof(tag), "* %s (%s): %s *",
			 m->telegraph_tag,
			 b->beam_high ? "DUCK/ROLL!" : "JUMP OVER!",
			 m->name);
		break;
	}

	case GG_BMOVE_EARTHSHATTER:
		/* Red/Orange seismic arena-wide floor tremors */
		for (i = 0; i < dw; i++) {
			put_ch(r, dx0 + i, floor_row,
			       ((i + tick) % 2 == 0) ? '*' : '^',
			       (i % 2 == 0) ? tc : GG_COL_BRIGHT_RED, 1);
			if (i % 4 == 0) {
				put_ch(r, dx0 + i, floor_row - 1, '*',
				       GG_COL_BRIGHT_YELLOW, 1);
			}
		}
		snprintf(tag, sizeof(tag), "* %s (JUMP WAVE!): %s *",
			 m->telegraph_tag, m->name);
		break;
	}

	/* Render color-coded telegraph label cleanly above boss */
	{
		int tlen = (int)strlen(tag);
		int tx = sx + (bw - tlen) / 2;
		int ty = sy - bh - 2;
		if (tx < 2)
			tx = 2;
		if (tx + tlen > r->cols - 2)
			tx = r->cols - tlen - 2;
		if (ty < 2)
			ty = 2;
		put_str(r, tx, ty, tag, tc, 1);
	}
}

static void draw_boss_quote(struct gg_renderer *r, const struct gg_boss *b,
			    int sx, int sy, int floor_row)
{
	char qbuf[112];
	int qlen;
	int qx;
	int qy;
	enum gg_color qcol;

	if (b->quote_timer <= 0 || b->quote[0] == '\0' || b->hp <= 0)
		return;

	snprintf(qbuf, sizeof(qbuf), "\"%s\"", b->quote);
	qlen = (int)strlen(qbuf);
	qcol = (b->phase >= 2) ? GG_COL_BRIGHT_RED : GG_COL_BRIGHT_YELLOW;

	/* Place speech bubble directly above boss head (or right-aligned) */
	qx = sx + ((int)b->width - qlen) / 2;
	if (qx < 2)
		qx = 2;
	if (qx + qlen > r->cols - 2)
		qx = r->cols - qlen - 2;

	qy = sy - (int)b->height - 2;
	if (qy < 2)
		qy = 2;
	if (qy > floor_row - 6)
		qy = floor_row - 6;

	put_str(r, qx, qy, qbuf, qcol, 1);
	if (sx + (int)b->width / 2 >= 2 &&
	    sx + (int)b->width / 2 < r->cols - 2) {
		put_ch(r, sx + (int)b->width / 2, qy + 1, 'v', qcol, 1);
	}
}

static void draw_boss_sprite(struct gg_renderer *r, const struct gg_boss *b,
			     int cam_x, int floor_row, int tick)
{
	int sx = (int)(b->x + 0.5f) - cam_x;
	int sy = floor_row - (int)(GG_GROUND_Y - b->y + 0.5f);
	enum gg_color col = b->color;
	int bold = 1;
	int tele = (b->state == GG_BSTATE_TELEGRAPH);
	int act = (b->state == GG_BSTATE_ACTIVE);
	int shift = (b->state == GG_BSTATE_PHASE_SHIFT);
	int stag = (b->state == GG_BSTATE_STAGGERED);
	int stride = (b->state == GG_BSTATE_CHASE && ((tick / 4) % 2 == 1));
	int hover = (b->primary_id == GG_BTPL_PONTIFF && ((tick / 6) % 2 == 1));

	if (b->hit_flash_timer > 0)
		col = GG_COL_WHITE;
	else if (stag)
		col = (tick % 3 == 0) ? GG_COL_BRIGHT_YELLOW : GG_COL_GRAY;
	else if (tele && (tick % 3 != 0))
		col = b->moves[b->active_move_idx].telegraph_color;
	else if (act || shift)
		col = b->accent_color;

	/* Multi-frame death collapse */
	if (b->state == GG_BSTATE_DEAD) {
		if (b->death_timer < 8) {
			put_str(r, sx, sy - 3, "  \\_x_x_/  ", GG_COL_RED, 1);
			put_str(r, sx, sy - 2, " _/#####\\_ ", GG_COL_GRAY, 1);
			put_str(r, sx, sy - 1, "/_#######_\\", GG_COL_GRAY, 0);
		} else {
			put_str(r, sx, sy - 1, "_..__x__.._", GG_COL_GRAY, 0);
		}
		return;
	}

	/* Color-coded telegraph or status alerts */
	if (tele) {
		draw_boss_telegraph(r, b, sx, sy, cam_x, floor_row, tick);
	} else if (shift) {
		put_str(r, sx, sy - (int)b->height - 1, "*** ROAR ***",
			GG_COL_BRIGHT_RED, 1);
	} else if (stag) {
		put_str(r, sx, sy - (int)b->height - 1, "* STAGGERED *",
			GG_COL_BRIGHT_YELLOW, 1);
	}

	/* Phase 2 crackling menace aura */
	if (b->phase >= 2) {
		if (tick % 3 == 0) {
			put_ch(r, sx - 1, sy - 6, '*', b->accent_color, 1);
			put_ch(r, sx + (int)b->width, sy - 4, '*',
			       b->accent_color, 1);
		} else if (tick % 3 == 1) {
			put_ch(r, sx - 1, sy - 2, '^', b->accent_color, 0);
			put_ch(r, sx + (int)b->width, sy - 7, '^',
			       GG_COL_BRIGHT_RED, 1);
		}
	}

	/* Towering 7-8 row ASCII silhouettes per predefined template */
	switch (b->primary_id) {
	case GG_BTPL_WARDEN:
		/* 11x8 colossal armored juggernaut */
		put_str(r, sx, sy - 8,
			tele ? "  |=====|  " : "  \\_____/  ",
			b->accent_color, 1);
		put_str(r, sx, sy - 7,
			stag ? "  /[x_x]\\  " : "  /[O_O]\\  ",
			col, bold);
		put_str(r, sx, sy - 6,
			tele ? " /|#####|\\ " : " _#######_ ",
			col, bold);
		put_str(r, sx, sy - 5, "/ |#####| \\", col, bold);
		put_str(r, sx, sy - 4,
			act ? "==|#####|==" : "| |#####| |",
			col, bold);
		put_str(r, sx, sy - 3, "  |##+##|  ", col, bold);
		put_str(r, sx, sy - 2,
			stride ? "  /|| ||\\  " : "   || ||   ",
			col, bold);
		put_str(r, sx, sy - 1,
			stride ? " /_|| ||_\\ " : "  /|| ||\\  ",
			col, bold);
		break;

	case GG_BTPL_BLADEMASTER:
		/* 9x7 tall spectral executioner / ronin */
		put_str(r, sx, sy - 7, "  __/\\__ ", b->accent_color, 1);
		put_str(r, sx, sy - 6,
			stag ? " / (xx) \\" : " / (oo) \\",
			col, bold);
		put_str(r, sx, sy - 5, "   /||\\  ", col, bold);
		put_str(r, sx, sy - 4,
			tele ? "\\_/|##|\\/" : (act ? "==|##|==" : "  /|##|\\ "),
			col, bold);
		put_str(r, sx, sy - 3, "  \\|##|/ ", col, bold);
		put_str(r, sx, sy - 2,
			stride ? "   |  \\  " : "   /  \\  ",
			col, bold);
		put_str(r, sx, sy - 1,
			stride ? "  _|   \\ " : "  /    \\ ",
			col, bold);
		if (!act && !stag) {
			put_str(r, b->facing > 0 ? sx + 9 : sx - 5, sy - 4,
				b->facing > 0 ? "====>" : "<====",
				GG_COL_WHITE, tele);
		}
		break;

	case GG_BTPL_PONTIFF: {
		/* 10x8 levitating dark cathedral archon */
		int hy = hover ? -1 : 0;
		put_str(r, sx, sy - 8 + hy, "   _*^*_  ", b->accent_color, 1);
		put_str(r, sx, sy - 7 + hy,
			stag ? "  / |x| \\ " : "  / |O| \\ ",
			col, bold);
		put_str(r, sx, sy - 6 + hy,
			tele ? " * /|#|\\ *" : "   /|#|\\  ",
			col, bold);
		put_str(r, sx, sy - 5 + hy, "  /|###|\\ ", col, bold);
		put_str(r, sx, sy - 4 + hy,
			act ? "~~ |###| ~~" : " / |###| \\",
			col, bold);
		put_str(r, sx, sy - 3 + hy, "   |###|  ", col, bold);
		put_str(r, sx, sy - 2 + hy, "  /~~~~~\\ ", col, bold);
		put_str(r, sx, sy - 1,
			hover ? "  ~  *  ~ " : "  *  ~  * ",
			b->accent_color, 0);
		break;
	}

	case GG_BTPL_GARGOYLE:
	default: {
		/* 12x8 huge winged iron colossus */
		int flap = (tick / 4) % 3;
		const char *wings_top = tele ? "\\\\   /\\   //" :
					(flap == 0) ? "/\\        /\\" :
					(flap == 1) ? "--        --" :
						      "\\/        \\/";
		const char *wings_mid = (flap == 1) ?
					"=== \\vv/ ===" :
					"\\\\  \\vv/  //";
		put_str(r, sx, sy - 8, wings_top, b->accent_color, 1);
		put_str(r, sx, sy - 7, wings_mid, col, bold);
		put_str(r, sx, sy - 6,
			stag ? " \\\\ (xx) // " : " \\\\ (OO) // ",
			col, bold);
		put_str(r, sx, sy - 5, "  \\|####|/  ", col, bold);
		put_str(r, sx, sy - 4,
			tele ? " //|####|\\\\ " : "  /|####|\\  ",
			col, bold);
		put_str(r, sx, sy - 3, "   |####|   ", col, bold);
		put_str(r, sx, sy - 2,
			stride ? "   /|  |\\   " : "   ||  ||   ",
			col, bold);
		put_str(r, sx, sy - 1,
			stride ? "  /_|  |_\\  " : "  / |  | \\  ",
			col, bold);
		break;
	}
	}

	/* Battle-start / Phase II taunt speech bubble */
	if (!tele)
		draw_boss_quote(r, b, sx, sy, floor_row);

	/* Active melee swing visual */
	if (act) {
		struct gg_aabb hbox;
		int dmg = 0;
		if (gg_boss_attack_hitbox(b, &hbox, &dmg)) {
			int ax = (int)(hbox.x + 0.5f) - cam_x;
			int aw = (int)(hbox.w + 0.5f);
			int i;
			enum gg_color mc =
				b->moves[b->active_move_idx].telegraph_color;
			for (i = 0; i < aw; i++) {
				put_ch(r, ax + i, sy - 4,
				       (i % 2 == 0) ? '\\' : '/',
				       GG_COL_BRIGHT_YELLOW, 1);
				put_ch(r, ax + i, sy - 3, '#', mc, 1);
				put_ch(r, ax + i, sy - 2, '#',
				       GG_COL_BRIGHT_RED, 1);
				put_ch(r, ax + i, sy - 1, '~',
				       b->accent_color, 1);
			}
		}
	}
}

static void draw_dread_vignette(struct gg_renderer *r, const struct gg_world *w,
				int floor_row)
{
	int y;
	char edge_ch;
	enum gg_color col;

	if (w->dread_pulse < 5)
		return;

	edge_ch = (w->dread_pulse >= 8) ? '!' : ':';
	col = (w->dread_pulse >= 8 || (w->tick % 4 < 2)) ?
	      GG_COL_BRIGHT_RED : GG_COL_RED;

	for (y = 3; y <= floor_row; y++) {
		if ((y + w->tick) % 2 == 0) {
			put_ch(r, 0, y, edge_ch, col, 1);
			put_ch(r, r->cols - 1, y, edge_ch, col, 1);
		}
	}
}

static void draw_popups(struct gg_renderer *r, const struct gg_world *w,
			int cam_x, int floor_row)
{
	int i;

	for (i = 0; i < GG_MAX_POPUPS; i++) {
		const struct gg_popup *pp = &w->popups[i];
		int sx;
		int sy;

		if (!pp->active)
			continue;
		sx = (int)(pp->x + 0.5f) - cam_x;
		sy = floor_row - (int)(GG_GROUND_Y - pp->y + 0.5f);
		if (sy < 2)
			sy = 2;
		put_str(r, sx, sy, pp->text, pp->color, pp->ttl > 6);
	}
}

void gg_render_world(struct gg_renderer *r, const struct gg_world *w)
{
	int floor_row = r->rows - 6;
	int cam_x = (int)(w->camera_x + 0.5f);
	int shake_x = 0;
	int shake_y = 0;
	int i;
	char buf[256];

	if (floor_row < 12)
		floor_row = 12;

	/* Graduated 2D screen rumble */
	if (w->shake_timer > 0) {
		int amp = w->shake_intensity;
		if (amp <= 1) {
			shake_x = ((w->tick % 2) == 0) ? 1 : -1;
		} else if (amp == 2) {
			shake_x = ((w->tick % 2) == 0) ? 1 : -1;
			shake_y = ((w->tick % 3) == 0) ? -1 : 0;
		} else {
			shake_x = ((w->tick % 2) == 0) ? 2 : -2;
			shake_y = ((w->tick % 2) == 0) ? -1 : 1;
		}
	}

	floor_row += shake_y;
	if (floor_row < 11)
		floor_row = 11;
	if (floor_row > r->rows - 5)
		floor_row = r->rows - 5;

	clear_canvas(r);

	/* 1. Arena scrolling background */
	draw_arena_bg(r, w, cam_x + shake_x, floor_row);

	/* 2. Screen-spanning hazards, afterimages & particles */
	draw_hazards(r, w, cam_x + shake_x, floor_row);
	draw_afterimages(r, w, cam_x + shake_x, floor_row);
	for (i = 0; i < GG_MAX_PARTICLES; i++) {
		const struct gg_particle *pt = &w->particles[i];
		int sx;
		int sy;
		if (!pt->active)
			continue;
		sx = (int)(pt->x + 0.5f) - (cam_x + shake_x);
		sy = floor_row - (int)(GG_GROUND_Y - pt->y + 0.5f);
		put_ch(r, sx, sy, pt->glyph, pt->color, 1);
	}

	/* 3. Projectiles (with velocity-aligned ballistic glyphs) */
	for (i = 0; i < GG_MAX_PROJECTILES; i++) {
		const struct gg_projectile *pr = &w->projectiles[i];
		int sx;
		int sy;
		char body;
		char tip;
		if (!pr->active)
			continue;
		sx = (int)(pr->x + 0.5f) - (cam_x + shake_x);
		sy = floor_row - (int)(GG_GROUND_Y - pr->y + 0.5f);
		if (pr->directional_glyph) {
			if (pr->vy < -0.14f)
				body = (pr->vx >= 0.0f) ? '/' : '\\';
			else if (pr->vy > 0.14f)
				body = (pr->vx >= 0.0f) ? '\\' : '/';
			else
				body = '-';
			tip = (pr->vx >= 0.0f) ? '>' : '<';
			if (pr->vx >= 0.0f) {
				put_ch(r, sx, sy - 1, body, pr->color, 1);
				put_ch(r, sx + 1, sy - 1, tip, GG_COL_WHITE, 1);
			} else {
				put_ch(r, sx, sy - 1, tip, GG_COL_WHITE, 1);
				put_ch(r, sx + 1, sy - 1, body, pr->color, 1);
			}
		} else {
			put_ch(r, sx, sy - 1, pr->glyph, pr->color, 1);
			put_ch(r, sx + 1, sy - 1, pr->glyph, pr->color, 1);
		}
	}

	/* 4. Boss & Player */
	draw_boss_sprite(r, &w->boss, cam_x + shake_x, floor_row, w->tick);
	draw_player_sprite(r, &w->player, cam_x + shake_x, floor_row, w->tick);

	if (w->boss.hp > 0) {
		int bsx = (int)(w->boss.x + 0.5f) - cam_x;
		if (bsx >= r->cols - 2) {
			put_str(r, r->cols - 10, floor_row - 4, "BOSS >>>",
				GG_COL_BRIGHT_RED, 1);
		} else if (bsx + (int)w->boss.width <= 1) {
			put_str(r, 2, floor_row - 4, "<<< BOSS",
				GG_COL_BRIGHT_RED, 1);
		}
	}

	/* 5. Floating combat popups & dread vignette */
	draw_popups(r, w, cam_x + shake_x, floor_row);
	draw_dread_vignette(r, w, floor_row);

	/* 6. Center status announcement */
	if (w->status_banner_timer > 0 && w->boss.quote_timer <= 0) {
		put_centered(r, 4, w->status_banner,
			     GG_COL_BRIGHT_YELLOW, 1);
	}

	/* 7. Top Player HUD */
	snprintf(buf, sizeof(buf), "[%s]", w->player.spec->name);
	put_str(r, 1, 0, buf, w->player.spec->color, 1);

	put_str(r, 14, 0, "HP", GG_COL_RED, 1);
	draw_bar(r, 17, 0, 14,
		 (float)w->player.hp / (float)w->player.max_hp,
		 GG_COL_BRIGHT_RED, GG_COL_GRAY);
	snprintf(buf, sizeof(buf), "%3d/%-3d", w->player.hp, w->player.max_hp);
	put_str(r, 34, 0, buf, GG_COL_WHITE, 0);

	put_str(r, 44, 0, "ST", GG_COL_GREEN, 1);
	draw_bar(r, 47, 0, 12,
		 w->player.stamina / w->player.max_stamina,
		 GG_COL_GREEN, GG_COL_GRAY);

	if (w->player.empower_timer > 0) {
		put_str(r, 63, 0, "*COUNTER*", GG_COL_BRIGHT_YELLOW, 1);
	} else if (w->player.power_cooldown <= 0) {
		put_str(r, 63, 0, "[ART:RDY]", GG_COL_CYAN, 1);
	} else {
		put_str(r, 63, 0, "[ART:...]", GG_COL_GRAY, 0);
	}

	put_str(r, 1, 1, "FLASKS:", GG_COL_YELLOW, 1);
	for (i = 0; i < w->player.max_flasks; i++) {
		put_str(r, 9 + i * 4, 1,
			i < w->player.flasks ? "[+]" : "[.]",
			i < w->player.flasks ? GG_COL_BRIGHT_YELLOW :
					       GG_COL_GRAY,
			i < w->player.flasks);
	}

	snprintf(buf, sizeof(buf), "LINEAGE: %s  SEED: %" PRIu64,
		 w->boss.lineage, w->seed);
	put_str(r, r->cols - (int)strlen(buf) - 1, 1, buf, GG_COL_GRAY, 0);

	/* 8. Bottom Souls-style Boss HP & Poise Bar */
	{
		int bar_y = r->rows - 3;
		int poise_w = 12;
		int bar_w = r->cols - (poise_w + 16);
		if (bar_w > 50)
			bar_w = 50;
		if (bar_w < 18)
			bar_w = 18;

		if (w->boss.phase >= 2) {
			snprintf(buf, sizeof(buf), "%s  * ENRAGED *",
				 w->boss.full_name);
			put_centered(r, bar_y - 1, buf,
				     GG_COL_BRIGHT_RED, 1);
		} else {
			put_centered(r, bar_y - 1, w->boss.full_name,
				     GG_COL_WHITE, 1);
		}

		{
			int total_w = (bar_w + 2) + 8 + (poise_w + 2);
			int bx = (r->cols - total_w) / 2;
			if (bx < 1)
				bx = 1;
			draw_bar(r, bx, bar_y, bar_w,
				 (float)w->boss.hp / (float)w->boss.max_hp,
				 GG_COL_RED, GG_COL_GRAY);
			put_str(r, bx + bar_w + 4, bar_y, "POISE",
				GG_COL_YELLOW, 1);
			draw_bar(r, bx + bar_w + 10, bar_y, poise_w,
				 (float)w->boss.poise /
					 (float)w->boss.max_poise,
				 GG_COL_BRIGHT_YELLOW, GG_COL_GRAY);
		}
	}

	/* 9. Controls Footer */
	put_centered(r, r->rows - 1,
		     "[A/D]Mv [W/S]Jmp/Dck [F/SPC]Dsh/Rol [P]Pry [J]Fst [K]Hvy/Plg [U]Rng [I]Art",
		     GG_COL_GRAY, 0);
}

void gg_render_outcome(struct gg_renderer *r, const struct gg_world *w,
		       enum gg_outcome outcome)
{
	static const char *died_banner[] = {
		"__   _____  _   _   ____ ___ _____ ____  ",
		"\\ \\ / / _ \\| | | | |  _ \\_ _| ____|  _ \\ ",
		" \\ V / | | | | | | | | | | ||  _| | | | |",
		"  | || |_| | |_| | | |_| | || |___| |_| |",
		"  |_| \\___/ \\___/  |____/___|_____|____/ "
	};
	static const char *victory_banner[] = {
		"__     _____ ____ _____ ___  ______   __",
		"\\ \\   / /_ _/ ___|_   _/ _ \\|  _ \\ \\ / /",
		" \\ \\ / / | | |     | || | | | |_) \\ V / ",
		"  \\ V /  | | |___  | || |_| |  _ < | |  ",
		"   \\_/  |___\\____| |_| \\___/|_| \\_\\|_|  "
	};
	int i;
	int top = (r->rows / 2) - 6;
	char buf[256];
	int secs = w->elapsed_ticks / GG_TICK_HZ;

	if (top < 2)
		top = 2;

	clear_canvas(r);

	if (outcome == GG_OUTCOME_VICTORY) {
		for (i = 0; i < 5; i++)
			put_centered(r, top + i, victory_banner[i],
				     GG_COL_BRIGHT_YELLOW, 1);
		put_centered(r, top + 6, "FOE FELLED", GG_COL_YELLOW, 1);
		snprintf(buf, sizeof(buf), "%s  (%s)",
			 w->boss.full_name, w->boss.lineage);
		put_centered(r, top + 8, buf, GG_COL_WHITE, 1);
		snprintf(buf, sizeof(buf),
			 "Time: %ds   Damage Dealt: %d   Hits Taken: %d   Flasks Left: %d",
			 secs, w->player.damage_dealt, w->player.hits_taken,
			 w->player.flasks);
		put_centered(r, top + 10, buf, GG_COL_CYAN, 0);
		put_centered(r, r->rows - 2,
			     "[N / R] Next Boss   [C] Change Class   [Q] Quit",
			     GG_COL_WHITE, 1);
	} else {
		for (i = 0; i < 5; i++)
			put_centered(r, top + i, died_banner[i],
				     GG_COL_BRIGHT_RED, 1);
		snprintf(buf, sizeof(buf), "Slain by %s (Boss HP left: %d/%d)",
			 w->boss.full_name, w->boss.hp, w->boss.max_hp);
		put_centered(r, top + 7, buf, GG_COL_WHITE, 1);
		snprintf(buf, sizeof(buf),
			 "Time: %ds   Damage Dealt: %d   Seed: %" PRIu64,
			 secs, w->player.damage_dealt, w->seed);
		put_centered(r, top + 9, buf, GG_COL_GRAY, 0);
		put_centered(r, r->rows - 2,
			     "[R] Retry Same Boss   [C] Change Class   [Q] Quit",
			     GG_COL_WHITE, 1);
	}
}

size_t gg_renderer_flush(struct gg_renderer *r)
{
	char *p = r->out_buf;
	char *end = r->out_buf + r->out_cap - 64;
	int y;
	int x;
	uint8_t cur_col = 255;
	uint8_t cur_bold = 255;
	size_t len;

	if (!r->out_buf)
		return 0;

	for (y = 0; y < r->rows && p < end; y++) {
		int n = snprintf(p, (size_t)(end - p), "\x1b[%d;1H", y + 1);
		if (n < 0)
			break;
		p += n;

		for (x = 0; x < r->cols && p < end; x++) {
			const struct gg_cell *c = &r->cells[y][x];
			if (c->color != cur_col || c->bold != cur_bold) {
				const char *seq = ansi_color_code(c->color,
								  c->bold);
				size_t slen = strlen(seq);
				if (p + slen < end) {
					memcpy(p, seq, slen);
					p += slen;
				}
				cur_col = c->color;
				cur_bold = c->bold;
			}
			*p++ = c->ch;
		}
	}

	{
		const char *reset = "\x1b[0m";
		size_t rlen = strlen(reset);
		if (p + rlen < end) {
			memcpy(p, reset, rlen);
			p += rlen;
		}
	}

	len = (size_t)(p - r->out_buf);
	gg_term_write_frame(r->out_buf, len);
	return len;
}
