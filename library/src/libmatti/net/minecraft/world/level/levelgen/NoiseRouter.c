#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouter.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouterData.h"

#include <stdlib.h>

#include <math.h>

// The vanilla parameter groups are octave stacks. Keeping the arrays here
// mirrors NoiseParameters' shape; NormalNoise owns the actual samplers.
static const int CONTINENTALNESS_OCTAVES[] = {1, 1, 2, 1, 2, 1, 1, 1, 1};
static const int EROSION_OCTAVES[] = {1, 1, 2, 2, 2, 1, 1, 1, 1};
static const int RIDGES_OCTAVES[] = {1, 2, 1, 1, 1};
static const int CLIMATE_OCTAVES[] = {1, 1, 1, 1};

static double normalized_factor(const int *amplitudes, int count)
{
    double sum = 0.0;
    for (int i = 0; i < count; i++)
        sum += fabs((double) amplitudes[i]);
    return sum > 0.0 ? 1.0 / (sum * sqrt(2.0)) : 1.0;
}

static void init_noise(LIBMATTI_MC_NormalNoise *noise, LIBMATTI_MC_RandomSource *parent, uint64_t salt,
                       int firstOctave, const int *amplitudes, int count)
{
    LIBMATTI_MC_RandomSource *fork = LIBMATTI_MC_RandomSource_Fork(parent, salt);
    LIBMATTI_MC_NormalNoise_Init(noise, fork, firstOctave, amplitudes, count,
                                 normalized_factor(amplitudes, count));
    LIBMATTI_MC_RandomSource_Free(fork);
}

void LIBMATTI_MC_NoiseRouter_InitDensityGraph(LIBMATTI_MC_NoiseRouter *router,
                                              int64_t seed)
{
    LIBMATTI_MC_NoiseRouterData_Overworld(router, seed);
}

void LIBMATTI_MC_NoiseRouter_Init(LIBMATTI_MC_NoiseRouter *router, int64_t seed)
{
    router->graphNoiseCount = 0;
    LIBMATTI_MC_RandomSource *random = LIBMATTI_MC_RandomSource_Create((uint64_t) seed);
    init_noise(&router->continentalness, random, 0x434F4E54ULL, -9, CONTINENTALNESS_OCTAVES,
               (int) (sizeof(CONTINENTALNESS_OCTAVES) / sizeof(CONTINENTALNESS_OCTAVES[0])));
    init_noise(&router->erosion, random, 0x45524F53ULL, -9, EROSION_OCTAVES,
               (int) (sizeof(EROSION_OCTAVES) / sizeof(EROSION_OCTAVES[0])));
    init_noise(&router->ridges, random, 0x52494447ULL, -7, RIDGES_OCTAVES,
               (int) (sizeof(RIDGES_OCTAVES) / sizeof(RIDGES_OCTAVES[0])));
    init_noise(&router->temperature, random, 0x54454D50ULL, -7, CLIMATE_OCTAVES,
               (int) (sizeof(CLIMATE_OCTAVES) / sizeof(CLIMATE_OCTAVES[0])));
    init_noise(&router->humidity, random, 0x48554D49ULL, -7, CLIMATE_OCTAVES,
               (int) (sizeof(CLIMATE_OCTAVES) / sizeof(CLIMATE_OCTAVES[0])));
    LIBMATTI_MC_RandomSource_Free(random);
    LIBMATTI_MC_NoiseRouter_InitDensityGraph(router, seed);
}

void LIBMATTI_MC_NoiseRouter_Free(LIBMATTI_MC_NoiseRouter *router)
{
    LIBMATTI_MC_DensityFunction *roots[15] = {
        router->barrierNoise,
        router->fluidLevelFloodednessNoise,
        router->fluidLevelSpreadNoise,
        router->lavaNoise,
        router->temperatureDensity,
        router->vegetation,
        router->continents,
        router->erosionDensity,
        router->depth,
        router->ridgesDensity,
        router->preliminarySurfaceLevel,
        router->finalDensity,
        router->veinToggle,
        router->veinRidged,
        router->veinGap,
    };
    LIBMATTI_MC_DensityFunction_FreeGraph(roots, 15);
    for (int i = 0; i < router->graphNoiseCount; i++) {
        LIBMATTI_MC_NormalNoise_Free(router->graphNoises[i]);
        free(router->graphNoises[i]);
        router->graphNoises[i] = NULL;
    }
    router->graphNoiseCount = 0;
    LIBMATTI_MC_NormalNoise_Free(&router->continentalness);
    LIBMATTI_MC_NormalNoise_Free(&router->erosion);
    LIBMATTI_MC_NormalNoise_Free(&router->ridges);
    LIBMATTI_MC_NormalNoise_Free(&router->temperature);
    LIBMATTI_MC_NormalNoise_Free(&router->humidity);
}

// Java: NoiseRouterData's overworld router feeds the climate noises through
// a shifted-noise density with xzScale = 0.25. NormalNoise already applies
// 2^firstOctave internally (-9 for continentalness/erosion, -7 for ridges),
// so passing 0.25 here gives the vanilla frequency. The old extra 8x/40x
// compensation divided the frequency again and made both the terrain and the
// biome climate almost constant over the whole spawn area.
#define CLIMATE_XZ_SCALE 0.25

double LIBMATTI_MC_NoiseRouter_Continentalness(const LIBMATTI_MC_NoiseRouter *router, double x, double z)
{
    return LIBMATTI_MC_NormalNoise_GetValue(&router->continentalness,
                                             x * CLIMATE_XZ_SCALE, 0.0,
                                             z * CLIMATE_XZ_SCALE);
}

double LIBMATTI_MC_NoiseRouter_Erosion(const LIBMATTI_MC_NoiseRouter *router, double x, double z)
{
    return LIBMATTI_MC_NormalNoise_GetValue(&router->erosion,
                                             x * CLIMATE_XZ_SCALE + 41.0, 0.0,
                                             z * CLIMATE_XZ_SCALE - 17.0);
}

double LIBMATTI_MC_NoiseRouter_Ridges(const LIBMATTI_MC_NoiseRouter *router, double x, double z)
{
    double value = LIBMATTI_MC_NormalNoise_GetValue(&router->ridges,
                                                    x * CLIMATE_XZ_SCALE - 23.0, 0.0,
                                                    z * CLIMATE_XZ_SCALE + 9.0);
    // Java's ridges density is 1 - abs(noise); mountains ride the crests.
    return 1.0 - fabs(value);
}
