// Port of net.minecraft.world.level.levelgen.synth.SimplexNoise.

#include "libmatti/net/minecraft/world/level/levelgen/synth/SimplexNoise.h"

#include "libmatti/net/minecraft/util/Mth.h"

#include <math.h>

// Java: protected static final int[][] GRADIENT
static const int GRADIENT[16][3] = {
    {1, 1, 0},   {-1, 1, 0},  {1, -1, 0},  {-1, -1, 0},
    {1, 0, 1},   {-1, 0, 1},  {1, 0, -1},  {-1, 0, -1},
    {0, 1, 1},   {0, -1, 1},  {0, 1, -1},  {0, -1, -1},
    {1, 1, 0},   {0, -1, 1},  {-1, 1, 0},  {0, -1, -1},
};

static const double SQRT_3 = 1.7320508075688772;
static const double F2 = 0.5 * (1.7320508075688772 - 1.0);
static const double G2 = (3.0 - 1.7320508075688772) / 6.0;

// Java: private int p(int)
static int p_lookup(const LIBMATTI_MC_SimplexNoise *self, int index)
{
    return self->p[index & 0xFF];
}

// Java: protected static double dot(int[] g, double x, double y, double z)
static double dot_gradient(int gradient, double x, double y, double z)
{
    return (double)GRADIENT[gradient][0] * x + (double)GRADIENT[gradient][1] * y +
           (double)GRADIENT[gradient][2] * z;
}

// Java: private double getCornerNoise3D(int, double, double, double, double)
static double corner_noise3d(int gradient, double x, double y, double z,
                             double decay)
{
    double d1 = decay - x * x - y * y - z * z;
    if (d1 < 0.0)
    {
        return 0.0;
    }
    d1 *= d1;
    return d1 * d1 * dot_gradient(gradient, x, y, z);
}

void LIBMATTI_MC_SimplexNoise_Init(LIBMATTI_MC_SimplexNoise *self,
                                   LIBMATTI_MC_RandomSource *random)
{
    if (!self || !random)
    {
        return;
    }

    // Java: this.xo = random.nextDouble() * 256.0 (and yo/zo)
    self->xo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;
    self->yo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;
    self->zo = LIBMATTI_MC_RandomSource_NextDouble(random) * 256.0;

    for (int i = 0; i < 256; i++)
    {
        self->p[i] = i;
    }

    for (int l = 0; l < 256; l++)
    {
        int j = LIBMATTI_MC_RandomSource_NextInt(random, 256 - l);
        int k = self->p[l];
        self->p[l] = self->p[j + l];
        self->p[j + l] = k;
    }
}

double LIBMATTI_MC_SimplexNoise_GetValue2D(const LIBMATTI_MC_SimplexNoise *self,
                                           double x, double y)
{
    if (!self)
    {
        return 0.0;
    }

    double d0 = (x + y) * F2;
    int i = LIBMATTI_MC_Mth_FloorD(x + d0);
    int j = LIBMATTI_MC_Mth_FloorD(y + d0);
    double d1 = (double)(i + j) * G2;
    double d2 = (double)i - d1;
    double d3 = (double)j - d1;
    double d4 = x - d2;
    double d5 = y - d3;
    int k;
    int l;
    if (d4 > d5)
    {
        k = 1;
        l = 0;
    }
    else
    {
        k = 0;
        l = 1;
    }

    double d6 = d4 - (double)k + G2;
    double d7 = d5 - (double)l + G2;
    double d8 = d4 - 1.0 + 2.0 * G2;
    double d9 = d5 - 1.0 + 2.0 * G2;
    int i1 = i & 0xFF;
    int j1 = j & 0xFF;
    int k1 = p_lookup(self, i1 + p_lookup(self, j1)) % 12;
    int l1 = p_lookup(self, i1 + k + p_lookup(self, j1 + l)) % 12;
    int i2 = p_lookup(self, i1 + 1 + p_lookup(self, j1 + 1)) % 12;
    double d10 = corner_noise3d(k1, d4, d5, 0.0, 0.5);
    double d11 = corner_noise3d(l1, d6, d7, 0.0, 0.5);
    double d12 = corner_noise3d(i2, d8, d9, 0.0, 0.5);
    return 70.0 * (d10 + d11 + d12);
}

