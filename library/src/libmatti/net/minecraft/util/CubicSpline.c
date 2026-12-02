// Port of net.minecraft.util.CubicSpline.

#include "libmatti/net/minecraft/util/CubicSpline.h"
#include "libmatti/net/minecraft/util/Mth.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// Java: public interface CubicSpline - Constant or Multipoint.
struct LIBMATTI_MC_CubicSpline
{
    int constant; // Java: instanceof CubicSpline.Constant
    float value;  // Constant.value

    void *coordinate;
    LIBMATTI_MC_CubicSpline_CoordinateApply coordinateApply;
    float *locations;
    LIBMATTI_MC_CubicSpline **values;
    float *derivatives;
    int count;
    float minValue;
    float maxValue;
};

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_CubicSpline_Constant(float value)
{
    LIBMATTI_MC_CubicSpline *self =
        (LIBMATTI_MC_CubicSpline *)calloc(1, sizeof(*self));
    if (!self)
    {
        return NULL;
    }
    self->constant = 1;
    self->value = value;
    self->minValue = value;
    self->maxValue = value;
    return self;
}

// Java: Multipoint.linearExtend(float, float[], float, float[], int)
static float linear_extend(float input, const float *locations, float value,
                           const float *derivatives, int index)
{
    float f = derivatives[index];
    return f == 0.0F ? value : value + f * (input - locations[index]);
}

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_CubicSpline_Multipoint(
    void *coordinate, LIBMATTI_MC_CubicSpline_CoordinateApply apply,
    float coordinateMinValue, float coordinateMaxValue,
    const float *locations, LIBMATTI_MC_CubicSpline **values,
    const float *derivatives, int count)
{
    // Java: validateSizes - equal, non-zero lengths.
    if (!locations || !values || !derivatives || count <= 0)
    {
        return NULL;
    }

    LIBMATTI_MC_CubicSpline *self =
        (LIBMATTI_MC_CubicSpline *)calloc(1, sizeof(*self));
    if (!self)
    {
        return NULL;
    }

    self->coordinate = coordinate;
    self->coordinateApply = apply;
    self->count = count;
    self->locations = (float *)malloc(sizeof(float) * (size_t)count);
    self->derivatives = (float *)malloc(sizeof(float) * (size_t)count);
    self->values = (LIBMATTI_MC_CubicSpline **)malloc(
        sizeof(LIBMATTI_MC_CubicSpline *) * (size_t)count);
    if (!self->locations || !self->derivatives || !self->values)
    {
        free(self->locations);
        free(self->derivatives);
        free(self->values);
        free(self);
        return NULL;
    }
    memcpy(self->locations, locations, sizeof(float) * (size_t)count);
    memcpy(self->derivatives, derivatives, sizeof(float) * (size_t)count);
    memcpy(self->values, values,
           sizeof(LIBMATTI_MC_CubicSpline *) * (size_t)count);

    // Java: Multipoint.create - minValue/maxValue bounds.
    int last = count - 1;
    float minValue = INFINITY;
    float maxValue = -INFINITY;
    if (coordinateMinValue < self->locations[0])
    {
        float f4 = linear_extend(coordinateMinValue, self->locations,
                                 self->values[0]->minValue, self->derivatives, 0);
        float f5 = linear_extend(coordinateMinValue, self->locations,
                                 self->values[0]->maxValue, self->derivatives, 0);
        minValue = fminf(minValue, fminf(f4, f5));
        maxValue = fmaxf(maxValue, fmaxf(f4, f5));
    }
    if (coordinateMaxValue > self->locations[last])
    {
        float f24 = linear_extend(coordinateMaxValue, self->locations,
                                  self->values[last]->minValue,
                                  self->derivatives, last);
        float f25 = linear_extend(coordinateMaxValue, self->locations,
                                  self->values[last]->maxValue,
                                  self->derivatives, last);
        minValue = fminf(minValue, fminf(f24, f25));
        maxValue = fmaxf(maxValue, fmaxf(f24, f25));
    }
    for (int i = 0; i < count; i++)
    {
        minValue = fminf(minValue, self->values[i]->minValue);
        maxValue = fmaxf(maxValue, self->values[i]->maxValue);
    }
    for (int j = 0; j < last; j++)
    {
        float f26 = self->locations[j];
        float f6 = self->locations[j + 1];
        float f7 = f6 - f26;
        float f8 = self->values[j]->minValue;
        float f9 = self->values[j]->maxValue;
        float f10 = self->values[j + 1]->minValue;
        float f11 = self->values[j + 1]->maxValue;
        float f12 = self->derivatives[j];
        float f13 = self->derivatives[j + 1];
        if (f12 != 0.0F || f13 != 0.0F)
        {
            float f14 = f12 * f7;
            float f15 = f13 * f7;
            float f16 = fminf(f8, f10);
            float f17 = fmaxf(f9, f11);
            float f18 = f14 - f11 + f8;
            float f19 = f14 - f10 + f9;
            float f20 = -f15 + f10 - f9;
            float f21 = -f15 + f11 - f8;
            float f22 = fminf(f18, f20);
            float f23 = fmaxf(f19, f21);
            minValue = fminf(minValue, f16 + 0.25F * f22);
            maxValue = fmaxf(maxValue, f17 + 0.25F * f23);
        }
    }

    self->minValue = minValue;
    self->maxValue = maxValue;
    return self;
}

