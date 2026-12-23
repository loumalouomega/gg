#include "gg/boss.h"

static const char *g_intro_quotes[] = {
	"Your end is here.",
	"Kneel before the ash.",
	"Another hollow dares the fog?",
	"Steel yourself, little spark.",
	"None leave this sanctum whole.",
	"Let the cinders judge you.",
	"Your flame flickers already.",
	"Step forth and be broken.",
	"The fog claims all who enter.",
	"Witness the weight of ruin.",
	"Turn back, or turn to dust.",
	"I have felled greater than you."
};

static const char *g_phase2_quotes[] = {
	"Enough! Burn to ash!",
	"Now face my true wrath!",
	"The abyss awakens!",
	"No mercy remains!",
	"Let the sanctum shatter!",
	"You dare push me this far?!"
};

static const struct gg_boss_template g_boss_templates[GG_BTPL_COUNT] = {
	{
		GG_BTPL_WARDEN,
		"Warden",
		"Warden",
		285, 105, 1,
		11.0f, 8.0f,
		0.56f,
		GG_COL_GRAY,
		{
			{
				"Great Club Slam",
				"CRUSH",
				GG_BMOVE_MELEE_SLAM,
				GG_COL_BRIGHT_RED,
				0.0f, 14.0f,
				34, 18, 5, 16, 8.5f, 0.0f
			},
			{
				"Crushing Sweep",
				"SWEEP",
				GG_BMOVE_MELEE_SWEEP,
				GG_COL_BRIGHT_YELLOW,
				0.0f, 16.0f,
				26, 16, 6, 13, 10.0f, 0.0f
			},
			{
				"Cathedral Leap",
				"LEAP",
				GG_BMOVE_LEAP_SLAM,
				GG_COL_BRIGHT_RED,
				14.0f, 38.0f,
				36, 18, 15, 17, 8.5f, 1.60f
			},
			{
				"Earthshatter Quake",
				"QUAKE",
				GG_BMOVE_EARTHSHATTER,
				GG_COL_ORANGE,
				8.0f, 52.0f,
				26, 22, 6, 18, 0.0f, 1.85f
			},
			{
				"Ruined Skyfall",
				"SKYFALL",
				GG_BMOVE_METEOR_RAIN,
				GG_COL_MAGENTA,
				14.0f, 62.0f,
				28, 25, 8, 18, 0.0f, 0.0f
			}
		},
		5
	},
	{
		GG_BTPL_BLADEMASTER,
		"Blademaster",
		"Blade",
		240, 76, 0,
		9.0f, 7.0f,
		0.92f,
		GG_COL_CYAN,
		{
			{
				"Piercing Lunge",
				"LUNGE",
				GG_BMOVE_LUNGE,
				GG_COL_CYAN,
				9.0f, 30.0f,
				24, 15, 9, 12, 7.0f, 2.35f
			},
			{
				"Hollow Crescent",
				"SWEEP",
				GG_BMOVE_MELEE_SWEEP,
				GG_COL_BRIGHT_YELLOW,
				0.0f, 14.0f,
				22, 14, 5, 10, 9.5f, 0.0f
			},
			{
				"Execution Strike",
				"CRUSH",
				GG_BMOVE_MELEE_SLAM,
				GG_COL_BRIGHT_RED,
				0.0f, 12.0f,
				32, 17, 4, 13, 7.5f, 0.0f
			},
			{
				"Horizon Razor Beam",
				"BEAM",
				GG_BMOVE_SCREEN_BEAM,
				GG_COL_CYAN,
				14.0f, 60.0f,
				28, 23, 8, 16, 56.0f, 0.0f
			},
			{
				"Blade Tempest",
				"NOVA",
				GG_BMOVE_NOVA,
				GG_COL_BRIGHT_YELLOW,
				0.0f, 15.0f,
				28, 19, 6, 15, 14.0f, 0.0f
			}
		},
		5
	},
	{
		GG_BTPL_PONTIFF,
		"Pontiff",
		"Pontiff",
		250, 82, 0,
		10.0f, 8.0f,
		0.62f,
		GG_COL_ORANGE,
		{
			{
				"Cinder Wave",
				"WAVE",
				GG_BMOVE_FLAME_WAVE,
				GG_COL_ORANGE,
				10.0f, 48.0f,
				24, 17, 5, 14, 0.0f, 1.70f
			},
			{
				"Ember Volley",
				"VOLLEY",
				GG_BMOVE_EMBER_VOLLEY,
				GG_COL_MAGENTA,
				14.0f, 56.0f,
				18, 16, 6, 15, 0.0f, 1.90f
			},
			{
				"Blazing Nova",
				"NOVA",
				GG_BMOVE_NOVA,
				GG_COL_BRIGHT_YELLOW,
				0.0f, 15.0f,
				30, 19, 6, 16, 15.0f, 0.0f
			},
			{
				"Ashen Skyfall",
				"SKYFALL",
				GG_BMOVE_METEOR_RAIN,
				GG_COL_MAGENTA,
				12.0f, 64.0f,
				26, 24, 8, 18, 0.0f, 0.0f
			},
			{
				"Cataclysm Beam",
				"BEAM",
				GG_BMOVE_SCREEN_BEAM,
				GG_COL_CYAN,
				14.0f, 62.0f,
				30, 24, 9, 17, 58.0f, 0.0f
			}
		},
		5
	},
	{
		GG_BTPL_GARGOYLE,
		"Gargoyle",
		"Gargoyle",
		270, 96, 1,
		12.0f, 8.0f,
		0.74f,
		GG_COL_MAGENTA,
		{
			{
				"Belfry Dive",
				"LEAP",
				GG_BMOVE_LEAP_SLAM,
				GG_COL_BRIGHT_RED,
				12.0f, 40.0f,
				32, 17, 14, 15, 9.0f, 1.85f
			},
			{
				"Iron Tail Sweep",
				"SWEEP",
				GG_BMOVE_MELEE_SWEEP,
				GG_COL_BRIGHT_YELLOW,
				0.0f, 16.0f,
				24, 15, 6, 12, 10.5f, 0.0f
			},
			{
				"Quake Stomp",
				"QUAKE",
				GG_BMOVE_EARTHSHATTER,
				GG_COL_ORANGE,
				6.0f, 52.0f,
				24, 21, 6, 16, 0.0f, 1.80f
			},
			{
				"Shard Volley",
				"VOLLEY",
				GG_BMOVE_EMBER_VOLLEY,
				GG_COL_MAGENTA,
				14.0f, 54.0f,
				18, 16, 6, 14, 0.0f, 1.95f
			},
			{
				"Spire Skyfall",
				"SKYFALL",
				GG_BMOVE_METEOR_RAIN,
				GG_COL_MAGENTA,
				12.0f, 62.0f,
				26, 24, 8, 17, 0.0f, 0.0f
			}
		},
		5
	}
};

