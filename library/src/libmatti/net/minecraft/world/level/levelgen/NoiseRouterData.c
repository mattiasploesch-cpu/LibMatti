#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouterData.h"

#include "libmatti/net/minecraft/data/worldgen/TerrainProvider.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunctions.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/BlendedNoise.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/NormalNoise.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct NoiseEntry {
    const char *name;
    int firstOctave;
    const double *amplitudes;
    int count;
    LIBMATTI_MC_NormalNoise *noise;
} NoiseEntry;

static const double A1[] = {1.0};
static const double A_SHIFT[] = {1.0, 1.0, 1.0, 0.0};
static const double A_TEMP[] = {1.5, 0.0, 1.0, 0.0, 0.0, 0.0};
static const double A_VEG[] = {1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
static const double A_CONT[] = {1.0, 1.0, 2.0, 2.0, 2.0, 1.0, 1.0, 1.0, 1.0};
static const double A_EROSION[] = {1.0, 1.0, 0.0, 1.0, 1.0};
static const double A_RIDGE[] = {1.0, 2.0, 1.0, 0.0, 0.0, 0.0};
static const double A_JAGGED[] = {1, 1, 1, 1, 1, 1, 1, 1,
                                  1, 1, 1, 1, 1, 1, 1, 1};
static const double A_ENTRANCE[] = {0.4, 0.5, 1.0};
static const double A_CHEESE[] = {0.5, 1.0, 2.0, 1.0, 2.0, 1.0, 0.0, 2.0, 0.0};
static const double A_PILLAR[] = {1.0, 1.0};
static const double A_TEMP_L[] = {1.5, 0.0, 1.0, 0.0, 0.0, 0.0};
static const double A_VEG_L[] = {1.0, 1.0, 0.0, 0.0, 0.0, 0.0};
static const double A_CONT_L[] = {1.0, 1.0, 2.0, 2.0, 2.0, 1.0, 1.0, 1.0, 1.0};
static const double A_ERO_L[] = {1.0, 1.0, 0.0, 1.0, 1.0};

#define ENTRY(n, fo, a) {n, fo, a, (int) (sizeof(a) / sizeof((a)[0])), NULL}

static NoiseEntry NOISES[] = {
    ENTRY("minecraft:aquifer_barrier", -3, A1),
    ENTRY("minecraft:aquifer_fluid_level_floodedness", -7, A1),
    ENTRY("minecraft:aquifer_fluid_level_spread", -5, A1),
    ENTRY("minecraft:aquifer_lava", -1, A1),
    ENTRY("minecraft:shift", -3, A_SHIFT),
    ENTRY("minecraft:temperature", -10, A_TEMP),
    ENTRY("minecraft:vegetation", -8, A_VEG),
    ENTRY("minecraft:continentalness", -9, A_CONT),
    ENTRY("minecraft:erosion", -9, A_EROSION),
    ENTRY("minecraft:ridge", -7, A_RIDGE),
    ENTRY("minecraft:jagged", -16, A_JAGGED),
    ENTRY("minecraft:spaghetti_roughness", -5, A1),
    ENTRY("minecraft:spaghetti_roughness_modulator", -8, A1),
    ENTRY("minecraft:spaghetti_2d", -7, A1),
    ENTRY("minecraft:spaghetti_2d_elevation", -8, A1),
    ENTRY("minecraft:spaghetti_2d_modulator", -11, A1),
    ENTRY("minecraft:spaghetti_2d_thickness", -11, A1),
    ENTRY("minecraft:spaghetti_3d_1", -7, A1),
    ENTRY("minecraft:spaghetti_3d_2", -7, A1),
    ENTRY("minecraft:spaghetti_3d_rarity", -11, A1),
    ENTRY("minecraft:spaghetti_3d_thickness", -8, A1),
    ENTRY("minecraft:cave_entrance", -7, A_ENTRANCE),
    ENTRY("minecraft:cave_layer", -8, A1),
    ENTRY("minecraft:cave_cheese", -8, A_CHEESE),
    ENTRY("minecraft:noodle", -8, A1),
    ENTRY("minecraft:noodle_thickness", -8, A1),
    ENTRY("minecraft:noodle_ridge_a", -7, A1),
    ENTRY("minecraft:noodle_ridge_b", -7, A1),
    ENTRY("minecraft:pillar", -7, A_PILLAR),
    ENTRY("minecraft:pillar_rareness", -8, A1),
    ENTRY("minecraft:pillar_thickness", -8, A1),
    ENTRY("minecraft:ore_veininess", -8, A1),
    ENTRY("minecraft:ore_vein_a", -7, A1),
    ENTRY("minecraft:ore_vein_b", -7, A1),
    ENTRY("minecraft:ore_gap", -5, A1),
    ENTRY("minecraft:temperature_large", -12, A_TEMP_L),
    ENTRY("minecraft:vegetation_large", -10, A_VEG_L),
    ENTRY("minecraft:continentalness_large", -11, A_CONT_L),
    ENTRY("minecraft:erosion_large", -11, A_ERO_L),
};

static NoiseEntry *find_noise(const char *name)
{
    for (size_t i = 0; i < sizeof(NOISES) / sizeof(NOISES[0]); i++)
        if (strcmp(NOISES[i].name, name) == 0)
            return &NOISES[i];
    return NULL;
}

static void init_noises(LIBMATTI_MC_XoroshiroPositionalRandomFactory *factory)
{
    for (size_t i = 0; i < sizeof(NOISES) / sizeof(NOISES[0]); i++) {
        NoiseEntry *e = &NOISES[i];
        LIBMATTI_MC_XoroshiroRandomSource *source =
            LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(factory,
                                                                    e->name);
        e->noise = (LIBMATTI_MC_NormalNoise *)calloc(1, sizeof(*e->noise));
        LIBMATTI_MC_NormalNoise_InitExact(e->noise, source, e->firstOctave,
                                          e->amplitudes, e->count);
        LIBMATTI_MC_XoroshiroRandomSource_Free(source);
    }
}

static void collect_noises(LIBMATTI_MC_NoiseRouter *router)
{
    router->graphNoiseCount = 0;
    for (size_t i = 0; i < sizeof(NOISES) / sizeof(NOISES[0]); i++)
        router->graphNoises[router->graphNoiseCount++] = NOISES[i].noise;
}

static LIBMATTI_MC_DensityFunction *noise_fn(const char *name, double xz,
                                             double y)
{
    NoiseEntry *e = find_noise(name);
    if (!e)
        return LIBMATTI_MC_DensityFunctions_zero();
    return LIBMATTI_MC_DensityFunctions_noise(
        LIBMATTI_MC_DensityFunctions_noiseHolder(e->noise), xz, y);
}

static LIBMATTI_MC_DensityFunction *noise1(const char *name)
{
    return noise_fn(name, 1.0, 1.0);
}

static LIBMATTI_MC_DensityFunction *mapped_noise(const char *name, double xz,
                                                 double y, double from,
                                                 double to)
{
    return LIBMATTI_MC_DensityFunctions_mapFromUnitTo(noise_fn(name, xz, y), from,
                                                      to);
}

static LIBMATTI_MC_DensityFunction *df_add(LIBMATTI_MC_DensityFunction *a,
                                           LIBMATTI_MC_DensityFunction *b)
{
    return LIBMATTI_MC_DensityFunctions_add(a, b);
}
static LIBMATTI_MC_DensityFunction *df_mul(LIBMATTI_MC_DensityFunction *a,
                                           LIBMATTI_MC_DensityFunction *b)
{
    return LIBMATTI_MC_DensityFunctions_mul(a, b);
}
static LIBMATTI_MC_DensityFunction *df_min(LIBMATTI_MC_DensityFunction *a,
                                           LIBMATTI_MC_DensityFunction *b)
{
    return LIBMATTI_MC_DensityFunctions_min(a, b);
}
static LIBMATTI_MC_DensityFunction *df_max(LIBMATTI_MC_DensityFunction *a,
                                           LIBMATTI_MC_DensityFunction *b)
{
    return LIBMATTI_MC_DensityFunctions_max(a, b);
}
static LIBMATTI_MC_DensityFunction *df_abs(LIBMATTI_MC_DensityFunction *a)
{
    return LIBMATTI_MC_DensityFunctions_abs(a);
}
static LIBMATTI_MC_DensityFunction *df_const(double v)
{
    return LIBMATTI_MC_DensityFunctions_constant(v);
}
static LIBMATTI_MC_DensityFunction *df_clamp(LIBMATTI_MC_DensityFunction *a,
                                             double lo, double hi)
{
    return LIBMATTI_MC_DensityFunction_newClamp(a, lo, hi);
}

static LIBMATTI_MC_DensityFunction *peaks_and_valleys(
    LIBMATTI_MC_DensityFunction *ridges)
{
    return df_mul(df_add(df_abs(df_add(df_abs(ridges),
                                       df_const(-0.6666666666666666))),
                         df_const(-0.3333333333333333)),
                  df_const(-3.0));
}

static LIBMATTI_MC_DensityFunction *spline_with_blending(
    LIBMATTI_MC_DensityFunction *input, LIBMATTI_MC_DensityFunction *blending)
{
    return LIBMATTI_MC_DensityFunctions_flatCache(
        LIBMATTI_MC_DensityFunctions_cache2d(LIBMATTI_MC_DensityFunctions_lerp(
            LIBMATTI_MC_DensityFunctions_blendAlpha(), blending, input)),
        0);
}

static LIBMATTI_MC_DensityFunction *offset_to_depth(
    LIBMATTI_MC_DensityFunction *offset)
{
    return df_add(LIBMATTI_MC_DensityFunctions_yClampedGradient(-64, 320, 1.5,
                                                                -1.5),
                  offset);
}

static LIBMATTI_MC_DensityFunction *noise_gradient_density(
    LIBMATTI_MC_DensityFunction *factor, LIBMATTI_MC_DensityFunction *depth)
{
    return df_mul(df_const(4.0),
                  LIBMATTI_MC_DensityFunctions_quarterNegative(df_mul(depth, factor)));
}

static LIBMATTI_MC_DensityFunction *slide(LIBMATTI_MC_DensityFunction *input,
                                          int minY, int height, int topFade,
                                          int bottomFade, double topTarget,
                                          int bottomStart, int bottomEnd,
                                          double bottomTarget)
{
    LIBMATTI_MC_DensityFunction *g0 =
        LIBMATTI_MC_DensityFunctions_yClampedGradient(
            minY + height - topFade, minY + height - bottomFade, 1.0, 0.0);
    LIBMATTI_MC_DensityFunction *top =
        LIBMATTI_MC_DensityFunctions_lerp(g0, df_const(topTarget), input);
    LIBMATTI_MC_DensityFunction *g1 =
        LIBMATTI_MC_DensityFunctions_yClampedGradient(
            minY + bottomStart, minY + bottomEnd, 0.0, 1.0);
    return LIBMATTI_MC_DensityFunctions_lerp(g1, df_const(bottomTarget), top);
}

static LIBMATTI_MC_DensityFunction *slide_overworld(
    int amplified, LIBMATTI_MC_DensityFunction *input)
{
    return slide(input, -64, 384, amplified ? 16 : 80, amplified ? 0 : 64,
                 -0.078125, 0, 24, amplified ? 0.4 : 0.1171875);
}

static LIBMATTI_MC_DensityFunction *post_process(
    LIBMATTI_MC_DensityFunction *input)
{
    return LIBMATTI_MC_DensityFunctions_squeeze(df_mul(
        LIBMATTI_MC_DensityFunctions_interpolated(
            LIBMATTI_MC_DensityFunctions_blendDensity(input)),
        df_const(0.64)));
}

static LIBMATTI_MC_DensityFunction *y_limited(
    LIBMATTI_MC_DensityFunction *y, LIBMATTI_MC_DensityFunction *value, int minY,
    int maxY, int outside)
{
    return LIBMATTI_MC_DensityFunctions_interpolated(
        LIBMATTI_MC_DensityFunctions_rangeChoice(
            y, (double) minY, (double) maxY + 1.0, value, df_const(outside)));
}

static LIBMATTI_MC_DensityFunction *spaghetti_roughness(void)
{
    return LIBMATTI_MC_DensityFunctions_cacheOnce(df_mul(
        mapped_noise("minecraft:spaghetti_roughness_modulator", 1.0, 1.0, 0.0,
                     -0.1),
        df_add(df_abs(noise1("minecraft:spaghetti_roughness")), df_const(-0.4))));
}

static LIBMATTI_MC_DensityFunction *spaghetti_2d_thickness(void)
{
    return LIBMATTI_MC_DensityFunctions_cacheOnce(mapped_noise(
        "minecraft:spaghetti_2d_thickness", 2.0, 1.0, -0.6, -1.3));
}

static LIBMATTI_MC_DensityFunction *spaghetti_2d(
    LIBMATTI_MC_DensityFunction *thickness)
{
    LIBMATTI_MC_DensityFunction *modulator =
        noise_fn("minecraft:spaghetti_2d_modulator", 2.0, 1.0);
    LIBMATTI_MC_DensityFunction *weird =
        LIBMATTI_MC_DensityFunctions_weirdScaledSampler(
            modulator, LIBMATTI_MC_DensityFunctions_noiseHolder(
                           find_noise("minecraft:spaghetti_2d")->noise),
            LIBMATTI_MC_DF_RARITY_TYPE2);
    LIBMATTI_MC_DensityFunction *elevation = mapped_noise(
        "minecraft:spaghetti_2d_elevation", 1.0, 0.0, -8.0, 8.0);
    LIBMATTI_MC_DensityFunction *absolute = df_abs(df_add(
        elevation, LIBMATTI_MC_DensityFunctions_yClampedGradient(-64, 320, 8.0,
                                                                 -40.0)));
    LIBMATTI_MC_DensityFunction *cubed =
        LIBMATTI_MC_DensityFunctions_cube(df_add(absolute, thickness));
    return df_clamp(df_max(df_add(weird, df_mul(df_const(0.083), thickness)),
                           cubed),
                    -1.0, 1.0);
}

static LIBMATTI_MC_DensityFunction *entrances(
    LIBMATTI_MC_DensityFunction *roughness)
{
    LIBMATTI_MC_DensityFunction *rarity = LIBMATTI_MC_DensityFunctions_cacheOnce(
        noise_fn("minecraft:spaghetti_3d_rarity", 2.0, 1.0));
    LIBMATTI_MC_DensityFunction *thickness =
        mapped_noise("minecraft:spaghetti_3d_thickness", 1.0, 1.0, -0.065, -0.088);
    LIBMATTI_MC_DensityFunction *s1 =
        LIBMATTI_MC_DensityFunctions_weirdScaledSampler(
            rarity, LIBMATTI_MC_DensityFunctions_noiseHolder(
                        find_noise("minecraft:spaghetti_3d_1")->noise),
            LIBMATTI_MC_DF_RARITY_TYPE1);
    LIBMATTI_MC_DensityFunction *s2 =
        LIBMATTI_MC_DensityFunctions_weirdScaledSampler(
            rarity, LIBMATTI_MC_DensityFunctions_noiseHolder(
                        find_noise("minecraft:spaghetti_3d_2")->noise),
            LIBMATTI_MC_DF_RARITY_TYPE1);
    LIBMATTI_MC_DensityFunction *caves = df_clamp(
        df_add(df_max(s1, s2), thickness), -1.0, 1.0);
    LIBMATTI_MC_DensityFunction *caveEntrance =
        noise_fn("minecraft:cave_entrance", 0.75, 0.5);
    LIBMATTI_MC_DensityFunction *value = df_add(
        df_add(caveEntrance, df_const(0.37)),
        LIBMATTI_MC_DensityFunctions_yClampedGradient(-10, 30, 0.3, 0.0));
    return LIBMATTI_MC_DensityFunctions_cacheOnce(
        df_min(value, df_add(roughness, caves)));
}

static LIBMATTI_MC_DensityFunction *noodle(LIBMATTI_MC_DensityFunction *y)
{
    LIBMATTI_MC_DensityFunction *value =
        y_limited(y, noise1("minecraft:noodle"), -60, 320, -1);
    LIBMATTI_MC_DensityFunction *thickness = y_limited(
        y, mapped_noise("minecraft:noodle_thickness", 1.0, 1.0, -0.05, -0.1),
        -60, 320, 0);
    LIBMATTI_MC_DensityFunction *ridgeA = y_limited(
        y, noise_fn("minecraft:noodle_ridge_a", 2.6666666666666665,
                    2.6666666666666665),
        -60, 320, 0);
    LIBMATTI_MC_DensityFunction *ridgeB = y_limited(
        y, noise_fn("minecraft:noodle_ridge_b", 2.6666666666666665,
                    2.6666666666666665),
        -60, 320, 0);
    LIBMATTI_MC_DensityFunction *ridges =
        df_mul(df_const(1.5), df_max(df_abs(ridgeA), df_abs(ridgeB)));
    return LIBMATTI_MC_DensityFunctions_rangeChoice(
        value, -1000000.0, 0.0, df_const(64.0), df_add(thickness, ridges));
}

static LIBMATTI_MC_DensityFunction *pillars(void)
{
    LIBMATTI_MC_DensityFunction *base =
        noise_fn("minecraft:pillar", 25.0, 0.3);
    LIBMATTI_MC_DensityFunction *rareness =
        mapped_noise("minecraft:pillar_rareness", 1.0, 1.0, 0.0, -2.0);
    LIBMATTI_MC_DensityFunction *thickness =
        mapped_noise("minecraft:pillar_thickness", 1.0, 1.0, 0.0, 1.1);
    LIBMATTI_MC_DensityFunction *value =
        df_add(df_mul(base, df_const(2.0)), rareness);
    return LIBMATTI_MC_DensityFunctions_cacheOnce(
        df_mul(value, LIBMATTI_MC_DensityFunctions_cube(thickness)));
}

static LIBMATTI_MC_DensityFunction *underground(
    LIBMATTI_MC_DensityFunction *spaghetti, LIBMATTI_MC_DensityFunction *roughness,
    LIBMATTI_MC_DensityFunction *entrance, LIBMATTI_MC_DensityFunction *pillar,
    LIBMATTI_MC_DensityFunction *slopedCheese)
{
    LIBMATTI_MC_DensityFunction *layer =
        LIBMATTI_MC_DensityFunctions_square(noise_fn("minecraft:cave_layer", 1.0, 8.0));
    LIBMATTI_MC_DensityFunction *layer4 = df_mul(df_const(4.0), layer);
    LIBMATTI_MC_DensityFunction *cheese =
        noise_fn("minecraft:cave_cheese", 1.0, 0.6666666666666666);
    LIBMATTI_MC_DensityFunction *cheeseClamped = df_clamp(
        df_add(df_const(0.27), cheese), -1.0, 1.0);
    LIBMATTI_MC_DensityFunction *cheeseDepth = df_clamp(
        df_add(df_const(1.5), df_mul(df_const(-0.64), slopedCheese)), 0.0, 0.5);
    LIBMATTI_MC_DensityFunction *cheeseTotal =
        df_add(layer4, df_add(cheeseClamped, cheeseDepth));
    LIBMATTI_MC_DensityFunction *combined = df_min(
        df_min(cheeseTotal, entrance), df_add(spaghetti, roughness));
    LIBMATTI_MC_DensityFunction *pillarChoice = LIBMATTI_MC_DensityFunctions_rangeChoice(
        pillar, -1000000.0, 0.03, df_const(-1000000.0), pillar);
    return df_max(combined, pillarChoice);
}

static LIBMATTI_MC_DensityFunction *remap(LIBMATTI_MC_DensityFunction *input,
                                          double fromMin, double fromMax,
                                          double toMin, double toMax)
{
    double scale = (toMax - toMin) / (fromMax - fromMin);
    double offset = toMin - fromMin * scale;
    return df_add(df_mul(input, df_const(scale)), df_const(offset));
}

static LIBMATTI_MC_DensityFunction *preliminary_surface_level(
    LIBMATTI_MC_DensityFunction *offset, LIBMATTI_MC_DensityFunction *factor,
    int amplified, int cellHeight)
{
    LIBMATTI_MC_DensityFunction *factor2 = LIBMATTI_MC_DensityFunctions_cache2d(factor);
    LIBMATTI_MC_DensityFunction *offset2 = LIBMATTI_MC_DensityFunctions_cache2d(offset);
    LIBMATTI_MC_DensityFunction *level = remap(
        df_add(df_mul(df_const(0.2734375),
                      LIBMATTI_MC_DensityFunctions_invert(factor2)),
               df_mul(df_const(-1.0), offset2)),
        1.5, -1.5, -64.0, 320.0);
    level = df_clamp(level, -40.0, 320.0);
    LIBMATTI_MC_DensityFunction *density = df_add(
        slide_overworld(amplified,
                        df_clamp(df_add(noise_gradient_density(
                                            factor2, offset_to_depth(offset2)),
                                        df_const(-0.703125)),
                                 -64.0, 64.0)),
        df_const(-0.390625));
    return LIBMATTI_MC_DensityFunctions_findTopSurface(density, level, -64,
                                                       cellHeight);
}

float LIBMATTI_MC_NoiseRouterData_PeaksAndValleysFloat(float value)
{
    return LIBMATTI_MC_TerrainProvider_peaksAndValleysFloat(value);
}

static void overworld_variant(LIBMATTI_MC_NoiseRouter *router, int64_t seed,
                              int large, int amplified)
{
    const char *contName =
        large ? "minecraft:continentalness_large" : "minecraft:continentalness";
    const char *eroName =
        large ? "minecraft:erosion_large" : "minecraft:erosion";
    const char *tempName =
        large ? "minecraft:temperature_large" : "minecraft:temperature";
    const char *vegName =
        large ? "minecraft:vegetation_large" : "minecraft:vegetation";
    LIBMATTI_MC_XoroshiroRandomSource *root =
        LIBMATTI_MC_XoroshiroRandomSource_Create((uint64_t) seed);
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positional =
        LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(root);
    init_noises(&positional);

    NoiseEntry *shift = find_noise("minecraft:shift");
    LIBMATTI_MC_DensityFunction_NoiseHolder shiftHolder =
        LIBMATTI_MC_DensityFunctions_noiseHolder(shift->noise);

    collect_noises(router);
    LIBMATTI_MC_DensityFunction *shiftX = LIBMATTI_MC_DensityFunctions_flatCache(
        LIBMATTI_MC_DensityFunctions_cache2d(
            LIBMATTI_MC_DensityFunctions_shiftA(shiftHolder)),
        0);
    LIBMATTI_MC_DensityFunction *shiftZ = LIBMATTI_MC_DensityFunctions_flatCache(
        LIBMATTI_MC_DensityFunctions_cache2d(
            LIBMATTI_MC_DensityFunctions_shiftB(shiftHolder)),
        0);

    LIBMATTI_MC_DensityFunction *continents =
        LIBMATTI_MC_DensityFunctions_flatCache(
            LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
                shiftX, shiftZ, 0.25,
                LIBMATTI_MC_DensityFunctions_noiseHolder(
                    find_noise(contName)->noise)),
            0);
    LIBMATTI_MC_DensityFunction *erosion =
        LIBMATTI_MC_DensityFunctions_flatCache(
            LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
                shiftX, shiftZ, 0.25,
                LIBMATTI_MC_DensityFunctions_noiseHolder(
                    find_noise(eroName)->noise)),
            0);
    LIBMATTI_MC_DensityFunction *ridges =
        LIBMATTI_MC_DensityFunctions_flatCache(
            LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
                shiftX, shiftZ, 0.25,
                LIBMATTI_MC_DensityFunctions_noiseHolder(
                    find_noise("minecraft:ridge")->noise)),
            0);
    LIBMATTI_MC_DensityFunction *ridgesFolded = peaks_and_valleys(ridges);
    LIBMATTI_MC_DensityFunction *jagged =
        noise_fn("minecraft:jagged", 1500.0, 0.0);

    LIBMATTI_MC_CubicSpline *offsetSpline =
        LIBMATTI_MC_TerrainProvider_overworldOffset(continents, erosion,
                                                    ridgesFolded, amplified);
    LIBMATTI_MC_DensityFunction *offset = spline_with_blending(
        df_add(df_const(-0.50375F),
               LIBMATTI_MC_DensityFunctions_spline(offsetSpline)),
        LIBMATTI_MC_DensityFunctions_blendOffset());
    LIBMATTI_MC_DensityFunction *factor = spline_with_blending(
        LIBMATTI_MC_DensityFunctions_spline(
            LIBMATTI_MC_TerrainProvider_overworldFactor(continents, erosion,
                                                        ridges, ridgesFolded, amplified)),
        df_const(10.0));
    LIBMATTI_MC_DensityFunction *depth = offset_to_depth(offset);
    LIBMATTI_MC_DensityFunction *jaggedness = spline_with_blending(
        LIBMATTI_MC_DensityFunctions_spline(
            LIBMATTI_MC_TerrainProvider_overworldJaggedness(
                continents, erosion, ridges, ridgesFolded, amplified)),
        LIBMATTI_MC_DensityFunctions_zero());
    LIBMATTI_MC_DensityFunction *jaggedHalf = df_mul(
        jaggedness, LIBMATTI_MC_DensityFunctions_halfNegative(jagged));

    LIBMATTI_MC_XoroshiroRandomSource *terrain =
        LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
            &positional, "minecraft:terrain");
    LIBMATTI_MC_BlendedNoise *baseNoise =
        (LIBMATTI_MC_BlendedNoise *)calloc(1, sizeof(*baseNoise));
    LIBMATTI_MC_BlendedNoise_Init(baseNoise, terrain, 0.25, 0.125, 80.0, 160.0,
                                  8.0);
    LIBMATTI_MC_XoroshiroRandomSource_Free(terrain);
    LIBMATTI_MC_DensityFunction *base3d =
        LIBMATTI_MC_DensityFunctions_blendedNoise(baseNoise);

    LIBMATTI_MC_DensityFunction *slopedCheese = df_add(
        noise_gradient_density(factor, df_add(depth, jaggedHalf)), base3d);

    LIBMATTI_MC_DensityFunction *roughness = spaghetti_roughness();
    LIBMATTI_MC_DensityFunction *thickness = spaghetti_2d_thickness();
    LIBMATTI_MC_DensityFunction *spaghetti = spaghetti_2d(thickness);
    LIBMATTI_MC_DensityFunction *entrance = entrances(roughness);
    LIBMATTI_MC_DensityFunction *pillar = pillars();
    LIBMATTI_MC_DensityFunction *y =
        LIBMATTI_MC_DensityFunctions_yClampedGradient(-128, 256, -128, 256);
    LIBMATTI_MC_DensityFunction *noodleFn = noodle(y);

    LIBMATTI_MC_DensityFunction *entranceFive =
        df_mul(df_const(5.0), entrance);
    LIBMATTI_MC_DensityFunction *slopedCaves =
        df_min(slopedCheese, entranceFive);
    LIBMATTI_MC_DensityFunction *undergroundChoice =
        LIBMATTI_MC_DensityFunctions_rangeChoice(
            slopedCheese, -1000000.0, 1.5625, slopedCaves,
            underground(spaghetti, roughness, entrance, pillar, slopedCheese));
    LIBMATTI_MC_DensityFunction *finalDensity = df_min(
        post_process(slide_overworld(amplified, undergroundChoice)), noodleFn);

    LIBMATTI_MC_DensityFunction *preliminary = preliminary_surface_level(
        offset, factor, amplified, 8);
    LIBMATTI_MC_DensityFunction *temperature =
        LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
            shiftX, shiftZ, 0.25,
            LIBMATTI_MC_DensityFunctions_noiseHolder(
                find_noise(tempName)->noise));
    LIBMATTI_MC_DensityFunction *vegetation =
        LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
            shiftX, shiftZ, 0.25,
            LIBMATTI_MC_DensityFunctions_noiseHolder(
                find_noise(vegName)->noise));

    // Ore vein Y bounds: OreVeinifier uses the union of the vein types'
    // ranges (COPPER 0..50, IRON -60..-8, so min -60, max 50).
    LIBMATTI_MC_DensityFunction *veinToggle = y_limited(
        y, noise_fn("minecraft:ore_veininess", 1.5, 1.5), -60, 50, 0);
    LIBMATTI_MC_DensityFunction *veinRidged = df_add(
        df_const(-0.08F),
        df_max(df_abs(y_limited(y, noise_fn("minecraft:ore_vein_a", 4.0, 4.0),
                                -60, 50, 0)),
               df_abs(y_limited(y, noise_fn("minecraft:ore_vein_b", 4.0, 4.0),
                                -60, 50, 0))));
    LIBMATTI_MC_DensityFunction *veinGap = noise1("minecraft:ore_gap");

    router->barrierNoise = noise_fn("minecraft:aquifer_barrier", 1.0, 0.5);
    router->fluidLevelFloodednessNoise =
        noise_fn("minecraft:aquifer_fluid_level_floodedness", 1.0, 0.67);
    router->fluidLevelSpreadNoise =
        noise_fn("minecraft:aquifer_fluid_level_spread", 1.0,
                 0.7142857142857143);
    router->lavaNoise = noise1("minecraft:aquifer_lava");
    router->temperatureDensity = temperature;
    router->vegetation = vegetation;
    router->continents = continents;
    router->erosionDensity = erosion;
    router->depth = depth;
    router->ridgesDensity = ridges;
    router->preliminarySurfaceLevel = preliminary;
    router->finalDensity = finalDensity;
    router->veinToggle = veinToggle;
    router->veinRidged = veinRidged;
    router->veinGap = veinGap;

    LIBMATTI_MC_XoroshiroRandomSource_Free(root);
}

