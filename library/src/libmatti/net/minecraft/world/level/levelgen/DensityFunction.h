// Port of net.minecraft.world.level.levelgen.DensityFunction.
//
// DensityFunction is the base interface of the worldgen density graph.  In C
// every concrete density function embeds LIBMATTI_MC_DensityFunction as its
// first member (field "base"), so a concrete pointer can always be cast to
// LIBMATTI_MC_DensityFunction *.
//
// Dispatch is done by tag: LIBMATTI_MC_DensityFunction_compute() switches on
// base.type, which keeps the concrete structs free of vtables.
//
// This header is the single source of truth for the record structs.  The
// factory functions live in DensityFunctions.h (Java: DensityFunctions) and
// the primitive constructors below (Java: the records' own create paths).

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITY_FUNCTION_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_DENSITY_FUNCTION_H

#include <stdbool.h>
#include <stdint.h>

struct LIBMATTI_MC_DensityFunction;
struct LIBMATTI_MC_NoiseChunk;
struct LIBMATTI_MC_CubicSpline;
struct LIBMATTI_MC_SimplexNoise;

// Java: DensityFunction.FunctionContext
typedef struct LIBMATTI_MC_DensityFunction_Context {
    int blockX;
    int blockY;
    int blockZ;
    // C only: identifies the owning NoiseChunk, so the chunk-bound wrappers
    // (NoiseChunk.Cache2D/CacheOnce/...) can tell "sampled through me" from
    // "sampled from outside" exactly like Java's `context != NoiseChunk.this`.
    const void *owner;
} LIBMATTI_MC_DensityFunction_Context;

// Java: DensityFunction.ContextProvider.  Java's provider knows the array
// length implicitly; the C port passes the length to fillArray.
typedef struct LIBMATTI_MC_DensityFunction_ContextProvider {
    // Opaque owner (the NoiseChunk in the Java implementation).
    void *self;
    // Java: FunctionContext forIndex(int)
    LIBMATTI_MC_DensityFunction_Context *(*forIndex)(
        void *self, int index);
    // Java: void fillAllDirectly(double[] array, DensityFunction func)
    void (*fillAllDirectly)(void *self, double *array,
                            struct LIBMATTI_MC_DensityFunction *func);
} LIBMATTI_MC_DensityFunction_ContextProvider;

// Java: DensityFunction.Visitor
typedef struct LIBMATTI_MC_Visitor {
    void (*apply)(struct LIBMATTI_MC_Visitor *self,
                  struct LIBMATTI_MC_DensityFunction *func);
    // C only: the traversal owner (e.g. the NoiseChunk binding the graph).
    void *context;
} LIBMATTI_MC_Visitor;

// --- Record type tags used for dynamic dispatch ---
typedef enum LIBMATTI_MC_DensityFunction_Type {
    LIBMATTI_MC_DF_TYPE_CONSTANT = 0,
    LIBMATTI_MC_DF_TYPE_AP2 = 1,
    LIBMATTI_MC_DF_TYPE_MUL_OR_ADD = 2,
    LIBMATTI_MC_DF_TYPE_MAPPED = 3,
    LIBMATTI_MC_DF_TYPE_NOISE = 4,
    LIBMATTI_MC_DF_TYPE_SHIFTED_NOISE = 5,
    LIBMATTI_MC_DF_TYPE_RANGE_CHOICE = 6,
    LIBMATTI_MC_DF_TYPE_SPLINE = 7,
    LIBMATTI_MC_DF_TYPE_Y_CLAMPED_GRADIENT = 8,
    LIBMATTI_MC_DF_TYPE_WEIRD_SCALED_SAMPLER = 9,
    LIBMATTI_MC_DF_TYPE_BLEND_ALPHA = 10,
    LIBMATTI_MC_DF_TYPE_BLEND_OFFSET = 11,
    LIBMATTI_MC_DF_TYPE_BLEND_DENSITY = 12,
    LIBMATTI_MC_DF_TYPE_INTERPOLATED = 13,
    LIBMATTI_MC_DF_TYPE_FLAT_CACHE = 14,
    LIBMATTI_MC_DF_TYPE_CACHE_2D = 15,
    LIBMATTI_MC_DF_TYPE_CACHE_ONCE = 16,
    LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL = 17,
    LIBMATTI_MC_DF_TYPE_BEARDIFIER_MARKER = 18,
    LIBMATTI_MC_DF_TYPE_END_ISLAND = 19,
    LIBMATTI_MC_DF_TYPE_FIND_TOP_SURFACE = 20,
    LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER = 21,
    LIBMATTI_MC_DF_TYPE_SHIFT_A = 22,
    LIBMATTI_MC_DF_TYPE_SHIFT_B = 23,
    LIBMATTI_MC_DF_TYPE_SHIFT = 24,
    LIBMATTI_MC_DF_TYPE_CLAMP = 25,
    LIBMATTI_MC_DF_TYPE_BLENDED_NOISE = 26,
} LIBMATTI_MC_DensityFunction_Type;

