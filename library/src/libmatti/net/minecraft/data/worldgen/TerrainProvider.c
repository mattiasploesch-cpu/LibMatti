#include "libmatti/net/minecraft/data/worldgen/TerrainProvider.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunctions.h"

#include <math.h>
#include <stdlib.h>

typedef float (*Transform)(float);
static float identity(float v) { return v; }
static float amp_offset(float v) { return v < 0.0F ? v : v * 2.0F; }
static float amp_factor(float v) { return 1.25F - 6.25F / (v + 5.0F); }
static float amp_jagged(float v) { return v * 2.0F; }

// Java: CubicSpline.Builder
typedef struct {
    float loc;
    LIBMATTI_MC_CubicSpline *value;
    float deriv;
} Point;

typedef struct {
    LIBMATTI_MC_DensityFunction *coord;
    Transform transform;
    Point *points;
    int count;
    int capacity;
} Builder;

static Builder builder_new(LIBMATTI_MC_DensityFunction *coord, Transform transform)
{
    Builder b;
    b.coord = coord;
    b.transform = transform ? transform : identity;
    b.points = NULL;
    b.count = 0;
    b.capacity = 0;
    return b;
}

static int builder_push(Builder *b, float loc, LIBMATTI_MC_CubicSpline *value,
                        float deriv)
{
    if (b->count == b->capacity) {
        int next = b->capacity ? b->capacity * 2 : 16;
        Point *p = (Point *)realloc(b->points, sizeof(Point) * (size_t) next);
        if (!p)
            return 0;
        b->points = p;
        b->capacity = next;
    }
    b->points[b->count].loc = loc;
    b->points[b->count].value = value;
    b->points[b->count].deriv = deriv;
    b->count++;
    return 1;
}

static void add_value(Builder *b, float loc, float value)
{
    builder_push(b, loc, LIBMATTI_MC_CubicSpline_Constant(b->transform(value)), 0.0F);
}

static void add_value_d(Builder *b, float loc, float value, float deriv)
{
    builder_push(b, loc, LIBMATTI_MC_CubicSpline_Constant(b->transform(value)), deriv);
}

static void add_spline(Builder *b, float loc, LIBMATTI_MC_CubicSpline *value)
{
    builder_push(b, loc, value, 0.0F);
}

static LIBMATTI_MC_CubicSpline *builder_build(Builder *b)
{
    if (b->count == 0)
        return NULL;
    float *locs = (float *)malloc(sizeof(float) * (size_t) b->count);
    float *derivs = (float *)malloc(sizeof(float) * (size_t) b->count);
    LIBMATTI_MC_CubicSpline **values = (LIBMATTI_MC_CubicSpline **)malloc(
        sizeof(LIBMATTI_MC_CubicSpline *) * (size_t) b->count);
    for (int i = 0; i < b->count; i++) {
        locs[i] = b->points[i].loc;
        derivs[i] = b->points[i].deriv;
        values[i] = b->points[i].value;
    }
    LIBMATTI_MC_CubicSpline *result = LIBMATTI_MC_DensityFunctions_splineMultipoint(
        b->coord, b->count, locs, values, derivs);
    free(locs);
    free(derivs);
    free(values);
    free(b->points);
    b->points = NULL;
    b->count = b->capacity = 0;
    return result;
}

// Java: NoiseRouterData.peaksAndValleys(float)
float LIBMATTI_MC_TerrainProvider_peaksAndValleysFloat(float value)
{
    return -(fabsf(fabsf(value) - 0.6666667F) - 0.33333334F) * 3.0F;
}

static float calculate_slope(float y0, float y1, float x0, float x1)
{
    return (y1 - y0) / (x1 - x0);
}

static float mountain_continentalness(float continentalness, float ridge,
                                      float zeroPoint)
{
    float f2 = 1.0F - (1.0F - ridge) * 0.5F;
    float f3 = 0.5F * (1.0F - ridge);
    float f4 = (continentalness + 1.17F) * 0.46082947F;
    float f5 = f4 * f2 - f3;
    return continentalness < zeroPoint ? fmaxf(f5, -0.2222F) : fmaxf(f5, 0.0F);
}