void LIBMATTI_MC_NoiseRouterData_Overworld(LIBMATTI_MC_NoiseRouter *router,
                                           int64_t seed)
{
    overworld_variant(router, seed, 0, 0);
}

void LIBMATTI_MC_NoiseRouterData_OverworldLarge(LIBMATTI_MC_NoiseRouter *router,
                                                int64_t seed)
{
    overworld_variant(router, seed, 1, 0);
}

void LIBMATTI_MC_NoiseRouterData_OverworldAmplified(
    LIBMATTI_MC_NoiseRouter *router, int64_t seed)
{
    overworld_variant(router, seed, 0, 1);
}

// Java: NoiseRouterData.noNewCaves - the nether/caves/floating-island shape.
static void zero_fields(LIBMATTI_MC_NoiseRouter *router)
{
    router->barrierNoise = LIBMATTI_MC_DensityFunctions_zero();
    router->fluidLevelFloodednessNoise = LIBMATTI_MC_DensityFunctions_zero();
    router->fluidLevelSpreadNoise = LIBMATTI_MC_DensityFunctions_zero();
    router->lavaNoise = LIBMATTI_MC_DensityFunctions_zero();
    router->temperatureDensity = LIBMATTI_MC_DensityFunctions_zero();
    router->vegetation = LIBMATTI_MC_DensityFunctions_zero();
    router->continents = LIBMATTI_MC_DensityFunctions_zero();
    router->erosionDensity = LIBMATTI_MC_DensityFunctions_zero();
    router->depth = LIBMATTI_MC_DensityFunctions_zero();
    router->ridgesDensity = LIBMATTI_MC_DensityFunctions_zero();
    router->preliminarySurfaceLevel = LIBMATTI_MC_DensityFunctions_zero();
    router->finalDensity = LIBMATTI_MC_DensityFunctions_zero();
    router->veinToggle = LIBMATTI_MC_DensityFunctions_zero();
    router->veinRidged = LIBMATTI_MC_DensityFunctions_zero();
    router->veinGap = LIBMATTI_MC_DensityFunctions_zero();
}

