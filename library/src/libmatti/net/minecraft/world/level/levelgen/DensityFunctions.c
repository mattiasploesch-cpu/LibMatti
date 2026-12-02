// Port of net.minecraft.world.level.levelgen.DensityFunctions.
//
// Factory methods mirroring the Java statics.  Each one builds a record from
// DensityFunction.h; the primitive ones route through the constructors in
// DensityFunction.c so there is a single implementation per record.

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunctions.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/BlendedNoise.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/NormalNoise.h"

#include "libmatti/net/minecraft/util/CubicSpline.h"

#include <math.h>
#include <stdlib.h>

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static double min_of(LIBMATTI_MC_DensityFunction *f) {
  return f ? f->minValue : 0.0;
}

static double max_of(LIBMATTI_MC_DensityFunction *f) {
  return f ? f->maxValue : 0.0;
}

static void init_base(LIBMATTI_MC_DensityFunction *base,
                      LIBMATTI_MC_DensityFunction_Type type, double minValue,
                      double maxValue) {
  base->type = type;
  base->refcount = 1;
  base->minValue = minValue;
  base->maxValue = maxValue;
}

// ---------------------------------------------------------------------------
// Factory functions
// ---------------------------------------------------------------------------

// Java: public static DensityFunction zero()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_zero(void) {
  return LIBMATTI_MC_DensityFunction_newConstant(0.0);
}

// Java: public static DensityFunction constant(double value)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_constant(double value) {
  return LIBMATTI_MC_DensityFunction_newConstant(value);
}

// Java: public static DensityFunction add(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_add(LIBMATTI_MC_DensityFunction *a,
                                                              LIBMATTI_MC_DensityFunction *b) {
  return LIBMATTI_MC_DensityFunction_newAdd(a, b);
}

// Java: public static DensityFunction mul(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_mul(LIBMATTI_MC_DensityFunction *a,
                                                              LIBMATTI_MC_DensityFunction *b) {
  return LIBMATTI_MC_DensityFunction_newMul(a, b);
}

// Java: public static DensityFunction min(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_min(LIBMATTI_MC_DensityFunction *a,
                                                              LIBMATTI_MC_DensityFunction *b) {
  return LIBMATTI_MC_DensityFunction_newMin(a, b);
}

// Java: public static DensityFunction max(DensityFunction a, DensityFunction b)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_max(LIBMATTI_MC_DensityFunction *a,
                                                              LIBMATTI_MC_DensityFunction *b) {
  return LIBMATTI_MC_DensityFunction_newMax(a, b);
}

// Java: public static DensityFunction clamp(DensityFunction input, double min, double max)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_clamp(LIBMATTI_MC_DensityFunction *input,
                                                                double min, double max) {
  return LIBMATTI_MC_DensityFunction_newClamp(input, min, max);
}

// Java: public static DensityFunction abs(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_abs(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_ABS);
}

// Java: public static DensityFunction square(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_square(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_SQUARE);
}

// Java: public static DensityFunction cube(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cube(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_CUBE);
}

// Java: public static DensityFunction halfNegative(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_halfNegative(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_HALF_NEGATIVE);
}

// Java: public static DensityFunction quarterNegative(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_quarterNegative(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_QUARTER_NEGATIVE);
}

// Java: public static DensityFunction invert(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_invert(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_INVERT);
}

// Java: public static DensityFunction squeeze(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_squeeze(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newMapped(input, LIBMATTI_MC_DF_MAPPED_SQUEEZE);
}

// Java: public static DensityFunction noise(NoiseHolder noise, double xzScale, double yScale)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_noise(LIBMATTI_MC_DensityFunction_NoiseHolder noise,
                                                                double xzScale,
                                                                double yScale) {
  return LIBMATTI_MC_DensityFunction_newNoise(noise, xzScale, yScale);
}