// --- Base struct shared by all density function implementations ---
typedef struct LIBMATTI_MC_DensityFunction {
    LIBMATTI_MC_DensityFunction_Type type;
    // Reference count for shared sub-functions (see DensityFunctions_Retain)
    int refcount;
    // Cached bounds (Java: minValue()/maxValue()).
    double minValue;
    double maxValue;
} LIBMATTI_MC_DensityFunction;

// Historical spelling of the base struct, kept for existing call sites.
typedef LIBMATTI_MC_DensityFunction LIBMATTI_MC_DensityFunction_Impl;

// Java: DensityFunction.NoiseHolder
typedef struct LIBMATTI_MC_DensityFunction_NoiseHolder {
    double (*getValue)(void *context, double x, double y, double z);
    void *context; // instance bound to the callback (C only)
    double maxValue;
} LIBMATTI_MC_DensityFunction_NoiseHolder;

// --- TwoArgumentSimpleFunction (Ap2, MulOrAdd) ---
typedef enum LIBMATTI_MC_DF_TwoArgType {
    LIBMATTI_MC_DF_TWOARG_ADD = 0,
    LIBMATTI_MC_DF_TWOARG_MUL = 1,
    LIBMATTI_MC_DF_TWOARG_MIN = 2,
    LIBMATTI_MC_DF_TWOARG_MAX = 3,
} LIBMATTI_MC_DF_TwoArgType;

// --- Mapped (PureTransformer) ---
typedef enum LIBMATTI_MC_DF_MappedType {
    LIBMATTI_MC_DF_MAPPED_ABS = 0,
    LIBMATTI_MC_DF_MAPPED_SQUARE = 1,
    LIBMATTI_MC_DF_MAPPED_CUBE = 2,
    LIBMATTI_MC_DF_MAPPED_HALF_NEGATIVE = 3,
    LIBMATTI_MC_DF_MAPPED_QUARTER_NEGATIVE = 4,
    LIBMATTI_MC_DF_MAPPED_INVERT = 5,
    LIBMATTI_MC_DF_MAPPED_SQUEEZE = 6,
} LIBMATTI_MC_DF_MappedType;

// --- Spline ---
typedef enum LIBMATTI_MC_DF_SplineType {
    LIBMATTI_MC_DF_SPLINE_CONSTANT = 0,
    LIBMATTI_MC_DF_SPLINE_MULTIPOINT = 1,
} LIBMATTI_MC_DF_SplineType;

// --- WeirdScaledSampler rarity mappers ---
typedef enum LIBMATTI_MC_DF_RarityMapperType {
    LIBMATTI_MC_DF_RARITY_TYPE1 = 0, // QuantizedSpaghettiRarity::getSpaghettiRarity3D
    LIBMATTI_MC_DF_RARITY_TYPE2 = 1, // QuantizedSpaghettiRarity::getSphaghettiRarity2D
} LIBMATTI_MC_DF_RarityMapperType;

// --- Constant ---
typedef struct LIBMATTI_MC_DensityFunction_Constant {
    LIBMATTI_MC_DensityFunction base;
    double value;
} LIBMATTI_MC_DensityFunction_Constant;