static LIBMATTI_MC_DensityFunction *make_base3d(
    LIBMATTI_MC_XoroshiroPositionalRandomFactory *factory, double xzScale,
    double yScale, double xzFactor, double yFactor, double smear)
{
    LIBMATTI_MC_XoroshiroRandomSource *terrain =
        LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
            factory, "minecraft:terrain");
    LIBMATTI_MC_BlendedNoise *noise =
        (LIBMATTI_MC_BlendedNoise *)calloc(1, sizeof(*noise));
    LIBMATTI_MC_BlendedNoise_Init(noise, terrain, xzScale, yScale, xzFactor,
                                  yFactor, smear);
    LIBMATTI_MC_XoroshiroRandomSource_Free(terrain);
    return LIBMATTI_MC_DensityFunctions_blendedNoise(noise);
}

// kind: 0 nether, 1 caves, 2 floating islands.
static void no_new_caves(LIBMATTI_MC_NoiseRouter *router, int64_t seed, int kind)
{
    LIBMATTI_MC_XoroshiroRandomSource *root =
        LIBMATTI_MC_XoroshiroRandomSource_Create((uint64_t) seed);
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positional =
        LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(root);
    init_noises(&positional);

    LIBMATTI_MC_DensityFunction_NoiseHolder shiftHolder =
        LIBMATTI_MC_DensityFunctions_noiseHolder(
            find_noise("minecraft:shift")->noise);
    LIBMATTI_MC_DensityFunction *shiftX = LIBMATTI_MC_DensityFunctions_flatCache(
        LIBMATTI_MC_DensityFunctions_cache2d(
            LIBMATTI_MC_DensityFunctions_shiftA(shiftHolder)), 0);
    LIBMATTI_MC_DensityFunction *shiftZ = LIBMATTI_MC_DensityFunctions_flatCache(
        LIBMATTI_MC_DensityFunctions_cache2d(
            LIBMATTI_MC_DensityFunctions_shiftB(shiftHolder)), 0);
    LIBMATTI_MC_DensityFunction *temperature =
        LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
            shiftX, shiftZ, 0.25,
            LIBMATTI_MC_DensityFunctions_noiseHolder(
                find_noise("minecraft:temperature")->noise));
    LIBMATTI_MC_DensityFunction *vegetation =
        LIBMATTI_MC_DensityFunctions_shiftedNoise2d(
            shiftX, shiftZ, 0.25,
            LIBMATTI_MC_DensityFunctions_noiseHolder(
                find_noise("minecraft:vegetation")->noise));

    LIBMATTI_MC_DensityFunction *base;
    LIBMATTI_MC_DensityFunction *slid;
    if (kind == 0) {
        base = make_base3d(&positional, 0.25, 0.375, 80.0, 60.0, 8.0);
        slid = slide(base, 0, 128, 24, 0, 0.9375, -8, 24, 2.5);
    } else if (kind == 1) {
        base = make_base3d(&positional, 0.25, 0.375, 80.0, 60.0, 8.0);
        slid = slide(base, -64, 192, 24, 0, 0.9375, -8, 24, 2.5);
    } else {
        base = make_base3d(&positional, 0.25, 0.25, 80.0, 160.0, 4.0);
        slid = slide(base, 0, 256, 72, -184, -23.4375, 4, 32, -0.234375);
    }

    zero_fields(router);
    // Replace the zero placeholders; the routers own their fields, so release
    // the values that zero_fields installed before overwriting them.
    LIBMATTI_MC_DensityFunction_Free(router->temperatureDensity);
    router->temperatureDensity = temperature;
    LIBMATTI_MC_DensityFunction_Free(router->vegetation);
    router->vegetation = vegetation;
    LIBMATTI_MC_DensityFunction_Free(router->finalDensity);
    router->finalDensity = post_process(slid);
    collect_noises(router);
    LIBMATTI_MC_XoroshiroRandomSource_Free(root);
}

