#include "libmatti/net/minecraft/world/level/levelgen/RandomState.h"
#include <stdlib.h>

// Xorshift64* implementation (from Vigna 2014)
// Matches Java's Random.nextLong() behavior

LIBMATTI_MC_RandomState *LIBMATTI_MC_RandomState_create(uint64_t seed)
{
    LIBMATTI_MC_RandomState *rs = (LIBMATTI_MC_RandomState *)calloc(1, sizeof(*rs));
    if (!rs) {
        return NULL;
    }
    rs->seed = seed;
    rs->state = seed;
    return rs;
}

void LIBMATTI_MC_RandomState_free(LIBMATTI_MC_RandomState *rs)
{
    if (rs) {
        free(rs);
    }
}

// xorshift64* state transition
static inline uint64_t xorshift64star_next(LIBMATTI_MC_RandomState *rs)
{
    uint64_t x = rs->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rs->state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

uint64_t LIBMATTI_MC_RandomState_nextLong(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return 0;
    return xorshift64star_next(rs);
}

double LIBMATTI_MC_RandomState_nextDouble(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return 0.0;
    // Java's nextDouble() uses upper 53 bits of nextLong()
    return ((xorshift64star_next(rs) >> 11) * 1.1102230246251565e-16);
}

int LIBMATTI_MC_RandomState_nextInt(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return 0;
    return (int)(xorshift64star_next(rs) >> 32);
}

float LIBMATTI_MC_RandomState_nextFloat(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return 0.0f;
    // Java's nextFloat() uses upper 24 bits
    return ((xorshift64star_next(rs) >> 40) * 5.9604645e-8f);
}

int LIBMATTI_MC_RandomState_nextIntBound(LIBMATTI_MC_RandomState *rs, int bound)
{
    if (!rs || bound <= 0) return 0;
    // Java's nextInt(bound): take 31 bits and reduce modulo bound
    return (int)((xorshift64star_next(rs) >> 33) % (uint64_t)bound);
}

LIBMATTI_MC_RandomState *LIBMATTI_MC_RandomState_Fork(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return NULL;
    LIBMATTI_MC_RandomState *forked = (LIBMATTI_MC_RandomState *)calloc(1, sizeof(*forked));
    if (!forked) return NULL;
    forked->seed = rs->seed;
    forked->state = rs->state;
    // Advance original to maintain sequence
    xorshift64star_next(rs);
    return forked;
}

uint64_t LIBMATTI_MC_RandomState_GetSeed(LIBMATTI_MC_RandomState *rs)
{
    if (!rs) return 0;
    return rs->seed;
}

void LIBMATTI_MC_RandomState_SetSeed(LIBMATTI_MC_RandomState *rs, uint64_t seed)
{
    if (!rs) return;
    rs->seed = seed;
    rs->state = seed;
}