// Port of net.minecraft.util.CubicSpline.
//
// Java: public interface CubicSpline<C, I extends BoundedFloatFunction<C>> -
// either a constant or a multipoint Hermite spline over a coordinate function.
// The C port keeps the same shape: a node is either constant or a multipoint
// with a coordinate callback, locations, nested values and derivatives.

#ifndef MATTICRAFT_MC_UTIL_CUBICSPLINE_H
#define MATTICRAFT_MC_UTIL_CUBICSPLINE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_CubicSpline LIBMATTI_MC_CubicSpline;

// Java: BoundedFloatFunction.apply(C) for the spline coordinate.
typedef float (*LIBMATTI_MC_CubicSpline_CoordinateApply)(void *coordinate,
                                                         void *point);

// Java: public record Constant<C, I>(float value)
LIBMATTI_MC_CubicSpline *LIBMATTI_MC_CubicSpline_Constant(float value);

// Java: CubicSpline.Multipoint.create(coordinate, locations, values,
//     derivatives) - validates the sizes and computes minValue/maxValue.
// Takes ownership of locations, derivatives, values and the nested nodes.
LIBMATTI_MC_CubicSpline *LIBMATTI_MC_CubicSpline_Multipoint(
    void *coordinate, LIBMATTI_MC_CubicSpline_CoordinateApply apply,
    float coordinateMinValue, float coordinateMaxValue,
    const float *locations, LIBMATTI_MC_CubicSpline **values,
    const float *derivatives, int count);

// Java: public float apply(C point)
float LIBMATTI_MC_CubicSpline_Apply(LIBMATTI_MC_CubicSpline *self, void *point);

// Java: BoundedFloatFunction.minValue() / maxValue()
float LIBMATTI_MC_CubicSpline_MinValue(const LIBMATTI_MC_CubicSpline *self);
float LIBMATTI_MC_CubicSpline_MaxValue(const LIBMATTI_MC_CubicSpline *self);

// Java: the spline tree is immutable, this releases it recursively.
void LIBMATTI_MC_CubicSpline_Free(LIBMATTI_MC_CubicSpline *self);
// Frees a spline DAG whose nested nodes may be shared: every reachable spline
// is released exactly once.
void LIBMATTI_MC_CubicSpline_FreeUnique(LIBMATTI_MC_CubicSpline **roots,
                                        int rootCount);
// Visits the coordinate payload of every multipoint spline once.
void LIBMATTI_MC_CubicSpline_VisitCoordinates(
    LIBMATTI_MC_CubicSpline *root,
    void (*visit)(void *coordinate, void *context), void *context);

#ifdef __cplusplus
}
#endif

#endif
