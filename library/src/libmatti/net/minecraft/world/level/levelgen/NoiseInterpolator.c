// Port of NoiseChunk.NoiseInterpolator.
//
// Java's NoiseInterpolator is a DensityFunctions.MarkerOrMarked node, so its
// per-cell state lives in LIBMATTI_MC_DensityFunction_Interpolated (see
// DensityFunction.c for compute/fillArray).  This file implements the slice
// storage and the incremental interpolation updates.

#include "libmatti/net/minecraft/world/level/levelgen/NoiseChunk.h"

#include "libmatti/net/minecraft/util/Mth.h"

#include <stdlib.h>

// Java: private double[][] allocateSlice(int cellCountY, int cellCountXZ)
//   adouble[cellCountXZ + 1][cellCountY + 1]
void LIBMATTI_MC_NoiseInterpolator_allocateSlice(
    LIBMATTI_MC_NoiseInterpolator *interp) {
  if (!interp || interp->slice0 || interp->slice1)
    return;

  const int rows = interp->sliceWidth > 0 ? interp->sliceWidth : 1;
  const int columns = interp->sliceHeight > 0 ? interp->sliceHeight : 1;

  interp->slice0 = (double **)calloc((size_t)rows, sizeof(double *));
  interp->slice1 = (double **)calloc((size_t)rows, sizeof(double *));
  if (!interp->slice0 || !interp->slice1)
    return;

  for (int i = 0; i < rows; i++) {
    interp->slice0[i] = (double *)calloc((size_t)columns, sizeof(double));
    interp->slice1[i] = (double *)calloc((size_t)columns, sizeof(double));
  }
}

// Java: void selectCellYZ(int cellY, int cellZ)
void LIBMATTI_MC_NoiseInterpolator_selectCellYZ(
    LIBMATTI_MC_NoiseInterpolator *interp, int cellY, int cellZ) {
  if (!interp || !interp->slice0 || !interp->slice1)
    return;
  if (cellZ < 0 || cellZ + 1 >= interp->sliceWidth || cellY < 0 ||
      cellY + 1 >= interp->sliceHeight)
    return;

  interp->noise000 = interp->slice0[cellZ][cellY];
  interp->noise001 = interp->slice0[cellZ + 1][cellY];
  interp->noise100 = interp->slice1[cellZ][cellY];
  interp->noise101 = interp->slice1[cellZ + 1][cellY];
  interp->noise010 = interp->slice0[cellZ][cellY + 1];
  interp->noise011 = interp->slice0[cellZ + 1][cellY + 1];
  interp->noise110 = interp->slice1[cellZ][cellY + 1];
  interp->noise111 = interp->slice1[cellZ + 1][cellY + 1];
}

// Java: void updateForY(double delta)
void LIBMATTI_MC_NoiseInterpolator_updateForY(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta) {
  if (!interp)
    return;
  interp->valueXZ00 = LIBMATTI_MC_Mth_LerpD(delta, interp->noise000, interp->noise010);
  interp->valueXZ10 = LIBMATTI_MC_Mth_LerpD(delta, interp->noise100, interp->noise110);
  interp->valueXZ01 = LIBMATTI_MC_Mth_LerpD(delta, interp->noise001, interp->noise011);
  interp->valueXZ11 = LIBMATTI_MC_Mth_LerpD(delta, interp->noise101, interp->noise111);
}

// Java: void updateForX(double delta)
void LIBMATTI_MC_NoiseInterpolator_updateForX(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta) {
  if (!interp)
    return;
  interp->valueZ0 = LIBMATTI_MC_Mth_LerpD(delta, interp->valueXZ00, interp->valueXZ10);
  interp->valueZ1 = LIBMATTI_MC_Mth_LerpD(delta, interp->valueXZ01, interp->valueXZ11);
}

// Java: void updateForZ(double delta)
void LIBMATTI_MC_NoiseInterpolator_updateForZ(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta) {
  if (!interp)
    return;
  interp->value = LIBMATTI_MC_Mth_LerpD(delta, interp->valueZ0, interp->valueZ1);
}

// Java: private void swapSlices()
void LIBMATTI_MC_NoiseInterpolator_swapSlices(
    LIBMATTI_MC_NoiseInterpolator *interp) {
  if (!interp)
    return;
  double **tmp = interp->slice0;
  interp->slice0 = interp->slice1;
  interp->slice1 = tmp;
}

// Frees the slice storage; the node itself is freed by the NoiseChunk.
void LIBMATTI_MC_NoiseInterpolator_free(LIBMATTI_MC_NoiseInterpolator *interp) {
  if (!interp)
    return;
  for (int i = 0; i < interp->sliceWidth; i++) {
    if (interp->slice0)
      free(interp->slice0[i]);
    if (interp->slice1)
      free(interp->slice1[i]);
  }
  free(interp->slice0);
  free(interp->slice1);
  interp->slice0 = NULL;
  interp->slice1 = NULL;
}