// --- Ap2 (binary operation) ---
typedef struct LIBMATTI_MC_DensityFunction_Ap2 {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DF_TwoArgType op;
    struct LIBMATTI_MC_DensityFunction *left;
    struct LIBMATTI_MC_DensityFunction *right;
} LIBMATTI_MC_DensityFunction_Ap2;

// MulOrAdd is a special case of Ap2 where one argument is a constant
typedef struct LIBMATTI_MC_DensityFunction_MulOrAdd {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DF_TwoArgType op; // only ADD or MUL
    struct LIBMATTI_MC_DensityFunction *input; // the non-constant side
    double argument; // the constant value
} LIBMATTI_MC_DensityFunction_MulOrAdd;

// --- Mapped (abs/square/cube/halfNegative/quarterNegative/invert/squeeze) ---
// For LIBMATTI_MC_DF_TYPE_CLAMP, minVal/maxVal hold the clamp bounds.
typedef struct LIBMATTI_MC_DensityFunction_Mapped {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DF_MappedType mapType;
    struct LIBMATTI_MC_DensityFunction *input;
    double minVal;
    double maxVal;
} LIBMATTI_MC_DensityFunction_Mapped;

// --- Noise ---
typedef struct LIBMATTI_MC_DensityFunction_Noise {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DensityFunction_NoiseHolder noise;
    double xzScale;
    double yScale;
} LIBMATTI_MC_DensityFunction_Noise;

// --- BlendedNoise (Java: net.minecraft...synth.BlendedNoise) ---
typedef struct LIBMATTI_MC_DensityFunction_BlendedNoise {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_BlendedNoise *noise;
} LIBMATTI_MC_DensityFunction_BlendedNoise;

// --- ShiftedNoise ---
typedef struct LIBMATTI_MC_DensityFunction_ShiftedNoise {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *shiftX;
    struct LIBMATTI_MC_DensityFunction *shiftY;
    struct LIBMATTI_MC_DensityFunction *shiftZ;
    double xzScale;
    double yScale;
    LIBMATTI_MC_DensityFunction_NoiseHolder noise;
} LIBMATTI_MC_DensityFunction_ShiftedNoise;

// --- ShiftA / ShiftB / Shift (ShiftNoise) ---
typedef struct LIBMATTI_MC_DensityFunction_ShiftA {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DensityFunction_NoiseHolder offsetNoise;
} LIBMATTI_MC_DensityFunction_ShiftA;

typedef struct LIBMATTI_MC_DensityFunction_ShiftB {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DensityFunction_NoiseHolder offsetNoise;
} LIBMATTI_MC_DensityFunction_ShiftB;

typedef struct LIBMATTI_MC_DensityFunction_Shift {
    LIBMATTI_MC_DensityFunction base;
    LIBMATTI_MC_DensityFunction_NoiseHolder offsetNoise;
} LIBMATTI_MC_DensityFunction_Shift;

// --- RangeChoice ---
typedef struct LIBMATTI_MC_DensityFunction_RangeChoice {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
    double minInclusive;
    double maxExclusive;
    struct LIBMATTI_MC_DensityFunction *whenInRange;
    struct LIBMATTI_MC_DensityFunction *whenOutOfRange;
} LIBMATTI_MC_DensityFunction_RangeChoice;

// --- Spline (Java: DensityFunctions.Spline) ---
// Java stores a CubicSpline<Spline.Point, Spline.Coordinate> whose coordinate
// is a density function.  The port keeps the spline tree (with its coordinate
// already bound) plus the coordinate function for minValue/maxValue.
typedef struct LIBMATTI_MC_DensityFunction_Spline {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_CubicSpline *spline;
    struct LIBMATTI_MC_DensityFunction *coordinate;
} LIBMATTI_MC_DensityFunction_Spline;

// --- YClampedGradient ---
typedef struct LIBMATTI_MC_DensityFunction_YClampedGradient {
    LIBMATTI_MC_DensityFunction base;
    int fromY;
    int toY;
    double fromValue;
    double toValue;
} LIBMATTI_MC_DensityFunction_YClampedGradient;

