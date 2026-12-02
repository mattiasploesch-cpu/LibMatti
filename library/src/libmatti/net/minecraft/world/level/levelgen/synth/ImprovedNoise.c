#include "libmatti/net/minecraft/world/level/levelgen/synth/ImprovedNoise.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include <math.h>

// Java: SimplexNoise.GRADIENT - the 16 3D gradient vectors.
static const int GRADIENT[16][3] = {
    {1, 1, 0},   {-1, 1, 0},  {1, -1, 0},  {-1, -1, 0},
    {1, 0, 1},   {-1, 0, 1},  {1, 0, -1},  {-1, 0, -1},
    {0, 1, 1},   {0, -1, 1},  {0, 1, -1},  {0, -1, -1},
    {1, 1, 0},   {0, -1, 1},  {-1, 1, 0},  {0, -1, -1}};

// Java: SimplexNoise.dot(int[], double, double, double)
double LIBMATTI_MC_ImprovedNoise_GradDot(int hash, double x, double y, double z)
{
    const int *g = GRADIENT[hash & 15];
    return (double) g[0] * x + (double) g[1] * y + (double) g[2] * z;
}

// Java: private int p(int) = p[index & 255] & 255
static int perm(const LIBMATTI_MC_ImprovedNoise *noise, int index)
{
    return noise->p[index & 255] & 255;
}

// Java: ImprovedNoise(RandomSource)
void LIBMATTI_MC_ImprovedNoise_InitRandom(LIBMATTI_MC_ImprovedNoise *noise,
                                          LIBMATTI_MC_RandomSource *random)
{
    double xo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;
    double yo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;
    double zo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;
    LIBMATTI_MC_ImprovedNoise_Init(noise, random, xo, yo, zo);
}

void LIBMATTI_MC_ImprovedNoise_InitSource(LIBMATTI_MC_ImprovedNoise *noise,
                                          struct LIBMATTI_MC_XoroshiroRandomSource *random)
{
    noise->xo = LIBMATTI_MC_XoroshiroRandomSource_NextDouble(random) * 256.0;
    noise->yo = LIBMATTI_MC_XoroshiroRandomSource_NextDouble(random) * 256.0;
    noise->zo = LIBMATTI_MC_XoroshiroRandomSource_NextDouble(random) * 256.0;
    for (int i = 0; i < 256; i++)
        noise->p[i] = i;
    // Java: for (int k = 0; k < 256; k++) { int j = random.nextInt(256 - k);
    //     byte b0 = p[k]; p[k] = p[k + j]; p[k + j] = b0; }
    for (int k = 0; k < 256; k++) {
        int j = LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(random, 256 - k);
        int swap = noise->p[k];
        noise->p[k] = noise->p[k + j];
        noise->p[k + j] = swap;
    }
}

void LIBMATTI_MC_ImprovedNoise_Init(LIBMATTI_MC_ImprovedNoise *noise,
                                    LIBMATTI_MC_RandomSource *random,
                                    double xo, double yo, double zo)
{
    noise->xo = xo;
    noise->yo = yo;
    noise->zo = zo;
    for (int i = 0; i < 256; i++)
        noise->p[i] = i;
    for (int k = 0; k < 256; k++) {
        int j = LIBMATTI_MC_RandomSource_NextInt(random, 256 - k);
        int swap = noise->p[k];
        noise->p[k] = noise->p[k + j];
        noise->p[k + j] = swap;
    }
}

// Java: sampleAndLerp(...)
static double sample_and_lerp(const LIBMATTI_MC_ImprovedNoise *noise, int x,
                              int y, int z, double dx, double dy, double dz,
                              double dySmooth)
{
    int i = perm(noise, x);
    int j = perm(noise, x + 1);
    int k = perm(noise, i + y);
    int l = perm(noise, i + y + 1);
    int i1 = perm(noise, j + y);
    int j1 = perm(noise, j + y + 1);
    double d0 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, k + z), dx, dy, dz);
    double d1 =
        LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, i1 + z), dx - 1.0, dy, dz);
    double d2 =
        LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, l + z), dx, dy - 1.0, dz);
    double d3 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, j1 + z), dx - 1.0,
                                                  dy - 1.0, dz);
    double d4 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, k + z + 1), dx, dy,
                                                  dz - 1.0);
    double d5 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, i1 + z + 1),
                                                  dx - 1.0, dy, dz - 1.0);
    double d6 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, l + z + 1), dx,
                                                  dy - 1.0, dz - 1.0);
    double d7 = LIBMATTI_MC_ImprovedNoise_GradDot(perm(noise, j1 + z + 1),
                                                  dx - 1.0, dy - 1.0, dz - 1.0);
    double fx = LIBMATTI_MC_Mth_Smoothstep(dx);
    double fy = LIBMATTI_MC_Mth_Smoothstep(dySmooth);
    double fz = LIBMATTI_MC_Mth_Smoothstep(dz);
    return LIBMATTI_MC_Mth_Lerp3(fx, fy, fz, d0, d1, d2, d3, d4, d5, d6, d7);
}

double LIBMATTI_MC_ImprovedNoise_Noise(const LIBMATTI_MC_ImprovedNoise *noise,
                                       double x, double y, double z)
{
    return LIBMATTI_MC_ImprovedNoise_Noise5(noise, x, y, z, 0.0, 0.0);
}

double LIBMATTI_MC_ImprovedNoise_Noise5(const LIBMATTI_MC_ImprovedNoise *noise,
                                        double x, double y, double z,
                                        double yFade, double yScale)
{
    double px = x + noise->xo;
    double py = y + noise->yo;
    double pz = z + noise->zo;
    int ix = LIBMATTI_MC_Mth_FloorD(px);
    int iy = LIBMATTI_MC_Mth_FloorD(py);
    int iz = LIBMATTI_MC_Mth_FloorD(pz);
    double dx = px - (double) ix;
    double dy = py - (double) iy;
    double dz = pz - (double) iz;
    double fade;
    if (yFade != 0.0) {
        double limited = (yScale >= 0.0 && yScale < dy) ? yScale : dy;
        fade = LIBMATTI_MC_Mth_FloorD(limited / yFade + 1.0E-7F) * yFade;
    } else {
        fade = 0.0;
    }
    return sample_and_lerp(noise, ix, iy, iz, dx, dy - fade, dz, dy);
}
