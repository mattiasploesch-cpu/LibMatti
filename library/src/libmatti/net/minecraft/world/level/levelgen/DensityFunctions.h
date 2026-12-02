// Port of net.minecraft.world.level.levelgen.DensityFunctions.
//
// Java: public final class DensityFunctions - factory methods that build the
// density function graph used by worldgen.
//
// The record structs themselves are declared in DensityFunction.h (single
// source of truth); this header only exposes the Java factory methods.  All
// factories return an allocated struct and the caller must free it with
// LIBMATTI_MC_DensityFunctions_Free().
//
// --- Factory methods (allocation: caller must Free) ---
//
// LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_zero(void);
// LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_constant(double value);
// ... add/mul/min/max/clamp/abs/square/cube/halfNegative/quarterNegative/
//     invert/squeeze/noise/shiftedNoise/shiftedNoise2d/rangeChoice/
//     yClampedGradient/lerp/lerpConstant/blendAlpha/blendOffset/blendDensity/
//     interpolated/flatCache/cache2d/cacheOnce/cacheAllInCell/
//     weirdScaledSampler/endIslands/findTopSurface/mapFromUnitTo/holderHolder

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITYFUNCTIONS_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITYFUNCTIONS_H

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"

#include <stdbool.h>
#include <stdint.h>

struct LIBMATTI_MC_CubicSpline;
#include <stdint.h>

struct LIBMATTI_MC_NormalNoise;
struct LIBMATTI_MC_BlendedNoise;

#ifdef __cplusplus
extern "C" {
#endif

// Java: public static DensityFunction zero()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_zero(void);

// Java: public static DensityFunction constant(double value)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_constant(double value);

// Java: public static DensityFunction add(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_add(LIBMATTI_MC_DensityFunction *a, LIBMATTI_MC_DensityFunction *b);

// Java: public static DensityFunction mul(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_mul(LIBMATTI_MC_DensityFunction *a, LIBMATTI_MC_DensityFunction *b);

// Java: public static DensityFunction min(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_min(LIBMATTI_MC_DensityFunction *a, LIBMATTI_MC_DensityFunction *b);

// Java: public static DensityFunction max(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_max(LIBMATTI_MC_DensityFunction *a, LIBMATTI_MC_DensityFunction *b);

// Java: public static DensityFunction clamp(DensityFunction input, double min, double max)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_clamp(LIBMATTI_MC_DensityFunction *input, double min, double max);

// Java: public static DensityFunction abs(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_abs(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction square(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_square(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction cube(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cube(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction halfNegative(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_halfNegative(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction quarterNegative(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_quarterNegative(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction invert(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_invert(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction squeeze(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_squeeze(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction noise(NoiseHolder noise, double xzScale, double yScale)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_noise(LIBMATTI_MC_DensityFunction_NoiseHolder noise, double xzScale, double yScale);

// Java: public static DensityFunction shiftedNoise(shiftX, shiftY, shiftZ, xzScale, yScale, noise)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftedNoise(LIBMATTI_MC_DensityFunction *shiftX,
                                                                      LIBMATTI_MC_DensityFunction *shiftY,
                                                                      LIBMATTI_MC_DensityFunction *shiftZ,
                                                                      double xzScale,
                                                                      double yScale,
                                                                      LIBMATTI_MC_DensityFunction_NoiseHolder noise);

// Java: public static DensityFunction shiftedNoise2d(shiftX, shiftZ, xzScale, noise)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftedNoise2d(LIBMATTI_MC_DensityFunction *shiftX,
                                                                         LIBMATTI_MC_DensityFunction *shiftZ,
                                                                         double xzScale,
                                                                         LIBMATTI_MC_DensityFunction_NoiseHolder noise);

// Java: public static DensityFunction rangeChoice(input, minInclusive, maxExclusive, whenInRange, whenOutOfRange)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_rangeChoice(LIBMATTI_MC_DensityFunction *input,
                                                                      double minInclusive,
                                                                      double maxExclusive,
                                                                      LIBMATTI_MC_DensityFunction *whenInRange,
                                                                      LIBMATTI_MC_DensityFunction *whenOutOfRange);