// Java: public static DensityFunction shiftedNoise(shiftX, shiftY, shiftZ, xzScale, yScale, noise)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftedNoise(LIBMATTI_MC_DensityFunction *shiftX,
                                                                       LIBMATTI_MC_DensityFunction *shiftY,
                                                                       LIBMATTI_MC_DensityFunction *shiftZ,
                                                                       double xzScale,
                                                                       double yScale,
                                                                       LIBMATTI_MC_DensityFunction_NoiseHolder noise) {
  if (!shiftX || !shiftZ || !noise.getValue) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_ShiftedNoise *self =
      (LIBMATTI_MC_DensityFunction_ShiftedNoise *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE, -noise.maxValue,
            noise.maxValue);
  self->shiftX = shiftX;
  self->shiftY = shiftY;
  self->shiftZ = shiftZ;
  self->xzScale = xzScale;
  self->yScale = yScale;
  self->noise = noise;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction shiftedNoise2d(shiftX, shiftZ, xzScale, noise)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftedNoise2d(LIBMATTI_MC_DensityFunction *shiftX,
                                                                         LIBMATTI_MC_DensityFunction *shiftZ,
                                                                         double xzScale,
                                                                         LIBMATTI_MC_DensityFunction_NoiseHolder noise) {
  // shiftY is NULL: the 2D variant has no Y offset.
  return LIBMATTI_MC_DensityFunctions_shiftedNoise(shiftX, NULL, shiftZ, xzScale,
                                                   0.0, noise);
}

// Java: public static DensityFunction rangeChoice(input, minInclusive, maxExclusive, whenInRange, whenOutOfRange)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_rangeChoice(LIBMATTI_MC_DensityFunction *input,
                                                                      double minInclusive,
                                                                      double maxExclusive,
                                                                      LIBMATTI_MC_DensityFunction *whenInRange,
                                                                      LIBMATTI_MC_DensityFunction *whenOutOfRange) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_RangeChoice *self =
      (LIBMATTI_MC_DensityFunction_RangeChoice *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  double lo = fmin(min_of(whenInRange), min_of(whenOutOfRange));
  double hi = fmax(max_of(whenInRange), max_of(whenOutOfRange));
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_RANGE_CHOICE, lo, hi);
  self->input = input;
  self->minInclusive = minInclusive;
  self->maxExclusive = maxExclusive;
  self->whenInRange = whenInRange;
  self->whenOutOfRange = whenOutOfRange;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction yClampedGradient(fromY, toY, fromValue, toValue)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_yClampedGradient(int fromY, int toY,
                                                                            double fromValue, double toValue) {
  LIBMATTI_MC_DensityFunction_YClampedGradient *self =
      (LIBMATTI_MC_DensityFunction_YClampedGradient *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_Y_CLAMPED_GRADIENT,
            fromValue < toValue ? fromValue : toValue,
            fromValue < toValue ? toValue : fromValue);
  self->fromY = fromY;
  self->toY = toY;
  self->fromValue = fromValue;
  self->toValue = toValue;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction lerp(delta, start, end)
// Java: start + delta * (end - start)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_lerp(LIBMATTI_MC_DensityFunction *delta,
                                                               LIBMATTI_MC_DensityFunction *start,
                                                               LIBMATTI_MC_DensityFunction *end) {
  if (!delta || !start || !end) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  // "start" is used twice, so it is retained once and released once more.
  start->refcount++;
  return LIBMATTI_MC_DensityFunctions_add(
      start, LIBMATTI_MC_DensityFunctions_mul(
                 delta, LIBMATTI_MC_DensityFunctions_add(
                            end, LIBMATTI_MC_DensityFunctions_mul(
                                     start, LIBMATTI_MC_DensityFunctions_constant(-1.0)))));
}

// Java: public static DensityFunction lerp(double delta, start, end)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_lerpConstant(double delta,
                                                                       LIBMATTI_MC_DensityFunction *start,
                                                                       LIBMATTI_MC_DensityFunction *end) {
  return LIBMATTI_MC_DensityFunctions_lerp(
      LIBMATTI_MC_DensityFunctions_constant(delta), start, end);
}

