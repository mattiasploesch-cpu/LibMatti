// Port of net.minecraft.world.level.levelgen.DensityFunction.
//
// Implements the interface dispatch (compute/fillArray/mapAll/minValue/
// maxValue) plus the primitive constructors.  Dispatch switches on
// base.type so the record structs stay free of function pointers.
//
// The marker nodes (Interpolated/FlatCache/Cache2D/CacheOnce/CacheAllInCell)
// are pass-throughs until a NoiseChunk binds them; NoiseChunk creates bound
// copies with the per-chunk slice/cell storage and sets node->chunk.

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/BlendedNoise.h"

#include "libmatti/net/minecraft/util/CubicSpline.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseChunk.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/SimplexNoise.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double clamp_double(double v, double lo, double hi) {
  if (v < lo)
    return lo;
  if (v > hi)
    return hi;
  return v;
}

// Java: QuartPos.fromBlock(int) / toBlock(int)
static int quart_from_block(int block) { return block >> 2; }
static int quart_to_block(int quart) { return quart << 2; }

// Java: ChunkPos.asLong(int x, int z)
static int64_t pos_as_long(int x, int z) {
  return (int64_t)((uint32_t)x) | ((int64_t)((uint32_t)z) << 32);
}

// Java: DensityFunctions.Mapped.transform(Type, double)
static double mapped_transform(LIBMATTI_MC_DF_MappedType type, double v) {
  switch (type) {
  case LIBMATTI_MC_DF_MAPPED_ABS:
    return fabs(v);
  case LIBMATTI_MC_DF_MAPPED_SQUARE:
    return v * v;
  case LIBMATTI_MC_DF_MAPPED_CUBE:
    return v * v * v;
  case LIBMATTI_MC_DF_MAPPED_HALF_NEGATIVE:
    return v > 0.0 ? v : v * 0.5;
  case LIBMATTI_MC_DF_MAPPED_QUARTER_NEGATIVE:
    return v > 0.0 ? v : v * 0.25;
  case LIBMATTI_MC_DF_MAPPED_INVERT:
    // Java: 1.0 / value
    return 1.0 / v;
  case LIBMATTI_MC_DF_MAPPED_SQUEEZE: {
    double e = clamp_double(v, -1.0, 1.0);
    return e / 2.0 - e * e * e / 24.0;
  }
  }
  return v;
}

// Java: NoiseRouterData.QuantizedSpaghettiRarity.getSpaghettiRarity3D
static double spaghetti_rarity_3d(double value) {
  if (value < -0.5)
    return 0.75;
  if (value < 0.0)
    return 1.0;
  return value < 0.5 ? 1.5 : 2.0;
}

// Java: NoiseRouterData.QuantizedSpaghettiRarity.getSphaghettiRarity2D
static double spaghetti_rarity_2d(double value) {
  if (value < -0.75)
    return 0.5;
  if (value < -0.5)
    return 0.75;
  if (value < 0.5)
    return 1.0;
  return value < 0.75 ? 2.0 : 3.0;
}

// Java: DensityFunctions.WeirdScaledSampler.RarityValueMapper.mapper
static double rarity_mapper(LIBMATTI_MC_DF_RarityMapperType type, double value) {
  return type == LIBMATTI_MC_DF_RARITY_TYPE2 ? spaghetti_rarity_2d(value)
                                             : spaghetti_rarity_3d(value);
}

// Java: DensityFunctions.EndIslandDensityFunction.getHeightValue
static float end_island_height(const LIBMATTI_MC_SimplexNoise *noise, int x,
                               int z) {
  int i = x / 2;
  int j = z / 2;
  int k = x % 2;
  int l = z % 2;
  float f = 100.0F -
            LIBMATTI_MC_Mth_Sqrt((float)((double)x * (double)x +
                                         (double)z * (double)z)) *
                8.0F;
  f = LIBMATTI_MC_Mth_Clamp(f, -100.0F, 80.0F);

  for (int i1 = -12; i1 <= 12; i1++) {
    for (int j1 = -12; j1 <= 12; j1++) {
      int64_t k1 = (int64_t)i + i1;
      int64_t l1 = (int64_t)j + j1;
      if (k1 * k1 + l1 * l1 > 4096L &&
          LIBMATTI_MC_SimplexNoise_GetValue2D(noise, (double)k1, (double)l1) <
              -0.9F) {
        float f1 = fmodf(LIBMATTI_MC_Mth_Abs((float)k1) * 3439.0F +
                             LIBMATTI_MC_Mth_Abs((float)l1) * 147.0F,
                         13.0F) +
                   9.0F;
        float f2 = (float)(k - i1 * 2);
        float f3 = (float)(l - j1 * 2);
        float f4 = 100.0F -
                   LIBMATTI_MC_Mth_Sqrt(f2 * f2 + f3 * f3) * f1;
        f4 = LIBMATTI_MC_Mth_Clamp(f4, -100.0F, 80.0F);
        f = fmaxf(f, f4);
      }
    }
  }
  return f;
}

// ---------------------------------------------------------------------------
// Interface dispatch
// ---------------------------------------------------------------------------