double LIBMATTI_MC_SimplexNoise_GetValue3D(const LIBMATTI_MC_SimplexNoise *self,
                                           double x, double y, double z)
{
    if (!self)
    {
        return 0.0;
    }

    double d1 = (x + y + z) * 0.3333333333333333;
    int i = LIBMATTI_MC_Mth_FloorD(x + d1);
    int j = LIBMATTI_MC_Mth_FloorD(y + d1);
    int k = LIBMATTI_MC_Mth_FloorD(z + d1);
    double d3 = (double)(i + j + k) * 0.16666666666666666;
    double d4 = (double)i - d3;
    double d5 = (double)j - d3;
    double d6 = (double)k - d3;
    double d7 = x - d4;
    double d8 = y - d5;
    double d9 = z - d6;
    int l;
    int i1;
    int j1;
    int k1;
    int l1;
    int i2;
    if (d7 >= d8)
    {
        if (d8 >= d9)
        {
            l = 1;
            i1 = 0;
            j1 = 0;
            k1 = 1;
            l1 = 1;
            i2 = 0;
        }
        else if (d7 >= d9)
        {
            l = 1;
            i1 = 0;
            j1 = 0;
            k1 = 1;
            l1 = 0;
            i2 = 1;
        }
        else
        {
            l = 0;
            i1 = 0;
            j1 = 1;
            k1 = 1;
            l1 = 0;
            i2 = 1;
        }
    }
    else if (d8 < d9)
    {
        l = 0;
        i1 = 0;
        j1 = 1;
        k1 = 0;
        l1 = 1;
        i2 = 1;
    }
    else if (d7 < d9)
    {
        l = 0;
        i1 = 1;
        j1 = 0;
        k1 = 0;
        l1 = 1;
        i2 = 1;
    }
    else
    {
        l = 0;
        i1 = 1;
        j1 = 0;
        k1 = 1;
        l1 = 1;
        i2 = 0;
    }

    double d10 = d7 - (double)l + 0.16666666666666666;
    double d11 = d8 - (double)i1 + 0.16666666666666666;
    double d12 = d9 - (double)j1 + 0.16666666666666666;
    double d13 = d7 - (double)k1 + 0.3333333333333333;
    double d14 = d8 - (double)l1 + 0.3333333333333333;
    double d15 = d9 - (double)i2 + 0.3333333333333333;
    double d16 = d7 - 1.0 + 0.5;
    double d17 = d8 - 1.0 + 0.5;
    double d18 = d9 - 1.0 + 0.5;
    int j2 = i & 0xFF;
    int k2 = j & 0xFF;
    int l2 = k & 0xFF;
    int i3 = p_lookup(self, j2 + p_lookup(self, k2 + p_lookup(self, l2))) % 12;
    int j3 = p_lookup(self, j2 + l + p_lookup(self, k2 + i1 + p_lookup(self, l2 + j1))) % 12;
    int k3 = p_lookup(self, j2 + k1 + p_lookup(self, k2 + l1 + p_lookup(self, l2 + i2))) % 12;
    int l3 = p_lookup(self, j2 + 1 + p_lookup(self, k2 + 1 + p_lookup(self, l2 + 1))) % 12;
    double d19 = corner_noise3d(i3, d7, d8, d9, 0.6);
    double d20 = corner_noise3d(j3, d10, d11, d12, 0.6);
    double d21 = corner_noise3d(k3, d13, d14, d15, 0.6);
    double d22 = corner_noise3d(l3, d16, d17, d18, 0.6);
    return 32.0 * (d19 + d20 + d21 + d22);
}
