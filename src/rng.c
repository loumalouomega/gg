#include "gg/rng.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <time.h>
#endif

void gg_rng_seed(struct gg_rng *rng, uint64_t seed)
{
	/* SplitMix64 mixing avoids poor initial zero/small states */
	uint64_t z = seed + UINT64_C(0x9e3779b97f4a7c15);

	z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
	z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
	z = z ^ (z >> 31);
	rng->state = z ? z : UINT64_C(0x2545f4914f6cdd1d);
}

uint64_t gg_rng_next(struct gg_rng *rng)
{
	uint64_t x = rng->state;

	x ^= x >> 12;
	x ^= x << 25;
	x ^= x >> 27;
	rng->state = x;
	return x * UINT64_C(0x2545f4914f6cdd1d);
}

uint32_t gg_rng_range(struct gg_rng *rng, uint32_t min_val, uint32_t max_val)
{
	uint32_t span;

	if (max_val <= min_val)
		return min_val;
	span = max_val - min_val + 1U;
	return min_val + (uint32_t)(gg_rng_next(rng) % (uint64_t)span);
}

float gg_rng_float(struct gg_rng *rng)
{
	return (float)(gg_rng_next(rng) >> 40) / 16777216.0f;
}

uint64_t gg_rng_time_seed(void)
{
#ifdef _WIN32
	FILETIME ft;
	uint64_t ticks;

	GetSystemTimeAsFileTime(&ft);
	ticks = ((uint64_t)ft.dwHighDateTime << 32) |
		(uint64_t)ft.dwLowDateTime;
	return ticks ^ (uint64_t)GetTickCount();
#else
	struct timespec ts;

	if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
		return ((uint64_t)ts.tv_sec << 20) ^ (uint64_t)ts.tv_nsec;
	}
	return (uint64_t)time(NULL);
#endif
}