double LIBMATTI_MC_DensityFunction_compute(LIBMATTI_MC_DensityFunction *self,
                                           LIBMATTI_MC_DensityFunction_Context *ctx) {
  if (!self)
    return 0.0;

  const double x = ctx ? (double)ctx->blockX : 0.0;
  const double y = ctx ? (double)ctx->blockY : 0.0;
  const double z = ctx ? (double)ctx->blockZ : 0.0;

  switch (self->type) {
  case LIBMATTI_MC_DF_TYPE_CONSTANT:
    return ((LIBMATTI_MC_DensityFunction_Constant *)self)->value;

  case LIBMATTI_MC_DF_TYPE_AP2: {
    LIBMATTI_MC_DensityFunction_Ap2 *a = (LIBMATTI_MC_DensityFunction_Ap2 *)self;
    double l = LIBMATTI_MC_DensityFunction_compute(a->left, ctx);
    switch (a->op) {
    case LIBMATTI_MC_DF_TWOARG_MUL:
      // Java: d0 == 0.0 ? 0.0 : d0 * argument2.compute(...)
      return l == 0.0 ? 0.0 : l * LIBMATTI_MC_DensityFunction_compute(a->right, ctx);
    case LIBMATTI_MC_DF_TWOARG_MIN:
      return l < a->right->minValue
                 ? l
                 : fmin(l, LIBMATTI_MC_DensityFunction_compute(a->right, ctx));
    case LIBMATTI_MC_DF_TWOARG_MAX:
      return l > a->right->maxValue
                 ? l
                 : fmax(l, LIBMATTI_MC_DensityFunction_compute(a->right, ctx));
    case LIBMATTI_MC_DF_TWOARG_ADD:
    default:
      return l + LIBMATTI_MC_DensityFunction_compute(a->right, ctx);
    }
  }

  case LIBMATTI_MC_DF_TYPE_MUL_OR_ADD: {
    LIBMATTI_MC_DensityFunction_MulOrAdd *m =
        (LIBMATTI_MC_DensityFunction_MulOrAdd *)self;
    double v = LIBMATTI_MC_DensityFunction_compute(m->input, ctx);
    return m->op == LIBMATTI_MC_DF_TWOARG_MUL ? v * m->argument
                                              : v + m->argument;
  }

  case LIBMATTI_MC_DF_TYPE_CLAMP: {
    LIBMATTI_MC_DensityFunction_Mapped *m =
        (LIBMATTI_MC_DensityFunction_Mapped *)self;
    return clamp_double(LIBMATTI_MC_DensityFunction_compute(m->input, ctx),
                        m->minVal, m->maxVal);
  }

  case LIBMATTI_MC_DF_TYPE_MAPPED: {
    LIBMATTI_MC_DensityFunction_Mapped *m =
        (LIBMATTI_MC_DensityFunction_Mapped *)self;
    return mapped_transform(
        m->mapType, LIBMATTI_MC_DensityFunction_compute(m->input, ctx));
  }

  case LIBMATTI_MC_DF_TYPE_NOISE: {
    LIBMATTI_MC_DensityFunction_Noise *n =
        (LIBMATTI_MC_DensityFunction_Noise *)self;
    if (!n->noise.getValue)
      return 0.0;
    return n->noise.getValue(n->noise.context, x * n->xzScale, y * n->yScale, z * n->xzScale);
  }

  case LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE: {
    LIBMATTI_MC_DensityFunction_ShiftedNoise *s =
        (LIBMATTI_MC_DensityFunction_ShiftedNoise *)self;
    if (!s->noise.getValue)
      return 0.0;
    // Java: blockX * xzScale + shiftX.compute(ctx), and likewise Y/Z.
    const double d0 =
        x * s->xzScale + LIBMATTI_MC_DensityFunction_compute(s->shiftX, ctx);
    const double d1 =
        y * s->yScale + LIBMATTI_MC_DensityFunction_compute(s->shiftY, ctx);
    const double d2 =
        z * s->xzScale + LIBMATTI_MC_DensityFunction_compute(s->shiftZ, ctx);
    return s->noise.getValue(s->noise.context, d0, d1, d2);
  }

  case LIBMATTI_MC_DF_TYPE_SHIFT:
  case LIBMATTI_MC_DF_TYPE_SHIFT_A:
  case LIBMATTI_MC_DF_TYPE_SHIFT_B: {
    LIBMATTI_MC_DensityFunction_Shift *s =
        (LIBMATTI_MC_DensityFunction_Shift *)self;
    if (!s->offsetNoise.getValue)
      return 0.0;
    if (self->type == LIBMATTI_MC_DF_TYPE_SHIFT_A)
      // Java: ShiftA.compute(blockX, 0.0, blockZ)
      return s->offsetNoise.getValue(s->offsetNoise.context, x * 0.25, 0.0, z * 0.25) * 4.0;
    if (self->type == LIBMATTI_MC_DF_TYPE_SHIFT_B)
      // Java: ShiftB.compute(blockZ, blockX, 0.0)
      return s->offsetNoise.getValue(s->offsetNoise.context, z * 0.25, x * 0.25, 0.0) * 4.0;
    return s->offsetNoise.getValue(s->offsetNoise.context, x * 0.25, y * 0.25, z * 0.25) * 4.0;
  }

  case LIBMATTI_MC_DF_TYPE_RANGE_CHOICE: {
    LIBMATTI_MC_DensityFunction_RangeChoice *r =
        (LIBMATTI_MC_DensityFunction_RangeChoice *)self;
    const double v = LIBMATTI_MC_DensityFunction_compute(r->input, ctx);
    return (v >= r->minInclusive && v < r->maxExclusive)
               ? LIBMATTI_MC_DensityFunction_compute(r->whenInRange, ctx)
               : LIBMATTI_MC_DensityFunction_compute(r->whenOutOfRange, ctx);
  }

  case LIBMATTI_MC_DF_TYPE_Y_CLAMPED_GRADIENT: {
    LIBMATTI_MC_DensityFunction_YClampedGradient *g =
        (LIBMATTI_MC_DensityFunction_YClampedGradient *)self;
    return LIBMATTI_MC_Mth_ClampedMap(y, (double)g->fromY, (double)g->toY,
                                      g->fromValue, g->toValue);
  }

  case LIBMATTI_MC_DF_TYPE_SPLINE: {
    LIBMATTI_MC_DensityFunction_Spline *s =
        (LIBMATTI_MC_DensityFunction_Spline *)self;
    // Java: spline.apply(new Spline.Point(ctx))
    return (double)LIBMATTI_MC_CubicSpline_Apply(s->spline, ctx);
  }

  case LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER: {
    LIBMATTI_MC_DensityFunction_WeirdScaledSampler *w =
        (LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)self;
    if (!w->noise.getValue)
      return 0.0;
    const double d0 = rarity_mapper(
        w->rarityType, LIBMATTI_MC_DensityFunction_compute(w->input, ctx));
    return d0 * fabs(w->noise.getValue(w->noise.context, x / d0, y / d0, z / d0));
  }

  case LIBMATTI_MC_DF_TYPE_END_ISLAND: {
    LIBMATTI_MC_DensityFunction_EndIsland *e =
        (LIBMATTI_MC_DensityFunction_EndIsland *)self;
    if (!e->islandNoise)
      return 0.0;
    return ((double)end_island_height(e->islandNoise, ctx ? ctx->blockX / 8 : 0,
                                      ctx ? ctx->blockZ / 8 : 0) -
            8.0) /
           128.0;
  }

  case LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE: {
    LIBMATTI_MC_DensityFunction_FindTopSurface *f =
        (LIBMATTI_MC_DensityFunction_FindTopSurface *)self;
    if (!f->density || !f->upperBound || f->cellHeight <= 0)
      return (double)f->lowerBound;
    int i = LIBMATTI_MC_Mth_FloorD(
                LIBMATTI_MC_DensityFunction_compute(f->upperBound, ctx) /
                (double)f->cellHeight) *
            f->cellHeight;
    if (i <= f->lowerBound)
      return (double)f->lowerBound;
    for (int j = i; j >= f->lowerBound; j -= f->cellHeight) {
      LIBMATTI_MC_DensityFunction_Context point;
      point.blockX = ctx ? ctx->blockX : 0;
      point.blockY = j;
      point.blockZ = ctx ? ctx->blockZ : 0;
      point.owner = NULL; // Java: new SinglePointContext(...)
      if (LIBMATTI_MC_DensityFunction_compute(f->density, &point) > 0.0)
        return (double)j;
    }
    return (double)f->lowerBound;
  }

  case LIBMATTI_MC_DF_TYPE_BLEND_ALPHA:
    return 1.0;

  case LIBMATTI_MC_DF_TYPE_BLEND_OFFSET:
  case LIBMATTI_MC_DF_TYPE_BEARDIFIER_MARKER:
    return 0.0;

  case LIBMATTI_MC_DF_TYPE_BLEND_DENSITY:
    // Java: blender.blendDensity(ctx, input.compute(ctx)); with Blender.empty()
    // this is the identity.
    return LIBMATTI_MC_DensityFunction_compute(
        ((LIBMATTI_MC_DensityFunction_BlendDensity *)self)->input, ctx);

  case LIBMATTI_MC_DF_TYPE_BLENDED_NOISE: {
    LIBMATTI_MC_DensityFunction_BlendedNoise *b =
        (LIBMATTI_MC_DensityFunction_BlendedNoise *)self;
    if (!b->noise || !ctx)
      return 0.0;
    return LIBMATTI_MC_BlendedNoise_Compute(b->noise, ctx->blockX, ctx->blockY,
                                            ctx->blockZ);
  }

  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER:
    return LIBMATTI_MC_DensityFunction_compute(
        ((LIBMATTI_MC_DensityFunction_HolderHolder *)self)->inner, ctx);

  // --- NoiseChunk-bound markers -------------------------------------------
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)self;
    if (!f->chunk || !ctx || ctx->owner != f->chunk)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    if (!f->chunk->interpolating) {
      // Java throws IllegalStateException here; downgrade to a direct sample.
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    }
    if (f->chunk->fillingCell)
      return LIBMATTI_MC_Mth_Lerp3(
          (double)f->chunk->inCellX / (double)f->chunk->cellWidth,
          (double)f->chunk->inCellY / (double)f->chunk->cellHeight,
          (double)f->chunk->inCellZ / (double)f->chunk->cellWidth,
          f->noise000, f->noise100, f->noise010, f->noise110, f->noise001,
          f->noise101, f->noise011, f->noise111);
    return f->value;
  }

  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)self;
    if (!f->chunk || !f->values || !ctx)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    int i = quart_from_block(ctx->blockX);
    int j = quart_from_block(ctx->blockZ);
    int k = i - f->chunk->firstNoiseX;
    int l = j - f->chunk->firstNoiseZ;
    return (k >= 0 && l >= 0 && k < f->sizeXZ && l < f->sizeXZ)
               ? f->values[k + l * f->sizeXZ]
               : LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
  }

  case LIBMATTI_MC_DF_TYPE_CACHE_2D: {
    LIBMATTI_MC_DensityFunction_Cache2D *f =
        (LIBMATTI_MC_DensityFunction_Cache2D *)self;
    if (!f->chunk || !ctx || ctx->owner != f->chunk)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    int64_t pos = pos_as_long(ctx->blockX, ctx->blockZ);
    if (f->lastPos2D == pos)
      return f->lastValue;
    f->lastPos2D = pos;
    double value = LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    f->lastValue = value;
    return value;
  }

  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *f =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)self;
    if (!f->chunk || !ctx || ctx->owner != f->chunk)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    if (f->lastArray &&
        f->lastArrayCounter == f->chunk->arrayInterpolationCounter)
      return f->lastArray[f->chunk->arrayIndex];
    if (f->lastCounter == f->chunk->interpolationCounter)
      return f->lastValue;
    f->lastCounter = f->chunk->interpolationCounter;
    double value = LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    f->lastValue = value;
    return value;
  }

  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *f =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)self;
    if (!f->chunk || !ctx || ctx->owner != f->chunk)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    if (!f->chunk->interpolating)
      return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
    int i = f->chunk->inCellX;
    int j = f->chunk->inCellY;
    int k = f->chunk->inCellZ;
    if (i >= 0 && j >= 0 && k >= 0 && i < f->chunk->cellWidth &&
        j < f->chunk->cellHeight && k < f->chunk->cellWidth)
      return f->values[((f->chunk->cellHeight - 1 - j) * f->chunk->cellWidth +
                        i) *
                           f->chunk->cellWidth +
                       k];
    return LIBMATTI_MC_DensityFunction_compute(f->input, ctx);
  }

  default:
    return 0.0;
  }
}