// Java: Mth.binarySearch(0, length, i -> value < locations[i]) - 1
static int find_interval_start(const float *locations, int count, float value)
{
    int min = 0;
    int i = count;
    while (i > 0)
    {
        int j = i / 2;
        int k = min + j;
        if (value < locations[k])
        {
            i = j;
        }
        else
        {
            min = k + 1;
            i -= j + 1;
        }
    }
    return min - 1;
}

float LIBMATTI_MC_CubicSpline_Apply(LIBMATTI_MC_CubicSpline *self, void *point)
{
    if (!self)
    {
        return 0.0F;
    }
    if (self->constant)
    {
        return self->value;
    }

    float f = self->coordinateApply
                  ? self->coordinateApply(self->coordinate, point)
                  : 0.0F;
    int i = find_interval_start(self->locations, self->count, f);
    int j = self->count - 1;
    if (i < 0)
    {
        return linear_extend(f, self->locations,
                             LIBMATTI_MC_CubicSpline_Apply(self->values[0], point),
                             self->derivatives, 0);
    }
    if (i == j)
    {
        return linear_extend(f, self->locations,
                             LIBMATTI_MC_CubicSpline_Apply(self->values[j], point),
                             self->derivatives, j);
    }

    float f1 = self->locations[i];
    float f2 = self->locations[i + 1];
    float f3 = (f - f1) / (f2 - f1);
    float f4 = self->derivatives[i];
    float f5 = self->derivatives[i + 1];
    float f6 = LIBMATTI_MC_CubicSpline_Apply(self->values[i], point);
    float f7 = LIBMATTI_MC_CubicSpline_Apply(self->values[i + 1], point);
    float f8 = f4 * (f2 - f1) - (f7 - f6);
    float f9 = -f5 * (f2 - f1) + (f7 - f6);
    return LIBMATTI_MC_Mth_Lerp(f3, f6, f7) +
           f3 * (1.0F - f3) * LIBMATTI_MC_Mth_Lerp(f3, f8, f9);
}

float LIBMATTI_MC_CubicSpline_MinValue(const LIBMATTI_MC_CubicSpline *self)
{
    return self ? self->minValue : 0.0F;
}

float LIBMATTI_MC_CubicSpline_MaxValue(const LIBMATTI_MC_CubicSpline *self)
{
    return self ? self->maxValue : 0.0F;
}

void LIBMATTI_MC_CubicSpline_Free(LIBMATTI_MC_CubicSpline *self)
{
    if (!self)
    {
        return;
    }
    if (!self->constant)
    {
        for (int i = 0; i < self->count; i++)
        {
            LIBMATTI_MC_CubicSpline_Free(self->values[i]);
        }
        free(self->values);
        free(self->locations);
        free(self->derivatives);
    }
    free(self);
}


typedef struct SplineList {
    LIBMATTI_MC_CubicSpline **items;
    int count;
    int capacity;
} SplineList;

static int spline_contains(const SplineList *list, LIBMATTI_MC_CubicSpline *self)
{
    for (int i = 0; i < list->count; i++)
        if (list->items[i] == self)
            return 1;
    return 0;
}

static void spline_push(SplineList *list, LIBMATTI_MC_CubicSpline *self)
{
    if (spline_contains(list, self))
        return;
    if (list->count == list->capacity)
    {
        int next = list->capacity ? list->capacity * 2 : 64;
        LIBMATTI_MC_CubicSpline **items = (LIBMATTI_MC_CubicSpline **)
            realloc(list->items, sizeof(*items) * (size_t) next);
        if (!items)
            return;
        list->items = items;
        list->capacity = next;
    }
    list->items[list->count++] = self;
}

static void spline_collect(LIBMATTI_MC_CubicSpline *self, SplineList *list)
{
    if (!self || spline_contains(list, self))
        return;
    spline_push(list, self);
    if (!self->constant)
    {
        for (int i = 0; i < self->count; i++)
            spline_collect(self->values[i], list);
    }
}

void LIBMATTI_MC_CubicSpline_FreeUnique(LIBMATTI_MC_CubicSpline **roots,
                                        int rootCount)
{
    SplineList list = {0};
    for (int i = 0; i < rootCount; i++)
        spline_collect(roots ? roots[i] : NULL, &list);
    for (int i = 0; i < list.count; i++)
    {
        LIBMATTI_MC_CubicSpline *self = list.items[i];
        if (!self->constant)
        {
            free(self->values);
            free(self->locations);
            free(self->derivatives);
        }
        free(self);
    }
    free(list.items);
}


void LIBMATTI_MC_CubicSpline_VisitCoordinates(
    LIBMATTI_MC_CubicSpline *root,
    void (*visit)(void *coordinate, void *context), void *context)
{
    if (!root || !visit)
        return;
    SplineList list = {0};
    spline_collect(root, &list);
    for (int i = 0; i < list.count; i++)
        if (!list.items[i]->constant && list.items[i]->coordinate)
            visit(list.items[i]->coordinate, context);
    free(list.items);
}
