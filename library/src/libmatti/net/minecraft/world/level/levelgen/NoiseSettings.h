// Port of net.minecraft.world.level.levelgen.NoiseSettings.
//
// Java: public record NoiseSettings(int minY, int height, int sizeHorizontal,
//     int sizeVertical) - the vertical world shape the chunk generator fills.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISESETTINGS_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISESETTINGS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_NoiseSettings
{
    int minY;
    int height;
    int sizeHorizontal;
    int sizeVertical;
} LIBMATTI_MC_NoiseSettings;

// Java: NoiseSettings.OVERWORLD
void LIBMATTI_MC_NoiseSettings_InitOverworld(LIBMATTI_MC_NoiseSettings *settings);

#ifdef __cplusplus
}
#endif

#endif