// Java: public static DensityFunction blendAlpha()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendAlpha(void) {
  LIBMATTI_MC_DensityFunction_BlendAlpha *self =
      (LIBMATTI_MC_DensityFunction_BlendAlpha *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_BLEND_ALPHA, 1.0, 1.0);
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction blendOffset()
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendOffset(void) {
  LIBMATTI_MC_DensityFunction_BlendOffset *self =
      (LIBMATTI_MC_DensityFunction_BlendOffset *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_BLEND_OFFSET, 0.0, 0.0);
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction blendDensity(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_blendDensity(LIBMATTI_MC_DensityFunction *input) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_BlendDensity *self =
      (LIBMATTI_MC_DensityFunction_BlendDensity *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_BLEND_DENSITY, -1e18, 1e18);
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction interpolated(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_interpolated(LIBMATTI_MC_DensityFunction *input) {
  return LIBMATTI_MC_DensityFunction_newInterpolated(input);
}

// Java: public static DensityFunction flatCache(DensityFunction input, boolean precompute)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_flatCache(LIBMATTI_MC_DensityFunction *input,
                                                                   bool precompute) {
  return LIBMATTI_MC_DensityFunction_newFlatCache(input, precompute ? 1 : 0);
}

// Java: public static DensityFunction cache2d(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cache2d(LIBMATTI_MC_DensityFunction *input) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_Cache2D *self =
      (LIBMATTI_MC_DensityFunction_Cache2D *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_CACHE_2D, input->minValue,
            input->maxValue);
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction cacheOnce(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cacheOnce(LIBMATTI_MC_DensityFunction *input) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_CacheOnce *self =
      (LIBMATTI_MC_DensityFunction_CacheOnce *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_CACHE_ONCE, input->minValue,
            input->maxValue);
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction cacheAllInCell(DensityFunction input)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_cacheAllInCell(LIBMATTI_MC_DensityFunction *input) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_CacheAllInCell *self =
      (LIBMATTI_MC_DensityFunction_CacheAllInCell *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL,
            input->minValue, input->maxValue);
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: public static DensityFunction weirdScaledSampler(input, noise, rarityValueMapper)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_weirdScaledSampler(LIBMATTI_MC_DensityFunction *input,
                                                                             LIBMATTI_MC_DensityFunction_NoiseHolder noise,
                                                                             int rarityValueMapperType) {
  if (!input || !noise.getValue) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  return LIBMATTI_MC_DensityFunction_newWeirdScaledSampler(
      input, noise, rarityValueMapperType);
}

// Java: public static DensityFunction endIslands(long seed)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_endIslands(int64_t seed) {
  return LIBMATTI_MC_DensityFunction_newEndIsland(seed);
}

// Java: public static DensityFunction findTopSurface(primary, secondary, minY, cellHeight)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_findTopSurface(LIBMATTI_MC_DensityFunction *primary,
                                                                       LIBMATTI_MC_DensityFunction *secondary,
                                                                       int minY,
                                                                       int cellHeight) {
  if (!primary) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  return LIBMATTI_MC_DensityFunction_newFindTopSurface(primary, secondary,
                                                       minY, cellHeight);
}

// Java: public static DensityFunction spline(CubicSpline spline)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_spline(
    LIBMATTI_MC_CubicSpline *spline) {
  if (!spline) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  return LIBMATTI_MC_DensityFunction_newSpline(spline, NULL);
}

// Java: CubicSpline.constant(float)
LIBMATTI_MC_CubicSpline *
LIBMATTI_MC_DensityFunctions_splineConstant(float value) {
  return LIBMATTI_MC_CubicSpline_Constant(value);
}

// Java: DensityFunctions.Spline.Coordinate.apply(Point) ->
// (float)function.compute(point.context())
static float spline_coordinate_apply(void *coordinate, void *point) {
  return (float)LIBMATTI_MC_DensityFunction_compute(
      (LIBMATTI_MC_DensityFunction *)coordinate,
      (LIBMATTI_MC_DensityFunction_Context *)point);
}

