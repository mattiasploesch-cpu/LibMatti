// Port of net.minecraft.world.level.levelgen.blending.Blender.
//
// Java: Blender holds the BlendingData of the old chunks around the chunk being
// generated and answers two questions:
//   blendOffsetAndFactor(x, z) -> (alpha, blendingOffset) for blendAlpha/blendOffset
//   blendDensity(ctx, density) -> the density blended with the old terrain
// The empty blender is the identity (alpha 1.0, offset 0.0, density unchanged).

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_BLENDING_BLENDER_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_BLENDING_BLENDER_H

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/blending/BlendingData.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_NormalNoise;

// Java: public record BlendingOutput(double alpha, double blendingOffset)
typedef struct LIBMATTI_MC_Blender_BlendingOutput {
    double alpha;
    double blendingOffset;
} LIBMATTI_MC_Blender_BlendingOutput;

typedef struct LIBMATTI_MC_Blender_Entry {
    int64_t key; // ChunkPos.asLong(chunkX, chunkZ)
    LIBMATTI_MC_BlendingData *data; // borrowed
} LIBMATTI_MC_Blender_Entry;

typedef struct LIBMATTI_MC_Blender {
    // Java: Long2ObjectOpenHashMap<BlendingData> heightAndBiomeBlendingData
    LIBMATTI_MC_Blender_Entry *heightEntries;
    int heightCount;
    int heightCapacity;
    // Java: Long2ObjectOpenHashMap<BlendingData> densityBlendingData
    LIBMATTI_MC_Blender_Entry *densityEntries;
    int densityCount;
    int densityCapacity;
    // Java: static SHIFT_NOISE (NormalNoise with NoiseData.DEFAULT_SHIFT)
    const struct LIBMATTI_MC_NormalNoise *shiftNoise; // optional
} LIBMATTI_MC_Blender;

// Java: Blender.empty() / new Blender(new Long2ObjectOpenHashMap(), ...)
LIBMATTI_MC_Blender *LIBMATTI_MC_Blender_Empty(void);
LIBMATTI_MC_Blender *LIBMATTI_MC_Blender_Create(void);
void LIBMATTI_MC_Blender_Free(LIBMATTI_MC_Blender *self);

// Java: put(...) while building the blender from getOrUpdateBlendingData()
void LIBMATTI_MC_Blender_PutHeight(LIBMATTI_MC_Blender *self, int chunkX,
                                   int chunkZ, LIBMATTI_MC_BlendingData *data);
void LIBMATTI_MC_Blender_PutDensity(LIBMATTI_MC_Blender *self, int chunkX,
                                    int chunkZ, LIBMATTI_MC_BlendingData *data);

// Java: public boolean isEmpty()
bool LIBMATTI_MC_Blender_IsEmpty(const LIBMATTI_MC_Blender *self);

// Java: public BlendingOutput blendOffsetAndFactor(int blockX, int blockZ)
LIBMATTI_MC_Blender_BlendingOutput
LIBMATTI_MC_Blender_BlendOffsetAndFactor(const LIBMATTI_MC_Blender *self,
                                         int blockX, int blockZ);

// Java: public double blendDensity(FunctionContext ctx, double density)
double LIBMATTI_MC_Blender_BlendDensity(const LIBMATTI_MC_Blender *self,
                                        const LIBMATTI_MC_DensityFunction_Context *ctx,
                                        double density);

// Java: private Holder<Biome> blendBiome(int quartX, int quartY, int quartZ).
// The port returns the biome id, or -1 when the noise biome should be used.
int LIBMATTI_MC_Blender_BlendBiome(const LIBMATTI_MC_Blender *self, int quartX,
                                   int quartY, int quartZ);

// Java: private static double heightToOffset(double height)
double LIBMATTI_MC_Blender_HeightToOffset(double height);

#ifdef __cplusplus
}
#endif

#endif