static void fill_all_directly(
    LIBMATTI_MC_DensityFunction *self,
    LIBMATTI_MC_DensityFunction_ContextProvider *provider, double *array,
    int length) {
  if (provider && provider->fillAllDirectly)
    provider->fillAllDirectly(provider->self, array, self);
  else
    for (int i = 0; i < length; i++)
      array[i] = 0.0;
}

void LIBMATTI_MC_DensityFunction_fillArray(
    LIBMATTI_MC_DensityFunction *self,
    LIBMATTI_MC_DensityFunction_ContextProvider *provider, double *array,
    int length) {
  if (!self || !provider || !array || length <= 0)
    return;

  switch (self->type) {
  case LIBMATTI_MC_DF_TYPE_CONSTANT: {
    double v = ((LIBMATTI_MC_DensityFunction_Constant *)self)->value;
    for (int i = 0; i < length; i++)
      array[i] = v;
    return;
  }
  case LIBMATTI_MC_DF_TYPE_AP2: {
    // Java: Ap2.fillArray
    LIBMATTI_MC_DensityFunction_Ap2 *a = (LIBMATTI_MC_DensityFunction_Ap2 *)self;
    LIBMATTI_MC_DensityFunction_fillArray(a->left, provider, array, length);
    switch (a->op) {
    case LIBMATTI_MC_DF_TWOARG_ADD: {
      double *tmp = (double *)calloc((size_t)length, sizeof(double));
      if (!tmp)
        return;
      LIBMATTI_MC_DensityFunction_fillArray(a->right, provider, tmp, length);
      for (int i = 0; i < length; i++)
        array[i] += tmp[i];
      free(tmp);
      return;
    }
    case LIBMATTI_MC_DF_TWOARG_MUL:
      for (int i = 0; i < length; i++) {
        double d1 = array[i];
        array[i] =
            d1 == 0.0
                ? 0.0
                : d1 * LIBMATTI_MC_DensityFunction_compute(
                             a->right, provider->forIndex(provider->self, i));
      }
      return;
    case LIBMATTI_MC_DF_TWOARG_MIN: {
      double d3 = a->right->minValue;
      for (int i = 0; i < length; i++) {
        double d4 = array[i];
        array[i] = d4 < d3
                       ? d4
                       : fmin(d4, LIBMATTI_MC_DensityFunction_compute(
                                       a->right,
                                       provider->forIndex(provider->self, i)));
      }
      return;
    }
    case LIBMATTI_MC_DF_TWOARG_MAX: {
      double d0 = a->right->maxValue;
      for (int i = 0; i < length; i++) {
        double d2 = array[i];
        array[i] = d2 > d0
                       ? d2
                       : fmax(d2, LIBMATTI_MC_DensityFunction_compute(
                                       a->right,
                                       provider->forIndex(provider->self, i)));
      }
      return;
    }
    }
    return;
  }
  case LIBMATTI_MC_DF_TYPE_MUL_OR_ADD: {
    LIBMATTI_MC_DensityFunction_MulOrAdd *m =
        (LIBMATTI_MC_DensityFunction_MulOrAdd *)self;
    LIBMATTI_MC_DensityFunction_fillArray(m->input, provider, array, length);
    for (int i = 0; i < length; i++)
      array[i] = m->op == LIBMATTI_MC_DF_TWOARG_MUL ? array[i] * m->argument
                                                    : array[i] + m->argument;
    return;
  }
  case LIBMATTI_MC_DF_TYPE_CLAMP: {
    LIBMATTI_MC_DensityFunction_Mapped *m =
        (LIBMATTI_MC_DensityFunction_Mapped *)self;
    LIBMATTI_MC_DensityFunction_fillArray(m->input, provider, array, length);
    for (int i = 0; i < length; i++)
      array[i] = clamp_double(array[i], m->minVal, m->maxVal);
    return;
  }
  case LIBMATTI_MC_DF_TYPE_MAPPED: {
    LIBMATTI_MC_DensityFunction_Mapped *m =
        (LIBMATTI_MC_DensityFunction_Mapped *)self;
    LIBMATTI_MC_DensityFunction_fillArray(m->input, provider, array, length);
    for (int i = 0; i < length; i++)
      array[i] = mapped_transform(m->mapType, array[i]);
    return;
  }
  case LIBMATTI_MC_DF_TYPE_RANGE_CHOICE: {
    LIBMATTI_MC_DensityFunction_RangeChoice *r =
        (LIBMATTI_MC_DensityFunction_RangeChoice *)self;
    LIBMATTI_MC_DensityFunction_fillArray(r->input, provider, array, length);
    for (int i = 0; i < length; i++) {
      double d0 = array[i];
      array[i] = (d0 >= r->minInclusive && d0 < r->maxExclusive)
                     ? LIBMATTI_MC_DensityFunction_compute(
                           r->whenInRange,
                           provider->forIndex(provider->self, i))
                     : LIBMATTI_MC_DensityFunction_compute(
                           r->whenOutOfRange,
                           provider->forIndex(provider->self, i));
    }
    return;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_2D:
    LIBMATTI_MC_DensityFunction_fillArray(
        ((LIBMATTI_MC_DensityFunction_Cache2D *)self)->input, provider, array,
        length);
    return;
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)self;
    if (f->chunk && f->chunk->fillingCell)
      fill_all_directly(self, provider, array, length);
    else
      LIBMATTI_MC_DensityFunction_fillArray(f->input, provider, array, length);
    return;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *f =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)self;
    if (!f->chunk) {
      LIBMATTI_MC_DensityFunction_fillArray(f->input, provider, array, length);
      return;
    }
    if (f->lastArray &&
        f->lastArrayCounter == f->chunk->arrayInterpolationCounter) {
      memcpy(array, f->lastArray, sizeof(double) * (size_t)length);
    } else {
      LIBMATTI_MC_DensityFunction_fillArray(f->input, provider, array, length);
      if (f->lastArray && f->lastArraySize == length) {
        memcpy(f->lastArray, array, sizeof(double) * (size_t)length);
      } else {
        free(f->lastArray);
        f->lastArray = (double *)malloc(sizeof(double) * (size_t)length);
        f->lastArraySize = length;
        if (f->lastArray)
          memcpy(f->lastArray, array, sizeof(double) * (size_t)length);
      }
      f->lastArrayCounter = f->chunk->arrayInterpolationCounter;
    }
    return;
  }
  case LIBMATTI_MC_DF_TYPE_BLEND_DENSITY: {
    LIBMATTI_MC_DensityFunction_BlendDensity *f =
        (LIBMATTI_MC_DensityFunction_BlendDensity *)self;
    LIBMATTI_MC_DensityFunction_fillArray(f->input, provider, array, length);
    return;
  }
  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER:
    LIBMATTI_MC_DensityFunction_fillArray(
        ((LIBMATTI_MC_DensityFunction_HolderHolder *)self)->inner, provider,
        array, length);
    return;
  default:
    // SimpleFunction / chunk-bound caches: Java's fillAllDirectly.
    fill_all_directly(self, provider, array, length);
    return;
  }
}

