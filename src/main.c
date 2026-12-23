#include "gg/gg.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_usage(const char *prog)
{
	printf("Good Game (gg) - 2D ASCII Souls-like Terminal Boss Rush\n\n"
	       "Usage: %s [options]\n\n"
	       "Options:\n"
	       "  -c, --class <name>  Select starting class (knight, rogue, pyromancer)\n"
	       "  -s, --seed <num>    Set deterministic procedural boss seed\n"
	       "  -p, --play          Skip class selection menu and enter arena\n"
	       "  -1, --single        Exit after a single boss encounter\n"
	       "  -h, --help          Show this help message\n\n"
	       "Controls:\n"
	       "  A/D or Arrows  Move left / right\n"
	       "  W or Up        Jump / Double Jump in mid-air\n"
	       "  S or Down      Crouch / bend down (duck high beams; fast-fall in air)\n"
	       "  Space or L     Dodge roll (ground) / Air-dash (mid-air)\n"
	       "  F, ; or 2xA/D  Dash burst (ground or mid-air)\n"
	       "  P or V         Timed parry / deflect\n"
	       "  J or Z         Fast attack (3-hit combo)\n"
	       "  K or X         Strong attack (ground) / Plunge slam (air)\n"
	       "  U or C         Long-range ballistic attack\n"
	       "  I or B         Class Power Art\n"
	       "  E or H         Drink healing flask\n"
	       "  Q              Quit\n",
	       prog);
}

static int parse_class(const char *arg, enum gg_class_id *out)
{
	if (strcmp(arg, "knight") == 0) {
		*out = GG_CLASS_KNIGHT;
		return 0;
	}
	if (strcmp(arg, "rogue") == 0) {
		*out = GG_CLASS_ROGUE;
		return 0;
	}
	if (strcmp(arg, "pyromancer") == 0 || strcmp(arg, "pyro") == 0) {
		*out = GG_CLASS_PYROMANCER;
		return 0;
	}
	return -1;
}

static int parse_seed(const char *arg, uint64_t *out)
{
	char *end = NULL;
	unsigned long long val;

	if (!arg || arg[0] == '\0' || arg[0] == '-')
		return -1;
	errno = 0;
	val = strtoull(arg, &end, 10);
	if (errno != 0 || !end || *end != '\0')
		return -1;
	*out = (uint64_t)val;
	return 0;
}

int main(int argc, char **argv)
{
	struct gg_config cfg;
	enum gg_outcome outcome;
	int i;

	gg_config_default(&cfg);

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-h") == 0 ||
		    strcmp(argv[i], "--help") == 0) {
			print_usage(argv[0]);
			return 0;
		} else if ((strcmp(argv[i], "-c") == 0 ||
			    strcmp(argv[i], "--class") == 0) &&
			   i + 1 < argc) {
			if (parse_class(argv[++i], &cfg.initial_class) != 0) {
				fprintf(stderr, "gg: unknown class '%s'\n",
					argv[i]);
				return 2;
			}
		} else if ((strcmp(argv[i], "-s") == 0 ||
			    strcmp(argv[i], "--seed") == 0) &&
			   i + 1 < argc) {
			if (parse_seed(argv[++i], &cfg.seed) != 0) {
				fprintf(stderr, "gg: invalid seed '%s'\n",
					argv[i]);
				return 2;
			}
			cfg.has_seed = 1;
		} else if (strcmp(argv[i], "-p") == 0 ||
			   strcmp(argv[i], "--play") == 0) {
			cfg.skip_menu = 1;
		} else if (strcmp(argv[i], "-1") == 0 ||
			   strcmp(argv[i], "--single") == 0) {
			cfg.single_fight = 1;
		} else {
			fprintf(stderr, "gg: unknown option '%s'\n", argv[i]);
			return 2;
		}
	}

	outcome = gg_run(&cfg);
	if (outcome == GG_OUTCOME_ERROR) {
		fprintf(stderr,
			"gg: failed to initialize interactive terminal\n");
		return 1;
	}
	if (cfg.single_fight && outcome != GG_OUTCOME_VICTORY)
		return 1;
	return 0;
}
