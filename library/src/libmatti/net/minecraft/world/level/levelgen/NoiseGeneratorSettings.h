// Port of net.minecraft.world.level.levelgen.NoiseGeneratorSettings.
//
// Java: public record NoiseGeneratorSettings(NoiseSettings noiseSettings,
//     BlockState defaultBlock, BlockState defaultFluid, NoiseRouter noiseRouter,
//     SurfaceRule surfaceRule, List<MobSpawnSettings.SpawnerData> spawnTarget,
//     int seaLevel, boolean disableMobGeneration, boolean aquifersEnabled,
//     boolean oreVeinsEnabled, boolean useLegacyRandomSource).

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEGENERATORSETTINGS_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEGENERATORSETTINGS_H

#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouter.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseSettings.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_NoiseGeneratorSettings
{
// Java: NoiseSettings noiseSettings
    LIBMATTI_MC_NoiseSettings noiseSettings;
// Java: BlockState defaultBlock / defaultFluid
    const char *defaultBlock;
    const char *defaultFluid;
// Java: NoiseRouter noiseRouter
    LIBMATTI_MC_NoiseRouter noiseRouter;
// Java: int seaLevel / boolean aquifersEnabled / oreVeinsEnabled
    int seaLevel;
    bool aquifersEnabled;
    bool oreVeinsEnabled;
    bool useLegacyRandomSource;
} LIBMATTI_MC_NoiseGeneratorSettings;

// Java: NoiseGeneratorSettings.overworld(...) - the port's overworld preset.
void LIBMATTI_MC_NoiseGeneratorSettings_InitOverworld(LIBMATTI_MC_NoiseGeneratorSettings *settings,
                                                       int64_t seed);
void LIBMATTI_MC_NoiseGeneratorSettings_Free(LIBMATTI_MC_NoiseGeneratorSettings *settings);

#ifdef __cplusplus
}
#endif

#endif
