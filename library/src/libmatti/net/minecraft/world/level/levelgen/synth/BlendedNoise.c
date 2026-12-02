#include "libmatti/net/minecraft/world/level/levelgen/synth/BlendedNoise.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include <stdlib.h>

static void create_legacy_perlin(LIBMATTI_MC_PerlinNoise *noise,
                                 struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                 int from, int to)
{
    int count = to - from + 1;
    double *amplitudes = (double *)malloc(sizeof(double) * (size_t) count);
    if (amplitudes == NULL)
        return;
    for (int i = 0; i < count; i++)
        amplitudes[i] = 1.0;
    LIBMATTI_MC_PerlinNoise_InitExact(noise, random, from, amplitudes, count, 0);
    free(amplitudes);
}

void LIBMATTI_MC_BlendedNoise_Init(LIBMATTI_MC_BlendedNoise *self,
                                   struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                   double xzScale, double yScale,
                                   double xzFactor, double yFactor,
                                   double smearScaleMultiplier)
{
    self->xzScale = xzScale;
    self->yScale = yScale;
    self->xzFactor = xzFactor;
    self->yFactor = yFactor;
    self->smearScaleMultiplier = smearScaleMultiplier;
    self->xzMultiplier = 684.412 * xzScale;
    self->yMultiplier = 684.412 * yScale;
    create_legacy_perlin(&self->minLimitNoise, random, -15, 0);
    create_legacy_perlin(&self->maxLimitNoise, random, -15, 0);
    create_legacy_perlin(&self->mainNoise, random, -7, 0);
    self->maxValue =
        LIBMATTI_MC_PerlinNoise_MaxBrokenValue(&self->minLimitNoise,
                                               self->yMultiplier);
}

void LIBMATTI_MC_BlendedNoise_Free(LIBMATTI_MC_BlendedNoise *self)
{
    LIBMATTI_MC_PerlinNoise_Free(&self->minLimitNoise);
    LIBMATTI_MC_PerlinNoise_Free(&self->maxLimitNoise);
    LIBMATTI_MC_PerlinNoise_Free(&self->mainNoise);
}

double LIBMATTI_MC_BlendedNoise_Compute(const LIBMATTI_MC_BlendedNoise *self,
                                        int blockX, int blockY, int blockZ)
{
    double x = (double) blockX * self->xzMultiplier;
    double y = (double) blockY * self->yMultiplier;
    double z = (double) blockZ * self->xzMultiplier;
    double xMain = x / self->xzFactor;
    double yMain = y / self->yFactor;
    double zMain = z / self->xzFactor;
    double smear = self->yMultiplier * self->smearScaleMultiplier;
    double smearMain = smear / self->yFactor;
    double minLimit = 0.0;
    double maxLimit = 0.0;
    double main = 0.0;
    double scale = 1.0;

    for (int i = 0; i < 8; i++) {
        LIBMATTI_MC_ImprovedNoise *level =
            LIBMATTI_MC_PerlinNoise_GetOctaveNoise(
                (LIBMATTI_MC_PerlinNoise *) &self->mainNoise, i);
        if (level != NULL)
            main += LIBMATTI_MC_ImprovedNoise_Noise5(
                        level, LIBMATTI_MC_PerlinNoise_Wrap(xMain * scale),
                        LIBMATTI_MC_PerlinNoise_Wrap(yMain * scale),
                        LIBMATTI_MC_PerlinNoise_Wrap(zMain * scale),
                        smearMain * scale, yMain * scale) /
                    scale;
        scale /= 2.0;
    }

    double alpha = (main / 10.0 + 1.0) / 2.0;
    int upper = alpha >= 1.0;
    int lower = alpha <= 0.0;
    scale = 1.0;
    for (int j = 0; j < 16; j++) {
        double sx = LIBMATTI_MC_PerlinNoise_Wrap(x * scale);
        double sy = LIBMATTI_MC_PerlinNoise_Wrap(y * scale);
        double sz = LIBMATTI_MC_PerlinNoise_Wrap(z * scale);
        double fade = smear * scale;
        if (!upper) {
            LIBMATTI_MC_ImprovedNoise *level =
                LIBMATTI_MC_PerlinNoise_GetOctaveNoise(
                    (LIBMATTI_MC_PerlinNoise *) &self->minLimitNoise, j);
            if (level != NULL)
                minLimit += LIBMATTI_MC_ImprovedNoise_Noise5(
                                level, sx, sy, sz, fade, y * scale) /
                            scale;
        }
        if (!lower) {
            LIBMATTI_MC_ImprovedNoise *level =
                LIBMATTI_MC_PerlinNoise_GetOctaveNoise(
                    (LIBMATTI_MC_PerlinNoise *) &self->maxLimitNoise, j);
            if (level != NULL)
                maxLimit += LIBMATTI_MC_ImprovedNoise_Noise5(
                                level, sx, sy, sz, fade, y * scale) /
                            scale;
        }
        scale /= 2.0;
    }
    return LIBMATTI_MC_Mth_ClampedLerp(alpha, minLimit / 512.0,
                                       maxLimit / 512.0) /
           128.0;
}

double LIBMATTI_MC_BlendedNoise_MaxValue(const LIBMATTI_MC_BlendedNoise *self)
{
    return self->maxValue;
}
