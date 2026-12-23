#include "gg/boss.h"

static const struct gg_boss_template g_boss_templates[GG_BTPL_COUNT] = {
	{
		GG_BTPL_WARDEN,
		"Warden",
		"Warden",
		270,
		7.0f, 5.0f,
		0.58f,
		GG_COL_GRAY,
		{
			{
				"Great Club Slam",
				GG_BMOVE_MELEE_SLAM,
				0.0f, 12.0f,
				34, 18, 5, 16, 7.5f, 0.0f
			},
			{
				"Crushing Sweep",
				GG_BMOVE_MELEE_SWEEP,
				0.0f, 14.0f,
				26, 15, 6, 13, 9.0f, 0.0f
			},
			{
				"Cathedral Leap",
				GG_BMOVE_LEAP_SLAM,
				13.0f, 34.0f,
				38, 16, 15, 17, 7.5f, 1.55f
			}
		},
		3
	},
	{
		GG_BTPL_BLADEMASTER,
		"Blademaster",
		"Blade",
		225,
		5.0f, 4.0f,
		0.92f,
		GG_COL_CYAN,
		{
			{
				"Piercing Lunge",
				GG_BMOVE_LUNGE,
				8.0f, 26.0f,
				24, 14, 9, 12, 6.0f, 2.25f
			},
			{
				"Hollow Crescent",
				GG_BMOVE_MELEE_SWEEP,
				0.0f, 12.0f,
				22, 13, 5, 10, 8.5f, 0.0f
			},
			{
				"Execution Strike",
				GG_BMOVE_MELEE_SLAM,
				0.0f, 10.0f,
				32, 16, 4, 13, 6.5f, 0.0f
			}
		},
		3
	},
	{
		GG_BTPL_PONTIFF,
		"Pontiff",
		"Pontiff",
		235,
		6.0f, 5.0f,
		0.62f,
		GG_COL_ORANGE,
		{
			{
				"Cinder Wave",
				GG_BMOVE_FLAME_WAVE,
				10.0f, 44.0f,
				24, 16, 5, 14, 0.0f, 1.65f
			},
			{
				"Ember Volley",
				GG_BMOVE_EMBER_VOLLEY,
				14.0f, 50.0f,
				18, 15, 6, 15, 0.0f, 1.85f
			},
			{
				"Blazing Nova",
				GG_BMOVE_NOVA,
				0.0f, 13.0f,
				30, 18, 6, 16, 11.0f, 0.0f
			}
		},
		3
	},
	{
		GG_BTPL_GARGOYLE,
		"Gargoyle",
		"Gargoyle",
		255,
		8.0f, 5.0f,
		0.75f,
		GG_COL_MAGENTA,
		{
			{
				"Belfry Dive",
				GG_BMOVE_LEAP_SLAM,
				12.0f, 36.0f,
				32, 15, 14, 15, 8.0f, 1.80f
			},
			{
				"Iron Tail Sweep",
				GG_BMOVE_MELEE_SWEEP,
				0.0f, 14.0f,
				24, 14, 6, 12, 9.5f, 0.0f
			},
			{
				"Quake Stomp",
				GG_BMOVE_FLAME_WAVE,
				6.0f, 36.0f,
				22, 16, 5, 14, 0.0f, 1.75f
			}
		},
		3
	}
};

static const struct gg_boss_modifier g_boss_modifiers[GG_BMOD_COUNT] = {
	{
		GG_BMOD_FRENZIED,
		"Frenzied",
		0.86f, 1.12f, 1.24f, 0.84f,
		GG_COL_BRIGHT_RED,
		0
	},
	{
		GG_BMOD_ARMORED,
		"Armored",
		1.26f, 1.05f, 0.84f, 1.14f,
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
		1.12f, 1.16f, 1.08f, 0.92f,
		GG_COL_MAGENTA,
		1
	},
	{
		GG_BMOD_RELENTLESS,
		"Relentless",
		1.04f, 1.02f, 1.16f, 0.88f,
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
