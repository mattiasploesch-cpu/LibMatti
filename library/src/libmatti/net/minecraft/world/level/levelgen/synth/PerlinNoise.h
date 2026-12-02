// Port of net.minecraft.world.level.levelgen.synth.PerlinNoise.
//
// Java: PerlinNoise - an octave stack of ImprovedNoise samplers with the
// lowest-frequency input/value factors and wrap() applied per sample.  Both
// the modern (positional, "octave_N" hashed) and the deprecated legacy
// construction paths are ported because BlendedNoise uses the legacy path.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_PERLINNOISE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_PERLINNOISE_H

#include "libmatti/net/minecraft/world/level/levelgen/synth/ImprovedNoise.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_XoroshiroRandomSource;

// Java: private static final int ROUND_OFF = 33554432
#define LIBMATTI_MC_PERLINNOISE_ROUND_OFF 3.3554432E7

typedef struct LIBMATTI_MC_PerlinNoise
{
    LIBMATTI_MC_ImprovedNoise **noiseLevels; // Java: ImprovedNoise[]
    double *amplitudes;                      // Java: DoubleList
    int levelCount;
    int firstOctave;
    double lowestFreqInputFactor;
    double lowestFreqValueFactor;
    double maxValue;                         // Java: maxValue()
} LIBMATTI_MC_PerlinNoise;

// Java: PerlinNoise(RandomSource, Pair<Integer, DoubleList>, boolean)
// modern = true uses random.forkPositional() and fromHashOf("octave_N");
// modern = false is createLegacyForBlendedNoise's shared/skipped stream.
void LIBMATTI_MC_PerlinNoise_InitExact(LIBMATTI_MC_PerlinNoise *noise,
                                       struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                       int firstOctave, const double *amplitudes,
                                       int count, int modern);

// Legacy C entry point: converts the int amplitudes and uses the legacy path
// with the existing RandomSource port.
void LIBMATTI_MC_PerlinNoise_Init(LIBMATTI_MC_PerlinNoise *noise,
                                  LIBMATTI_MC_RandomSource *random,
                                  int firstOctave, const int *amplitudes,
                                  int count);
void LIBMATTI_MC_PerlinNoise_Free(LIBMATTI_MC_PerlinNoise *noise);

// Java: public double getValue(double x, double y, double z)
double LIBMATTI_MC_PerlinNoise_GetValue(const LIBMATTI_MC_PerlinNoise *noise,
                                        double x, double y, double z);
// Java: deprecated getValue(x, y, z, yFade, yScale, useOrigin)
double LIBMATTI_MC_PerlinNoise_GetValue5(const LIBMATTI_MC_PerlinNoise *noise,
                                         double x, double y, double z,
                                         double yFade, double yScale,
                                         int useOrigin);
// Java: public double maxValue()
double LIBMATTI_MC_PerlinNoise_MaxValue(const LIBMATTI_MC_PerlinNoise *noise);
// Java: public double maxBrokenValue(double)
double LIBMATTI_MC_PerlinNoise_MaxBrokenValue(const LIBMATTI_MC_PerlinNoise *noise,
                                              double value);
// Java: public @Nullable ImprovedNoise getOctaveNoise(int)
LIBMATTI_MC_ImprovedNoise *LIBMATTI_MC_PerlinNoise_GetOctaveNoise(
    LIBMATTI_MC_PerlinNoise *noise, int index);
// Java: public static double wrap(double)
double LIBMATTI_MC_PerlinNoise_Wrap(double value);

#ifdef __cplusplus
}
#endif

#endif
