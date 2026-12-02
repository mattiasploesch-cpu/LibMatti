#include "libmatti/net/minecraft/world/level/levelgen/NoiseGeneratorSettings.h"

void LIBMATTI_MC_NoiseGeneratorSettings_InitOverworld(LIBMATTI_MC_NoiseGeneratorSettings *settings,
                                                       int64_t seed)
{
    LIBMATTI_MC_NoiseSettings_InitOverworld(&settings->noiseSettings);
    settings->defaultBlock = "STONE";
    settings->defaultFluid = "WATER";
    // Java: NoiseGeneratorSettings.OVERWORLD.seaLevel() = 63
    settings->seaLevel = 63;
    settings->aquifersEnabled = true;
    settings->oreVeinsEnabled = true;
    settings->useLegacyRandomSource = false;
    LIBMATTI_MC_NoiseRouter_Init(&settings->noiseRouter, seed);
}

void LIBMATTI_MC_NoiseGeneratorSettings_Free(LIBMATTI_MC_NoiseGeneratorSettings *settings)
{
    LIBMATTI_MC_NoiseRouter_Free(&settings->noiseRouter);
}
