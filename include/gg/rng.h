#ifndef GG_RNG_H
#define GG_RNG_H

#include <stdint.h>

struct gg_rng {
	uint64_t state;
};

void gg_rng_seed(struct gg_rng *rng, uint64_t seed);
uint64_t gg_rng_next(struct gg_rng *rng);
uint32_t gg_rng_range(struct gg_rng *rng, uint32_t min_val, uint32_t max_val);
float gg_rng_float(struct gg_rng *rng);
uint64_t gg_rng_time_seed(void);

#endif /* GG_RNG_H */