void LIBMATTI_MC_NoiseRouterData_Nether(LIBMATTI_MC_NoiseRouter *router,
                                        int64_t seed)
{
    no_new_caves(router, seed, 0);
}

void LIBMATTI_MC_NoiseRouterData_Caves(LIBMATTI_MC_NoiseRouter *router,
                                       int64_t seed)
{
    no_new_caves(router, seed, 1);
}

void LIBMATTI_MC_NoiseRouterData_FloatingIslands(LIBMATTI_MC_NoiseRouter *router,
                                                 int64_t seed)
{
    no_new_caves(router, seed, 2);
}

void LIBMATTI_MC_NoiseRouterData_End(LIBMATTI_MC_NoiseRouter *router,
                                     int64_t seed)
{
    LIBMATTI_MC_XoroshiroRandomSource *root =
        LIBMATTI_MC_XoroshiroRandomSource_Create((uint64_t) seed);
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positional =
        LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(root);
    init_noises(&positional);

    LIBMATTI_MC_DensityFunction *islands =
        LIBMATTI_MC_DensityFunctions_cache2d(
            LIBMATTI_MC_DensityFunctions_endIslands(0));
    LIBMATTI_MC_DensityFunction *base =
        make_base3d(&positional, 0.25, 0.25, 80.0, 160.0, 4.0);
    LIBMATTI_MC_DensityFunction *sloped = df_add(islands, base);
    LIBMATTI_MC_DensityFunction *slid =
        slide(sloped, 0, 128, 72, -184, -23.4375, 4, 32, -0.234375);

    zero_fields(router);
    // Java end(): the islands function sits in the erosion slot.
    LIBMATTI_MC_DensityFunction_Free(router->erosionDensity);
    router->erosionDensity = islands;
    LIBMATTI_MC_DensityFunction_Free(router->finalDensity);
    router->finalDensity = post_process(slid);
    collect_noises(router);
    LIBMATTI_MC_XoroshiroRandomSource_Free(root);
}
