#ifndef GG_H
#define GG_H

#include <stdint.h>
#include "gg/types.h"

struct gg_config {
	uint64_t seed;
	int has_seed;
	enum gg_class_id initial_class;
	int skip_menu;
	int single_fight;
};

void gg_config_default(struct gg_config *cfg);
enum gg_outcome gg_run(const struct gg_config *cfg);

#endif /* GG_H */