// --- WeirdScaledSampler ---
typedef struct LIBMATTI_MC_DensityFunction_WeirdScaledSampler {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
    LIBMATTI_MC_DensityFunction_NoiseHolder noise;
    LIBMATTI_MC_DF_RarityMapperType rarityType;
    double maxRarity;
} LIBMATTI_MC_DensityFunction_WeirdScaledSampler;

// --- BlendAlpha / BlendOffset / BlendDensity ---
typedef struct LIBMATTI_MC_DensityFunction_BlendAlpha {
    LIBMATTI_MC_DensityFunction base;
} LIBMATTI_MC_DensityFunction_BlendAlpha;

typedef struct LIBMATTI_MC_DensityFunction_BlendOffset {
    LIBMATTI_MC_DensityFunction base;
} LIBMATTI_MC_DensityFunction_BlendOffset;

typedef struct LIBMATTI_MC_DensityFunction_BlendDensity {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
} LIBMATTI_MC_DensityFunction_BlendDensity;

// --- Markers ---
//
// Outside a NoiseChunk the markers are pass-throughs (chunk == NULL).  A
// NoiseChunk binds them through LIBMATTI_MC_NoiseChunk_wrap(), which fills in
// the chunk pointer and the per-chunk storage below, mirroring Java's inner
// classes NoiseChunk.NoiseInterpolator/Cache2D/CacheOnce/CacheAllInCell/
// FlatCache.
typedef struct LIBMATTI_MC_DensityFunction_Interpolated {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input; // Java: noiseFiller
    struct LIBMATTI_MC_NoiseChunk *chunk;
    // Java: double[][] slice0, slice1 - slice[z][y]
    double **slice0;
    double **slice1;
    int sliceWidth;  // cellCountXZ + 1
    int sliceHeight; // cellCountY + 1
    // Java: the 8 cell corners selected by selectCellYZ().
    double noise000, noise001, noise100, noise101;
    double noise010, noise011, noise110, noise111;
    // Java: the incremental interpolation values.
    double valueXZ00, valueXZ10, valueXZ01, valueXZ11;
    double valueZ0, valueZ1, value;
} LIBMATTI_MC_DensityFunction_Interpolated;

typedef struct LIBMATTI_MC_DensityFunction_FlatCache {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
    struct LIBMATTI_MC_NoiseChunk *chunk;
    double *values;
    int sizeXZ;   // Java: sizeXZ = noiseSizeXZ + 1
    int precompute;
} LIBMATTI_MC_DensityFunction_FlatCache;

typedef struct LIBMATTI_MC_DensityFunction_Cache2D {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
    struct LIBMATTI_MC_NoiseChunk *chunk;
    int64_t lastPos2D;
    double lastValue;
} LIBMATTI_MC_DensityFunction_Cache2D;

typedef struct LIBMATTI_MC_DensityFunction_CacheOnce {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input;
    struct LIBMATTI_MC_NoiseChunk *chunk;
    int64_t lastCounter;
    int64_t lastArrayCounter;
    double lastValue;
    double *lastArray;
    int lastArraySize;
} LIBMATTI_MC_DensityFunction_CacheOnce;

typedef struct LIBMATTI_MC_DensityFunction_CacheAllInCell {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *input; // Java: noiseFiller
    struct LIBMATTI_MC_NoiseChunk *chunk;
    double *values;
    int valueCount; // cellWidth * cellWidth * cellHeight
} LIBMATTI_MC_DensityFunction_CacheAllInCell;

typedef struct LIBMATTI_MC_DensityFunction_BeardifierMarker {
    LIBMATTI_MC_DensityFunction base;
} LIBMATTI_MC_DensityFunction_BeardifierMarker;

// --- EndIslandDensityFunction ---
typedef struct LIBMATTI_MC_DensityFunction_EndIsland {
    LIBMATTI_MC_DensityFunction base;
    int64_t seed;
    struct LIBMATTI_MC_SimplexNoise *islandNoise;
} LIBMATTI_MC_DensityFunction_EndIsland;

