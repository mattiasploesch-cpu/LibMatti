// Port of net.minecraft.util.RandomSource.
//
// Java: public interface RandomSource - the worldgen-facing random surface.
// The port keeps the interface's concrete implementation (LegacyRandomSource,
// backed by java.util.Random) behind the same name.

#ifndef MATTICRAFT_MC_UTIL_RANDOMSOURCE_H
#define MATTICRAFT_MC_UTIL_RANDOMSOURCE_H

#include "libmatti/java/util/Random.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public interface RandomSource
typedef struct LIBMATTI_MC_RandomSource
{
    // Java: LegacyRandomSource.random (a java.util.Random)
    LIBMATTI_JU_Random random;
} LIBMATTI_MC_RandomSource;

// Java: RandomSource.create(long) - LegacyRandomSource(seed)
LIBMATTI_MC_RandomSource *LIBMATTI_MC_RandomSource_Create(uint64_t seed);
void LIBMATTI_MC_RandomSource_Free(LIBMATTI_MC_RandomSource *source);

// Java: public int nextInt(int bound) / nextInt()
int LIBMATTI_MC_RandomSource_NextInt(LIBMATTI_MC_RandomSource *source, int bound);
int LIBMATTI_MC_RandomSource_NextIntUnbounded(LIBMATTI_MC_RandomSource *source);
// Java: public double nextDouble() / nextFloat()
double LIBMATTI_MC_RandomSource_NextDouble(LIBMATTI_MC_RandomSource *source);
float LIBMATTI_MC_RandomSource_NextFloat(LIBMATTI_MC_RandomSource *source);

// Java: RandomSource.fromHashOf(...) / the positional factory's fork. The port
// exposes the same deterministic split as a seed mix, so a world's noises are
// independent but remain reproducible from the world seed.
LIBMATTI_MC_RandomSource *LIBMATTI_MC_RandomSource_Fork(LIBMATTI_MC_RandomSource *source, uint64_t salt);
uint64_t LIBMATTI_MC_RandomSource_GetSeed(const LIBMATTI_MC_RandomSource *source);

#ifdef __cplusplus
}
#endif

#endif