// Java: CubicSpline.Builder(coordinate).addPoint(...).build()
LIBMATTI_MC_CubicSpline *
LIBMATTI_MC_DensityFunctions_splineMultipoint(
    LIBMATTI_MC_DensityFunction *coordinate, int pointCount,
    const float *locations, LIBMATTI_MC_CubicSpline **values,
    const float *derivatives) {
  if (!coordinate || pointCount <= 0) {
    return NULL;
  }
  return LIBMATTI_MC_CubicSpline_Multipoint(
      coordinate, spline_coordinate_apply, (float)coordinate->minValue,
      (float)coordinate->maxValue, locations, values, derivatives,
      pointCount);
}

// Java: public static DensityFunction mapFromUnitTo(f, from, to)
// Java: add(mul(input, constant(to - from)), constant(from))
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_mapFromUnitTo(LIBMATTI_MC_DensityFunction *input,
                                                                        double from,
                                                                        double to) {
  if (!input) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  return LIBMATTI_MC_DensityFunctions_add(
      LIBMATTI_MC_DensityFunctions_mul(input,
                                       LIBMATTI_MC_DensityFunctions_constant(to - from)),
      LIBMATTI_MC_DensityFunctions_constant(from));
}

// Java: DensityFunctions.HolderHolder(inner)
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_holderHolder(LIBMATTI_MC_DensityFunction *inner) {
  if (!inner) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_HolderHolder *self =
      (LIBMATTI_MC_DensityFunction_HolderHolder *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER, inner->minValue,
            inner->maxValue);
  self->inner = inner;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// --- Memory management ---

// Java: void freeAll() — recursive free of a density function and its children
void LIBMATTI_MC_DensityFunctions_Free(LIBMATTI_MC_DensityFunction *func) {
  LIBMATTI_MC_DensityFunction_Free(func);
}

// Increments refcount for shared sub-functions
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_Retain(LIBMATTI_MC_DensityFunction *func) {
  if (func) {
    func->refcount++;
  }
  return func;
}


// Java: DensityFunctions.noise(NoiseHolder, xzScale, yScale) binding for a
// concrete NormalNoise instance.
static double normal_noise_holder_get(void *context, double x, double y,
                                      double z) {
  return LIBMATTI_MC_NormalNoise_GetValue(
      (const LIBMATTI_MC_NormalNoise *)context, x, y, z);
}

LIBMATTI_MC_DensityFunction_NoiseHolder
LIBMATTI_MC_DensityFunctions_noiseHolder(
    const struct LIBMATTI_MC_NormalNoise *noise) {
  LIBMATTI_MC_DensityFunction_NoiseHolder holder;
  holder.getValue = normal_noise_holder_get;
  holder.context = (void *)noise;
  holder.maxValue = noise ? LIBMATTI_MC_NormalNoise_MaxValue(noise) : 0.0;
  return holder;
}

// Java: BlendedNoise as a DensityFunction.SimpleFunction
LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunctions_blendedNoise(LIBMATTI_MC_BlendedNoise *noise) {
  if (!noise) {
    return LIBMATTI_MC_DensityFunctions_zero();
  }
  LIBMATTI_MC_DensityFunction_BlendedNoise *self =
      (LIBMATTI_MC_DensityFunction_BlendedNoise *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  double maximum = LIBMATTI_MC_BlendedNoise_MaxValue(noise);
  init_base(&self->base, LIBMATTI_MC_DF_TYPE_BLENDED_NOISE, -maximum, maximum);
  self->noise = noise;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: DensityFunctions.shiftA(NoiseHolder) / shiftB(NoiseHolder)
static LIBMATTI_MC_DensityFunction *shift_create(
    LIBMATTI_MC_DensityFunction_Type type,
    LIBMATTI_MC_DensityFunction_NoiseHolder noise) {
  LIBMATTI_MC_DensityFunction_Shift *self =
      (LIBMATTI_MC_DensityFunction_Shift *)calloc(1, sizeof(*self));
  if (!self) {
    return NULL;
  }
  init_base(&self->base, type, -noise.maxValue, noise.maxValue);
  self->offsetNoise = noise;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftA(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise) {
  return shift_create(LIBMATTI_MC_DF_TYPE_SHIFT_A, noise);
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunctions_shiftB(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise) {
  return shift_create(LIBMATTI_MC_DF_TYPE_SHIFT_B, noise);
}