// Java: public static DensityFunction yClampedGradient(fromY, toY, fromValue, toValue)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_yClampedGradient(int fromY, int toY,
                                                                            double fromValue, double toValue);

// Java: public static DensityFunction lerp(delta, start, end) - delta is a DensityFunction
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_lerp(LIBMATTI_MC_DensityFunction *delta,
                                                               LIBMATTI_MC_DensityFunction *start,
                                                               LIBMATTI_MC_DensityFunction *end);

// Java: public static DensityFunction lerp(double delta, start, end) - delta is a constant
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_lerpConstant(double delta,
                                                                       LIBMATTI_MC_DensityFunction *start,
                                                                       LIBMATTI_MC_DensityFunction *end);

// Java: public static DensityFunction blendAlpha()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendAlpha(void);

// Java: public static DensityFunction blendOffset()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendOffset(void);

// Java: public static DensityFunction blendDensity(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendDensity(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction interpolated(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_interpolated(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction flatCache(DensityFunction input, boolean precompute)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_flatCache(LIBMATTI_MC_DensityFunction *input, bool precompute);

// Java: public static DensityFunction cache2d(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cache2d(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction cacheOnce(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cacheOnce(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction cacheAllInCell(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cacheAllInCell(LIBMATTI_MC_DensityFunction *input);

// Java: public static DensityFunction weirdScaledSampler(input, noise, rarityValueMapper)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_weirdScaledSampler(LIBMATTI_MC_DensityFunction *input,
                                                                             LIBMATTI_MC_DensityFunction_NoiseHolder noise,
                                                                             int rarityValueMapperType);

// Java: public static DensityFunction endIslands(long seed)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_endIslands(int64_t seed);

// Java: public static DensityFunction findTopSurface(primary, secondary, minY, cellHeight)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_findTopSurface(LIBMATTI_MC_DensityFunction *primary,
                                                                         LIBMATTI_MC_DensityFunction *secondary,
                                                                         int minY,
                                                                         int cellHeight);

// Java: public static DensityFunction spline(CubicSpline spline)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_spline(
    struct LIBMATTI_MC_CubicSpline *spline);

// Java: CubicSpline.constant(float)
struct LIBMATTI_MC_CubicSpline *
LIBMATTI_MC_DensityFunctions_splineConstant(float value);

// Java: CubicSpline.Builder(coordinate).addPoint(...).build()
struct LIBMATTI_MC_CubicSpline *
LIBMATTI_MC_DensityFunctions_splineMultipoint(
    LIBMATTI_MC_DensityFunction *coordinate, int pointCount,
    const float *locations, struct LIBMATTI_MC_CubicSpline **values,
    const float *derivatives);

// Java: public static DensityFunction mapFromUnitTo(f, from, to)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_mapFromUnitTo(LIBMATTI_MC_DensityFunction *input,
                                                                        double from,
                                                                        double to);

// Java: DensityFunctions.HolderHolder(inner)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_holderHolder(LIBMATTI_MC_DensityFunction *inner);

// --- Memory management ---
// Frees a density function and all its children (recursive)
void LIBMATTI_MC_DensityFunctions_Free(LIBMATTI_MC_DensityFunction *func);

// Increments refcount (for shared sub-functions)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_Retain(LIBMATTI_MC_DensityFunction *func);

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITYFUNCTIONS_H

// C helper: bind a concrete NormalNoise to a NoiseHolder callback.
LIBMATTI_MC_DensityFunction_NoiseHolder
LIBMATTI_MC_DensityFunctions_noiseHolder(
    const struct LIBMATTI_MC_NormalNoise *noise);
// Java: DensityFunctions.blendedNoise(BlendedNoise) - takes ownership.
LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunctions_blendedNoise(struct LIBMATTI_MC_BlendedNoise *noise);
// Java: DensityFunctions.shiftA / shiftB
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftA(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftB(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise);