static const struct gg_boss_modifier g_boss_modifiers[GG_BMOD_COUNT] = {
	{
		GG_BMOD_FRENZIED,
		"Frenzied",
		0.86f, 1.12f, 1.24f, 0.86f,
		GG_COL_BRIGHT_RED,
		0
	},
	{
		GG_BMOD_ARMORED,
		"Armored",
		1.26f, 1.05f, 0.84f, 1.12f,
		GG_COL_WHITE,
		0
	},
	{
		GG_BMOD_ASHEN,
		"Ashen",
		1.00f, 1.08f, 1.04f, 0.96f,
		GG_COL_ORANGE,
		1
	},
	{
		GG_BMOD_ABYSSAL,
		"Abyssal",
		1.12f, 1.16f, 1.08f, 0.94f,
		GG_COL_MAGENTA,
		1
	},
	{
		GG_BMOD_RELENTLESS,
		"Relentless",
		1.04f, 1.02f, 1.16f, 0.90f,
		GG_COL_BRIGHT_YELLOW,
		0
	}
};

const struct gg_boss_template *gg_boss_template_get(enum gg_boss_template_id id)
{
	if (id < 0 || id >= GG_BTPL_COUNT)
		id = GG_BTPL_WARDEN;
	return &g_boss_templates[id];
}

const struct gg_boss_modifier *gg_boss_modifier_get(enum gg_boss_mod_id id)
{
	if (id < 0 || id >= GG_BMOD_COUNT)
		id = GG_BMOD_ASHEN;
	return &g_boss_modifiers[id];
}

const char *gg_boss_random_intro_quote(struct gg_rng *rng)
{
	uint32_t count = (uint32_t)(sizeof(g_intro_quotes) /
				    sizeof(g_intro_quotes[0]));
	return g_intro_quotes[gg_rng_range(rng, 0, count - 1)];
}

const char *gg_boss_random_phase2_quote(struct gg_rng *rng)
{
	uint32_t count = (uint32_t)(sizeof(g_phase2_quotes) /
				    sizeof(g_phase2_quotes[0]));
	return g_phase2_quotes[gg_rng_range(rng, 0, count - 1)];
}
