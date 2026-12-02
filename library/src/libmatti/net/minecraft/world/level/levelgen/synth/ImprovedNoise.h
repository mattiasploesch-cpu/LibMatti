// Port of net.minecraft.world.level.levelgen.synth.ImprovedNoise.
//
// Java: 256-entry permutation table and Perlin gradient noise.  The port keeps
// the Java constructor's shuffle (for k = 0..255: swap p[k] with p[k+j]) and
// the exact noise()/noise(x,y,z,yFade,yScale) paths used by BlendedNoise.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_IMPROVEDNOISE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_IMPROVEDNOISE_H

#include "libmatti/net/minecraft/util/RandomSource.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_XoroshiroRandomSource;

// Java: public class ImprovedNoise
typedef struct LIBMATTI_MC_ImprovedNoise
{
    // Java: private final byte[] p = new byte[256]
    int p[256];
    // Java: public final double xo, yo, zo
    double xo;
    double yo;
    double zo;
} LIBMATTI_MC_ImprovedNoise;

// Java: public ImprovedNoise(RandomSource)
void LIBMATTI_MC_ImprovedNoise_InitRandom(LIBMATTI_MC_ImprovedNoise *noise,
                                          LIBMATTI_MC_RandomSource *random);
// Java: public ImprovedNoise(RandomSource) for the Xoroshiro worldgen source
void LIBMATTI_MC_ImprovedNoise_InitSource(LIBMATTI_MC_ImprovedNoise *noise,
                                          struct LIBMATTI_MC_XoroshiroRandomSource *random);
// Legacy constructor shape with explicit offsets (same shuffle).
void LIBMATTI_MC_ImprovedNoise_Init(LIBMATTI_MC_ImprovedNoise *noise,
                                    LIBMATTI_MC_RandomSource *random,
                                    double xo, double yo, double zo);

// Java: public double noise(double x, double y, double z)
double LIBMATTI_MC_ImprovedNoise_Noise(const LIBMATTI_MC_ImprovedNoise *noise,
                                       double x, double y, double z);

// Java: @Deprecated public double noise(x, y, z, yFade, yScale)
double LIBMATTI_MC_ImprovedNoise_Noise5(const LIBMATTI_MC_ImprovedNoise *noise,
                                        double x, double y, double z,
                                        double yFade, double yScale);

// Java: private static double gradDot(int, double, double, double)
double LIBMATTI_MC_ImprovedNoise_GradDot(int hash, double x, double y, double z);

#ifdef __cplusplus
}
#endif

#endif