static float mountain_zero_point(float ridge)
{
    float f2 = 1.0F - (1.0F - ridge) * 0.5F;
    float f3 = 0.5F * (1.0F - ridge);
    return f3 / (0.46082947F * f2) - 1.17F;
}

static LIBMATTI_MC_CubicSpline *build_weirdness_jaggedness(
    LIBMATTI_MC_DensityFunction *coord, float factor, Transform transform)
{
    Builder b = builder_new(coord, transform);
    add_value(&b, -0.01F, 0.63F * factor);
    add_value(&b, 0.01F, 0.3F * factor);
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *build_ridge_jaggedness(
    LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, float factorHigh,
    float factorLow, Transform transform)
{
    float f = LIBMATTI_MC_TerrainProvider_peaksAndValleysFloat(0.4F);
    float f1 = LIBMATTI_MC_TerrainProvider_peaksAndValleysFloat(0.56666666F);
    float f2 = (f + f1) / 2.0F;
    Builder b = builder_new(ridgesFolded, transform);
    add_value(&b, f, 0.0F);
    if (factorLow > 0.0F)
        add_spline(&b, f2, build_weirdness_jaggedness(ridges, factorLow, transform));
    else
        add_value(&b, f2, 0.0F);
    if (factorHigh > 0.0F)
        add_spline(&b, 1.0F, build_weirdness_jaggedness(ridges, factorHigh, transform));
    else
        add_value(&b, 1.0F, 0.0F);
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *build_erosion_jaggedness(
    LIBMATTI_MC_DensityFunction *erosion, LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, float high, float low,
    float lowFolded, Transform transform)
{
    LIBMATTI_MC_CubicSpline *s0 =
        build_ridge_jaggedness(ridges, ridgesFolded, high, lowFolded, transform);
    LIBMATTI_MC_CubicSpline *s1 =
        build_ridge_jaggedness(ridges, ridgesFolded, low, lowFolded, transform);
    Builder b = builder_new(erosion, transform);
    add_spline(&b, -1.0F, s0);
    add_spline(&b, -0.78F, s1);
    add_spline(&b, -0.5775F, s1);
    add_value(&b, -0.375F, 0.0F);
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *build_mountain_ridge(
    LIBMATTI_MC_DensityFunction *ridgesFolded, float ridge, int useZero,
    Transform transform)
{
    Builder b = builder_new(ridgesFolded, transform);
    float f2 = mountain_continentalness(-1.0F, ridge, -0.7F);
    float f4 = mountain_continentalness(1.0F, ridge, -0.7F);
    float f5 = mountain_zero_point(ridge);
    if (-0.65F < f5 && f5 < 1.0F) {
        float f14 = mountain_continentalness(-0.65F, ridge, -0.7F);
        float f9 = mountain_continentalness(-0.75F, ridge, -0.7F);
        float f10 = calculate_slope(f2, f9, -1.0F, -0.75F);
        add_value_d(&b, -1.0F, f2, f10);
        add_value(&b, -0.75F, f9);
        add_value(&b, -0.65F, f14);
        float f11 = mountain_continentalness(f5, ridge, -0.7F);
        float f12 = calculate_slope(f11, f4, f5, 1.0F);
        add_value(&b, f5 - 0.01F, f11);
        add_value_d(&b, f5, f11, f12);
        add_value_d(&b, 1.0F, f4, f12);
    } else {
        float f7 = calculate_slope(f2, f4, -1.0F, 1.0F);
        if (useZero) {
            add_value(&b, -1.0F, fmaxf(0.2F, f2));
            add_value_d(&b, 0.0F, LIBMATTI_MC_Mth_Lerp(0.5F, f2, f4), f7);
        } else {
            add_value_d(&b, -1.0F, f2, f7);
        }
        add_value_d(&b, 1.0F, f4, f7);
    }
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *ridge_spline(
    LIBMATTI_MC_DensityFunction *ridgesFolded, float v0, float v1, float v2,
    float v3, float v4, float v5, Transform transform)
{
    float f = fmaxf(0.5F * (v1 - v0), v5);
    float f1 = 5.0F * (v2 - v1);
    Builder b = builder_new(ridgesFolded, transform);
    add_value_d(&b, -1.0F, v0, f);
    add_value_d(&b, -0.4F, v1, fminf(f, f1));
    add_value_d(&b, 0.0F, v2, f1);
    add_value_d(&b, 0.4F, v3, 2.0F * (v3 - v2));
    add_value_d(&b, 1.0F, v4, 0.7F * (v4 - v3));
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *build_erosion_offset(
    LIBMATTI_MC_DensityFunction *erosion, LIBMATTI_MC_DensityFunction *ridgesFolded,
    float v0, float v1, float v2, float v3, float v4, float v5,
    int useZero, int useMid, Transform transform)
{
    LIBMATTI_MC_CubicSpline *s0 = build_mountain_ridge(
        ridgesFolded, LIBMATTI_MC_Mth_Lerp(v3, 0.6F, 1.5F), useMid, transform);
    LIBMATTI_MC_CubicSpline *s1 = build_mountain_ridge(
        ridgesFolded, LIBMATTI_MC_Mth_Lerp(v3, 0.6F, 1.0F), useMid, transform);
    LIBMATTI_MC_CubicSpline *s2 =
        build_mountain_ridge(ridgesFolded, v3, useMid, transform);
    LIBMATTI_MC_CubicSpline *s3 = ridge_spline(
        ridgesFolded, v0 - 0.15F, 0.5F * v3, LIBMATTI_MC_Mth_Lerp(0.5F, 0.5F, 0.5F) * v3,
        0.5F * v3, 0.6F * v3, 0.5F, transform);
    LIBMATTI_MC_CubicSpline *s4 = ridge_spline(
        ridgesFolded, v0, v4 * v3, v1 * v3, 0.5F * v3, 0.6F * v3, 0.5F, transform);
    LIBMATTI_MC_CubicSpline *s5 = ridge_spline(
        ridgesFolded, v0, v4, v4, v1, v2, 0.5F, transform);
    LIBMATTI_MC_CubicSpline *s7 = ridge_spline(
        ridgesFolded, -0.02F, v5, v5, v1, v2, 0.0F, transform);
    Builder b = builder_new(erosion, transform);
    add_spline(&b, -0.85F, s0);
    add_spline(&b, -0.7F, s1);
    add_spline(&b, -0.4F, s2);
    add_spline(&b, -0.35F, s3);
    add_spline(&b, -0.1F, s4);
    add_spline(&b, 0.2F, s5);
    if (useZero) {
        LIBMATTI_MC_CubicSpline *s6 = ridge_spline(
            ridgesFolded, v0, v4, v4, v1, v2, 0.5F, transform);
        Builder mid = builder_new(ridgesFolded, transform);
        add_value(&mid, -1.0F, v0);
        add_spline(&mid, -0.4F, s5);
        add_value(&mid, 0.0F, v2 + 0.07F);
        LIBMATTI_MC_CubicSpline *s7b = builder_build(&mid);
        add_spline(&b, 0.4F, s6);
        add_spline(&b, 0.45F, s7b);
        add_spline(&b, 0.55F, s7b);
        add_spline(&b, 0.58F, s6);
    }
    add_spline(&b, 0.7F, s7);
    return builder_build(&b);
}

static LIBMATTI_MC_CubicSpline *get_erosion_factor(
    LIBMATTI_MC_DensityFunction *continentalness, LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridges, float base, int withRidge,
    Transform transform)
{
    Builder c = builder_new(erosion, transform);
    add_value(&c, -0.2F, 6.3F);
    add_value(&c, 0.2F, base);
    LIBMATTI_MC_CubicSpline *s0 = builder_build(&c);
    Builder b = builder_new(continentalness, transform);
    add_spline(&b, -0.6F, s0);
    Builder l = builder_new(erosion, transform);
    add_value(&l, -0.05F, 6.3F);
    add_value(&l, 0.05F, 2.67F);
    add_spline(&b, -0.5F, builder_build(&l));
    add_spline(&b, -0.35F, s0);
    add_spline(&b, -0.25F, s0);
    Builder r = builder_new(erosion, transform);
    add_value(&r, -0.05F, 2.67F);
    add_value(&r, 0.05F, 6.3F);
    add_spline(&b, -0.1F, builder_build(&r));
    add_spline(&b, 0.03F, s0);
    if (withRidge) {
        Builder c1 = builder_new(erosion, transform);
        add_value(&c1, 0.0F, base);
        add_value(&c1, 0.1F, 0.625F);
        LIBMATTI_MC_CubicSpline *s1 = builder_build(&c1);
        Builder c2 = builder_new(ridges, transform);
        add_value(&c2, -0.9F, base);
        add_spline(&c2, -0.69F, s1);
        LIBMATTI_MC_CubicSpline *s2 = builder_build(&c2);
        add_value(&b, 0.35F, base);
        add_spline(&b, 0.45F, s2);
        add_spline(&b, 0.55F, s2);
        add_value(&b, 0.62F, base);
    } else {
        Builder c3 = builder_new(ridges, transform);
        add_spline(&c3, -0.7F, s0);
        add_value(&c3, -0.15F, 1.37F);
        LIBMATTI_MC_CubicSpline *s3 = builder_build(&c3);
        Builder c4 = builder_new(ridges, transform);
        add_spline(&c4, 0.45F, s0);
        add_value(&c4, 0.7F, 1.56F);
        LIBMATTI_MC_CubicSpline *s4 = builder_build(&c4);
        add_spline(&b, 0.05F, s4);
        add_spline(&b, 0.4F, s4);
        add_spline(&b, 0.45F, s3);
        add_spline(&b, 0.55F, s3);
        add_value(&b, 0.58F, base);
    }
    return builder_build(&b);
}

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldOffset(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified)
{
    Transform tf = amplified ? amp_offset : identity;
    LIBMATTI_MC_CubicSpline *s0 = build_erosion_offset(
        erosion, ridgesFolded, -0.15F, 0.0F, 0.0F, 0.1F, 0.0F, -0.03F, 0, 0, tf);
    LIBMATTI_MC_CubicSpline *s1 = build_erosion_offset(
        erosion, ridgesFolded, -0.1F, 0.03F, 0.1F, 0.1F, 0.01F, -0.03F, 0, 0, tf);
    LIBMATTI_MC_CubicSpline *s2 = build_erosion_offset(
        erosion, ridgesFolded, -0.1F, 0.03F, 0.1F, 0.7F, 0.01F, -0.03F, 1, 1, tf);
    LIBMATTI_MC_CubicSpline *s3 = build_erosion_offset(
        erosion, ridgesFolded, -0.05F, 0.03F, 0.1F, 1.0F, 0.01F, 0.01F, 1, 1, tf);
    Builder b = builder_new(continentalness, tf);
    add_value(&b, -1.1F, 0.044F);
    add_value(&b, -1.02F, -0.2222F);
    add_value(&b, -0.51F, -0.2222F);
    add_value(&b, -0.44F, -0.12F);
    add_value(&b, -0.18F, -0.12F);
    add_spline(&b, -0.16F, s0);
    add_spline(&b, -0.15F, s0);
    add_spline(&b, -0.1F, s1);
    add_spline(&b, 0.25F, s2);
    add_spline(&b, 1.0F, s3);
    return builder_build(&b);
}

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldFactor(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified)
{
    (void) ridgesFolded;
    Transform tf = amplified ? amp_factor : identity;
    Builder b = builder_new(continentalness, identity);
    add_value(&b, -0.19F, 3.95F);
    add_spline(&b, -0.15F, get_erosion_factor(continentalness, erosion, ridges, 6.25F, 1, identity));
    add_spline(&b, -0.1F, get_erosion_factor(continentalness, erosion, ridges, 5.47F, 1, tf));
    add_spline(&b, 0.03F, get_erosion_factor(continentalness, erosion, ridges, 5.08F, 1, tf));
    add_spline(&b, 0.06F, get_erosion_factor(continentalness, erosion, ridges, 4.69F, 0, tf));
    return builder_build(&b);
}

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldJaggedness(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified)
{
    Transform tf = amplified ? amp_jagged : identity;
    Builder b = builder_new(continentalness, tf);
    add_value(&b, -0.11F, 0.0F);
    add_spline(&b, 0.03F, build_erosion_jaggedness(erosion, ridges, ridgesFolded,
                                                   1.0F, 0.5F, 0.0F, tf));
    add_spline(&b, 0.65F, build_erosion_jaggedness(erosion, ridges, ridgesFolded,
                                                   1.0F, 1.0F, 1.0F, tf));
    return builder_build(&b);
}