// --- FindTopSurface ---
// Java: record FindTopSurface(density, upperBound, lowerBound, cellHeight)
typedef struct LIBMATTI_MC_DensityFunction_FindTopSurface {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *density;
    struct LIBMATTI_MC_DensityFunction *upperBound;
    int lowerBound;
    int cellHeight;
} LIBMATTI_MC_DensityFunction_FindTopSurface;

// --- HolderHolder ---
typedef struct LIBMATTI_MC_DensityFunction_HolderHolder {
    LIBMATTI_MC_DensityFunction base;
    struct LIBMATTI_MC_DensityFunction *inner;
} LIBMATTI_MC_DensityFunction_HolderHolder;

#define LIBMATTI_MC_Density_SURFACE 0.0
#define LIBMATTI_MC_Density_UNRECOVERABLY_DENSE 64.0
#define LIBMATTI_MC_Density_UNRECOVERABLY_THIN -64.0

#ifdef __cplusplus
extern "C" {
#endif

// --- Primitive constructors (Java: the records' own constructors) ---
// All return an allocated struct; caller must call
// LIBMATTI_MC_DensityFunction_Free().

LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newConstant(double value);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newAdd(LIBMATTI_MC_DensityFunction *a,
                                                               LIBMATTI_MC_DensityFunction *b);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newMul(LIBMATTI_MC_DensityFunction *a,
                                                               LIBMATTI_MC_DensityFunction *b);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newMin(LIBMATTI_MC_DensityFunction *a,
                                                               LIBMATTI_MC_DensityFunction *b);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newMax(LIBMATTI_MC_DensityFunction *a,
                                                               LIBMATTI_MC_DensityFunction *b);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newClamp(LIBMATTI_MC_DensityFunction *input,
                                                                 double min, double max);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newMapped(
    LIBMATTI_MC_DensityFunction *input, LIBMATTI_MC_DF_MappedType mapType);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newNoise(
    LIBMATTI_MC_DensityFunction_NoiseHolder noise, double xzScale, double yScale);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newInterpolated(
    LIBMATTI_MC_DensityFunction *input);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newFlatCache(
    LIBMATTI_MC_DensityFunction *input, int precompute);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newEndIsland(
    int64_t seed);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newWeirdScaledSampler(
    LIBMATTI_MC_DensityFunction *input,
    LIBMATTI_MC_DensityFunction_NoiseHolder noise, int rarityType);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newFindTopSurface(
    LIBMATTI_MC_DensityFunction *density,
    LIBMATTI_MC_DensityFunction *upperBound, int lowerBound, int cellHeight);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_newSpline(
    struct LIBMATTI_MC_CubicSpline *spline,
    LIBMATTI_MC_DensityFunction *coordinate);

// --- Interface dispatch ---
double LIBMATTI_MC_DensityFunction_compute(LIBMATTI_MC_DensityFunction *self,
                                           LIBMATTI_MC_DensityFunction_Context *ctx);
void LIBMATTI_MC_DensityFunction_fillArray(
    LIBMATTI_MC_DensityFunction *self,
    LIBMATTI_MC_DensityFunction_ContextProvider *provider, double *array,
    int length);
LIBMATTI_MC_DensityFunction *LIBMATTI_MC_DensityFunction_mapAll(
    LIBMATTI_MC_DensityFunction *self, LIBMATTI_MC_Visitor *visitor);
double LIBMATTI_MC_DensityFunction_minValue(LIBMATTI_MC_DensityFunction *self);
double LIBMATTI_MC_DensityFunction_maxValue(LIBMATTI_MC_DensityFunction *self);

// --- Memory management (recursive) ---
void LIBMATTI_MC_DensityFunction_Free(LIBMATTI_MC_DensityFunction *func);
// Frees a graph whose nodes may be shared: every reachable node is collected
// once, its owned leaf storage is released, then the node itself is freed.
// Child edges are not followed during the free, so shared subgraphs are safe.
void LIBMATTI_MC_DensityFunction_FreeGraph(LIBMATTI_MC_DensityFunction **roots,
                                           int rootCount);

#ifdef __cplusplus
}
#endif

#endif
