#include "libmatti/net/minecraft/util/RandomSource.h"

#include <stdlib.h>

// Java: RandomSource.create(long) -> new LegacyRandomSource(seed)
LIBMATTI_MC_RandomSource *LIBMATTI_MC_RandomSource_Create(uint64_t seed)
{
    LIBMATTI_MC_RandomSource *source = calloc(1, sizeof(*source));
    if (source == NULL)
        return NULL;
    LIBMATTI_JU_Random_SetSeed(&source->random, seed);
    return source;
}

void LIBMATTI_MC_RandomSource_Free(LIBMATTI_MC_RandomSource *source)
{
    free(source);
}

int LIBMATTI_MC_RandomSource_NextInt(LIBMATTI_MC_RandomSource *source, int bound)
{
    if (source == NULL || bound <= 0)
        return 0;
    return LIBMATTI_JU_Random_NextIntBound(&source->random, bound);
}

int LIBMATTI_MC_RandomSource_NextIntUnbounded(LIBMATTI_MC_RandomSource *source)
{
    return source != NULL ? LIBMATTI_JU_Random_NextInt(&source->random) : 0;
}

double LIBMATTI_MC_RandomSource_NextDouble(LIBMATTI_MC_RandomSource *source)
{
    return source != NULL ? LIBMATTI_JU_Random_NextDouble(&source->random) : 0.0;
}

float LIBMATTI_MC_RandomSource_NextFloat(LIBMATTI_MC_RandomSource *source)
{
    return source != NULL ? LIBMATTI_JU_Random_NextFloat(&source->random) : 0.0f;
}

// Java: RandomSource is a splittable source; the positional factories derive
// their streams from a seed hash. The splitmix finalizer gives the same useful
// property here: an independent, stable stream per salt.
uint64_t LIBMATTI_MC_RandomSource_GetSeed(const LIBMATTI_MC_RandomSource *source)
{
    return source != NULL ? source->random.seed : 0;
}

LIBMATTI_MC_RandomSource *LIBMATTI_MC_RandomSource_Fork(LIBMATTI_MC_RandomSource *source, uint64_t salt)
{
    uint64_t value = LIBMATTI_MC_RandomSource_GetSeed(source) ^ (salt + 0x9E3779B97F4A7C15ULL);
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    value ^= value >> 31;
    return LIBMATTI_MC_RandomSource_Create(value);
}