static void apply_visitor(LIBMATTI_MC_Visitor *visitor,
                          LIBMATTI_MC_DensityFunction *func) {
  if (visitor && visitor->apply)
    visitor->apply(visitor, func);
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_mapAll(LIBMATTI_MC_DensityFunction *self,
                                   LIBMATTI_MC_Visitor *visitor) {
  if (!self)
    return self;

  switch (self->type) {
  case LIBMATTI_MC_DF_TYPE_AP2: {
    LIBMATTI_MC_DensityFunction_Ap2 *a = (LIBMATTI_MC_DensityFunction_Ap2 *)self;
    a->left = LIBMATTI_MC_DensityFunction_mapAll(a->left, visitor);
    a->right = LIBMATTI_MC_DensityFunction_mapAll(a->right, visitor);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_MUL_OR_ADD:
    ((LIBMATTI_MC_DensityFunction_MulOrAdd *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_MulOrAdd *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_CLAMP:
  case LIBMATTI_MC_DF_TYPE_MAPPED:
    ((LIBMATTI_MC_DensityFunction_Mapped *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_Mapped *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED:
    ((LIBMATTI_MC_DensityFunction_Interpolated *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_Interpolated *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE:
    ((LIBMATTI_MC_DensityFunction_FlatCache *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_FlatCache *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_2D:
    ((LIBMATTI_MC_DensityFunction_Cache2D *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_Cache2D *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE:
    ((LIBMATTI_MC_DensityFunction_CacheOnce *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_CacheOnce *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL:
    ((LIBMATTI_MC_DensityFunction_CacheAllInCell *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_CacheAllInCell *)self)->input,
            visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_BLEND_DENSITY:
    ((LIBMATTI_MC_DensityFunction_BlendDensity *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_BlendDensity *)self)->input, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER:
    ((LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)self)->input =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)self)->input,
            visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE: {
    LIBMATTI_MC_DensityFunction_ShiftedNoise *s =
        (LIBMATTI_MC_DensityFunction_ShiftedNoise *)self;
    s->shiftX = LIBMATTI_MC_DensityFunction_mapAll(s->shiftX, visitor);
    s->shiftY = LIBMATTI_MC_DensityFunction_mapAll(s->shiftY, visitor);
    s->shiftZ = LIBMATTI_MC_DensityFunction_mapAll(s->shiftZ, visitor);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_RANGE_CHOICE: {
    LIBMATTI_MC_DensityFunction_RangeChoice *r =
        (LIBMATTI_MC_DensityFunction_RangeChoice *)self;
    r->input = LIBMATTI_MC_DensityFunction_mapAll(r->input, visitor);
    r->whenInRange =
        LIBMATTI_MC_DensityFunction_mapAll(r->whenInRange, visitor);
    r->whenOutOfRange =
        LIBMATTI_MC_DensityFunction_mapAll(r->whenOutOfRange, visitor);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER:
    ((LIBMATTI_MC_DensityFunction_HolderHolder *)self)->inner =
        LIBMATTI_MC_DensityFunction_mapAll(
            ((LIBMATTI_MC_DensityFunction_HolderHolder *)self)->inner, visitor);
    break;
  case LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE: {
    LIBMATTI_MC_DensityFunction_FindTopSurface *f =
        (LIBMATTI_MC_DensityFunction_FindTopSurface *)self;
    f->density = LIBMATTI_MC_DensityFunction_mapAll(f->density, visitor);
    f->upperBound =
        LIBMATTI_MC_DensityFunction_mapAll(f->upperBound, visitor);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_SPLINE:
    // Java: Spline.mapAll maps the coordinate and every nested spline value
    // through the density visitor; the spline tree is immutable and shared,
    // so the port leaves it untouched.
    break;
  default:
    break;
  }

  apply_visitor(visitor, self);
  return self;
}

double
LIBMATTI_MC_DensityFunction_minValue(LIBMATTI_MC_DensityFunction *self) {
  return self ? self->minValue : 0.0;
}

double
LIBMATTI_MC_DensityFunction_maxValue(LIBMATTI_MC_DensityFunction *self) {
  return self ? self->maxValue : 0.0;
}

// ---------------------------------------------------------------------------
// Primitive constructors
// ---------------------------------------------------------------------------

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newConstant(double value) {
  LIBMATTI_MC_DensityFunction_Constant *self =
      (LIBMATTI_MC_DensityFunction_Constant *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_CONSTANT;
  self->base.refcount = 1;
  self->base.minValue = value;
  self->base.maxValue = value;
  self->value = value;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// Java: TwoArgumentSimpleFunction.create - MulOrAdd when one side is constant,
// Ap2 otherwise, and the exact bounds/monomial special cases.
static LIBMATTI_MC_DensityFunction *two_arg_create(LIBMATTI_MC_DF_TwoArgType type,
                                                   LIBMATTI_MC_DensityFunction *a,
                                                   LIBMATTI_MC_DensityFunction *b) {
  if (!a || !b)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);

  const double d0 = a->minValue;
  const double d1 = b->minValue;
  const double d2 = a->maxValue;
  const double d3 = b->maxValue;
  double minValue;
  double maxValue;
  switch (type) {
  case LIBMATTI_MC_DF_TWOARG_ADD:
    minValue = d0 + d1;
    maxValue = d2 + d3;
    break;
  case LIBMATTI_MC_DF_TWOARG_MUL:
    minValue = d0 > 0.0 && d1 > 0.0
                   ? d0 * d1
                   : (d2 < 0.0 && d3 < 0.0 ? d2 * d3 : fmin(d0 * d3, d2 * d1));
    maxValue = d0 > 0.0 && d1 > 0.0
                   ? d2 * d3
                   : (d2 < 0.0 && d3 < 0.0 ? d0 * d1 : fmax(d0 * d1, d2 * d3));
    break;
  case LIBMATTI_MC_DF_TWOARG_MIN:
    minValue = fmin(d0, d1);
    maxValue = fmin(d2, d3);
    break;
  case LIBMATTI_MC_DF_TWOARG_MAX:
  default:
    minValue = fmax(d0, d1);
    maxValue = fmax(d2, d3);
    break;
  }

  if ((type == LIBMATTI_MC_DF_TWOARG_ADD || type == LIBMATTI_MC_DF_TWOARG_MUL) &&
      (a->type == LIBMATTI_MC_DF_TYPE_CONSTANT ||
       b->type == LIBMATTI_MC_DF_TYPE_CONSTANT)) {
    LIBMATTI_MC_DensityFunction *nonConstant =
        a->type == LIBMATTI_MC_DF_TYPE_CONSTANT ? b : a;
    double argument =
        a->type == LIBMATTI_MC_DF_TYPE_CONSTANT
            ? ((LIBMATTI_MC_DensityFunction_Constant *)a)->value
            : ((LIBMATTI_MC_DensityFunction_Constant *)b)->value;
    LIBMATTI_MC_DensityFunction_MulOrAdd *self =
        (LIBMATTI_MC_DensityFunction_MulOrAdd *)calloc(1, sizeof(*self));
    if (!self)
      return NULL;
    self->base.type = LIBMATTI_MC_DF_TYPE_MUL_OR_ADD;
    self->base.refcount = 1;
    self->base.minValue = minValue;
    self->base.maxValue = maxValue;
    self->op = type;
    self->input = nonConstant;
    self->argument = argument;
    // The constant operand is folded into `argument` and is no longer part of
    // the graph; release the caller's reference instead of orphaning it.
    LIBMATTI_MC_DensityFunction *folded =
        a->type == LIBMATTI_MC_DF_TYPE_CONSTANT ? a : b;
    if (folded != nonConstant)
      LIBMATTI_MC_DensityFunction_Free(folded);
    return (LIBMATTI_MC_DensityFunction *)self;
  }

  LIBMATTI_MC_DensityFunction_Ap2 *self =
      (LIBMATTI_MC_DensityFunction_Ap2 *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_AP2;
  self->base.refcount = 1;
  self->base.minValue = minValue;
  self->base.maxValue = maxValue;
  self->op = type;
  self->left = a;
  self->right = b;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newAdd(LIBMATTI_MC_DensityFunction *a,
                                   LIBMATTI_MC_DensityFunction *b) {
  return two_arg_create(LIBMATTI_MC_DF_TWOARG_ADD, a, b);
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newMul(LIBMATTI_MC_DensityFunction *a,
                                   LIBMATTI_MC_DensityFunction *b) {
  return two_arg_create(LIBMATTI_MC_DF_TWOARG_MUL, a, b);
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newMin(LIBMATTI_MC_DensityFunction *a,
                                   LIBMATTI_MC_DensityFunction *b) {
  return two_arg_create(LIBMATTI_MC_DF_TWOARG_MIN, a, b);
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newMax(LIBMATTI_MC_DensityFunction *a,
                                   LIBMATTI_MC_DensityFunction *b) {
  return two_arg_create(LIBMATTI_MC_DF_TWOARG_MAX, a, b);
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newClamp(LIBMATTI_MC_DensityFunction *input,
                                     double min, double max) {
  if (!input)
    return LIBMATTI_MC_DensityFunction_newConstant(min);
  LIBMATTI_MC_DensityFunction_Mapped *self =
      (LIBMATTI_MC_DensityFunction_Mapped *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_CLAMP;
  self->base.refcount = 1;
  self->base.minValue = min;
  self->base.maxValue = max;
  self->mapType = LIBMATTI_MC_DF_MAPPED_ABS;
  self->input = input;
  self->minVal = min;
  self->maxVal = max;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newMapped(LIBMATTI_MC_DensityFunction *input,
                                      LIBMATTI_MC_DF_MappedType mapType) {
  if (!input)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_Mapped *self =
      (LIBMATTI_MC_DensityFunction_Mapped *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;

  // Java: Mapped.create bounds.
  const double d0 = input->minValue;
  const double d1 = input->maxValue;
  const double d2 = mapped_transform(mapType, d0);
  const double d3 = mapped_transform(mapType, d1);
  double outMin;
  double outMax;
  if (mapType == LIBMATTI_MC_DF_MAPPED_INVERT) {
    if (d0 < 0.0 && d1 > 0.0) {
      outMin = -INFINITY;
      outMax = INFINITY;
    } else {
      outMin = d3;
      outMax = d2;
    }
  } else if (mapType == LIBMATTI_MC_DF_MAPPED_ABS ||
             mapType == LIBMATTI_MC_DF_MAPPED_SQUARE) {
    outMin = fmax(0.0, d0);
    outMax = fmax(d2, d3);
  } else {
    outMin = d2;
    outMax = d3;
  }

  self->base.type = LIBMATTI_MC_DF_TYPE_MAPPED;
  self->base.refcount = 1;
  self->base.minValue = outMin;
  self->base.maxValue = outMax;
  self->mapType = mapType;
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newNoise(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise, double xzScale,
    double yScale) {
  if (!noise.getValue)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_Noise *self =
      (LIBMATTI_MC_DensityFunction_Noise *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_NOISE;
  self->base.refcount = 1;
  self->base.minValue = -noise.maxValue;
  self->base.maxValue = noise.maxValue;
  self->noise = noise;
  self->xzScale = xzScale;
  self->yScale = yScale;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newInterpolated(
    LIBMATTI_MC_DensityFunction *input) {
  if (!input)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_Interpolated *self =
      (LIBMATTI_MC_DensityFunction_Interpolated *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_INTERPOLATED;
  self->base.refcount = 1;
  self->base.minValue = input->minValue;
  self->base.maxValue = input->maxValue;
  self->input = input;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newFlatCache(
    LIBMATTI_MC_DensityFunction *input, int precompute) {
  if (!input)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_FlatCache *self =
      (LIBMATTI_MC_DensityFunction_FlatCache *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_FLAT_CACHE;
  self->base.refcount = 1;
  self->base.minValue = input->minValue;
  self->base.maxValue = input->maxValue;
  self->input = input;
  self->values = NULL;
  self->sizeXZ = 0;
  self->precompute = precompute;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newEndIsland(int64_t seed) {
  LIBMATTI_MC_DensityFunction_EndIsland *self =
      (LIBMATTI_MC_DensityFunction_EndIsland *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;

  // Java: EndIslandDensityFunction(long)
  //   RandomSource random = new LegacyRandomSource(seed);
  //   random.consumeCount(17292);
  //   this.islandNoise = new SimplexNoise(random);
  LIBMATTI_MC_RandomSource *random = LIBMATTI_MC_RandomSource_Create((uint64_t)seed);
  self->islandNoise =
      (LIBMATTI_MC_SimplexNoise *)calloc(1, sizeof(LIBMATTI_MC_SimplexNoise));
  if (random && self->islandNoise) {
    for (int i = 0; i < 17292; i++)
      (void)LIBMATTI_MC_RandomSource_NextIntUnbounded(random);
    LIBMATTI_MC_SimplexNoise_Init(self->islandNoise, random);
  }
  LIBMATTI_MC_RandomSource_Free(random);

  self->base.type = LIBMATTI_MC_DF_TYPE_END_ISLAND;
  self->base.refcount = 1;
  self->base.minValue = -0.84375;
  self->base.maxValue = 0.5625;
  self->seed = seed;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_DensityFunction_newWeirdScaledSampler(
    LIBMATTI_MC_DensityFunction *input,
    LIBMATTI_MC_DensityFunction_NoiseHolder noise, int rarityType) {
  if (!input)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_WeirdScaledSampler *self =
      (LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  // Java: RarityValueMapper.maxRarity (TYPE1 2.0, TYPE2 3.0)
  self->base.type = LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER;
  self->base.refcount = 1;
  self->base.minValue = 0.0;
  self->maxRarity = rarityType == LIBMATTI_MC_DF_RARITY_TYPE2 ? 3.0 : 2.0;
  self->base.maxValue = self->maxRarity * noise.maxValue;
  self->input = input;
  self->noise = noise;
  self->rarityType = (LIBMATTI_MC_DF_RarityMapperType)rarityType;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newFindTopSurface(
    LIBMATTI_MC_DensityFunction *density,
    LIBMATTI_MC_DensityFunction *upperBound, int lowerBound, int cellHeight) {
  if (!density)
    return LIBMATTI_MC_DensityFunction_newConstant(0.0);
  LIBMATTI_MC_DensityFunction_FindTopSurface *self =
      (LIBMATTI_MC_DensityFunction_FindTopSurface *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE;
  self->base.refcount = 1;
  self->base.minValue = (double)lowerBound;
  self->base.maxValue =
      fmax((double)lowerBound, upperBound ? upperBound->maxValue : 0.0);
  self->density = density;
  self->upperBound = upperBound;
  self->lowerBound = lowerBound;
  self->cellHeight = cellHeight;
  return (LIBMATTI_MC_DensityFunction *)self;
}

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newSpline(
    LIBMATTI_MC_CubicSpline *spline, LIBMATTI_MC_DensityFunction *coordinate) {
  LIBMATTI_MC_DensityFunction_Spline *self =
      (LIBMATTI_MC_DensityFunction_Spline *)calloc(1, sizeof(*self));
  if (!self)
    return NULL;
  self->base.type = LIBMATTI_MC_DF_TYPE_SPLINE;
  self->base.refcount = 1;
  self->base.minValue = (double)LIBMATTI_MC_CubicSpline_MinValue(spline);
  self->base.maxValue = (double)LIBMATTI_MC_CubicSpline_MaxValue(spline);
  self->spline = spline;
  self->coordinate = coordinate;
  return (LIBMATTI_MC_DensityFunction *)self;
}

// ---------------------------------------------------------------------------
// Memory management
// ---------------------------------------------------------------------------


typedef struct GraphList {
  LIBMATTI_MC_DensityFunction **items;
  int count;
  int capacity;
} GraphList;

static int graph_contains(const GraphList *list,
                          const LIBMATTI_MC_DensityFunction *func) {
  for (int i = 0; i < list->count; i++)
    if (list->items[i] == func)
      return 1;
  return 0;
}

static void graph_push(GraphList *list, LIBMATTI_MC_DensityFunction *func) {
  if (graph_contains(list, func))
    return;
  if (list->count == list->capacity) {
    int next = list->capacity ? list->capacity * 2 : 64;
    LIBMATTI_MC_DensityFunction **items = (LIBMATTI_MC_DensityFunction **)
        realloc(list->items, sizeof(*items) * (size_t) next);
    if (!items)
      return;
    list->items = items;
    list->capacity = next;
  }
  list->items[list->count++] = func;
}

static void graph_collect(LIBMATTI_MC_DensityFunction *func, GraphList *list);

static void graph_collect_coordinate(void *coordinate, void *context) {
  if (coordinate)
    graph_collect((LIBMATTI_MC_DensityFunction *)coordinate,
                  (GraphList *)context);
}

static void graph_collect(LIBMATTI_MC_DensityFunction *func, GraphList *list) {
  if (!func || graph_contains(list, func))
    return;
  graph_push(list, func);
  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_AP2: {
    LIBMATTI_MC_DensityFunction_Ap2 *a =
        (LIBMATTI_MC_DensityFunction_Ap2 *)func;
    graph_collect(a->left, list);
    graph_collect(a->right, list);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_MUL_OR_ADD:
    graph_collect(((LIBMATTI_MC_DensityFunction_MulOrAdd *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_CLAMP:
  case LIBMATTI_MC_DF_TYPE_MAPPED:
    graph_collect(((LIBMATTI_MC_DensityFunction_Mapped *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE: {
    LIBMATTI_MC_DensityFunction_ShiftedNoise *s =
        (LIBMATTI_MC_DensityFunction_ShiftedNoise *)func;
    graph_collect(s->shiftX, list);
    graph_collect(s->shiftY, list);
    graph_collect(s->shiftZ, list);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_RANGE_CHOICE: {
    LIBMATTI_MC_DensityFunction_RangeChoice *r =
        (LIBMATTI_MC_DensityFunction_RangeChoice *)func;
    graph_collect(r->input, list);
    graph_collect(r->whenInRange, list);
    graph_collect(r->whenOutOfRange, list);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_SPLINE:
    graph_collect(((LIBMATTI_MC_DensityFunction_Spline *)func)->coordinate,
                  list);
    break;
  case LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER:
    graph_collect(
        ((LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_BLEND_DENSITY:
    graph_collect(((LIBMATTI_MC_DensityFunction_BlendDensity *)func)->input,
                  list);
    break;
  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER:
    graph_collect(((LIBMATTI_MC_DensityFunction_HolderHolder *)func)->inner,
                  list);
    break;
  case LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE: {
    LIBMATTI_MC_DensityFunction_FindTopSurface *f =
        (LIBMATTI_MC_DensityFunction_FindTopSurface *)func;
    graph_collect(f->density, list);
    graph_collect(f->upperBound, list);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED:
    graph_collect(((LIBMATTI_MC_DensityFunction_Interpolated *)func)->input,
                  list);
    break;
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE:
    graph_collect(((LIBMATTI_MC_DensityFunction_FlatCache *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_2D:
    graph_collect(((LIBMATTI_MC_DensityFunction_Cache2D *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE:
    graph_collect(((LIBMATTI_MC_DensityFunction_CacheOnce *)func)->input, list);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL:
    graph_collect(
        ((LIBMATTI_MC_DensityFunction_CacheAllInCell *)func)->input, list);
    break;
  default:
    break;
  }
}

// Frees one node's own storage without touching its children.
static void graph_free_shallow(LIBMATTI_MC_DensityFunction *func) {
  if (!func)
    return;
  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)func;
    if (f->chunk) {
      for (int i = 0; i < f->sliceWidth; i++) {
        free(f->slice0 ? f->slice0[i] : NULL);
        free(f->slice1 ? f->slice1[i] : NULL);
      }
      free(f->slice0);
      free(f->slice1);
    }
    break;
  }
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)func;
    if (!f->chunk)
      free(f->values);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE:
    free(((LIBMATTI_MC_DensityFunction_CacheOnce *)func)->lastArray);
    break;
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *f =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)func;
    if (!f->chunk)
      free(f->values);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_END_ISLAND:
    free(((LIBMATTI_MC_DensityFunction_EndIsland *)func)->islandNoise);
    break;
  case LIBMATTI_MC_DF_TYPE_BLENDED_NOISE: {
    LIBMATTI_MC_DensityFunction_BlendedNoise *b =
        (LIBMATTI_MC_DensityFunction_BlendedNoise *)func;
    if (b->noise) {
      LIBMATTI_MC_BlendedNoise_Free(b->noise);
      free(b->noise);
    }
    break;
  }
  default:
    break;
  }
  free(func);
}

void LIBMATTI_MC_DensityFunction_FreeGraph(LIBMATTI_MC_DensityFunction **roots,
                                           int rootCount) {
  GraphList list = {0};
  for (int i = 0; i < rootCount; i++)
    graph_collect(roots ? roots[i] : NULL, &list);
  // Spline coordinates (continents/erosion/ridges/folded) are only reachable
  // through the CubicSpline tree, so visit them before freeing.
  for (int i = 0; i < list.count; i++)
    if (list.items[i]->type == LIBMATTI_MC_DF_TYPE_SPLINE)
      LIBMATTI_MC_CubicSpline_VisitCoordinates(
          ((LIBMATTI_MC_DensityFunction_Spline *)list.items[i])->spline,
          graph_collect_coordinate, &list);
  // Splines are a shared DAG; free each reachable spline exactly once.
  LIBMATTI_MC_CubicSpline **splines = NULL;
  int splineCount = 0;
  int splineCapacity = 0;
  for (int i = 0; i < list.count; i++) {
    if (list.items[i]->type != LIBMATTI_MC_DF_TYPE_SPLINE)
      continue;
    LIBMATTI_MC_CubicSpline *spline =
        ((LIBMATTI_MC_DensityFunction_Spline *)list.items[i])->spline;
    int seen = 0;
    for (int j = 0; j < splineCount; j++)
      if (splines[j] == spline) { seen = 1; break; }
    if (seen)
      continue;
    if (splineCount == splineCapacity) {
      int next = splineCapacity ? splineCapacity * 2 : 16;
      LIBMATTI_MC_CubicSpline **grown = (LIBMATTI_MC_CubicSpline **)
          realloc(splines, sizeof(*grown) * (size_t) next);
      if (!grown)
        break;
      splines = grown;
      splineCapacity = next;
    }
    splines[splineCount++] = spline;
  }
  LIBMATTI_MC_CubicSpline_FreeUnique(splines, splineCount);
  free(splines);
  for (int i = 0; i < list.count; i++)
    graph_free_shallow(list.items[i]);
  free(list.items);
}

void LIBMATTI_MC_DensityFunction_Free(LIBMATTI_MC_DensityFunction *func) {
  if (!func)
    return;
  if (func->refcount > 1) {
    func->refcount--;
    return;
  }

  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_AP2: {
    LIBMATTI_MC_DensityFunction_Ap2 *a =
        (LIBMATTI_MC_DensityFunction_Ap2 *)func;
    // Right first: shared operands are retained, so the outer left reference
    // is released last.
    LIBMATTI_MC_DensityFunction_Free(a->right);
    LIBMATTI_MC_DensityFunction_Free(a->left);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_MUL_OR_ADD:
    LIBMATTI_MC_DensityFunction_Free(
        ((LIBMATTI_MC_DensityFunction_MulOrAdd *)func)->input);
    break;
  case LIBMATTI_MC_DF_TYPE_CLAMP:
  case LIBMATTI_MC_DF_TYPE_MAPPED:
    LIBMATTI_MC_DensityFunction_Free(
        ((LIBMATTI_MC_DensityFunction_Mapped *)func)->input);
    break;
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)func;
    // A chunk-owned interpolator frees only its slices; the chunk frees the
    // wrapper itself through wrappedValues.
    if (f->chunk) {
      for (int i = 0; i < f->sliceWidth; i++) {
        free(f->slice0 ? f->slice0[i] : NULL);
        free(f->slice1 ? f->slice1[i] : NULL);
      }
      free(f->slice0);
      free(f->slice1);
    } else {
      LIBMATTI_MC_DensityFunction_Free(f->input);
    }
    break;
  }
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)func;
    if (!f->chunk)
      LIBMATTI_MC_DensityFunction_Free(f->input);
    free(f->values);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_2D: {
    LIBMATTI_MC_DensityFunction_Cache2D *f =
        (LIBMATTI_MC_DensityFunction_Cache2D *)func;
    if (!f->chunk)
      LIBMATTI_MC_DensityFunction_Free(f->input);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *f =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)func;
    if (!f->chunk)
      LIBMATTI_MC_DensityFunction_Free(f->input);
    free(f->lastArray);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *f =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)func;
    if (!f->chunk)
      LIBMATTI_MC_DensityFunction_Free(f->input);
    free(f->values);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_BLEND_DENSITY:
    LIBMATTI_MC_DensityFunction_Free(
        ((LIBMATTI_MC_DensityFunction_BlendDensity *)func)->input);
    break;
  case LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER:
    LIBMATTI_MC_DensityFunction_Free(
        ((LIBMATTI_MC_DensityFunction_WeirdScaledSampler *)func)->input);
    break;
  case LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE: {
    LIBMATTI_MC_DensityFunction_ShiftedNoise *s =
        (LIBMATTI_MC_DensityFunction_ShiftedNoise *)func;
    LIBMATTI_MC_DensityFunction_Free(s->shiftX);
    LIBMATTI_MC_DensityFunction_Free(s->shiftY);
    LIBMATTI_MC_DensityFunction_Free(s->shiftZ);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_RANGE_CHOICE: {
    LIBMATTI_MC_DensityFunction_RangeChoice *r =
        (LIBMATTI_MC_DensityFunction_RangeChoice *)func;
    LIBMATTI_MC_DensityFunction_Free(r->input);
    LIBMATTI_MC_DensityFunction_Free(r->whenInRange);
    LIBMATTI_MC_DensityFunction_Free(r->whenOutOfRange);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER:
    LIBMATTI_MC_DensityFunction_Free(
        ((LIBMATTI_MC_DensityFunction_HolderHolder *)func)->inner);
    break;
  case LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE: {
    LIBMATTI_MC_DensityFunction_FindTopSurface *f =
        (LIBMATTI_MC_DensityFunction_FindTopSurface *)func;
    LIBMATTI_MC_DensityFunction_Free(f->density);
    LIBMATTI_MC_DensityFunction_Free(f->upperBound);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_SPLINE: {
    LIBMATTI_MC_DensityFunction_Spline *s =
        (LIBMATTI_MC_DensityFunction_Spline *)func;
    LIBMATTI_MC_CubicSpline_Free(s->spline);
    LIBMATTI_MC_DensityFunction_Free(s->coordinate);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_END_ISLAND:
    free(((LIBMATTI_MC_DensityFunction_EndIsland *)func)->islandNoise);
    break;
  case LIBMATTI_MC_DF_TYPE_BLENDED_NOISE: {
    LIBMATTI_MC_DensityFunction_BlendedNoise *b =
        (LIBMATTI_MC_DensityFunction_BlendedNoise *)func;
    if (b->noise) {
      LIBMATTI_MC_BlendedNoise_Free(b->noise);
      free(b->noise);
    }
    break;
  }
  default:
    break;
  }

  free(func);
}
